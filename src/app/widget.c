// Tien trinh chinh: giu du lieu, ve widget, menu, hen gio. Khong lam gi phai cho o day:
// cua so widget thuoc so huu cua Progman nen hai ben chung hang doi nhap, treo o day la treo ca desktop.
#include "draw.h"
#include <windowsx.h>

static HWND gHost,gWid; static Cfg gC; static Data gD;
static ULONGLONG gTn[NSRC],gTd[NSRC],gTq[NSRC],gLaunch;     // luc nhan du lieu: hien tai, du bao ngay, AQI
static SYSTEMTIME gSn[NSRC],gSq[NSRC]; static int gDay[NSRC],gFail; static BOOL gQuit,gBusy;
static UINT gTaskbar;
#define MINUTE 60000ULL
enum { TICK, MANUAL, RELOAD, TOGGLE };  // RELOAD, TOGGLE bo qua gioi han 15 giay

static SYSTEMTIME gNext;
static void sched(DWORD ms){
    ULARGE_INTEGER u; FILETIME f; GetLocalTime(&gNext); SystemTimeToFileTime(&gNext,&f); u.LowPart=f.dwLowDateTime; u.HighPart=f.dwHighDateTime;
    u.QuadPart+=(ULONGLONG)ms*10000; f.dwLowDateTime=u.LowPart; f.dwHighDateTime=u.HighPart; FileTimeToSystemTime(&f,&gNext);
#ifdef SIM
    WCHAR e[16]; if(GetEnvironmentVariableW(L"SIM_TICK",e,16)) ms=_wtoi(e);
#endif
    SetCoalescableTimer(gHost,1,ms,0,ms>120000?30000:TIMERV_DEFAULT_COALESCING); }

static const struct { int max; const WCHAR *s; COLORREF c; BOOL dark; } AQ[]={
    {50,L"Tốt",RGB(104,210,120),1},{100,L"Trung bình",RGB(250,212,70),1},{150,L"Kém",RGB(255,155,66),1},
    {200,L"Xấu",RGB(226,60,60),0},{300,L"Rất xấu",RGB(143,63,151),0},{9999,L"Nguy hại",RGB(126,0,35),0}};

static BOOL on(unsigned mask,int i){ return mask>>i&1; }
static BOOL fresh(int i){ return (gD.s[i].flags&HAVE_NOW)&&GetTickCount64()-gTn[i]<max(180,gC.interval*3)*MINUTE+SRC[i].minage*MINUTE; }
static const Cur *cur(int i){ // Yr: lay dung gio hien tai trong du bao da tai
    if(i==S_YR&&gD.nyr){ long long k=utc_hour()-gD.yrhour; return &gD.yr[k<0?0:k>=gD.nyr?gD.nyr-1:k]; }
    return &gD.s[i].now;
}
static int pick(void){ // nguon chinh: nguon da chon, khong co so lieu moi thi nguon ke tiep
    if(gC.main>=0&&on(gC.wsrc,gC.main)&&fresh(gC.main)) return gC.main;
    for(int i=0;i<NSRC;i++) if(on(gC.wsrc,i)&&fresh(i)) return i;
    for(int i=0;i<NSRC;i++) if(on(gC.wsrc,i)&&(gD.s[i].flags&HAVE_NOW)) return i;
    return -1;
}
static void clock_text(const SYSTEMTIME *u,WCHAR *o,int n){ SYSTEMTIME t; GetLocalTime(&t);
    if(u->wDay==t.wDay&&u->wMonth==t.wMonth) _snwprintf(o,n-1,L"%02d:%02d",u->wHour,u->wMinute);
    else _snwprintf(o,n-1,L"%02d/%02d %02d:%02d",u->wDay,u->wMonth,u->wHour,u->wMinute);
    o[n-1]=0; }

// Trang thai chung, tach khoi loi cua tung nguon
static ULONGLONG gHt; static RECT gNc;                      // luc doc duoc nguy co gan nhat; vung bam de doc ban tin
static BOOL gOff; static RECT gFc; // gOff: lan goi vua roi khong nguon nao ket noi duoc; gFc: vung bam de mo du bao
static const Hour *hour_at(const Src *s,long long h){ // nguon 3 gio mot moc: lay moc sat ben
    static const int o[]={0,1,-1}; for(int i=0;i<3;i++){ long long k=h+o[i]-s->hr0; if(k>=0&&k<NHR&&s->hr[k].temp!=NODATA) return &s->hr[k]; }
    return 0; }
static int with(int m,int flag){ // nguon chinh khong co du bao thi muon nguon ke tiep, co ghi ten
    if(m>=0&&(gD.s[m].flags&flag)) return m;
    for(int i=0;i<NSRC;i++) if(on(gC.wsrc,i)&&(gD.s[i].flags&flag)) return i;
    return -1; }
static COLORREF heat(int t){ // mau theo nhiet do cho thanh cao thap
    static const struct { int t; BYTE r,g,b; } K[]={{-10,120,150,255},{5,110,200,255},{15,110,220,200},{22,170,220,110},{28,255,205,70},{33,255,150,60},{39,240,80,60}};
    if(t<=K[0].t) return RGB(K[0].r,K[0].g,K[0].b);
    for(int i=1;i<7;i++) if(t<=K[i].t){ float k=(float)(t-K[i-1].t)/(K[i].t-K[i-1].t);
        return RGB(K[i-1].r+(K[i].r-K[i-1].r)*k,K[i-1].g+(K[i].g-K[i-1].g)*k,K[i-1].b+(K[i].b-K[i-1].b)*k); }
    return RGB(K[6].r,K[6].g,K[6].b); }
static void bar(int x,int y,int w,int h,COLORREF a,COLORREF b){ // thanh bo tron, chuyen mau
    for(int j=0;j<h;j++) for(int i=0;i<w;i++){ float k=w>1?(float)i/(w-1):0;
        COLORREF c=RGB(GetRValue(a)+(GetRValue(b)-GetRValue(a))*k,GetGValue(a)+(GetGValue(b)-GetGValue(a))*k,GetBValue(a)+(GetBValue(b)-GetBValue(a))*k);
        blend(x+i,y+j,c,cov(rrect(i+.5f,j+.5f,w/2.f,h/2.f,w/2.f,h/2.f,h/2.f))); } }
#define WHITE RGB(255,255,255)
#define WARN  RGB(255,205,120)
#define RAIN  RGB(170,215,255)

static BOOL gTight;                                         // man hinh khong du cao: tam dung du bao gon, khong doi cai dat
// Chay hai lan voi cung mot ma: lan dau chua co bo dem (gPx rong) chi de do chieu cao, lan sau ve that. Tra ve chieu cao.
static int paint(void){
    const int P=S(16),IW=gW-2*P; int m=pick(),y; const Cur *c=m>=0?cur(m):0; const Src *ms=m>=0?&gD.s[m]:0; WCHAR b[200],t[32];
    int row[NSRC],nr=0,aq[NSRC],na=0; WCHAR credit[400]=L"";
    for(int i=0;i<NSRC;i++){ const Src *s=&gD.s[i]; BOOL w=on(gC.wsrc,i)&&(s->flags&HAVE_NOW),q=on(gC.asrc,i)&&(s->flags&HAVE_AQI);
        BOOL e=s->err[0]&&!(gOff&&(s->flags&NETFAIL));      // mat mang thi bao mot lan o tren, khong lap lai tung dong
        if(on(gC.wsrc,i)&&i!=m&&(w||e)) row[nr++]=i;
        if(on(gC.asrc,i)&&(q||e)) aq[na++]=i;
        if(w||q){ if(credit[0]) wcscat(credit,L" · "); wcscat(credit,SRC[i].credit); } }
    BOOL any=credit[0]!=0;
#define LINE() do{ if(gPx) for(int x_=P;x_<gW-P;x_++) blend(x_,y,WHITE,.18f); }while(0)

    if(gPx){ // nen: chuyen sac theo thoi tiet
        static const BYTE G[][6]={{52,60,78,34,39,54},{36,104,178,24,66,128},{48,98,152,32,62,108},{72,88,112,46,56,78},
            {48,76,104,28,44,68},{52,54,88,28,28,54},{84,106,134,54,70,98},{88,96,108,58,64,76},{56,96,124,34,60,86}};
        static const BYTE N[6]={36,42,86,18,20,46};
        const BYTE *q=!c?G[0]:(c->night&&c->kind!=K_STORM)?N:G[c->kind]; float r=S(16);
        for(int j=0;j<gH;j++){ float k=(float)j/gH;
            COLORREF col=RGB(q[0]+(q[3]-q[0])*k,q[1]+(q[4]-q[1])*k,q[2]+(q[5]-q[2])*k);
            for(int x=0;x<gW;x++) blend(x,j,col,.94f*cov(rrect(x+.5f,j+.5f,gW/2.f,gH/2.f,gW/2.f,gH/2.f,r))); } }

    text(gC.name[0]?gC.name:gD.city[0]?gD.city:L"Thời tiết",P,S(11),IW-S(c?130:0),14,600,AL_L,WHITE,1);
    if(c){ clock_text(&gSn[m],t,32); SP(b,L"%s · %s",SRC[m].name,t); text(b,gW-P-S(128),S(13),S(128),11,400,AL_R,ms->err[0]?WARN:WHITE,ms->err[0]?1:.75f); }
    y=S(34);

    // Thong bao: mat mang, hoac nguon chinh hong ma van dang hien so cu
    if(gOff||(ms&&ms->err[0])){
        if(any){ int h=S(24); if(gPx) round_fill(P,y,IW,h,S(7),RGB(20,22,30),.45f);
            if(gOff) SP(b,L"Mất kết nối Internet · đang hiện số liệu cũ"); else SP(b,L"%s: %s",SRC[m].name,ms->err);
            text(b,P+S(10),y+S(4),IW-S(20),12,600,AL_L,WARN,1); y+=h+S(4); }
        else { text(L"Không có Internet",P,y+S(2),IW,15,600,AL_L,WARN,1);
            SP(b,L"Chưa có dữ liệu nào để hiện. Tự thử lại lúc %02d:%02d.",gNext.wHour,gNext.wMinute); text(b,P,y+S(24),IW,12,400,AL_L,WHITE,.88f); y+=S(48); } }
    else if(!any&&!na&&!nr){
        const WCHAR *h=!gC.have?L"Chưa đặt vị trí":!(gC.wsrc|gC.asrc)?L"Chưa chọn nguồn nào":gBusy?L"Đang tải…":L"Không có dữ liệu",
            *d=!gC.have?L"Nhấp phải, chọn Cài đặt.":!(gC.wsrc|gC.asrc)?L"Nhấp phải để chọn nguồn thời tiết hoặc AQI.":gBusy?L"":L"Các nguồn không trả lời. Bấm đúp để thử lại.";
        text(h,P,y+S(2),IW,15,600,AL_L,WHITE,1); if(d[0]) text(d,P,y+S(24),IW,12,400,AL_L,WHITE,.88f);
        y+=S(d[0]?48:30); }

    if(c){
        if(gPx) icon(P-S(2),y,S(60),c->kind,c->night);
        SP(b,L"%d°",c->temp); text(b,P+S(64),y-S(7),S(98),48,300,AL_L,WHITE,1);
        int x=P+S(158),w=gW-P-x; WCHAR ds[64]; BOOL hl=(ms->flags&HAVE_DAYS)&&ms->day[0].hi!=NODATA,fl=c->feels!=NODATA; int q=y+S(fl&&hl?7:fl||hl?13:19);
        lstrcpynW(ds,c->desc,64); if(ds[0]) CharUpperBuffW(ds,1);
        text(ds,x,q,w,13,600,AL_L,WHITE,1); q+=S(18);
        if(fl){ SP(b,L"Cảm giác %d°",c->feels); text(b,x,q,w,12,400,AL_L,WHITE,.88f); q+=S(16); }
        if(hl){ SP(b,L"%d° / %d°",ms->day[0].hi,ms->day[0].lo); text(b,x,q,w,12,400,AL_L,WHITE,.88f); }
        WCHAR v[24]; b[0]=0;                                // chi hien muc nguon co cho; gio co khoi rieng ben duoi
#define ADD(val,...) if((val)>=0){ SP(v,__VA_ARGS__); if(b[0]) wcscat(b,L"  ·  "); wcscat(b,v); }
        ADD(c->hum,L"Ẩm %d%%",c->hum) ADD(c->rain,L"Mưa %d%%",c->rain) ADD(c->uv,L"UV %d",c->uv)
        if(c->at>=0){ SP(v,L"Đo lúc %d giờ",c->at); if(b[0]) wcscat(b,L"  ·  "); wcscat(b,v); }
        y+=S(66); if(b[0]){ text(b,P,y,IW,12,400,AL_L,WHITE,.92f); y+=S(20); }
        if(c->wind>=0){ // la ban: mui ten chi noi gio thoi toi, chu ghi huong gio thoi tu
            SYSTEMTIME n; GetLocalTime(&n); const WCHAR *tip=wind_tip(gC.lat,gC.lon,n.wMonth,c->dir,c->wind); int R=S(13),X=P+R,Y=y+S(tip[0]?16:12);
            if(gPx){ float a=(c->dir<0?0:c->dir+180)*(float)M_PI/180,s=sinf(a),k=-cosf(a),u=(float)gDpi/96;
                for(int j=-R-1;j<=R+1;j++) for(int i=-R-1;i<=R+1;i++){ float x=i+.5f,q=j+.5f,l=hypotf(x,q);
                    blend(X+i,Y+j,RGB(0,0,0),.22f*cov(l-R)); blend(X+i,Y+j,WHITE,.35f*cov(fabsf(l-R+u*.6f)-u*.5f));
                    if(c->dir<0||c->wind<1){ blend(X+i,Y+j,WHITE,cov(l-2*u)); continue; }
                    float d=seg(x,q,-s*7*u,-k*7*u,s*7*u,k*7*u); // than va hai canh mui ten
                    d=fminf(d,fminf(seg(x,q,s*7*u,k*7*u,s*2*u-k*4*u,k*2*u+s*4*u),seg(x,q,s*7*u,k*7*u,s*2*u+k*4*u,k*2*u-s*4*u)));
                    blend(X+i,Y+j,WHITE,cov(d-.9f*u)); } }
            if(c->wind<1) wcscpy(b,L"Lặng gió"); else if(c->dir<0) SP(b,L"Gió %d km/h · cấp %d",c->wind,beaufort(c->wind));
            else SP(b,L"Gió %s · %d km/h · cấp %d",DIR8[((c->dir%360)*2+45)/90%8],c->wind,beaufort(c->wind));
            text(b,P+S(36),y+S(tip[0]?2:4),IW-S(36),12,600,AL_L,WHITE,1); if(tip[0]) text(tip,P+S(36),y+S(17),IW-S(36),11,400,AL_L,WHITE,.8f);
            y+=S(tip[0]?36:28); } }
    if(gD.warn[0]&&on(gC.wsrc,S_KTTV)){ // nguyen van cua co quan khi tuong, khong dien giai
        WCHAR z[300]; SP(z,L"Cảnh báo của KTTV: %s",gD.warn); int h=text_h(z,IW-S(24),12)+S(12); if(gPx) round_fill(P,y,IW,h,S(8),RGB(190,40,40),.92f);
        text(z,P+S(10),y+S(5),IW-S(24),12,600,AL_L|AL_WRAP,WHITE,1); y+=h+S(6); }
    if(on(gC.wsrc,S_KTTV)&&gD.hazard[0]){ // ma so chua ro thang muc nen noi ro la ma, va chi toi ban tin
        WCHAR z[420]; SP(z,L"KTTV báo tại đây%s%s: %s. Hãy xem bản tin chính thức.",gD.hazat[0]?L" lúc ":L"",gD.hazat,gD.hazard); int h=text_h(z,IW-S(24),12)+S(12);
        if(gPx) round_fill(P,y,IW,h,S(8),RGB(190,40,40),.92f);
        text(z,P+S(10),y+S(5),IW-S(24),12,600,AL_L|AL_WRAP,WHITE,1); y+=h+S(6); }
    if(on(gC.wsrc,S_KTTV)&&gD.asked&&!gD.hazok&&!gOff){ text(L"Chưa đọc được cảnh báo lũ quét, sạt lở, dông sét.",P,y,IW,11,400,AL_L,WARN,1); y+=S(19); }
    SetRectEmpty(&gNc); long long age=utc_hour()*60+420-gD.newsat;
    if(on(gC.wsrc,S_KTTV)&&gD.news[0]&&age<72*60){ // ban tin moi nhat, bam de doc
        SYSTEMTIME a,n; vn_time(gD.newsat,&a); GetLocalTime(&n); int h=S(37); if(gPx) round_fill(P,y,IW,h,S(8),RGB(0,0,0),.22f);
        if(a.wDay==n.wDay) SP(b,L"Bản tin KTTV · %02d:%02d",a.wHour,a.wMinute); else SP(b,L"Bản tin KTTV · %02d/%02d %02d:%02d",a.wDay,a.wMonth,a.wHour,a.wMinute);
        text(b,P+S(11),y+S(4),S(200),11,600,AL_L,WHITE,.7f); text(L"Bấm để đọc",gW-P-S(91),y+S(4),S(80),11,400,AL_R,WHITE,.7f);
        text(gD.news,P+S(11),y+S(18),IW-S(22),12,600,AL_L,WHITE,1); SetRect(&gNc,P,y,P+IW,y+h); y+=h+S(6); }

    for(int n=0;n<na;n++){ int i=aq[n],k=0; const Src *s=&gD.s[i];
        BOOL ok=s->flags&HAVE_AQI,old=ok&&(s->err[0]||GetTickCount64()-gTq[i]>max(180,gC.interval*3)*MINUTE);
        while(ok&&s->aqi>AQ[k].max&&k<5) k++;
        y+=S(3); if(gPx) round_fill(P,y,S(44),S(21),S(7),ok?AQ[k].c:RGB(120,128,142),old?.6f:1);
        if(ok) SP(b,L"%d",s->aqi); else wcscpy(b,L"–");
        text(b,P,y+S(1),S(44),13,600,AL_C,ok&&AQ[k].dark?RGB(24,28,36):WHITE,1);
        if(ok) SP(b,s->pol[0]?L"%s · %s":L"%s",AQ[k].s,s->pol); else lstrcpynW(b,s->err,64);
        text(b,P+S(54),y+S(s->place[0]?-3:2),IW-S(old?166:132),12,ok?600:400,AL_L,ok?WHITE:WARN,1);
        if(old){ clock_text(&gSq[i],t,32); SP(b,L"%s %s",SRC[i].name,t); }
        text(old?b:SRC[i].name,gW-P-S(old?110:76),y+S(s->place[0]?-2:3),S(old?110:76),11,400,AL_R,old?WARN:WHITE,old?1:.75f);
        if(s->place[0]) text(s->place,P+S(54),y+S(12),IW-S(54),10,400,AL_L,WHITE,.7f);
        y+=S(s->place[0]?27:23); }
    if(na) y+=S(4);

    if(nr){ y+=S(3); LINE(); y+=S(5);
        for(int n=0;n<nr;n++,y+=S(20)){ int i=row[n]; const Src *s=&gD.s[i]; const Cur *w=cur(i);
            BOOL ok=s->flags&HAVE_NOW,old=s->err[0]||!fresh(i); float al=old?.6f:1;
            text(SRC[i].name,P+S(26),y+S(1),S(84),12,400,AL_L,WHITE,.88f*al);
            if(!ok){ text(s->err,P+S(112),y+S(1),IW-S(112),11,400,AL_L,WARN,1); continue; }
            if(gPx) icon(P,y-S(1),S(20),w->kind,w->night);
            SP(b,L"%d°",w->temp); text(b,P+S(108),y,S(38),13,600,AL_R,WHITE,al);
            const Day *d=(s->flags&HAVE_DAYS)?&s->day[0]:0;
            if(old){ clock_text(&gSn[i],t,32); SP(b,s->err[0]?L"lỗi, số lúc %s":L"số lúc %s",t); text(b,gW-P-S(120),y+S(1),S(120),11,400,AL_R,WARN,1); continue; }
            if(d&&d->hi!=NODATA){ SP(b,L"%d° / %d°",d->hi,d->lo); text(b,P+S(154),y+S(1),S(74),12,400,AL_C,WHITE,.8f); }
            int rn=d?d->rain:w->rain; if(w->at>=0){ SP(b,L"đo %d giờ",w->at); text(b,gW-P-S(64),y+S(1),S(64),11,400,AL_R,WHITE,.7f); } else if(rn>=0){ SP(b,L"mưa %d%%",rn); text(b,gW-P-S(64),y+S(1),S(64),11,400,AL_R,RAIN,1); } }
        y+=S(3); }

    if(gC.talk&&c){ // nhan dinh
        Facts f; memset(&f,0,sizeof f); int i1=with(m,HAVE_HOURS),i2=with(m,HAVE_DAYS); SYSTEMTIME n; GetLocalTime(&n);
        f.lat=gC.lat; f.lon=gC.lon; f.now=utc_hour(); int tz=gD.zoned?gD.tzx:gD.tz; long long mi=f.now*60+tz; f.hour=(int)((mi/60)%24); f.month=n.wMonth;
        f.c=*c; f.hours=i1>=0?&gD.s[i1]:0; f.days=i2>=0?&gD.s[i2]:0; f.mai=on(gC.wsrc,S_KTTV)?gD.mai:L""; f.lo=f.hi=NODATA; f.aqi=-1;
        for(int i=0;i<NSRC;i++){ if(on(gC.wsrc,i)&&fresh(i)&&!gD.s[i].err[0]&&cur(i)->at<0){ int t1=cur(i)->temp; if(f.hi==NODATA||t1>f.hi) f.hi=t1; if(f.lo==NODATA||t1<f.lo) f.lo=t1; }
            if(on(gC.asrc,i)&&(gD.s[i].flags&HAVE_AQI)&&!gD.s[i].err[0]&&gD.s[i].aqi>f.aqi) f.aqi=gD.s[i].aqi; }
        static WCHAR say[1000]; explain(&f,say,COUNT(say));
        if(say[0]){ int h=text_h(say,IW-S(22),12)+S(28); y+=S(4); if(gPx) round_fill(P,y,IW,h,S(10),RGB(0,0,0),.22f);
            text(L"Nhận định",P+S(11),y+S(6),S(100),11,600,AL_L,WHITE,.7f); text(L"máy suy ra từ số liệu",gW-P-S(141),y+S(6),S(130),10,400,AL_R,WHITE,.5f);
            text(say,P+S(11),y+S(21),IW-S(22),12,400,AL_L|AL_WRAP,WHITE,.95f); y+=h+S(6); } }

    // Du bao
    static const WCHAR *dn[]={L"CN",L"T2",L"T3",L"T4",L"T5",L"T6",L"T7"};
    int fd=with(m,HAVE_DAYS),fh=with(m,HAVE_HOURS); SetRectEmpty(&gFc);
    if(gC.wsrc&&gC.forecast&&any&&c){ y+=S(3); LINE(); y+=S(6); int y0=y; BOOL full=gC.forecast==2&&!gTight;
        text(full?L"Dự báo theo giờ":L"Dự báo",P,y,S(150),11,600,AL_L,WHITE,.7f);
        text(full?L"Thu gọn":L"Chi tiết",gW-P-S(90),y,S(78),11,400,AL_R,WHITE,.7f);
        if(gPx){ int cx=gW-P-S(5),cy=y+S(7),dir=full?-1:1; for(int j=-S(4);j<=S(4);j++) for(int i=-S(6);i<=S(6);i++){ // mui ten
            float d1=seg(i+.5f,j+.5f,-S(3),-1.5f*dir*gDpi/96,0,1.5f*dir*gDpi/96),d2=seg(i+.5f,j+.5f,S(3),-1.5f*dir*gDpi/96,0,1.5f*dir*gDpi/96);
            blend(cx+i,cy+j,WHITE,.7f*cov(fminf(d1,d2)-.6f*gDpi/96)); } }
        y+=S(18); gFc.left=0; gFc.right=gW; gFc.top=y0-S(6); gFc.bottom=y;
        if(full){ // 8 moc, cach nhau 3 gio
            int n=0,wetrow=0,cw=IW/8,tz=gD.zoned?gD.tzx:gD.tz; long long h=utc_hour()+1; h+=(3-h%3)%3;
            for(int i=0;i<8&&fh>=0;i++){ const Hour *o=hour_at(&gD.s[fh],h+i*3); if(!o) continue;
                int x=P+i*cw; n++; long long mi=(h+i*3)*60+tz; SP(b,L"%d giờ",(int)((mi/60)%24)); text(b,x,y,cw,10,400,AL_C,WHITE,.8f);
                if(gPx) icon(x+(cw-S(24))/2,y+S(14),S(24),o->kind,o->night);
                SP(b,L"%d°",o->temp); text(b,x,y+S(38),cw,12,600,AL_C,WHITE,1);
                if(o->rain>=0){ wetrow=1; SP(b,L"%d%%",o->rain); text(b,x,y+S(53),cw,10,400,AL_C,RAIN,1); } }
            if(n){ y+=S(wetrow?68:56); if(fh!=m){ SP(b,L"Theo %s",SRC[fh].name); text(b,P+S(100),y0,S(110),11,400,AL_L,WHITE,.6f); } }
            else if(fd>=0){ text(L"Các nguồn đang bật chưa cho dự báo theo giờ.",P,y,IW,11,400,AL_L,WHITE,.75f); y+=S(18); } }
        if(fd<0){ text(L"Bật thêm Open-Meteo hoặc Yr để có dự báo.",P,y,IW,11,400,AL_L,WARN,1); y+=S(20); }
        else if(!full){ const Src *s=&gD.s[fd]; int n=min(s->ndays-1,4); if(n<1) n=1;
            int cw=IW/n; if(fd!=m){ SP(b,L"Theo %s",SRC[fd].name); text(b,P+S(52),y0,S(120),11,400,AL_L,WHITE,.6f); }
            for(int i=0;i<n&&i+1<s->ndays;i++){ const Day *d=&s->day[i+1]; int x=P+i*cw;
                text(dn[d->dow],x,y,cw,11,600,AL_C,WHITE,.85f);
                if(gPx) icon(x+(cw-S(28))/2,y+S(14),S(28),d->kind,FALSE);
                SP(b,L"%d° / %d°",d->hi,d->lo); text(b,x,y+S(42),cw,12,400,AL_C,WHITE,1);
                if(d->rain>=0){ SP(b,L"mưa %d%%",d->rain); text(b,x,y+S(57),cw,10,400,AL_C,RAIN,1); } }
            y+=S(72); }
        else { const Src *s=&gD.s[fd]; int lo=999,hi=-999; y+=S(2); LINE(); y+=S(6);
            for(int i=0;i<s->ndays;i++) if(s->day[i].hi!=NODATA){ lo=min(lo,s->day[i].lo); hi=max(hi,s->day[i].hi); }
            SP(b,L"Dự báo %d ngày",s->ndays); text(b,P,y,S(150),11,600,AL_L,WHITE,.7f);
            if(fd!=m){ SP(b,L"Theo %s",SRC[fd].name); text(b,P+S(100),y,S(120),11,400,AL_L,WHITE,.6f); }
            y+=S(17);
            for(int i=0;i<s->ndays;i++){ const Day *d=&s->day[i]; if(d->hi==NODATA||hi<lo) continue;
                text(i?dn[d->dow]:L"Hôm nay",P,y+S(2),S(56),12,i?400:600,AL_L,WHITE,1);
                if(gPx) icon(P+S(58),y,S(20),d->kind,FALSE);
                if(d->rain>=0){ SP(b,L"%d%%",d->rain); text(b,P+S(80),y+S(3),S(34),11,400,AL_R,RAIN,1); }
                SP(b,L"%d°",d->lo); text(b,P+S(118),y+S(2),S(34),12,400,AL_R,WHITE,.7f);
                int bx=P+S(160),bw=IW-S(160)-S(38),bh=S(5),by=y+S(8),r=max(1,hi-lo),x1=(d->lo-lo)*bw/r,x2=(d->hi-lo)*bw/r; if(x2-x1<bh) x2=x1+bh;
                if(gPx){ round_fill(bx,by,bw,bh,bh/2,RGB(0,0,0),.25f); bar(bx+min(x1,bw-bh),by,min(x2,bw)-min(x1,bw-bh),bh,heat(d->lo),heat(d->hi)); }
                SP(b,L"%d°",d->hi); text(b,gW-P-S(34),y+S(2),S(34),12,600,AL_R,WHITE,1); y+=S(22); }
            y+=S(4); } }

    if(any){ y+=S(2); text(credit,P,y,IW-S(10),10,400,AL_L|AL_WRAP,WHITE,.6f); y+=text_h(credit,IW-S(10),10)+S(8); } // cac nguon bat buoc ghi ten
    else y+=S(6);
    return y;
}

static POINT gAt;                                            // cho dang hien, co the khac cho da luu khi bi day len
static void render(void){
    if(!gWid) return;
    gDpi=GetDpiForWindow(gWid); if(!gDpi) gDpi=96;
#ifdef SIM
    WCHAR ev[260]; if(GetEnvironmentVariableW(L"SIM_DPI",ev,16)) gDpi=_wtoi(ev);
#endif
    gSS=gDpi>=168?2:4; gW=S(320); HDC sc=GetDC(0),dc=CreateCompatibleDC(sc); gTdc=CreateCompatibleDC(sc);
    MONITORINFO mi; mi.cbSize=sizeof mi; POINT mp={gC.x+gW/2,gC.y+S(20)}; if(!GetMonitorInfoW(MonitorFromPoint(mp,MONITOR_DEFAULTTONEAREST),&mi)) SetRect(&mi.rcWork,0,0,1920,1080);
    gPx=0; gTall=0; gTight=FALSE; gH=paint(); if(gH>mi.rcWork.bottom-mi.rcWork.top){ gTight=TRUE; gH=paint(); }
    BITMAPINFO bi; memset(&bi,0,sizeof bi); bi.bmiHeader.biSize=sizeof bi.bmiHeader; bi.bmiHeader.biWidth=gW;
    bi.bmiHeader.biHeight=-gH; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32;
    HBITMAP bm=CreateDIBSection(dc,&bi,0,(void**)&gPx,0,0),tb;
    gTw=(gW+S(12))*gSS; gTh=(max(gTall,S(64))+S(16))*gSS; bi.bmiHeader.biWidth=gTw; bi.bmiHeader.biHeight=-gTh; tb=CreateDIBSection(gTdc,&bi,0,(void**)&gTx,0,0);
    if(!bm||!tb) goto done;
    HGDIOBJ o1=SelectObject(dc,bm),o2=SelectObject(gTdc,tb);
    SetTextColor(gTdc,RGB(255,255,255)); SetBkMode(gTdc,TRANSPARENT);
    paint();

#ifdef SIM  // chep dung buc hinh dua cho Windows ra file BGRA tho cho tools/sim
    if(GetEnvironmentVariableW(L"SIM_SHOT",ev,260)){ FILE *f=_wfopen(ev,L"wb");
        if(f){ int hd[2]={gW,gH}; fwrite(hd,4,2,f); fwrite(gPx,4,(size_t)gW*gH,f); fclose(f); } }
#endif
    { // widget cao len ma cham day man hinh thi day no len, khong doi cho da luu
      gAt.x=gC.x; gAt.y=gC.y;
      if(gAt.y+gH>mi.rcWork.bottom) gAt.y=max(mi.rcWork.top,mi.rcWork.bottom-gH);
      SIZE sz={gW,gH}; POINT z={0,0}; BLENDFUNCTION bf={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
      UpdateLayeredWindow(gWid,sc,&gAt,&sz,dc,&z,0,&bf,ULW_ALPHA); }
    SelectObject(dc,o1); SelectObject(gTdc,o2);
done:
    if(bm) DeleteObject(bm);
    if(tb) DeleteObject(tb);
    DeleteDC(dc); DeleteDC(gTdc); ReleaseDC(0,sc); gPx=gTx=0;
    SetProcessWorkingSetSize(GetCurrentProcess(),(SIZE_T)-1,(SIZE_T)-1);
}

static void spawn(const WCHAR *arg){
    WCHAR cmd[MAX_PATH+64]; SP(cmd,L"\"%s\" %s",gExe,arg);
    STARTUPINFOW si; memset(&si,0,sizeof si); si.cb=sizeof si; PROCESS_INFORMATION pi; si.dwFlags=STARTF_FORCEOFFFEEDBACK;
    if(CreateProcessW(gExe,cmd,0,0,FALSE,0,0,0,&si,&pi)){ 
        AllowSetForegroundWindow(pi.dwProcessId); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
}
static void refresh(int why){
    if(!gC.have) return;
    ULONGLONG n=GetTickCount64(); SYSTEMTIME t; GetLocalTime(&t);
#ifdef SIM
    WCHAR tk[16]; if(GetEnvironmentVariableW(L"SIM_TICK",tk,16)) gLaunch=0;
#endif
    if(why<RELOAD&&gLaunch&&n-gLaunch<15000) return;       // tranh vuot gioi han theo phut cua cac nguon
    unsigned w=0,d=0,q=0; ULONGLONG age=(why==TICK||why==TOGGLE?gC.interval*6/10:0)*MINUTE;
#ifdef SIM
    WCHAR e[16]; if(GetEnvironmentVariableW(L"SIM_TICK",e,16)) age=0;
#endif
    for(int i=0;i<NSRC;i++){ const Src *s=&gD.s[i]; BOOL err=s->err[0]!=0; ULONGLONG keep=max(age,SRC[i].minage*MINUTE-(SRC[i].minage?MINUTE:0));
        // Khong goi lai nguon vua tra loi tot: lan thu lai sau mat mang chi goi nguon bi loi
        if(on(gC.wsrc,i)&&(!(s->flags&HAVE_NOW)||err||n-gTn[i]>=keep)) w|=1u<<i;
        if(on(gC.asrc,i)&&(!(s->flags&HAVE_AQI)||err||n-gTq[i]>=keep)) q|=1u<<i;
        // Du bao ngay cua Google, AccuWeather, OpenWeather la loi goi rieng: 3 gio mot lan, hoac khi sang ngay moi
        if(on(w,i)&&(SRC[i].caps&CAP_DAYCALL)&&(!(s->flags&HAVE_DAYS)||n-gTd[i]>179*MINUTE||t.wDay!=gDay[i])) d|=1u<<i; }
    sched(gC.interval*60000);
    if(!(w|q)) return;
    gLaunch=n; gBusy=TRUE; WCHAR a[64]; SP(a,L"--fetch %x %x %x",w,d,q); spawn(a);
    SetTimer(gHost,3,100000,0);                             // tien trinh con chet giua chung thi timer 3 bao loi
}
static void on_data(const Data *d){
    if(fabs(d->lat-gC.lat)>1e-4||fabs(d->lon-gC.lon)>1e-4) return; // ket qua cua vi tri cu
    ULONGLONG n=GetTickCount64(); SYSTEMTIME t; GetLocalTime(&t); gBusy=FALSE; KillTimer(gHost,3); BOOL net=FALSE; int tried=0,dead=0;
    for(int i=0;i<NSRC;i++) if(on(d->mask,i)){ const Src *s=&d->s[i]; Src *g=&gD.s[i];
        if(s->flags&HAVE_NOW){ g->now=s->now; gTn[i]=n; gSn[i]=t; }
        if(s->flags&HAVE_DAYS){ memcpy(g->day,s->day,sizeof g->day); g->ndays=s->ndays; gTd[i]=n; gDay[i]=t.wDay; }
        if(s->flags&HAVE_AQI){ g->aqi=s->aqi; wcscpy(g->pol,s->pol); gTq[i]=n; gSq[i]=t; }
        g->flags|=s->flags&(HAVE_NOW|HAVE_DAYS|HAVE_AQI); wcscpy(g->err,s->err); net|=(s->flags&NETFAIL)!=0;
        g->flags=(g->flags&~NETFAIL)|(s->flags&NETFAIL);
        if(s->flags&(HAVE_NOW|HAVE_AQI|NETFAIL)||wcsstr(s->err,L"key")==0) tried++;   // nguon thieu key khong noi len dieu gi ve mang
        if(s->flags&NETFAIL) dead++;
        if(s->flags&HAVE_HOURS){ memcpy(g->hr,s->hr,sizeof g->hr); g->hr0=s->hr0; g->flags|=HAVE_HOURS; }
        if(s->place[0]) wcscpy(g->place,s->place); else if(i!=S_OM&&!(s->flags&NETFAIL)) g->place[0]=0;
        if(i==S_YR&&d->nyr){ memcpy(gD.yr,d->yr,sizeof gD.yr); gD.nyr=d->nyr; gD.yrhour=d->yrhour; }
        if(i==S_AIR&&d->city[0]) wcscpy(gD.city,d->city);
        if(i==S_KTTV&&(s->flags&HAVE_DAYS)){ wcscpy(gD.ward,d->ward); wcscpy(gD.warn,d->warn); wcscpy(gD.mai,d->mai); }
        if(i==S_KTTV){ gD.asked=d->asked; gD.hazok=d->hazok;    // khong doc duoc thi giu canh bao cu, toi da 3 gio
            if(d->hazok||d->hazard[0]){ wcscpy(gD.hazard,d->hazard); wcscpy(gD.hazat,d->hazat); gHt=n; } else if(n-gHt>180*MINUTE) gD.hazard[0]=0;
            if(d->newsok){ wcscpy(gD.news,d->news); gD.newsat=d->newsat; } } }
    gOff=dead>0&&dead==tried; gD.tz=d->tz; if(d->zoned){ gD.zoned=1; gD.tzx=d->tzx; }
    if(net){ gFail++; sched(gFail<=10?30000:120000); }      // co mang lai la co so trong nua phut
    else gFail=0;
    render();
}
static void default_pos(void){
    RECT w; SystemParametersInfoW(SPI_GETWORKAREA,0,&w,0); int m=MulDiv(24,GetDpiForSystem(),96);
    gC.x=w.right-MulDiv(320,GetDpiForSystem(),96)-m; gC.y=w.top+m;
}
static void make_widget(void){
    if(gWid){ HWND o=gWid; gWid=0; DestroyWindow(o); }
    POINT p={gC.x+20,gC.y+20};
    if(!gC.havexy||!MonitorFromPoint(p,MONITOR_DEFAULTTONULL)) default_pos();
    // Chu so huu la Progman (nen desktop) nen Win+D khong giau widget
    HWND own=gC.top?0:FindWindowW(L"Progman",0);
    DWORD ex=WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|(gC.top?WS_EX_TOPMOST:0);
    gWid=CreateWindowExW(ex,WIDCLS,L"Thời tiết",WS_POPUP,gC.x,gC.y,10,10,own,0,gI,0);
    if(!gWid) return;
    render(); ShowWindow(gWid,SW_SHOWNOACTIVATE);
    if(!gC.top) SetWindowPos(gWid,HWND_BOTTOM,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
}
static void open_settings(void){
    HWND h=FindWindowW(L"#32770",SETCAP);
    if(h) SetForegroundWindow(h); else spawn(L"--settings");
}
enum { M_W=20, M_Q=40, M_MAIN=60, M_FC=80, M_WEB=90 };
static const struct { const WCHAR *n,*u; } OFFICIAL[]={
    {L"Bản tin của Trung tâm Dự báo KTTV quốc gia",L"https://nchmf.gov.vn/"},
    {L"Giám sát thiên tai (VNDMS)",L"https://vndms.gov.vn/"},
    {L"Dự báo AQI của Cục Môi trường (Envisoft)",L"http://dubao.envisoft.gov.vn:8000/airforecast/index.html"}};
static void menu(void){
    POINT p; GetCursorPos(&p); HMENU m=CreatePopupMenu(); BOOL ar=autorun(-1);
    AppendMenuW(m,gC.have?0:MF_GRAYED,1,L"Làm mới ngay");
    HMENU sw=CreatePopupMenu(),sq=CreatePopupMenu(),sm=CreatePopupMenu();
    AppendMenuW(sm,gC.main<0?MF_CHECKED:0,M_MAIN,L"Tự động"); AppendMenuW(sm,MF_SEPARATOR,0,0);
    for(int i=0;i<NSRC;i++){ BOOL ready=!(SRC[i].caps&CAP_KEY)||on(gC.haskey,i); WCHAR b[64];
        SP(b,ready?L"%s":L"%s (chưa có API key)",SRC[i].name);
        if(SRC[i].caps&CAP_W) AppendMenuW(sw,(on(gC.wsrc,i)?MF_CHECKED:0)|(ready||on(gC.wsrc,i)?0:MF_GRAYED),M_W+i,b);
        if(SRC[i].caps&CAP_Q) AppendMenuW(sq,(on(gC.asrc,i)?MF_CHECKED:0)|(ready||on(gC.asrc,i)?0:MF_GRAYED),M_Q+i,b);
        if(on(gC.wsrc,i)) AppendMenuW(sm,gC.main==i?MF_CHECKED:0,M_MAIN+1+i,SRC[i].name); }
    AppendMenuW(m,MF_POPUP,(UINT_PTR)sw,L"Nguồn thời tiết"); AppendMenuW(m,MF_POPUP,(UINT_PTR)sm,L"Nguồn chính");
    AppendMenuW(m,MF_POPUP,(UINT_PTR)sq,L"Nguồn AQI");
    static const WCHAR *fn[]={L"Ẩn",L"Gọn: 4 ngày",L"Chi tiết: theo giờ và 7 ngày"}; HMENU sf=CreatePopupMenu();
    for(int i=2;i>=0;i--) AppendMenuW(sf,gC.forecast==i?MF_CHECKED:0,M_FC+i,fn[i]);
    AppendMenuW(m,MF_POPUP,(UINT_PTR)sf,L"Dự báo"); AppendMenuW(m,gC.talk?MF_CHECKED:0,7,L"Nhận định"); AppendMenuW(m,MF_SEPARATOR,0,0);
    HMENU so=CreatePopupMenu(); for(int i=0;i<(int)COUNT(OFFICIAL);i++) AppendMenuW(so,0,M_WEB+i,OFFICIAL[i].n);
    AppendMenuW(m,MF_POPUP,(UINT_PTR)so,L"Mở trang chính thức");
    AppendMenuW(m,0,8,L"Đọc bản tin KTTV");
    AppendMenuW(m,0,2,L"Cài đặt (vị trí, nguồn, API key)…");
    AppendMenuW(m,gC.top?MF_CHECKED:0,3,L"Luôn nổi trên cùng");
    AppendMenuW(m,gC.lock?MF_CHECKED:0,4,L"Khoá vị trí (không kéo được)");
    AppendMenuW(m,ar?MF_CHECKED:0,5,L"Khởi động cùng Windows");
    AppendMenuW(m,MF_SEPARATOR,0,0);
    AppendMenuW(m,0,6,L"Thoát");
    SetForegroundWindow(gHost);
    int c=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,gHost,0); DestroyMenu(m);
    if(c>=M_WEB){ WCHAR a[16]; SP(a,L"--open %d",c-M_WEB); spawn(a); return; }
    if(c>=M_FC){ gC.forecast=c-M_FC; ini_seti(L"forecast",gC.forecast); render(); return; }
    if(c>=M_MAIN){ gC.main=c-M_MAIN-1; ini_set(L"main",gC.main<0?L"auto":SRC[gC.main].id); render(); return; }
    if(c>=M_W){ BOOL q=c>=M_Q; unsigned *v=q?&gC.asrc:&gC.wsrc,bit=1u<<(c-(q?M_Q:M_W)); *v^=bit; srcs_save(q?L"aqi":L"weather",*v);
        if(*v&bit) refresh(TOGGLE);
        render(); return; }
    switch(c){
        case 1: refresh(MANUAL); break;
        case 2: open_settings(); break;
        case 8: spawn(L"--news"); break;
        case 3: gC.top=!gC.top; ini_seti(L"top",gC.top); make_widget(); break;
        case 4: gC.lock=!gC.lock; ini_seti(L"lock",gC.lock); break;
        case 5: autorun(!ar); break;
        case 7: gC.talk=!gC.talk; ini_seti(L"explain",gC.talk); render(); break;
        case 6: gQuit=TRUE; DestroyWindow(gHost); break;
    }
}
static LRESULT CALLBACK WidProc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_LBUTTONDOWN: { POINT a={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; RECT r1,r2; GetWindowRect(h,&r1);
        if(!gC.lock){ ReleaseCapture(); SendMessageW(h,WM_NCLBUTTONDOWN,HTCAPTION,0); }
        GetWindowRect(h,&r2);                               // bam ma khong keo: mo hoac thu gon du bao
        if(PtInRect(&gNc,a)&&r1.left==r2.left&&r1.top==r2.top) spawn(L"--news");
        if(PtInRect(&gFc,a)&&r1.left==r2.left&&r1.top==r2.top){ gC.forecast=gC.forecast==2?1:2; ini_seti(L"forecast",gC.forecast); render(); }
        return 0; }
    case WM_LBUTTONDBLCLK: { POINT a={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; if(PtInRect(&gNc,a)) return 0; if(PtInRect(&gFc,a)) return SendMessageW(h,WM_LBUTTONDOWN,w,l); } // fallthrough
    case WM_NCLBUTTONDBLCLK: if(gC.have) refresh(MANUAL); else open_settings(); return 0;
    case WM_RBUTTONUP: menu(); return 0;
    case WM_EXITSIZEMOVE: { RECT r; GetWindowRect(h,&r);
        if(r.left!=gAt.x||r.top!=gAt.y){ gC.x=r.left; gC.y=r.top; gC.havexy=1; ini_seti(L"x",gC.x); ini_seti(L"y",gC.y); } return 0; }
    case WM_WINDOWPOSCHANGING: if(!gC.top){ WINDOWPOS *p=(WINDOWPOS*)l; p->hwndInsertAfter=HWND_BOTTOM; p->flags&=~SWP_NOZORDER; } return 0;
    case WM_DPICHANGED: render(); return 0;
    case WM_DESTROY: if(h==gWid){ gWid=0; if(!gQuit) SetTimer(gHost,2,8000,0); } return 0; // explorer khoi dong lai
    }
    return DefWindowProcW(h,m,w,l);
}
static LRESULT CALLBACK HostProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==gTaskbar&&gTaskbar){ make_widget(); return 0; }
    switch(m){
    case WM_TIMER: if(w==1){ refresh(TICK); render(); }  // Yr doi gio ma khong can goi mang
        else if(w==3){ KillTimer(h,3); if(gBusy){ gBusy=FALSE; sched(180000); render(); } }
        else { KillTimer(h,2); if(!gWid) make_widget(); } return 0;
    case WM_COPYDATA: { const COPYDATASTRUCT *c=(void*)l;
        if(c->dwData==MAGIC&&c->cbData==sizeof(Data)&&((const Data*)c->lpData)->magic==MAGIC){
            static Data d; memcpy(&d,c->lpData,sizeof d);
            sanitize(&d);
            on_data(&d); }
        return TRUE; }
    case WM_RELOAD: { double a=gC.lat,o=gC.lon; cfg_load(&gC,FALSE);
        if(a!=gC.lat||o!=gC.lon) memset(&gD,0,sizeof gD);
        for(int i=0;i<NSRC;i++) gD.s[i].err[0]=0;
        gD.s[S_AIR].flags&=~HAVE_AQI; gD.s[S_WAQI].flags&=~HAVE_AQI; // tram co the vua doi
        gBusy=TRUE; refresh(RELOAD); render(); return 0; }
    case WM_LEAVE: DestroyWindow(h); return 0;
    case WM_OPENSET: open_settings(); return 0;
    case WM_POWERBROADCAST: if(w==PBT_APMRESUMEAUTOMATIC&&gC.have) sched(15000); return TRUE; // doi mang len lai
    case WM_DISPLAYCHANGE: { RECT r; if(gWid&&GetWindowRect(gWid,&r)&&!MonitorFromRect(&r,MONITOR_DEFAULTTONULL)){
        default_pos(); render(); } return 0; }
    case WM_DESTROY: gQuit=TRUE; if(gWid) DestroyWindow(gWid); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
int run_open(int i){ if(i>=0&&i<(int)COUNT(OFFICIAL)) open_url(OFFICIAL[i].u); return 0; } // tien trinh rieng, de widget khong phai nap shell32

int run_main(void){
    CreateMutexW(0,FALSE,L"Local\\" APPDIR);
    if(GetLastError()==ERROR_ALREADY_EXISTS){ HWND h=FindWindowW(HOSTCLS,0);
        if(h){ DWORD pid; GetWindowThreadProcessId(h,&pid); AllowSetForegroundWindow(pid); PostMessageW(h,WM_OPENSET,0,0); } return 0; }
    WNDCLASSW a; memset(&a,0,sizeof a); a.hInstance=gI; a.hCursor=LoadCursorW(0,IDC_ARROW); a.lpfnWndProc=HostProc; a.lpszClassName=HOSTCLS; RegisterClassW(&a);
    a.style=CS_DBLCLKS; a.lpfnWndProc=WidProc; a.lpszClassName=WIDCLS; RegisterClassW(&a);
    gTaskbar=RegisterWindowMessageW(L"TaskbarCreated"); cfg_load(&gC,FALSE); fonts_init(gC.font);
    gHost=CreateWindowExW(WS_EX_TOOLWINDOW,HOSTCLS,L"",WS_POPUP,0,0,0,0,0,0,gI,0); if(!gHost) return 1;
    gBusy=gC.have; make_widget();
    if(gC.have) refresh(RELOAD); else open_settings();
    MSG m; while(GetMessageW(&m,0,0,0)>0) DispatchMessageW(&m);
    return 0;
}
