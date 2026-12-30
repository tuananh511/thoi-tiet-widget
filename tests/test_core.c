// Test phan khong can mang va giao dien. Chay: python tools/check.py
#include "../src/app.h"
HINSTANCE gI;
static int bad,total;
#define OK(x) do{ total++; if(!(x)){ bad++; printf("HONG dong %d: %s\n",__LINE__,#x); } }while(0)
static Data D;
static Data *fresh(void){ memset(&D,0,sizeof D); D.hour=496137; D.tz=420; return &D; } // 2026-08-07 09:00 UTC = 16:00 VN
#define ERR(x) D.s[x].err

static void json(void){
    const char *j="{ \"a\" : {\"b\":[1, {\"c\":-2.5}, \"x,]}\\\"y\"]}, \"s\":\"\\u0110\\u00e0 L\xe1\xba\xa1t\", \"n\":null, \"e\":[] }"; WCHAR s[32];
    OK(jnum(j,"a.b.1.c",0)==-2.5); OK(jint(j,"a.b.0",9)==1); OK(jint(j,"a.b.7",9)==9); OK(jint(j,"n",9)==9);
    OK(jstr(j,"a.b.2",s,32)&&!wcscmp(s,L"x,]}\"y")); OK(jstr(j,"s",s,32)&&!wcscmp(s,L"Đà Lạt"));
    OK(!jfirst(jfind(j,"e"))); OK(jnext(jnext(jfirst(jfind(j,"a.b"))))&&!jnext(jnext(jnext(jfirst(jfind(j,"a.b"))))));
    OK(jstr(j,"s",s,4)&&wcslen(s)==3);
    // Bi cat ngang o moi vi tri deu khong duoc sap hay lap vo han
    char c[256]; for(size_t n=0;n<=strlen(j);n++){ memcpy(c,j,n); c[n]=0; jnum(c,"a.b.1.c",0); jstr(c,"s",s,32); jstr(c,"a.b.2",s,32); jfirst(jfind(c,"a.b")); }
}
static void geo(void){
    double a,o; WCHAR s[64];
    OK(parse_coord(L"10.7769, 106.7009",&a,&o)&&a==10.7769&&o==106.7009);
    OK(parse_coord(L"-33.86;151.2",&a,&o)&&a==-33.86);
    OK(parse_coord(L"https://www.google.com/maps/place/X/@11.94,108.44,15z/data=!3m1!3d11.95!4d108.45",&a,&o)&&a==11.95&&o==108.45);
    OK(parse_coord(L"https://www.google.com/maps/@11.94,108.44,15z",&a,&o)&&o==108.44);
    OK(!parse_coord(L"Đà Lạt",&a,&o)); OK(!parse_coord(L"91, 10",&a,&o)); OK(!parse_coord(L"12, Lê Lợi",&a,&o)); OK(!parse_coord(L"12, 3 Lê Lợi",&a,&o));
    OK(!parse_coord(L"https://maps.app.goo.gl/abc",&a,&o));
    urlenc(L"Đà Lạt&key=x",s,64); OK(!wcscmp(s,L"%C4%90%C3%A0%20L%E1%BA%A1t%26key%3Dx"));
}
static void errors(void){
    fresh(); OK(!parse_google_now(0,0,&D)&&(D.s[S_GOOGLE].flags&NETFAIL));
    OK(!parse_google_now(403,"{}",&D)&&wcsstr(ERR(S_GOOGLE),L"billing"));
    OK(!parse_google_now(400,"{\"error\":{\"message\":\"API key not valid.\"}}",&D)&&wcsstr(ERR(S_GOOGLE),L"không hợp lệ"));
    OK(!parse_google_now(200,"{}",&D)&&ERR(S_GOOGLE)[0]);
    OK(!parse_google_now(200,"<html>",&D)&&ERR(S_GOOGLE)[0]);
    OK(!parse_air(200,"{\"status\":\"fail\",\"data\":{\"message\":\"call_limit_reached\"}}",&D)&&wcsstr(ERR(S_AIR),L"hạn mức"));
    OK(!parse_air(403,"{\"status\":\"fail\",\"data\":{\"message\":\"api_key_expired\"}}",&D)&&wcsstr(ERR(S_AIR),L"hết hạn"));
    OK(!parse_air(400,"{\"status\":\"fail\",\"data\":{\"message\":\"no_nearest_station\"}}",&D)&&wcsstr(ERR(S_AIR),L"không có dữ liệu"));
    OK(!parse_waqi(200,"{\"status\":\"error\",\"data\":\"Invalid key\"}",&D)&&wcsstr(ERR(S_WAQI),L"không hợp lệ"));
    OK(!parse_waqi(200,"{\"status\":\"ok\",\"data\":{\"aqi\":\"-\"}}",&D)&&!(D.s[S_WAQI].flags&HAVE_AQI));
    OK(!parse_wapi(403,"{\"error\":{\"code\":2007,\"message\":\"API key has exceeded calls per month quota.\"}}",&D)&&wcsstr(ERR(S_WAPI),L"hạn mức"));
    OK(!parse_yr(403,"",&D)&&ERR(S_YR)[0]); OK(!parse_om(500,0,&D)&&wcsstr(ERR(S_OM),L"máy chủ"));
}
static void values(void){
    // So 0 bi luoc: 0 do, khong phai "khong co"
    fresh(); OK(parse_google_now(200,"{\"temperature\":{\"unit\":\"CELSIUS\"},\"weatherCondition\":{\"type\":\"CLEAR\"}}",&D));
    OK(D.s[S_GOOGLE].now.temp==0&&D.s[S_GOOGLE].now.night&&!wcscmp(D.s[S_GOOGLE].now.desc,L"Trời quang")&&D.s[S_GOOGLE].now.feels==NODATA);
    // Nhat, Han: chi co fullDayForecast
    OK(parse_google_days(200,"{\"forecastDays\":[{\"displayDate\":{\"year\":2026,\"month\":12,\"day\":30},\"maxTemperature\":{\"degrees\":9.6},"
        "\"minTemperature\":{\"degrees\":-1.4},\"fullDayForecast\":{\"weatherCondition\":{\"type\":\"WIND_AND_RAIN\"},\"precipitation\":{\"probability\":{\"percent\":40}}}}]}",&D));
    Day *y=&D.s[S_GOOGLE].day[0]; OK(y->hi==10&&y->lo==-1&&y->kind==K_RAIN&&y->rain==40&&y->dow==3);
    // OpenWeather: gop 3 gio mot moc thanh ngay theo gio dia phuong, m/s sang km/h
    OK(parse_owm_now(200,"{\"main\":{\"temp\":29.5,\"humidity\":70},\"wind\":{\"speed\":5},\"weather\":[{\"id\":211,\"icon\":\"11n\",\"description\":\"d\\u00f4ng\"}]}",&D));
    OK(D.s[S_OWM].now.wind==18&&D.s[S_OWM].now.kind==K_STORM&&D.s[S_OWM].now.night&&D.s[S_OWM].now.uv==-1);
    char b[1024]; long long h=D.hour*3600; // 16 gio hom nay, 01 gio va 13 gio mai
    sprintf(b,"{\"list\":[{\"dt\":%lld,\"main\":{\"temp_max\":30,\"temp_min\":29},\"weather\":[{\"id\":800}],\"pop\":0},"
        "{\"dt\":%lld,\"main\":{\"temp_max\":25,\"temp_min\":24},\"weather\":[{\"id\":500}],\"pop\":0.8},"
        "{\"dt\":%lld,\"main\":{\"temp_max\":33,\"temp_min\":31},\"weather\":[{\"id\":801}],\"pop\":0.1}],\"city\":{\"timezone\":25200}}",h,h+9*3600,h+21*3600);
    OK(parse_owm_days(200,b,&D)); y=D.s[S_OWM].day; OK(D.s[S_OWM].ndays==2&&y[1].hi==33&&y[1].lo==24&&y[1].rain==80&&y[1].kind==K_PARTLY);
    OK(y[0].hi==NODATA&&y[1].dow==(y[0].dow+1)%7&&y[0].dow==5);
    // Yr: giu vai gio toi
    sprintf(b,"{\"properties\":{\"timeseries\":[{\"time\":\"2026-08-07T09:00:00Z\",\"data\":{\"instant\":{\"details\":{\"air_temperature\":30.4,\"wind_speed\":2}},\"next_1_hours\":{\"summary\":{\"symbol_code\":\"fair_day\"}}}},"
        "{\"time\":\"2026-08-07T10:00:00Z\",\"data\":{\"instant\":{\"details\":{\"air_temperature\":28.6}},\"next_1_hours\":{\"summary\":{\"symbol_code\":\"heavyrainandthunder\"}}}}]}}");
    OK(parse_yr(200,b,&D)&&D.nyr==2&&D.yr[0].temp==30&&D.yr[0].kind==K_CLEAR&&D.yr[1].temp==29&&D.yr[1].kind==K_STORM&&D.yrhour==D.hour);
    OK(parse_om_air(200,"{\"current\":{\"us_aqi\":90,\"us_aqi_pm2_5\":60,\"us_aqi_ozone\":90}}",&D)&&D.s[S_OM].aqi==90&&!wcscmp(D.s[S_OM].pol,L"O₃"));
    // AccuWeather khong tim thay noi do
    WCHAR k[32]; OK(!parse_accu_loc(200,"null",&D,k,32)&&ERR(S_ACCU)[0]);
    memset(&D,0x7f,sizeof D); sanitize(&D); OK(D.s[3].ndays==0&&D.s[3].now.kind==0&&D.s[3].err[63]==0&&D.nyr==0);
}
static void stations(void){ // tram gan nhat khong co so, tram ke tiep da chet, tram cong dong co uid bang chu
    static Station t[8]; long long h=fresh()->hour; // 2026-08-07 09 gio UTC
    const char *b="{\"status\":\"ok\",\"data\":[{\"lat\":20.9,\"lon\":106.6,\"uid\":\"A77\",\"aqi\":\"97\",\"station\":{\"name\":\"hanh lang\",\"time\":\"2026-08-07T15:00:00+07:00\"}},"
        "{\"lat\":20.861,\"lon\":106.681,\"uid\":11,\"aqi\":\"-\",\"station\":{\"name\":\"tat\"}},{\"lat\":20.87,\"lon\":106.69,\"uid\":12,\"aqi\":\"55\",\"station\":{\"name\":\"cu\",\"time\":\"2026-08-06T09:00:00+07:00\"}}]}";
    int n=parse_stations(200,b,20.86,106.68,h,t,8); OK(n==3&&!wcscmp(t[0].uid,L"11")&&t[0].aqi==-1&&t[1].age==31&&t[2].age==1);
    OK(nearest_live(t,n)==2&&!wcscmp(t[2].uid,L"A77")&&t[2].km>9&&t[2].km<10);
    const char *q="{\"status\":\"ok\",\"data\":[{\"uid\":5,\"aqi\":\"60\",\"time\":{\"vtime\":1786093200},\"station\":{\"name\":\"x\",\"geo\":[20.8,106.7]}}]}";
    OK(parse_stations(200,q,20.86,106.68,h,t,8)==1&&t[0].lat==20.8&&t[0].age==h-1786093200/3600);
    OK(parse_stations(200,"{\"status\":\"error\",\"data\":\"Invalid key\"}",0,0,h,t,8)==-1); OK(parse_stations(200,"{\"status\":\"ok\",\"data\":[]}",0,0,h,t,8)==0);
    OK(air_denied(403,"{\"data\":{\"message\":\"feature_not_available\"}}")&&!air_denied(403,"{\"data\":{\"message\":\"incorrect_api_key\"}}")&&!air_denied(0,0)&&!air_denied(429,""));
    // Du bao theo gio: gio dia phuong doi ve UTC, gio ngoai khung thi bo
    fresh(); OK(parse_om(200,"{\"utc_offset_seconds\":25200,\"current\":{\"temperature_2m\":30},\"hourly\":{\"time\":[\"2026-08-07T16:00\",\"2026-08-07T17:00\",\"2026-08-10T17:00\"],"
        "\"temperature_2m\":[31.4,29.6,1],\"weather_code\":[2,80,0],\"is_day\":[1,0,1],\"precipitation_probability\":[5,60,0]}}",&D));
    Src *s=&D.s[S_OM]; OK((s->flags&HAVE_HOURS)&&s->hr[0].temp==31&&s->hr[1].temp==30&&s->hr[1].rain==60&&s->hr[1].night&&s->hr[2].temp==NODATA&&D.tzx==420);
}
static char *sample(const char *n){ char p[128]; sprintf(p,"tests/samples/%s",n); FILE *f=fopen(p,"rb"); static char b[65536]; if(!f){ printf("Thieu %s\n",p); return ""; }
    b[fread(b,1,sizeof b-1,f)]=0; fclose(f); return b; }
#define NOW_3012 499620LL                                   // 12:00 UTC 30/12/2026
static void kttv(void){ // hai mau that, tai ve ngay 30/12/2026
    fresh(); D.hour=NOW_3012; D.lat=20.8449; D.lon=106.6881; Src *s=&D.s[S_KTTV];
    OK(parse_kttv_now(200,sample("kttv_now.json"),&D)&&s->now.temp==22&&s->now.at==16&&s->now.dir==180&&s->now.wind==7&&s->now.kind==K_CLEAR);
    OK(parse_kttv(200,sample("kttv_forecast.json"),&D)&&s->ndays==NDAY&&s->day[0].hi==23&&s->day[0].kind==K_PARTLY&&s->day[0].dow==3);
    OK(s->day[1].kind==K_RAIN&&s->day[1].rain==-1&&!wcscmp(D.mai,L"Nhiều mây, có mưa nhỏ")&&!wcscmp(D.ward,L"Phường Gia Viên")&&!D.warn[0]);
    D.hour+=8; OK(parse_kttv(200,sample("kttv_forecast.json"),&D)&&s->day[0].hi==25); // qua nua dem thi "hom nay" doi theo
    D.lat=35; OK(!parse_kttv(200,sample("kttv_forecast.json"),&D)&&s->err[0]);
    OK(parse_kttv_now(200,"[{\"Current_Temp\":20.0,\"Wind\":\"Lặng gió\"}]",&D)&&s->now.wind==0&&s->now.dir==-1);
    OK(parse_kttv_now(200,"[{\"Current_Temp\":20.0,\"Wind\":\"Gió Nam đông nam - tốc độ: 3.5 m/s\"}]",&D)&&s->now.dir==157&&s->now.wind==13);
    OK(!parse_kttv_now(200,"[]",&D));
    fresh(); OK(parse_om_air(200,sample("openmeteo_air.json"),&D)&&D.s[S_OM].aqi==87&&!wcscmp(D.s[S_OM].pol,L"PM2.5"));
}
static void hazard(void){ // hai mau that luc khong co canh bao; cac gia tri khac la gia dinh, vi chua thay luc co canh bao
    fresh(); OK(parse_hazard(200,sample("kttv_app_hai_phong.json"),&D)&&!D.hazard[0]&&!wcscmp(D.hazat,L"19:27"));
    OK(parse_hazard(200,sample("kttv_app_sa_pa.json"),&D)&&!D.hazard[0]);
#define HZ(a,b,c) parse_hazard(200,"{\"data\":[{\"valid_time\":\"2026-12-30 19:27:44\",\"nguycoluquet\":" a ",\"nguycosatlo\":" b ",\"giongset\":" c "}]}",&D)
    OK(HZ("3","-1","null")&&!wcscmp(D.hazard,L"nguy cơ lũ quét (mã 3)"));
    OK(HZ("0","1.5","\"Cao\"")&&!wcscmp(D.hazard,L"nguy cơ lũ quét (mã 0), nguy cơ sạt lở (mã 1.5), dông sét: Cao"));
    OK(HZ("\"-1\"","-1.0","\"\"")&&!D.hazard[0]); OK(HZ("-1","-1","[ ]")&&!D.hazard[0]); OK(HZ("-1","true","[{\"x\":1}]")&&!wcscmp(D.hazard,L"nguy cơ sạt lở, dông sét"));
    OK(!parse_hazard(200,"{\"data\":[{\"nguycoluquet\":2,\"nguycosatlo\":-1}]}",&D)&&D.hazard[0]);  // thieu mot truong: van bao cai co, va nhan la chua doc du
    OK(!parse_hazard(200,"{\"data\":[]}",&D)&&!parse_hazard(0,0,&D)&&!parse_hazard(200,"<html>",&D)&&!parse_hazard(500,"{}",&D)&&!D.hazard[0]);
}
static BOOL html(const WCHAR *in,const WCHAR *want){ WCHAR *t=html_text(in); BOOL ok=t&&!wcscmp(t,want); if(!ok) printf("  [%ls]\n",t?t:L"(null)"); free(t); return ok; }
static void news(void){
    OK(html(L"<p>\r\n\t<b>A</b>&nbsp; b</p>\r\n<p>c<br/>d</p>",L"A b\r\n\r\nc\r\nd")); OK(html(L"<ul><li> x</li><li>y</li></ul>",L"• x\r\n• y"));
    OK(html(L"<table><tr><td>Ngày</td>\n<td> <p>Trời</p></td></tr></table>",L"Ngày · Trời")); OK(html(L"m&ocirc; &#432;&#x1EDD; &lt;b&gt; a&b 1<2",L"mô ườ <b> a&b 1<2"));
    OK(html(L"<style>p{}</style>a<!-- x>y -->b<script>1<2</script>",L"ab")); OK(html(L"LÊ\u0303",L"LỄ")); OK(html(L"",L"")); OK(html(L"a<b",L"a")); OK(html(L"<p>",L""));
    static News n[12]; OK(parse_news(200,sample("kttv_app_news.json"),n,12)==3); SYSTEMTIME t; vn_time(n[0].at,&t);
    OK(!wcscmp(n[0].title,L"TIN GIÓ MÙA ĐÔNG BẮC")&&t.wDay==30&&t.wMonth==12&&t.wHour==15&&t.wMinute==30&&!n[0].hot);
    OK(!wcscmp(n[1].title,L"NHẬN ĐỊNH THỜI TIẾT PHỤC VỤ NGHỈ LỄ TẾT DƯƠNG LỊCH NĂM 2027 (Từ ngày 31/12/2026-03/01/2027)")&&wcsstr(n[2].title,L"nước dâng"));
    WCHAR *b=news_body(&n[1]); OK(b&&wcsstr(b,L"Ngày · Thời tiết · Nhiệt độ\r\n")&&wcsstr(b,L"Cao nhất: 21-24 độ")&&!wcschr(b,L'<')&&!wcsstr(b,L"&nbsp")); free(b);
    b=news_body(&n[0]); OK(b&&wcsstr(b,L"Diễn biến:\r\n\r\nHiện nay")&&!wcschr(b,0xD83D)); free(b);
    OK(parse_news(200,"{\"items\":[{\"News_Tittle\":\"TIN A\",\"News_DatePublished\":\"2026-12-30T10:00:00\"},{\"News_Tittle\":\"b\",\"News_IsHot\":true}]}",n,12)==2&&n[0].hot&&n[0].at==0);
    OK(parse_news(200,"{\"items\":[]}",n,12)==0&&parse_news(200,"{}",n,12)==-1&&parse_news(0,0,n,12)==-1&&parse_news(400,"{}",n,12)==-1);
    OK(vn_minute(1970,1,1,0,0)==0&&vn_minute(1970,1,2,1,5)==1505);
    // Bi cat ngang o bat ky dau cung khong duoc sap
    static char c[65536]; char *s=sample("kttv_app_news.json"); size_t L=strlen(s); for(size_t k=0;k<L;k+=97){ memcpy(c,s,k); c[k]=0; int q=parse_news(200,c,n,12); for(int i=0;i<q;i++) free(news_body(&n[i])); } OK(1);
}
static void talk(void){
    OK(beaufort(0)==0&&beaufort(7)==2&&beaufort(19)==3&&beaufort(39)==6&&beaufort(130)==12);
    OK(in_vietnam(20.86,106.68)&&in_vietnam(21.03,105.85)&&in_vietnam(16.05,108.2)&&in_vietnam(10.77,106.7)&&in_vietnam(12.67,108.04)&&in_vietnam(9.18,105.15)&&in_vietnam(21.39,103.02));
    OK(!in_vietnam(17.97,102.63)&&!in_vietnam(11.56,104.92)&&!in_vietnam(13.75,100.5)&&!in_vietnam(35.7,139.7)&&!in_vietnam(22.82,108.32));
    OK(wcsstr(wind_tip(20.86,106.68,12,45,15),L"Đông Bắc")&&wcsstr(wind_tip(16.05,108.2,6,225,20),L"Lào")&&wcsstr(wind_tip(10.77,106.7,7,225,12),L"Tây Nam"));
    OK(!wind_tip(35.7,139.7,7,225,12)[0]&&wcsstr(wind_tip(35.7,139.7,7,225,2),L"lặng gió"));
    static Facts f; static Src s; static WCHAR o[1000]; memset(&f,0,sizeof f); memset(&s,0,sizeof s);
    f.lat=20.86; f.lon=106.68; f.month=12; f.hour=19; f.now=NOW_3012; f.days=f.hours=&s; f.mai=L""; f.lo=f.hi=NODATA; f.aqi=118; s.hr0=f.now;
    f.c.temp=18; f.c.feels=NODATA; f.c.hum=93; f.c.wind=13; f.c.dir=139; f.c.uv=f.c.rain=f.c.at=-1; f.c.kind=K_CLEAR;
    for(int i=0;i<NHR;i++){ Hour *h=&s.hr[i]; h->temp=18; h->rain=-1; h->wind=10; h->dir=i<9?6:0; h->kind=i>=6&&i<13?K_FOG:K_CLOUDY; }
    s.ndays=5; for(int i=0;i<5;i++){ s.day[i].hi=25-i*2; s.day[i].lo=16-i; s.day[i].rain=-1; s.day[i].kind=K_CLOUDY; s.day[i].dow=(3+i)%7; }
    explain(&f,o,1000); OK(wcsstr(o,L"4 giờ sáng mai gió đổi sang hướng bắc")&&wcsstr(o,L"không khí lạnh")&&wcsstr(o,L"từ 25° hôm nay xuống 17° vào Chủ nhật"));
    OK(wcsstr(o,L"1 giờ sáng mai dễ có sương mù")&&wcsstr(o,L"AQI 118")&&wcsstr(o,L"khẩu trang")&&wcsstr(o,L"áo ấm")&&!wcsstr(o,L"áo mưa"));
    f.lat=35.7; f.lon=139.7; explain(&f,o,1000); OK(!wcsstr(o,L"không khí lạnh")&&!wcsstr(o,L"rét"));  // luat cua Viet Nam khong dung cho noi khac
    f.lat=20.86; f.lon=106.68; explain(&f,o,60); OK(wcslen(o)<60);                                          // bo dem nho khong tran
    f.days=f.hours=0; f.aqi=-1; explain(&f,o,1000); OK(!wcsstr(o,L"mưa"));                                  // khong co so thi khong noi
    for(int m=1;m<=12;m++) for(int d=0;d<360;d+=15) for(int a=8;a<24;a++) OK(wcslen(wind_tip(a,106,m,d,20))<60);
}
static void table(void){
    for(int i=0;i<NSRC;i++){ OK(SRC[i].id&&SRC[i].name&&SRC[i].credit&&(SRC[i].caps&(CAP_W|CAP_Q))); OK(((SRC[i].caps&CAP_KEY)!=0)==(SRC[i].keyurl!=0)); }
}
int main(void){ json(); geo(); errors(); values(); stations(); kttv(); hazard(); news(); talk(); table(); printf("%d kiem tra, %d hong\n",total,bad); return bad!=0; }
