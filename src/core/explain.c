// "Nhan dinh": giai thich so lieu bang loi, theo luat co dinh, chay tren may, khong goi AI.
// Chi noi nhung gi suy ra duoc tu so da tai. Nguong nang nong, ret dam theo cach goi cua nganh khi tuong Viet Nam.
#include "../app.h"

const WCHAR *DIR8[]={L"bắc",L"đông bắc",L"đông",L"đông nam",L"nam",L"tây nam",L"tây",L"tây bắc"};
const WCHAR *DIR8S[]={L"B",L"ĐB",L"Đ",L"ĐN",L"N",L"TN",L"T",L"TB"};
enum { B, DB, D_, DN, N, TN, T_, TB };
#define ON(k) (1u<<(k))

int beaufort(int k){ static const int m[]={1,5,11,19,28,38,49,61,74,88,102,117}; int i=0; while(i<12&&k>m[i]) i++; return i; }

BOOL in_vietnam(double la,double lo){ // da giac tho, du de khong ap luat mua cua Viet Nam cho Lao, Campuchia, Thai Lan
    static const float P[][2]={{23.4f,105.3f},{22.8f,106.8f},{21.6f,108.2f},{20.f,107.9f},{17.5f,107.4f},{16.3f,109.f},{12.5f,109.7f},{11.f,109.3f},{8.3f,106.9f},
        {8.3f,104.5f},{10.3f,103.7f},{10.9f,105.f},{10.9f,105.9f},{11.7f,105.8f},{12.3f,107.4f},{14.5f,107.4f},{16.2f,106.9f},{17.6f,105.5f},{19.3f,103.8f},{20.8f,104.2f},{21.f,102.9f},{22.5f,102.1f}};
    int n=COUNT(P); BOOL in=FALSE;
    for(int i=0,j=n-1;i<n;j=i++) if((P[i][0]>la)!=(P[j][0]>la)&&lo<(P[j][1]-P[i][1])*(la-P[i][0])/(P[j][0]-P[i][0])+P[i][1]) in=!in;
    return in;
}
static int sector(int dir){ return ((dir%360)*2+45)/90%8; }
enum { BAC, TRUNG, TAYNGUYEN, NAM_ };
static int region(double la,double lo){ return la>=20?BAC:la>11.3&&la<15.5&&lo<108.75?TAYNGUYEN:la>=11.4?TRUNG:NAM_; }

// Huong gio nay thuong mang theo gi, o vung nay, mua nay. Chuoi rong: khong co gi chac de noi
const WCHAR *wind_tip(double la,double lo,int mo,int dir,int kmh){
    if(kmh>=0&&kmh<4) return L"Gần như lặng gió, không khí ít lưu thông";
    if(dir<0||!in_vietnam(la,lo)) return L"";
    unsigned s=ON(sector(dir)); BOOL cold=mo>=10||mo<=3;
    switch(region(la,lo)){
    case BAC:
        if(cold){
            if(s&(ON(B)|ON(DB))) return mo==2||mo==3?L"Gió mùa Đông Bắc qua biển: lạnh ẩm, dễ mưa phùn":L"Gió mùa Đông Bắc: trời lạnh, thường khô";
            if(s&ON(TB)) return L"Không khí từ lục địa: lạnh và khô";
            if(s&(ON(D_)|ON(DN))) return mo==2||mo==3?L"Gió biển ấm ẩm: dễ nồm và sương mù":L"Gió từ biển: ấm, ẩm hơn, dễ có sương mù";
            if(s&(ON(N)|ON(TN))) return L"Trời ấm lên, hay gặp trước khi không khí lạnh về";
            return L"Gió từ đất liền: khô"; }
        if(s&(ON(D_)|ON(DN)|ON(N))) return L"Gió từ biển: mát, ẩm, dễ có mưa rào";
        if(s&(ON(T_)|ON(TN))) return L"Gió tây khô nóng: trời oi bức";
        return L"Gió bắc giữa mùa nóng: dễ có mưa dông";
    case TRUNG:
        if(mo>=9||mo==1){ if(s&(ON(B)|ON(DB)|ON(D_))) return L"Gió từ biển gặp Trường Sơn: dễ mưa nhiều"; }
        else if(mo>=4){ if(s&(ON(T_)|ON(TN))) return L"Gió Lào: khô và nóng"; }
        if(s&(ON(D_)|ON(DN)|ON(DB))) return L"Gió từ biển: dịu và ẩm hơn";
        return L"";
    case TAYNGUYEN:
        if(mo>=5&&mo<=10){ if(s&(ON(N)|ON(TN)|ON(T_))) return L"Gió mùa Tây Nam: ẩm, hay mưa về chiều"; }
        else if(s&(ON(B)|ON(DB)|ON(D_))) return L"Gió mùa Đông Bắc: khô, nắng, sáng sớm lạnh";
        return L"";
    default:
        if(mo>=5&&mo<=10){ if(s&(ON(N)|ON(TN)|ON(T_))) return L"Gió mùa Tây Nam: nhiều hơi ẩm, hay mưa chiều"; }
        else { if(s&(ON(B)|ON(DB))) return L"Gió mùa Đông Bắc: khô, nắng, sáng mát";
            if(s&(ON(D_)|ON(DN))) return L"Gió chướng từ biển, đặc trưng mùa khô"; }
        return L"";
    }
}

// ───────── ghep cau ─────────
typedef struct { int h; WCHAR s[150]; } Ev;                 // viec sap xay ra, ke theo thu tu thoi gian
static void add(WCHAR *o,int n,const WCHAR *f,...){         // them mot cau; xuong dong thi khong chen dau cach
    size_t k=wcslen(o); va_list a; va_start(a,f); if(k&&(int)k<n-1&&o[k-1]!=L'\n'){ o[k++]=L' '; o[k]=0; }
    _vsnwprintf(o+k,n-k-1,f,a); o[n-1]=0; va_end(a); }
static void br(WCHAR *o,int n){ size_t k=wcslen(o); if(k&&o[k-1]!=L'\n'&&(int)k<n-1){ o[k]=L'\n'; o[k+1]=0; } }
static void ev(Ev *e,int *c,int h,const WCHAR *f,...){ if(*c>=4) return;
    va_list a; va_start(a,f); e[*c].h=h; _vsnwprintf(e[*c].s,149,f,a); e[*c].s[149]=0; (*c)++; va_end(a); }
static const WCHAR *when(const Facts *f,int ahead,WCHAR *b){ // "4 giờ sáng mai", "9 giờ tối nay"
    int h=f->hour+ahead,day=h/24; h%=24; const WCHAR *p=h<11?L"sáng":h<13?L"trưa":h<18?L"chiều":L"tối"; int s=h==0?12:h>12?h-12:h;
    if(h==0) p=L"đêm";
    _snwprintf(b,31,L"%d giờ %s %s",s,p,h==0?L"nay":day==0?L"nay":L"mai"); b[31]=0; return b; }
static const WCHAR *dayname(const Src *s,int i,WCHAR *b){ static const WCHAR *w[]={L"Chủ nhật",L"thứ Hai",L"thứ Ba",L"thứ Tư",L"thứ Năm",L"thứ Sáu",L"thứ Bảy"};
    if(i<2){ wcscpy(b,i?L"ngày mai":L"hôm nay"); return b; }
    return w[s->day[i].dow]; }
static const Hour *hr(const Facts *f,int ahead){ if(!f->hours) return 0;
    long long k=f->now+ahead-f->hours->hr0; return k>=0&&k<NHR&&f->hours->hr[k].temp!=NODATA?&f->hours->hr[k]:0; }
static BOOL wet(int k){ return k==K_RAIN||k==K_STORM; }

void explain(const Facts *f,WCHAR *o,int n){
    WCHAR t[32],u[32]; BOOL vn=in_vietnam(f->lat,f->lon),cold=f->month>=10||f->month<=4,north=vn&&f->lat>=17; const Src *y=f->days;
    BOOL coat=FALSE,umb=FALSE,mask=FALSE,sun=FALSE,slow=FALSE; const Cur *c=&f->c; o[0]=0;
    Ev e[4]; int ne=0;

    // 1. Gio sap doi huong, dau hieu ro nhat cua khong khi lanh
    int turn=-1,to=-1; BOOL nowN=c->dir>=0&&(sector(c->dir)==B||sector(c->dir)==DB||sector(c->dir)==TB);
    if(north&&cold&&!nowN&&c->dir>=0) for(int i=1;i<24&&turn<0;i++){ int k=0; // phai giu huong bac it nhat 3 gio
        for(int q=0;q<3;q++){ const Hour *h=hr(f,i+q); if(h&&h->dir>=0&&(h->dir<=3||h->dir>=15)&&h->wind>=4) k++; }
        if(k==3){ turn=i; to=sector((int)(hr(f,i+1)->dir*22.5f+.5f)); } }
    // 2. Xu the nhiet do vai ngay toi
    int d0=y&&y->ndays?(y->day[0].hi!=NODATA?0:1):-1,dm=-1,dx=-1;
    if(d0>=0&&d0<y->ndays) for(int i=d0+1;i<y->ndays&&i<=d0+4;i++){ if(y->day[i].hi==NODATA) continue;
        if(dm<0||y->day[i].hi<y->day[dm].hi) dm=i;
        if(dx<0||y->day[i].hi>y->day[dx].hi) dx=i; }
    int drop=dm>0?y->day[d0].hi-y->day[dm].hi:0,rise=dx>0?y->day[dx].hi-y->day[d0].hi:0;
    if(turn>0) ev(e,&ne,turn,L"Khoảng %s gió đổi sang hướng %s%s.",when(f,turn,t),DIR8[to],drop>=3?L", hợp với một đợt không khí lạnh đang về":L"");
    // 4. Mua
    int r=-1; if(f->hours) for(int i=1;i<=18&&r<0;i++){ const Hour *h=hr(f,i); if(h&&(h->rain>=55||(h->rain<0&&wet(h->kind)))) r=i; }
    if(wet(c->kind)&&c->at<0){ int stop=-1; for(int i=1;i<=12&&stop<0;i++){ const Hour *h=hr(f,i),*g=hr(f,i+1); if(h&&g&&!wet(h->kind)&&!wet(g->kind)&&h->rain<45) stop=i; }
        if(stop>0) ev(e,&ne,0,L"Đang mưa, có thể ngớt khoảng %s.",when(f,stop,t)); else ev(e,&ne,0,L"Đang mưa và còn kéo dài."); umb=TRUE; }
    else if(r>0){ const Hour *h=hr(f,r); if(h->rain>=0) ev(e,&ne,r,L"Dễ mưa%s từ khoảng %s (%d%%).",h->kind==K_STORM?L" dông":L"",when(f,r,t),h->rain); else ev(e,&ne,r,L"Có thể mưa%s từ khoảng %s.",h->kind==K_STORM?L" dông":L"",when(f,r,t)); umb=TRUE; }
    else if(y){ int i=1; while(i<y->ndays&&i<5&&!(y->day[i].rain>=60||(y->day[i].rain<0&&wet(y->day[i].kind)))) i++;
        if(i<y->ndays&&i<5) ev(e,&ne,99,L"Chưa thấy mưa trong hôm nay, %s mới có khả năng.",dayname(y,i,t)); else if(f->hours) ev(e,&ne,99,L"Vài ngày tới ít khả năng mưa."); }
    // 5. Suong mu, nom
    int fog=c->kind==K_FOG&&c->at<0?0:-1; for(int i=1;i<=14&&fog<0;i++){ const Hour *h=hr(f,i); if(h&&h->kind==K_FOG) fog=i; }
    if(fog==0){ ev(e,&ne,0,L"Đang có sương mù."); slow=TRUE; }
    else if(fog>0){ ev(e,&ne,fog,L"Khoảng %s dễ có sương mù%s.",when(f,fog,t),hr(f,fog)->wind<12?L" vì gió yếu và không khí ẩm":L""); slow=TRUE; }
    for(int i=1;i<ne;i++) for(int k=i;k>0&&e[k].h<e[k-1].h;k--){ Ev q=e[k]; e[k]=e[k-1]; e[k-1]=q; }
    for(int i=0;i<ne;i++) add(o,n,L"%s",e[i].s);
    br(o,n);
    if(drop>=4) add(o,n,L"Nhiệt độ cao nhất giảm từ %d° %s xuống %d° vào %s.",y->day[d0].hi,dayname(y,d0,t),y->day[dm].hi,dayname(y,dm,u));
    else if(rise>=4) add(o,n,L"Trời ấm dần, cao nhất từ %d° %s lên %d° vào %s.",y->day[d0].hi,dayname(y,d0,t),y->day[dx].hi,dayname(y,dx,u));
    // 3. Ret dam, nang nong
    int bad=-1,hot=-1; if(y) for(int i=0;i<y->ndays&&i<5;i++) if(y->day[i].hi!=NODATA){
        if(bad<0&&y->day[i].hi+y->day[i].lo<=30) bad=i;
        if(hot<0&&y->day[i].hi>=35) hot=i; }
    if(vn&&bad>=0){ const Day *d=&y->day[bad]; add(o,n,L"%s có thể %s, thấp nhất %d°.",_wcsicmp(dayname(y,bad,t),L"hôm nay")?bad==1?L"Ngày mai":dayname(y,bad,t):L"Hôm nay",d->hi+d->lo<=26?L"rét hại":L"rét đậm",d->lo); coat=TRUE; }
    if(vn&&hot>=0){ int h=y->day[hot].hi; add(o,n,L"%s nắng nóng%s, cao nhất %d°.",hot==0?L"Hôm nay":hot==1?L"Ngày mai":dayname(y,hot,t),h>=39?L" đặc biệt gay gắt":h>=37?L" gay gắt":L"",h); sun=TRUE; }
    if(f->mai&&f->mai[0]){ WCHAR k[80]; lstrcpynW(k,f->mai,80); CharLowerBuffW(k,1); add(o,n,L"KTTV báo ngày mai %s.",k); }
    br(o,n);
    if(vn&&f->lat>=18&&f->month>=2&&f->month<=4&&c->hum>=90&&c->temp>=18&&c->temp<=26) add(o,n,L"Độ ẩm %d%% dễ gây nồm, nên đóng kín cửa.",c->hum);
    // 6. Khong khi
    if(f->aqi>100){ mask=TRUE;
        if(c->wind>=0&&c->wind<8&&!wet(c->kind)) add(o,n,L"Không khí kém (AQI %d): gió yếu nên bụi khó tan.",f->aqi); else add(o,n,L"Không khí kém (AQI %d).",f->aqi);
        if(turn>0||r>0) add(o,n,L"%s có thể giúp bớt bụi.",r>0?L"Mưa":L"Gió đổi hướng"); }
    // 7. Gio manh, nong am
    if(c->wind>=39) add(o,n,L"Gió mạnh cấp %d, cẩn thận cây và biển hiệu.",beaufort(c->wind));
    if(c->feels!=NODATA&&c->feels-c->temp>=4&&c->feels>=36) add(o,n,L"Độ ẩm cao làm %d° mà cảm giác như %d°.",c->temp,c->feels);
    if(c->uv>=8){ add(o,n,L"Tia UV rất mạnh (%d).",c->uv); sun=TRUE; }
    if(c->temp<=16||(drop>=5&&y->day[dm].lo<=17)) coat=TRUE;
    // 8. Do tin cay
    if(f->hi!=NODATA&&f->hi-f->lo>=4) add(o,n,L"Các nguồn đang lệch nhau (%d° đến %d°), nên xem như tham khảo.",f->lo,f->hi);
    br(o,n);
    // 9. Loi khuyen
    const WCHAR *g[5]; int k=0;
    if(umb) g[k++]=L"mang áo mưa";
    if(coat) g[k++]=L"chuẩn bị áo ấm";
    if(mask) g[k++]=L"đeo khẩu trang lọc bụi mịn";
    if(sun) g[k++]=L"tránh nắng từ 11 đến 15 giờ";
    if(slow) g[k++]=L"đi xe chậm khi có sương";
    if(k){ WCHAR z[200]=L""; for(int i=0;i<k&&i<3;i++){ if(i) wcscat(z,i==k-1||i==2?L" và ":L", "); wcscat(z,g[i]); } add(o,n,L"Nên %s.",z); }
    size_t q=wcslen(o); if(q&&o[q-1]==L'\n') o[q-1]=0;
}
