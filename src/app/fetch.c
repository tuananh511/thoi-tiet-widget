// Tien trinh con: goi cac nguon duoc chon, moi nguon mot luong, gui ket qua cho widget roi thoat.
// Khong ghi du lieu thoi tiet ra dia.   Tham so: --fetch <thoi tiet> <du bao ngay> <aqi>  (bit theo S_*, he 16)
#include "../app.h"

static Cfg C; static Data D; static unsigned mW,mD,mQ;

static BOOL call(const WCHAR *host,const WCHAR *path,const WCHAR *hdr,Parser p){
    char *j; int code=http_get(host,path,hdr,&j); BOOL ok=p(code,j,&D); free(j); return ok; }

static void accu(const WCHAR *k){
    WCHAR q[512],h[256],loc[32],tag[64]; char *j;
    // Tai lieu cong khai khong noi ro key dat o dau, nen gui ca hai cach AccuWeather tung dung
    SP(h,L"Authorization: Bearer %s\r\n",C.key[S_ACCU]);
    SP(tag,L"%.4f,%.4f,",C.lat,C.lon);
    if(!wcsncmp(C.accloc,tag,wcslen(tag))&&C.accloc[wcslen(tag)]) lstrcpynW(loc,C.accloc+wcslen(tag),32);
    else {
        SP(q,L"/locations/v1/cities/geoposition/search?apikey=%s&q=%.4f,%.4f",k,C.lat,C.lon);
        int code=http_get(L"dataservice.accuweather.com",q,h,&j); BOOL ok=parse_accu_loc(code,j,&D,loc,32); free(j); if(!ok) return;
        for(WCHAR *c=loc;*c;c++) if(!iswalnum(*c)&&*c!=L'_') return;    // se duoc ghep vao dia chi
        WCHAR s[64]; SP(s,L"%s%s",tag,loc); ini_set(L"accuweather_location",s); }
    SP(q,L"/currentconditions/v1/%s?apikey=%s&details=true&language=vi-vn",loc,k);
    if(!call(L"dataservice.accuweather.com",q,h,parse_accu_now)||!(mD>>S_ACCU&1)) return;
    SP(q,L"/forecasts/v1/daily/5day/%s?apikey=%s&metric=true&details=true&language=vi-vn",loc,k);
    call(L"dataservice.accuweather.com",q,h,parse_accu_days);
    SP(q,L"/forecasts/v1/hourly/12hour/%s?apikey=%s&metric=true&details=true&language=vi-vn",loc,k);
    call(L"dataservice.accuweather.com",q,h,parse_accu_hours);
}
static void near_text(Src *s,const WCHAR *name,double km){ WCHAR n[52]; lstrcpynW(n,name,52); // "ten tram · cach 4,2 km"
    if(km<0.05) lstrcpynW(s->place,n,80);
    else { SP(s->place,km<10?L"%s · cách %.1f km":L"%s · cách %.0f km",n,km); WCHAR *p=wcsrchr(s->place,L'.'); if(p&&km<10) *p=L','; } }
static BOOL waqi_feed(const WCHAR *uid,const WCHAR *k){     // co them chat gay o nhiem
    for(const WCHAR *c=uid+(*uid==L'-');*c;c++) if(*c<'0'||*c>'9') return FALSE;
    WCHAR q[512]; SP(q,L"/feed/@%s/?token=%s",uid,k); return call(L"api.waqi.info",q,0,parse_waqi); }
static void waqi(const WCHAR *k){
    static Station st[400]; WCHAR q[512]; char *j; Src *s=&D.s[S_WAQI]; double la=C.lat,lo=C.lon; WCHAR uid[24]=L"",*name=0;
    if(C.waqist[0]){ WCHAR *e; lstrcpynW(uid,C.waqist,24); if((e=wcschr(uid,L'~'))) *e=0;        // uid~lat~lon~ten
        e=wcschr(C.waqist,L'~'); if(e){ la=wcstod(e+1,&e); if(*e) lo=wcstod(e+1,&e); if(*e) name=e+1; } }
    int code=0,n=-1,pick=-1;
    for(int w=0;w<2&&pick<0;w++){ double b=uid[0]?0.05:w?1.2:0.35; if(w&&uid[0]) break;
        SP(q,L"/v2/map/bounds?latlng=%.4f,%.4f,%.4f,%.4f&networks=all&token=%s",la-b,lo-b,la+b,lo+b,k);
        code=http_get(L"api.waqi.info",q,0,&j); n=parse_stations(code,j,C.lat,C.lon,D.hour,st,COUNT(st));
        if(n<0){ if(code==0||code==401||code==403||(j&&strstr(j,"nvalid key"))){ parse_waqi(code,j,&D); free(j); return; } free(j); break; }
        free(j);
        if(uid[0]){ for(int i=0;i<n;i++) if(!wcscmp(st[i].uid,uid)) pick=i; } else pick=nearest_live(st,n); }
    if(pick>=0){ Station *t=&st[pick]; near_text(s,t->name,t->km);
        if(t->aqi<0||t->age>6){ wcscpy(s->err,L"trạm này đang không có số liệu"); return; }
        if(!waqi_feed(t->uid,k)){ s->err[0]=0; s->aqi=t->aqi; s->pol[0]=0; s->flags|=HAVE_AQI; } }
    else if(uid[0]){ if(name) near_text(s,name,dist_km(C.lat,C.lon,la,lo));
        if(!waqi_feed(uid,k)&&!(s->flags&NETFAIL)) wcscpy(s->err,L"trạm này đang không có số liệu"); }
    else if(n>=0) wcscpy(s->err,L"không có trạm nào có số liệu gần đây");
    else { SP(q,L"/feed/geo:%.5f;%.5f/?token=%s",C.lat,C.lon,k); call(L"api.waqi.info",q,0,parse_waqi); }
}
static void air(const WCHAR *k){
    WCHAR q[1400],e[4][300]; char *j; const WCHAR *H=L"api.airvisual.com"; int code; BOOL no;
    if(C.airst[0]){ WCHAR t[240]; wcscpy(t,C.airst); WCHAR *p=t; for(int i=0;i<4;i++){ WCHAR *x=wcschr(p,L'~'); if(x) *x=0; urlenc(p,e[i],300); p=x?x+1:p+wcslen(p); }
        SP(q,L"/v2/station?station=%s&city=%s&state=%s&country=%s&key=%s",e[0],e[1],e[2],e[3],k); if(call(H,q,0,parse_air)) return;
        if(D.s[S_AIR].flags&NETFAIL) return; }
    else if(wcscmp(C.airplan,L"city")){                     // chua biet key co duoc xem tung tram khong: thu mot lan roi nho
        SP(q,L"/v2/nearest_station?lat=%.5f&lon=%.5f&key=%s",C.lat,C.lon,k); code=http_get(H,q,0,&j);
        no=air_denied(code,j); BOOL none=j&&strstr(j,"no_nearest")!=0,ok=!no&&!none&&parse_air(code,j,&D); free(j);
        if(none) ; else if(no) ini_set(L"airvisual_plan",L"city");
        else { if(ok) ini_set(L"airvisual_plan",L"station"); return; } }
    SP(q,L"/v2/nearest_city?lat=%.5f&lon=%.5f&key=%s",C.lat,C.lon,k); D.s[S_AIR].err[0]=0; call(H,q,0,parse_air);
}
static void official(double la,double lo){ // app cua KTTV: nguy co tai toa do, va tieu de ban tin. Chi tra loi mang Viet Nam
    WCHAR q[128]; char *j; News n[12]; int code,k; D.asked=TRUE;
    SP(q,L"/api/mobile_app_data/get_data_realtime/%.4f/%.4f",la,lo);
    code=http_get(L"m.thoitietnguyhiem.gov.vn",q,0,&j); parse_hazard(code,j,&D); free(j); if(!code) return;
    // Than ban tin nang vai chuc KB: xin rieng tieu de. May chu khong nhan bo loc thi xin ca
    for(int i=0;i<2;i++){ code=http_get(L"m.thoitietnguyhiem.gov.vn",L"/api/mobile_app_news/get_mobile_news",i?0:L"X-Fields: items{News_Tittle,News_DatePublished,News_IsHot}\r\n",&j);
        k=parse_news(code,j,n,COUNT(n)); free(j); if(k<0) continue;
        D.newsok=TRUE; if(k){ wcscpy(D.news,n[0].title); D.newsat=n[0].at; return; } }
}
static DWORD WINAPI worker(void *arg){
    int s=(int)(INT_PTR)arg; WCHAR q[640],h[256],k[400]; urlenc(C.key[s],k,400);
    BOOL w=mW>>s&1,dy=mD>>s&1,a=mQ>>s&1; double la=C.lat,lo=C.lon;
    if((SRC[s].caps&CAP_KEY)&&!C.key[s][0]){ wcscpy(D.s[s].err,C.lost>>s&1?L"key không mở được, nhập lại":L"chưa có API key"); return 0; }
    switch(s){
    case S_GOOGLE:
        SP(h,L"X-Goog-Api-Key: %s\r\n",C.key[s]);           // key nam trong header, khong nam trong dia chi
        SP(q,L"/v1/currentConditions:lookup?location.latitude=%.5f&location.longitude=%.5f&languageCode=vi",la,lo);
        if(!call(L"weather.googleapis.com",q,h,parse_google_now)||!dy) break;
        SP(q,L"/v1/forecast/days:lookup?location.latitude=%.5f&location.longitude=%.5f&days=%d&pageSize=%d&languageCode=vi",la,lo,NDAY,NDAY);
        call(L"weather.googleapis.com",q,h,parse_google_days);
        SP(q,L"/v1/forecast/hours:lookup?location.latitude=%.5f&location.longitude=%.5f&hours=24&pageSize=24&languageCode=vi",la,lo);
        call(L"weather.googleapis.com",q,h,parse_google_hours); break;
    case S_ACCU: accu(k); break;
    case S_OWM:
        SP(q,L"/data/2.5/weather?lat=%.4f&lon=%.4f&units=metric&lang=vi&appid=%s",la,lo,k);
        if(!call(L"api.openweathermap.org",q,0,parse_owm_now)||!dy) break;
        SP(q,L"/data/2.5/forecast?lat=%.4f&lon=%.4f&units=metric&lang=vi&appid=%s",la,lo,k);
        call(L"api.openweathermap.org",q,0,parse_owm_days); break;
    case S_WAPI:
        SP(q,L"/v1/forecast.json?key=%s&q=%.4f,%.4f&days=%d&aqi=no&alerts=no&lang=vi",k,la,lo,NDAY);
        call(L"api.weatherapi.com",q,0,parse_wapi); break;
    case S_YR:                                              // toi da 4 so le, nhieu hon bi tu choi
        SP(q,L"/weatherapi/locationforecast/2.0/complete?lat=%.4f&lon=%.4f",la,lo);
        call(L"api.met.no",q,0,parse_yr); break;
    case S_OM:
        if(w){ SP(q,L"/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,apparent_temperature,relative_humidity_2m,is_day,"
                L"weather_code,wind_speed_10m,wind_direction_10m,uv_index,precipitation_probability&daily=weather_code,temperature_2m_max,temperature_2m_min,"
                L"precipitation_probability_max&hourly=temperature_2m,precipitation_probability,weather_code,is_day,wind_speed_10m,wind_direction_10m&forecast_hours=30"
                L"&timezone=auto&forecast_days=%d",la,lo,NDAY);
            if(!call(L"api.open-meteo.com",q,0,parse_om)) break; }
        if(a){ SP(q,L"/v1/air-quality?latitude=%.4f&longitude=%.4f&current=us_aqi,us_aqi_pm2_5,us_aqi_pm10,us_aqi_ozone,"
                L"us_aqi_nitrogen_dioxide,us_aqi_sulphur_dioxide,us_aqi_carbon_monoxide",la,lo);
            call(L"air-quality-api.open-meteo.com",q,0,parse_om_air); } break;
    case S_KTTV:                                            // so do cua tram truoc, du bao phuong/xa sau
        SP(q,L"/WeatherApiService/api/wetherlocal?Lat=%.4f&Lon=%.4f",la,lo); w=call(L"khituongvietnam.gov.vn",q,0,parse_kttv_now);
        SP(q,L"/WeatherApiService/api/forecast?lat=%.4f&lon=%.4f",la,lo);
        dy=call(L"khituongvietnam.gov.vn",q,0,parse_kttv); if(!dy&&w) D.s[S_KTTV].flags&=~HAVE_NOW; // vi tri ngoai Viet Nam: bo ca so do
        if(dy||in_vietnam(la,lo)) official(la,lo);
        break;
    case S_AIR: air(k); break;
    case S_WAQI: waqi(k); break;
    }
    return 0;
}
static int zone(double lon){ // phut lech UTC: mui gio cua may neu hop voi kinh do, khong thi uoc theo kinh do
    TIME_ZONE_INFORMATION t; DWORD r=GetTimeZoneInformation(&t);
    int m=-(int)(t.Bias+(r==TIME_ZONE_ID_DAYLIGHT?t.DaylightBias:r==TIME_ZONE_ID_STANDARD?t.StandardBias:0)),g=(int)lround(lon/15)*60;
    return abs(m-g)<=150?m:g;
}
int run_fetch(const WCHAR *args){
    WCHAR *e; mW=wcstoul(args,&e,16); mD=wcstoul(e,&e,16); mQ=wcstoul(e,0,16);
    cfg_load(&C,TRUE); HWND h=FindWindowW(HOSTCLS,0); if(!h||!C.have) return 1;
    D.magic=MAGIC; D.mask=mW|mD|mQ; D.lat=C.lat; D.lon=C.lon; D.hour=utc_hour(); D.tz=zone(C.lon);
    HANDLE t[NSRC]; DWORD n=0;
    // Cac luong chi ghi vao phan rieng cua nguon minh trong D
    if(http_init()) for(int i=0;i<NSRC;i++) if(D.mask>>i&1){ HANDLE x=CreateThread(0,0,worker,(void*)(INT_PTR)i,0,0); if(x) t[n++]=x; }
    if(n) WaitForMultipleObjects(n,t,TRUE,90000);
    COPYDATASTRUCT cd={MAGIC,sizeof D,&D}; DWORD_PTR r;
    SendMessageTimeoutW(h,WM_COPYDATA,0,(LPARAM)&cd,SMTO_ABORTIFHUNG,5000,&r);
    return 0;
}
