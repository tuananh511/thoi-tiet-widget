// Dich JSON cua tung nguon thanh struct Data. Khong dung mang, nen test duoc.
// Quy uoc: so lieu nguon khong cho thi de -1 (hoac NODATA voi nhiet do), khong bia.
#include "../app.h"

// ───────── ngay gio ─────────
static long long days_civil(int y,int m,int d){ // so ngay tu 1970-01-01
    y-=m<=2; long long era=(y>=0?y:y-399)/400; int yoe=(int)(y-era*400),doy=(153*(m+(m>2?-3:9))+2)/5+d-1;
    return era*146097+yoe*365+yoe/4-yoe/100+doy-719468;
}
static int dow(long long days){ return (int)(((days+4)%7+7)%7); } // 0: chu nhat
static BOOL iso(const char *j,const char *path,long long *day,int *hour){ // "2026-12-30[T ]07..."
    const char *p=jfind(j,path); int y,m,d,h=0; if(!p||*p!='"') return FALSE;
    if(sscanf(p+1,"%4d-%2d-%2d%*c%2d",&y,&m,&d,&h)<3||m<1||m>12) return FALSE;
    *day=days_civil(y,m,d); if(hour) *hour=h;
    return TRUE;
}
long long utc_hour(void){ SYSTEMTIME s; GetSystemTime(&s); return days_civil(s.wYear,s.wMonth,s.wDay)*24+s.wHour; }
static long long fdiv(long long a,long long b){ return a/b-(a%b<0); }

// ───────── loi ─────────
static BOOL has(const char *j,const char *a){ // tim khong phan biet hoa thuong
    size_t n=strlen(a); if(j) for(;*j;j++) if(!_strnicmp(j,a,n)) return TRUE;
    return FALSE;
}
static BOOL fail(Data *d,int s,int code,const char *j){
    const WCHAR *m;
    if(code==0){ m=L"không kết nối được"; d->s[s].flags|=NETFAIL; }
    else if(code==200&&s!=S_AIR&&s!=S_WAQI) m=L"dữ liệu trả về lạ";
    else if(code==429) m=L"đã hết hạn mức";
    else if(s==S_GOOGLE&&code==403) m=L"chưa bật Weather API, billing";
    else if(has(j,"expired")) m=L"API key đã hết hạn";
    else if(has(j,"no_nearest")||has(j,"No matching location")||has(j,"Unknown station")||code==404) m=L"không có dữ liệu ở đây";
    else if(has(j,"limit")||has(j,"quota")||has(j,"too_many")||has(j,"exceeded")) m=L"đã hết hạn mức";
    else if(code==401||has(j,"api key")||has(j,"api_key")||has(j,"invalid key")) m=L"API key không hợp lệ";
    else if(code==403) m=L"key không có quyền";
    else if(code>=500) m=L"máy chủ đang lỗi";
    else m=L"yêu cầu bị từ chối";
    lstrcpynW(d->s[s].err,m,64); return FALSE;
}
static Cur *begin(Data *d,int s){
    Cur *c=&d->s[s].now; memset(c,0,sizeof *c); c->feels=NODATA; c->hum=c->uv=c->rain=c->dir=c->at=-1; d->s[s].err[0]=0; return c;
}
static BOOL done(Data *d,int s){ // nguon khong kem mo ta thi dung ten chung
    Cur *c=&d->s[s].now; if(!c->desc[0]) wcscpy(c->desc,KINDNAME[c->kind]);
    d->s[s].flags|=HAVE_NOW; return TRUE;
}

static void put_hour(Data *d,int s,long long hour,double t,int rain,int kind,BOOL night,int dir,int kmh){
    Src *o=&d->s[s]; if(!(o->flags&HAVE_HOURS)){ o->hr0=d->hour; for(int i=0;i<NHR;i++) o->hr[i].temp=NODATA; }
    long long i=hour-o->hr0; if(i<0||i>=NHR||t<=NODATA) return;
    Hour *h=&o->hr[i]; h->temp=(short)lround(t); h->rain=(signed char)(rain>100?100:rain); h->kind=(signed char)kind; h->night=night!=0;
    h->dir=(signed char)(dir<0?-1:((dir%360)*2+22)/45%16); h->wind=(unsigned char)(kmh<0?0:kmh>255?255:kmh); o->flags|=HAVE_HOURS;
}

// ───────── Google ─────────
static int kind_word(const char *j,const char *path){ // CHANCE_OF_SHOWERS, partlycloudy_day...
    char t[64]; const char *p=jfind(j,path); int n=0; if(!p||*p!='"') return K_NONE;
    for(p++;*p&&*p!='"'&&n<63;p++) t[n++]=(char)(*p>='a'&&*p<='z'?*p-32:*p);
    t[n]=0;
#define WORD_(w) strstr(t,w)
    if(WORD_("THUNDER")) return K_STORM;
    if(WORD_("SNOW")||WORD_("HAIL")||WORD_("SLEET")||WORD_("ICE")) return K_SNOW;
    if(WORD_("RAIN")||WORD_("SHOWER")||WORD_("DRIZZLE")) return K_RAIN;
    if(WORD_("FOG")||WORD_("HAZE")||WORD_("MIST")) return K_FOG;
    if(WORD_("WIND")) return K_WIND;
    if(WORD_("CLEAR")||WORD_("FAIR")) return K_CLEAR;
    if(WORD_("PARTLY")) return K_PARTLY;
    if(WORD_("CLOUD")) return K_CLOUDY;
    return K_NONE;
}
static BOOL jdeg(const char *j,const char *obj,int *o){ // {degrees:0} co the bi luoc so 0
    const char *p=jfind(j,obj); if(!p||*p!='{') return FALSE;
    *o=jint(p,"degrees",0); return TRUE;
}
BOOL parse_google_now(int code,const char *j,Data *d){
    Cur *g=begin(d,S_GOOGLE); if(code!=200||!jdeg(j,"temperature",&g->temp)) return fail(d,S_GOOGLE,code,j);
    jdeg(j,"feelsLikeTemperature",&g->feels);
    g->hum=jint(j,"relativeHumidity",-1); g->uv=jint(j,"uvIndex",0);
    g->wind=jint(j,"wind.speed.value",0); g->dir=jint(j,"wind.direction.degrees",jfind(j,"wind.direction")?0:-1); g->rain=jint(j,"precipitation.probability.percent",0);
    g->kind=kind_word(j,"weatherCondition.type"); g->night=!jis(j,"isDaytime","true");
    jstr(j,"weatherCondition.description.text",g->desc,64); return done(d,S_GOOGLE);
}
BOOL parse_google_days(int code,const char *j,Data *d){
    Src *s=&d->s[S_GOOGLE]; s->ndays=0;
    for(const char *o=code==200?jfirst(jfind(j,"forecastDays")):0;o&&s->ndays<NDAY;o=jnext(o)){
        Day *y=&s->day[s->ndays]; if(!jdeg(o,"maxTemperature",&y->hi)||!jdeg(o,"minTemperature",&y->lo)) break;
        const char *pd=jfind(o,"daytimeForecast"),*pn=jfind(o,"nighttimeForecast"),*pf=jfind(o,"fullDayForecast");
        if(pf) pd=pf;                                       // Nhat, Han
        y->kind=kind_word(pd,"weatherCondition.type"); if(!y->kind) y->kind=kind_word(pn,"weatherCondition.type");
        int a=jint(pd,"precipitation.probability.percent",0),b=jint(pn,"precipitation.probability.percent",0);
        y->rain=a>b?a:b;
        y->dow=dow(days_civil(jint(o,"displayDate.year",1970),jint(o,"displayDate.month",1),jint(o,"displayDate.day",1)));
        s->ndays++;
    }
    if(!s->ndays) return fail(d,S_GOOGLE,code,j);
    s->flags|=HAVE_DAYS; return TRUE;
}

BOOL parse_google_hours(int code,const char *j,Data *d){
    for(const char *o=code==200?jfirst(jfind(j,"forecastHours")):0;o;o=jnext(o)){ long long day; int h,t;
        if(iso(o,"interval.startTime",&day,&h)&&jdeg(o,"temperature",&t))
            put_hour(d,S_GOOGLE,day*24+h,t,jint(o,"precipitation.probability.percent",0),kind_word(o,"weatherCondition.type"),!jis(o,"isDaytime","true"),
                jint(o,"wind.direction.degrees",-1),jint(o,"wind.speed.value",0)); }
    return (d->s[S_GOOGLE].flags&HAVE_HOURS)!=0;            // thieu phan nay khong coi la nguon hong
}

// ───────── AccuWeather ─────────
static int kind_accu(int i){
    static const BYTE t[]={0,1,1,2,2,2,3,3,3,0,0,7,4,4,4,5,5,5,4,6,6,6,6,6,6,6,6,0,0,6,1,1,8,1,1,2,2,2,3,4,4,5,5,6,6};
    return i>0&&i<(int)sizeof t?t[i]:K_NONE;
}
BOOL parse_accu_loc(int code,const char *j,Data *d,WCHAR *key,int n){
    if(code==200&&jstr(j,"Key",key,n)&&key[0]) return TRUE;
    return fail(d,S_ACCU,code==200?404:code,j);
}
BOOL parse_accu_now(int code,const char *j,Data *d){
    Cur *c=begin(d,S_ACCU); const char *o=code==200?jfirst(j):0;
    double t=jnum(o,"Temperature.Metric.Value",NODATA); if(t==NODATA) return fail(d,S_ACCU,code,j);
    c->temp=(int)lround(t); c->feels=jint(o,"RealFeelTemperature.Metric.Value",NODATA);
    c->hum=jint(o,"RelativeHumidity",-1); c->wind=jint(o,"Wind.Speed.Metric.Value",-1); c->dir=jint(o,"Wind.Direction.Degrees",-1); c->uv=jint(o,"UVIndex",-1);
    c->kind=kind_accu(jint(o,"WeatherIcon",0)); c->night=jis(o,"IsDayTime","false");
    jstr(o,"WeatherText",c->desc,64); return done(d,S_ACCU);
}
BOOL parse_accu_days(int code,const char *j,Data *d){
    Src *s=&d->s[S_ACCU]; s->ndays=0; long long day;
    for(const char *o=code==200?jfirst(jfind(j,"DailyForecasts")):0;o&&s->ndays<NDAY&&iso(o,"Date",&day,0);o=jnext(o)){
        Day *y=&s->day[s->ndays++]; y->dow=dow(day);
        y->hi=jint(o,"Temperature.Maximum.Value",NODATA); y->lo=jint(o,"Temperature.Minimum.Value",NODATA);
        y->kind=kind_accu(jint(o,"Day.Icon",0));
        int a=jint(o,"Day.PrecipitationProbability",-1),b=jint(o,"Night.PrecipitationProbability",-1); y->rain=a>b?a:b;
    }
    if(!s->ndays) return fail(d,S_ACCU,code,j);
    s->flags|=HAVE_DAYS; return TRUE;
}

BOOL parse_accu_hours(int code,const char *j,Data *d){
    for(const char *o=code==200?jfirst(j):0;o;o=jnext(o))
        put_hour(d,S_ACCU,(long long)(jnum(o,"EpochDateTime",0)/3600),jnum(o,"Temperature.Value",NODATA),jint(o,"PrecipitationProbability",-1),
            kind_accu(jint(o,"WeatherIcon",0)),jis(o,"IsDaylight","false"),jint(o,"Wind.Direction.Degrees",-1),jint(o,"Wind.Speed.Value",0));
    return (d->s[S_ACCU].flags&HAVE_HOURS)!=0;
}

// ───────── gop du bao theo gio thanh ngay (OpenWeather, Yr) ─────────
typedef struct { Day d[NDAY]; int off[NDAY],n; long long today; int tz; int hournow; } Agg;
static void agg_init(Agg *a,long long hour,int tz){ memset(a,0,sizeof *a); a->tz=tz;
    a->today=fdiv(hour*60+tz,1440); a->hournow=(int)(fdiv(hour*60+tz,60)-a->today*24);
    for(int i=0;i<NDAY;i++){ a->d[i].hi=-1000; a->d[i].lo=1000; a->d[i].rain=-1; a->off[i]=99; a->d[i].dow=dow(a->today+i); } }
static void agg_add(Agg *a,long long hour,double hi,double lo,int kind,int rain){
    long long m=hour*60+a->tz; int i=(int)(fdiv(m,1440)-a->today); if(i<0||i>=NDAY) return;
    Day *y=&a->d[i]; int h=(int)(fdiv(m,60)-fdiv(m,1440)*24),off=abs(h-13);
    if(lround(hi)>y->hi) y->hi=(int)lround(hi);
    if(lround(lo)<y->lo) y->lo=(int)lround(lo);
    if(rain>y->rain) y->rain=rain;
    if(kind&&off<a->off[i]){ y->kind=kind; a->off[i]=off; }  // lay bieu tuong gan 13 gio nhat
    if(i>=a->n) a->n=i+1;
}
static void agg_out(Agg *a,Src *s){
    for(s->ndays=0;s->ndays<a->n&&a->d[s->ndays].hi>-1000;s->ndays++) s->day[s->ndays]=a->d[s->ndays];
    // Chi con phan cuoi ngay thi cao/thap cua hom nay khong dung nua: bo trong
    if(s->ndays&&a->hournow>6) s->day[0].hi=s->day[0].lo=NODATA;
    if(s->ndays) s->flags|=HAVE_DAYS;
}

// ───────── OpenWeather ─────────
static int kind_owm(int i){ return i>=200&&i<300?K_STORM:i>=300&&i<600?K_RAIN:i>=600&&i<700?K_SNOW:i==771||i==781?K_WIND:
    i>=700&&i<800?K_FOG:i==800?K_CLEAR:i==801||i==802?K_PARTLY:i>802?K_CLOUDY:K_NONE; }
BOOL parse_owm_now(int code,const char *j,Data *d){
    Cur *c=begin(d,S_OWM); double t=code==200?jnum(j,"main.temp",NODATA):NODATA; if(t==NODATA) return fail(d,S_OWM,code,j);
    WCHAR ic[8]; c->temp=(int)lround(t); c->feels=jint(j,"main.feels_like",NODATA); c->hum=jint(j,"main.humidity",-1);
    c->wind=(int)lround(jnum(j,"wind.speed",0)*3.6); c->kind=kind_owm(jint(j,"weather.0.id",0)); c->dir=jint(j,"wind.deg",-1);
    jstr(j,"weather.0.icon",ic,8); c->night=wcschr(ic,L'n')!=0; jstr(j,"weather.0.description",c->desc,64);
    return done(d,S_OWM);
}
BOOL parse_owm_days(int code,const char *j,Data *d){
    if(code!=200||!jfirst(jfind(j,"list"))) return fail(d,S_OWM,code,j);
    Agg a; agg_init(&a,d->hour,jint(j,"city.timezone",d->tz*60)/60);
    for(const char *o=jfirst(jfind(j,"list"));o;o=jnext(o)){ double t=jnum(o,"main.temp",0),p=jnum(o,"pop",-1);
        put_hour(d,S_OWM,(long long)(jnum(o,"dt",0)/3600),t,p<0?-1:(int)lround(p*100),kind_owm(jint(o,"weather.0.id",0)),jis(o,"sys.pod","\"n\""),
            jint(o,"wind.deg",-1),(int)lround(jnum(o,"wind.speed",0)*3.6));
        agg_add(&a,(long long)(jnum(o,"dt",0)/3600),jnum(o,"main.temp_max",t),jnum(o,"main.temp_min",t),kind_owm(jint(o,"weather.0.id",0)),p<0?-1:(int)lround(p*100)); }
    agg_out(&a,&d->s[S_OWM]); return TRUE;
}

// ───────── WeatherAPI.com ─────────
static int kind_wapi(int i){
    if(i==1000) return K_CLEAR;
    if(i==1003) return K_PARTLY;
    if(i==1006||i==1009) return K_CLOUDY;
    if(i==1030||i==1135||i==1147) return K_FOG;
    if(i==1087||(i>=1273&&i<=1282)) return K_STORM;
    if(i==1066||i==1069||i==1114||i==1117||(i>=1204&&i<=1237)||(i>=1249&&i<=1264)) return K_SNOW;
    return i>1000?K_RAIN:K_NONE;
}
BOOL parse_wapi(int code,const char *j,Data *d){
    Cur *c=begin(d,S_WAPI); Src *s=&d->s[S_WAPI]; const char *n=code==200?jfind(j,"current"):0; double t=jnum(n,"temp_c",NODATA);
    if(t==NODATA) return fail(d,S_WAPI,code,j);
    c->temp=(int)lround(t); c->feels=jint(n,"feelslike_c",NODATA); c->hum=jint(n,"humidity",-1); c->wind=jint(n,"wind_kph",-1); c->dir=jint(n,"wind_degree",-1);
    c->uv=jint(n,"uv",-1); c->night=jint(n,"is_day",1)==0; c->kind=kind_wapi(jint(n,"condition.code",0)); jstr(n,"condition.text",c->desc,64);
    s->ndays=0; long long day;
    for(const char *o=jfirst(jfind(j,"forecast.forecastday"));o&&s->ndays<NDAY&&iso(o,"date",&day,0);o=jnext(o)){
        Day *y=&s->day[s->ndays++]; y->dow=dow(day); y->hi=jint(o,"day.maxtemp_c",NODATA); y->lo=jint(o,"day.mintemp_c",NODATA);
        y->rain=jint(o,"day.daily_chance_of_rain",-1); y->kind=kind_wapi(jint(o,"day.condition.code",0));
        for(const char *q=jfirst(jfind(o,"hour"));q;q=jnext(q))
            put_hour(d,S_WAPI,(long long)(jnum(q,"time_epoch",0)/3600),jnum(q,"temp_c",NODATA),jint(q,"chance_of_rain",-1),
                kind_wapi(jint(q,"condition.code",0)),jint(q,"is_day",1)==0,jint(q,"wind_degree",-1),jint(q,"wind_kph",0)); }
    if(s->ndays) s->flags|=HAVE_DAYS;
    return done(d,S_WAPI);
}

// ───────── Yr / MET Norway ─────────
BOOL parse_yr(int code,const char *j,Data *d){
    const char *ts=code==200?jfirst(jfind(j,"properties.timeseries")):0; if(!ts) return fail(d,S_YR,code,j);
    Agg a; agg_init(&a,d->hour,d->tz); d->nyr=0;
    for(const char *o=ts;o;o=jnext(o)){
        long long day; int h; if(!iso(o,"time",&day,&h)) continue;
        h+=(int)(day*24-d->hour);                           // con may gio nua
        const char *q=jfind(o,"data.instant.details"),*n1=jfind(o,"data.next_1_hours"),*n6=jfind(o,"data.next_6_hours");
        double t=jnum(q,"air_temperature",NODATA); if(t==NODATA) continue;
        const char *n=n1?n1:n6; int kind=kind_word(n,"summary.symbol_code"),rain=jint(n,"details.probability_of_precipitation",-1);
        if(h==d->nyr&&d->nyr<NHOUR&&n){
            Cur *c=begin(d,S_YR); WCHAR sy[48]; c->temp=(int)lround(t); c->hum=jint(q,"relative_humidity",-1);
            c->wind=(int)lround(jnum(q,"wind_speed",0)*3.6); c->dir=jint(q,"wind_from_direction",-1); c->rain=rain; c->kind=kind;
            jstr(n,"summary.symbol_code",sy,48); c->night=wcsstr(sy,L"_night")!=0; wcscpy(c->desc,KINDNAME[kind]);
            d->yr[d->nyr++]=*c; }
        if(n){ WCHAR sy[48]; jstr(n,"summary.symbol_code",sy,48); put_hour(d,S_YR,d->hour+h,t,rain,kind,wcsstr(sy,L"_night")!=0,
            jint(q,"wind_from_direction",-1),(int)lround(jnum(q,"wind_speed",0)*3.6)); }
        agg_add(&a,d->hour+h,t,t,kind,rain);
        if(!n1&&n6) agg_add(&a,d->hour+h+3,jnum(n6,"details.air_temperature_max",t),jnum(n6,"details.air_temperature_min",t),kind,rain);
    }
    if(!d->nyr) return fail(d,S_YR,code,j);
    d->yrhour=d->hour; d->s[S_YR].now=d->yr[0]; agg_out(&a,&d->s[S_YR]); return done(d,S_YR);
}

// ───────── Open-Meteo ─────────
static int kind_wmo(int i){ return i==0||i==1?K_CLEAR:i==2?K_PARTLY:i==3?K_CLOUDY:i==45||i==48?K_FOG:i>=95?K_STORM:
    (i>=71&&i<=77)||i==85||i==86?K_SNOW:i>=51?K_RAIN:K_NONE; }
BOOL parse_om(int code,const char *j,Data *d){
    Cur *c=begin(d,S_OM); Src *s=&d->s[S_OM]; const char *n=code==200?jfind(j,"current"):0; double t=jnum(n,"temperature_2m",NODATA);
    if(t==NODATA) return fail(d,S_OM,code,j);
    c->temp=(int)lround(t); c->feels=jint(n,"apparent_temperature",NODATA); c->hum=jint(n,"relative_humidity_2m",-1);
    c->wind=jint(n,"wind_speed_10m",-1); c->dir=jint(n,"wind_direction_10m",-1); c->uv=jint(n,"uv_index",-1); c->rain=jint(n,"precipitation_probability",-1);
    c->night=jint(n,"is_day",1)==0; c->kind=kind_wmo(jint(n,"weather_code",-1));
    s->ndays=0; const char *y=jfind(j,"daily");
    for(int i=0;i<NDAY;i++){ char p[48]; long long day; Day *o=&s->day[i];
#define AT(f) (sprintf(p,f ".%d",i),p)
        if(!iso(y,AT("time"),&day,0)) break;
        o->dow=dow(day); o->hi=jint(y,AT("temperature_2m_max"),NODATA); o->lo=jint(y,AT("temperature_2m_min"),NODATA);
        if(o->hi==NODATA) break;
        o->rain=jint(y,AT("precipitation_probability_max"),-1); o->kind=kind_wmo(jint(y,AT("weather_code"),-1)); s->ndays=i+1; }
    if(s->ndays) s->flags|=HAVE_DAYS;
    int off=jint(j,"utc_offset_seconds",99999); y=jfind(j,"hourly"); // gio trong bang nay la gio dia phuong
    if(off!=99999){ d->tzx=off/60; d->zoned=1;
        for(int i=0;i<NHR+2;i++){ char p[48]; long long day; int h; if(!iso(y,AT("time"),&day,&h)) break;
            long long at=fdiv((day*24+h)*60-off/60,60); double v=jnum(y,AT("temperature_2m"),NODATA);
            int rn=jint(y,AT("precipitation_probability"),-1),kd=kind_wmo(jint(y,AT("weather_code"),-1));
            int nt=jint(y,AT("is_day"),1)==0,wd=jint(y,AT("wind_direction_10m"),-1);
            put_hour(d,S_OM,at,v,rn,kd,nt,wd,jint(y,AT("wind_speed_10m"),0)); } }
    return done(d,S_OM);
}

// ───────── KTTV (khituongvietnam.gov.vn) ─────────
// Khong dung hai truong cua ban ghi ngay: PoP khong phai xac suat mua (ghi 96 cho ngay khong mua), va Direction
// khong khop huong gio cua Yr (30/12/2026, Hai Phong: 224 do trong ngay gio dong bac).
static int kind_viet(const WCHAR *t){
    WCHAR s[96]; lstrcpynW(s,t,96); CharLowerBuffW(s,(DWORD)wcslen(s)); const WCHAR *m=wcsstr(s,L"mưa"),*k=wcsstr(s,L"không mưa");
    if(m&&(!k||k+6!=m)) return wcsstr(s,L"dông")?K_STORM:K_RAIN;
    if(wcsstr(s,L"sương mù")) return K_FOG;
    if(wcsstr(s,L"nhiều mây")||wcsstr(s,L"âm u")) return K_CLOUDY;
    if(wcsstr(s,L"ít mây")||wcsstr(s,L"quang")||wcsstr(s,L"trời nắng")) return K_CLEAR;
    return wcsstr(s,L"mây")?K_PARTLY:K_NONE;
}
BOOL parse_kttv(int code,const char *j,Data *d){
    Src *s=&d->s[S_KTTV]; s->ndays=0; long long day,today=fdiv(d->hour+7,24); d->warn[0]=d->mai[0]=0;
    if(code!=200||!jfirst(jfind(j,"Forecasts"))) return fail(d,S_KTTV,code,j);
    // Ngoai Viet Nam may chu van tra ve tram gan nhat, co khi cach ca nghin cay so
    if(dist_km(d->lat,d->lon,jnum(j,"Station.StationLat",0),jnum(j,"Station.StationLon",0))>60) return fail(d,S_KTTV,404,j);
    jstr(j,"Station.Name",d->ward,80);
    for(const char *o=jfirst(jfind(j,"Forecasts"));o;o=jnext(o)){ WCHAR t[96],w[200]; if(!iso(o,"ForecastDate",&day,0)||day<today) continue;
        if(day<=today+1&&jstr(o,"Weather_War",w,200)&&w[0]&&!wcsstr(d->warn,w)&&wcslen(d->warn)+wcslen(w)<230){
            if(d->warn[0]) wcscat(d->warn,L"; ");
            wcscat(d->warn,w); }
        if(jint(o,"ForecastHour",0)!=99||s->ndays>=NDAY) continue;
        Day *y=&s->day[s->ndays]; y->hi=jint(o,"Tmax",NODATA); y->lo=jint(o,"Tmin",NODATA); if(y->hi==NODATA||y->lo==NODATA) continue;
        jstr(o,"Weather_Text",t,96); y->rain=-1; y->dow=dow(day); y->kind=kind_viet(t); if(!y->kind) y->kind=jnum(o,"Cloud",0)>.6?K_CLOUDY:K_PARTLY;
        if(day==today+1) lstrcpynW(d->mai,t,80);
        s->ndays++; }
    if(!s->ndays) return fail(d,S_KTTV,200,j);
    s->flags|=HAVE_DAYS; return TRUE;
}
BOOL parse_kttv_now(int code,const char *j,Data *d){ // quan trac cua tram gan nhat, thuong 3 gio mot lan
    const char *o=code==200?jfirst(j):0; Cur *c=begin(d,S_KTTV); WCHAR w[80]; double t=jnum(o,"Current_Temp",NODATA);
    if(t==NODATA) return fail(d,S_KTTV,code,j);
    c->temp=(int)lround(t); c->hum=jint(o,"Humidity",-1); jstr(o,"Weather_Text",c->desc,64); c->kind=kind_viet(c->desc);
    jstr(o,"TimeObservation",w,8); if(w[0]>='0'&&w[0]<='9') c->at=_wtoi(w)%24;
    jstr(o,"Name",d->s[S_KTTV].place,64);
    c->wind=-1; jstr(o,"Wind",w,80); CharLowerBuffW(w,(DWORD)wcslen(w)); // "Gió đông nam - tốc độ: 2 m/s", "Lặng gió"
    if(wcsstr(w,L"lặng")){ c->wind=0; }
    else { WCHAR *p=wcschr(w,L':'); if(p){ c->wind=(int)lround(wcstod(p+1,0)*3.6); }
        static const struct { const WCHAR *n; int d; } H[]={{L"bắc đông bắc",22},{L"đông đông bắc",67},{L"đông đông nam",112},{L"nam đông nam",157},{L"nam tây nam",202},
            {L"tây tây nam",247},{L"tây tây bắc",292},{L"bắc tây bắc",337},{L"đông bắc",45},{L"đông nam",135},{L"tây nam",225},{L"tây bắc",315},{L"bắc",0},{L"đông",90},{L"nam",180},{L"tây",270}};
        p=wcschr(w,L'-'); if(p) *p=0;
        for(int i=0;i<16&&c->dir<0;i++) if(wcsstr(w,H[i].n)) c->dir=H[i].d; }
    return done(d,S_KTTV);
}

// ───────── AQI, thang cua EPA My ─────────
static BOOL aqi_ok(Data *d,int s,int v,const WCHAR *pol){
    d->s[s].aqi=v; lstrcpynW(d->s[s].pol,pol,12); d->s[s].flags|=HAVE_AQI; return TRUE; }
BOOL parse_om_air(int code,const char *j,Data *d){
    static const struct { const char *k; const WCHAR *n; } P[]={{"pm2_5",L"PM2.5"},{"pm10",L"PM10"},{"ozone",L"O₃"},
        {"nitrogen_dioxide",L"NO₂"},{"sulphur_dioxide",L"SO₂"},{"carbon_monoxide",L"CO"}};
    int v=code==200?jint(j,"current.us_aqi",-1):-1; const WCHAR *w=L""; int best=-1; if(v<0) return fail(d,S_OM,code,j);
    for(int i=0;i<6;i++){ char p[64]; sprintf(p,"current.us_aqi_%s",P[i].k); int x=jint(j,p,-1); if(x>best){ best=x; w=P[i].n; } }
    wcscpy(d->s[S_OM].place,L"tính từ mô hình, không phải trạm đo"); return aqi_ok(d,S_OM,v,w);
}
static const WCHAR *pol(const char *j,const char *path){
    static const WCHAR *t[][2]={{L"p2",L"PM2.5"},{L"p1",L"PM10"},{L"pm25",L"PM2.5"},{L"pm10",L"PM10"},{L"o3",L"O₃"},{L"n2",L"NO₂"},
        {L"no2",L"NO₂"},{L"s2",L"SO₂"},{L"so2",L"SO₂"},{L"co",L"CO"}};
    WCHAR s[16]; jstr(j,path,s,16); for(int i=0;i<(int)COUNT(t);i++) if(!wcscmp(s,t[i][0])) return t[i][1];
    return L"";
}
BOOL parse_air(int code,const char *j,Data *d){
    Cur *c=begin(d,S_AIR); WCHAR s[16];
    if(code!=200||!jis(j,"status","\"success\"")) return fail(d,S_AIR,code,j);
    const char *w=jfind(j,"data.current.weather"),*p=jfind(j,"data.current.pollution");
    jstr(j,"data.city",d->city,64);
    // Goi tram co them ten tram; goi thanh pho thi chi co so chung
    WCHAR nm[64]; if(!jstr(j,"data.name",nm,64)||!nm[0]) jstr(j,"data.station",nm,64);
    Src *o=&d->s[S_AIR]; if(nm[0]) lstrcpynW(o->place,nm,64); else SP(o->place,L"số chung của %s",d->city);
    int v=jint(p,"aqius",-1); if(v>=0) aqi_ok(d,S_AIR,v,pol(p,"mainus"));
    c->temp=jint(w,"tp",NODATA); c->hum=jint(w,"hu",-1); c->wind=(int)lround(jnum(w,"ws",0)*3.6); c->dir=jint(w,"wd",-1);
    jstr(w,"ic",s,16); c->night=wcschr(s,L'n')!=0;
    switch(_wtoi(s)){ case 1:c->kind=K_CLEAR;break; case 2:c->kind=K_PARTLY;break; case 3:case 4:c->kind=K_CLOUDY;break;
        case 9:case 10:c->kind=K_RAIN;break; case 11:c->kind=K_STORM;break; case 13:c->kind=K_SNOW;break; case 50:c->kind=K_FOG; }
    return c->temp==NODATA||done(d,S_AIR);
}
BOOL air_denied(int code,const char *j){ // key khong duoc dung loi goi theo tram
    return code!=0&&code!=429&&!has(j,"api_key")&&!has(j,"limit")&&!has(j,"too_many")&&(has(j,"feature_not_available")||has(j,"permission")||has(j,"forbidden")||has(j,"not_available")||code==404||code==403); }

// Danh sach tram: ca hai dang cua AQICN, /v2/map/bounds va /search
static void raw(const char *p,WCHAR *o,int n){ int k=0; if(p&&*p=='"') p++; // so hoac chuoi
    for(;p&&k<n-1&&(iswalnum((BYTE)*p)||*p=='-'||*p=='@');p++) o[k++]=(WCHAR)*p;
    o[k]=0; }
int parse_stations(int code,const char *j,double lat,double lon,long long hour,Station *o,int max){
    if(code!=200||!jis(j,"status","\"ok\"")) return -1;
    int n=0;
    for(const char *q=jfirst(jfind(j,"data"));q&&n<max;q=jnext(q)){ Station *s=&o[n]; WCHAR a[16];
        s->lat=jnum(q,"lat",jnum(q,"station.geo.0",999)); s->lon=jnum(q,"lon",jnum(q,"station.geo.1",999));
        raw(jfind(q,"uid"),s->uid,24); if(!s->uid[0]||s->lat>90||s->lon>180) continue;
        jstr(q,"station.name",s->name,80); raw(jfind(q,"aqi"),a,16); s->aqi=a[0]>='0'&&a[0]<='9'?_wtoi(a):-1;
        s->km=dist_km(lat,lon,s->lat,s->lon); s->age=-1;
        double v=jnum(q,"time.vtime",0); long long day; int h;
        if(v>0) s->age=(int)(hour-(long long)(v/3600));
        else if(iso(q,"station.time",&day,&h)){ const char *t=jfind(q,"station.time"); int z=0,neg=0; // 2026-12-30T17:00:00+07:00
            if(strlen(t)>22&&(t[20]=='+'||t[20]=='-')){ z=atoi(t+21); neg=t[20]=='-'; }
            s->age=(int)(hour-(day*24+h-(neg?-z:z))); }
        n++; }
    for(int i=1;i<n;i++) for(int k=i;k>0&&o[k].km<o[k-1].km;k--){ Station t=o[k]; o[k]=o[k-1]; o[k-1]=t; }
    return n;
}
int nearest_live(const Station *s,int n){ for(int i=0;i<n;i++) if(s[i].aqi>=0&&s[i].age<=6) return i; return -1; }
BOOL parse_waqi(int code,const char *j,Data *d){
    begin(d,S_WAQI); if(code!=200||!jis(j,"status","\"ok\"")) return fail(d,S_WAQI,code,j);
    int v=jint(j,"data.aqi",-1);                            // "-" khi tram dang khong do
    if(v<0) return fail(d,S_WAQI,404,j);
    return aqi_ok(d,S_WAQI,v,pol(j,"data.dominentpol"));
}

// Du lieu di qua WM_COPYDATA: tien trinh nao cua cung nguoi dung cung gui duoc, nen kiem lai truoc khi ve
static void fix(Cur *c){ c->desc[63]=0; if(c->dir>360) c->dir=-1; if((unsigned)c->kind>K_WIND) c->kind=0; }
void sanitize(Data *d){
    d->city[63]=d->ward[79]=d->warn[239]=d->mai[79]=d->hazard[239]=d->hazat[7]=d->news[199]=0; if((unsigned)d->nyr>NHOUR) d->nyr=0;
    for(int i=0;i<NHOUR;i++) fix(&d->yr[i]);
    for(int i=0;i<NSRC;i++){ Src *s=&d->s[i]; fix(&s->now); s->pol[11]=s->err[63]=s->place[79]=0;
        for(int k=0;k<NHR;k++) if((unsigned char)s->hr[k].kind>K_WIND) s->hr[k].kind=0;
        if((unsigned)s->ndays>NDAY) s->ndays=0;
        for(int k=0;k<NDAY;k++){ if((unsigned)s->day[k].kind>K_WIND) s->day[k].kind=0; if((unsigned)s->day[k].dow>6) s->day[k].dow=0; } }
}
