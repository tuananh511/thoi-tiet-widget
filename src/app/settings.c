// Hop thoai cai dat, chay trong tien trinh rieng.
#include "../app.h"
#include <commctrl.h>
#include "../res/res.h"

typedef struct { double lat,lon; WCHAR label[200],name[64]; } Hit;
static Hit gHit[6]; static int gNh; static double gLat,gLon; static BOOL gSel,gReady;
static void hit(double la,double lo,const WCHAR *label,const WCHAR *name){
    if(gNh>=6||fabs(la)>90||fabs(lo)>180) return;
    Hit *h=&gHit[gNh++]; h->lat=la; h->lon=lo; lstrcpynW(h->label,label,200); lstrcpynW(h->name,name,64);
}
static void search(HWND h){
    static WCHAR q[300],enc[900],p[1500],k[160],ek[400],lb[200],nm[64]; double la,lo; char *j=0;
    GetDlgItemTextW(h,ID_QUERY,q,300); if(!q[0]) return;
    gNh=0; SendDlgItemMessageW(h,ID_LIST,LB_RESETCONTENT,0,0);
    if(parse_coord(q,&la,&lo)){ SP(lb,L"Toạ độ %.5f, %.5f",la,lo); hit(la,lo,lb,L""); }
    else {
        HCURSOR oc=SetCursor(LoadCursorW(0,IDC_WAIT)); urlenc(q,enc,900); int code=0;
        GetDlgItemTextW(h,ID_K+S_GOOGLE,k,160);
        if(k[0]){ urlenc(k,ek,400); SP(p,L"/maps/api/geocode/json?address=%s&language=vi&key=%s",enc,ek);
            code=http_get(L"maps.googleapis.com",p,0,&j);
            const char *a=code==200?jfind(j,"results"):0;
            for(int i=0;a&&i<6;i++){ char ix[4]; sprintf(ix,"%d",i); const char *o=jfind(a,ix); if(!o) break;
                jstr(o,"formatted_address",lb,200); lstrcpynW(nm,lb,64); WCHAR *c=wcschr(nm,L','); if(c) *c=0;
                hit(jnum(o,"geometry.location.lat",999),jnum(o,"geometry.location.lng",999),lb,nm); }
            free(j); j=0; }
        if(!gNh){ // khong co key Google / chua bat Geocoding API: tra ten dia danh mien phi
            SP(p,L"/v1/search?name=%s&count=6&language=vi",enc); code=http_get(L"geocoding-api.open-meteo.com",p,0,&j);
            const char *a=code==200?jfind(j,"results"):0;
            for(int i=0;a&&i<6;i++){ char ix[4]; WCHAR s[64],c[64]; sprintf(ix,"%d",i); const char *o=jfind(a,ix); if(!o) break;
                jstr(o,"name",nm,64); jstr(o,"admin1",s,64); jstr(o,"country",c,64);
                SP(lb,s[0]&&wcscmp(s,nm)?L"%s, %s, %s":L"%s%.0s, %s",nm,s,c);
                hit(jnum(o,"latitude",999),jnum(o,"longitude",999),lb,nm); }
            free(j); }
        SetCursor(oc);
        if(!gNh){ MessageBoxW(h,code?L"Không tìm thấy địa điểm này. Thử tên khác, hoặc dán toạ độ / link Google Maps.":L"Không kết nối được mạng để tìm địa điểm.",SETCAP,MB_ICONINFORMATION); return; }
    }
    for(int i=0;i<gNh;i++) SendDlgItemMessageW(h,ID_LIST,LB_ADDSTRING,0,(LPARAM)gHit[i].label);
    SendDlgItemMessageW(h,ID_LIST,LB_SETCURSEL,0,0); SendMessageW(h,WM_COMMAND,MAKEWPARAM(ID_LIST,LBN_SELCHANGE),0);
}
static void trim(WCHAR *s){ WCHAR *a=s; while(*a==L' '||*a==L'\t') a++;
    size_t n=wcslen(a); while(n&&(a[n-1]==L' '||a[n-1]==L'\t'||a[n-1]==L'\r'||a[n-1]==L'\n')) n--;
    memmove(s,a,n*2); s[n]=0; }
// ───────── chon tram AQI ─────────
static Station gSt[200]; static int gStn,gStSrc; static WCHAR gPick[2][240]; // gPick: [0] AirVisual, [1] AQICN; rong la tu dong
static WCHAR gAirCity[3][64];
static void st_list(HWND h){
    SendDlgItemMessageW(h,ID_LIST,LB_RESETCONTENT,0,0);
    SendDlgItemMessageW(h,ID_LIST,LB_ADDSTRING,0,(LPARAM)(gStSrc==S_WAQI?L"Tự động: trạm gần nhất đang có số liệu":L"Tự động"));
    for(int i=0;i<gStn;i++){ WCHAR b[160],a[24]; const Station *s=&gSt[i];
        if(gStSrc!=S_WAQI) lstrcpynW(b,s->name,160);
        else { if(s->aqi<0) wcscpy(a,L"không có số liệu"); else if(s->age>6) SP(a,L"AQI %d, cũ",s->aqi); else SP(a,L"AQI %d",s->aqi);
            SP(b,L"%s  (%s, cách %.0f km)",s->name,a,s->km); }
        SendDlgItemMessageW(h,ID_LIST,LB_ADDSTRING,0,(LPARAM)b); }
    SendDlgItemMessageW(h,ID_LIST,LB_SETCURSEL,0,0);
}
static void st_load(HWND h,const WCHAR *word){ // word rong: cac tram quanh vi tri dang chon
    WCHAR k[160],ek[400],p[1400],e[3][200]; char *j=0; int code; const WCHAR *msg=L""; gStn=0;
    GetDlgItemTextW(GetParent(h),ID_K+gStSrc,k,160); trim(k); urlenc(k,ek,400); HCURSOR oc=SetCursor(LoadCursorW(0,IDC_WAIT));
    if(gStSrc==S_WAQI){
        if(word[0]){ urlenc(word,p,900); WCHAR q[1400]; SP(q,L"/search/?token=%s&keyword=%s",ek,p); code=http_get(L"api.waqi.info",q,0,&j); }
        else { SP(p,L"/v2/map/bounds?latlng=%.4f,%.4f,%.4f,%.4f&networks=all&token=%s",gLat-.6,gLon-.6,gLat+.6,gLon+.6,ek); code=http_get(L"api.waqi.info",p,0,&j); }
        gStn=parse_stations(code,j,gLat,gLon,utc_hour(),gSt,COUNT(gSt)); free(j);
        msg=gStn<0?(code?L"AQICN từ chối yêu cầu. Kiểm tra lại API key.":L"Không kết nối được mạng."):gStn?L"Các trạm của AQICN, gần nhất ở trên. Gõ tên để tìm nơi khác.":L"AQICN không có trạm nào. Thử tên khác.";
    } else {
        SP(p,L"/v2/nearest_city?lat=%.5f&lon=%.5f&key=%s",gLat,gLon,ek); code=http_get(L"api.airvisual.com",p,0,&j);
        BOOL ok=code==200&&jis(j,"status","\"success\"");
        if(ok){ jstr(j,"data.city",gAirCity[0],64); jstr(j,"data.state",gAirCity[1],64); jstr(j,"data.country",gAirCity[2],64); } free(j); j=0;
        if(!ok) msg=code?L"IQAir từ chối yêu cầu, hoặc không phủ nơi này. Kiểm tra lại API key.":L"Không kết nối được mạng.";
        else { for(int i=0;i<3;i++) urlenc(gAirCity[i],e[i],200);
            SP(p,L"/v2/stations?city=%s&state=%s&country=%s&key=%s",e[0],e[1],e[2],ek); code=http_get(L"api.airvisual.com",p,0,&j);
            if(code==200&&jis(j,"status","\"success\"")){
                for(const char *o=jfirst(jfind(j,"data"));o&&gStn<(int)COUNT(gSt);o=jnext(o)){ jstr(o,"station",gSt[gStn].name,80); if(gSt[gStn].name[0]) gStn++; }
                msg=L"Các trạm của IQAir trong thành phố này."; }
            else msg=code?L"Key của bạn chỉ được xem số chung của cả thành phố. IQAir chỉ cho xem từng trạm ở gói cao hơn. Có thể thử tìm trạm bên AQICN.":L"Không kết nối được mạng.";
            free(j); } }
    if(gStn<0) gStn=0;
    SetCursor(oc); SetDlgItemTextW(h,ID_POS,msg); st_list(h);
}
static INT_PTR CALLBACK StProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_INITDIALOG){ WCHAR b[64]; gStSrc=(int)l; SP(b,L"Chọn trạm %s",SRC[gStSrc].name); SetWindowTextW(h,b);
        BOOL q=gStSrc==S_WAQI; ShowWindow(GetDlgItem(h,ID_QUERY),q?SW_SHOW:SW_HIDE); ShowWindow(GetDlgItem(h,ID_FIND),q?SW_SHOW:SW_HIDE);
        SendDlgItemMessageW(h,ID_QUERY,EM_SETCUEBANNER,1,(LPARAM)L"Tên trạm hoặc thành phố, ví dụ hai phong"); st_load(h,L""); return TRUE; }
    if(m!=WM_COMMAND) return FALSE;
    WCHAR q[200];
    switch(LOWORD(w)){
    case ID_LIST: if(HIWORD(w)!=LBN_DBLCLK) return TRUE; // fallthrough
    case IDOK: if(GetFocus()!=GetDlgItem(h,ID_QUERY)||LOWORD(w)==ID_LIST){
            int i=(int)SendDlgItemMessageW(h,ID_LIST,LB_GETCURSEL,0,0)-1; WCHAR *o=gPick[gStSrc==S_WAQI];
            if(i<0) o[0]=0;
            else if(gStSrc==S_WAQI) _snwprintf(o,159,L"%s~%.5f~%.5f~%s",gSt[i].uid,gSt[i].lat,gSt[i].lon,gSt[i].name);
            else _snwprintf(o,239,L"%s~%s~%s~%s",gSt[i].name,gAirCity[0],gAirCity[1],gAirCity[2]);
            EndDialog(h,1); return TRUE; }
        __attribute__((fallthrough));                       // Enter trong o tim kiem
    case ID_FIND: GetDlgItemTextW(h,ID_QUERY,q,200); trim(q); st_load(h,q); return TRUE;
    case IDCANCEL: EndDialog(h,0); return TRUE; }
    return FALSE;
}
static void st_buttons(HWND h){ // nut mang ten tram dang chon
    for(int i=0;i<2;i++) SetDlgItemTextW(h,ID_S+(i?S_WAQI:S_AIR),gPick[i][0]?L"Đổi trạm":L"Trạm…"); }

static void show_pos(HWND h){ WCHAR b[96]; if(gSel) SP(b,L"Đang chọn: %.5f, %.5f",gLat,gLon); else wcscpy(b,L"Chưa chọn vị trí"); SetDlgItemTextW(h,ID_POS,b); }
static const int IV[]={15,30,60,120};
static INT_PTR CALLBACK SetProc(HWND h,UINT m,WPARAM w,LPARAM l){
    switch(m){
    case WM_INITDIALOG: { static Cfg c; cfg_load(&c,TRUE); SetWindowTextW(h,SETCAP);
        SendMessageW(h,WM_SETICON,ICON_SMALL,(LPARAM)LoadIconW(gI,MAKEINTRESOURCEW(1)));
        SetDlgItemTextW(h,ID_NAME,c.name); SendDlgItemMessageW(h,ID_NAME,EM_LIMITTEXT,60,0);
        SendDlgItemMessageW(h,ID_MAIN,CB_ADDSTRING,0,(LPARAM)L"Tự động (theo thứ tự trên)"); int sel=0;
        for(int i=0;i<NSRC;i++){
            CheckDlgButton(h,ID_W+i,c.wsrc>>i&1); CheckDlgButton(h,ID_Q+i,c.asrc>>i&1);
            SendDlgItemMessageW(h,ID_K+i,EM_LIMITTEXT,150,0); SetDlgItemTextW(h,ID_K+i,c.key[i]);
            if(SRC[i].hint) SendDlgItemMessageW(h,ID_K+i,EM_SETCUEBANNER,1,(LPARAM)SRC[i].hint);
            if(SRC[i].caps&CAP_W){ int n=(int)SendDlgItemMessageW(h,ID_MAIN,CB_ADDSTRING,0,(LPARAM)SRC[i].name); // S_* cua dong n la n-1
                if(c.main==i) sel=n; } }
        SendDlgItemMessageW(h,ID_MAIN,CB_SETCURSEL,sel,0); gReady=TRUE;
        SendDlgItemMessageW(h,ID_QUERY,EM_SETCUEBANNER,1,(LPARAM)L"Tên nơi, toạ độ, hoặc link Google Maps");
        SendDlgItemMessageW(h,ID_NAME,EM_SETCUEBANNER,1,(LPARAM)L"Để trống = dùng tên của AirVisual");
        gLat=c.lat; gLon=c.lon; gSel=c.have; show_pos(h); wcscpy(gPick[0],c.airst); wcscpy(gPick[1],c.waqist); st_buttons(h); int s=1;
        for(int i=0;i<4;i++){ WCHAR b[32]; SP(b,IV[i]<60?L"%d phút":L"%d giờ",IV[i]<60?IV[i]:IV[i]/60);
            SendDlgItemMessageW(h,ID_IV,CB_ADDSTRING,0,(LPARAM)b); if(IV[i]==c.interval) s=i; }
        SendDlgItemMessageW(h,ID_IV,CB_SETCURSEL,s,0); SetForegroundWindow(h); return TRUE; }
    case WM_COMMAND:
        for(int i=0;i<NSRC;i++){
            if(LOWORD(w)==ID_G+i&&SRC[i].keyurl){ open_url(SRC[i].keyurl); return TRUE; }
            if(LOWORD(w)==ID_S+i&&(i==S_AIR||i==S_WAQI)){
                if(!gSel||!GetWindowTextLengthW(GetDlgItem(h,ID_K+i))){ MessageBoxW(h,!gSel?L"Hãy tìm và chọn một vị trí trước.":L"Hãy nhập API key của nguồn này trước.",SETCAP,MB_ICONINFORMATION); return TRUE; }
                if(DialogBoxParamW(gI,MAKEINTRESOURCEW(101),h,StProc,i)==1){ CheckDlgButton(h,ID_Q+i,1); st_buttons(h); } return TRUE; }
            // Vua dan key vao thi tu chon nguon do, xoa key thi bo chon
            if(LOWORD(w)==ID_K+i&&HIWORD(w)==EN_CHANGE&&gReady){ static BOOL was[NSRC]; BOOL now=GetWindowTextLengthW((HWND)l)>0;
                if(!was[i]&&now&&!IsDlgButtonChecked(h,ID_W+i)&&!IsDlgButtonChecked(h,ID_Q+i)) CheckDlgButton(h,(SRC[i].caps&CAP_Q?ID_Q:ID_W)+i,1);
                if(!now){ if(SRC[i].caps&CAP_W) CheckDlgButton(h,ID_W+i,0); if(SRC[i].caps&CAP_Q) CheckDlgButton(h,ID_Q+i,0); }
                was[i]=now; return TRUE; } }
        switch(LOWORD(w)){
        case ID_FIND: search(h); return TRUE;
        case ID_LIST: if(HIWORD(w)==LBN_SELCHANGE){ int i=(int)SendDlgItemMessageW(h,ID_LIST,LB_GETCURSEL,0,0);
            if(i>=0&&i<gNh){ gLat=gHit[i].lat; gLon=gHit[i].lon; gSel=TRUE; gPick[0][0]=gPick[1][0]=0; st_buttons(h); SetDlgItemTextW(h,ID_NAME,gHit[i].name); show_pos(h); } } return TRUE;
        case IDOK: { if(GetFocus()==GetDlgItem(h,ID_QUERY)){ search(h); return TRUE; } // Enter trong o tim kiem
            static WCHAR k[NSRC][160]; WCHAR n[64],b[160]; unsigned w=0,q=0;
            GetDlgItemTextW(h,ID_NAME,n,64); trim(n);
            if(!gSel){ MessageBoxW(h,L"Hãy tìm và chọn một vị trí trước.",SETCAP,MB_ICONINFORMATION); return TRUE; }
            for(int i=0;i<NSRC;i++){ k[i][0]=0; if(SRC[i].caps&CAP_KEY){ GetDlgItemTextW(h,ID_K+i,k[i],160); trim(k[i]); }
                if((SRC[i].caps&CAP_W)&&IsDlgButtonChecked(h,ID_W+i)) w|=1u<<i;
                if((SRC[i].caps&CAP_Q)&&IsDlgButtonChecked(h,ID_Q+i)) q|=1u<<i;
                if(((w|q)>>i&1)&&(SRC[i].caps&CAP_KEY)&&!k[i][0]){ SP(b,L"%s cần API key. Nhập key, hoặc bỏ chọn nguồn này.",SRC[i].name);
                    MessageBoxW(h,b,SETCAP,MB_ICONINFORMATION); SetFocus(GetDlgItem(h,ID_K+i)); return TRUE; } }
            if(!(w|q)){ MessageBoxW(h,L"Hãy chọn ít nhất một nguồn.",SETCAP,MB_ICONINFORMATION); return TRUE; }
            int mi=(int)SendDlgItemMessageW(h,ID_MAIN,CB_GETCURSEL,0,0);
            SP(b,L"%.6f",gLat); ini_set(L"lat",b); SP(b,L"%.6f",gLon); ini_set(L"lon",b);
            ini_set(L"name",n); srcs_save(L"weather",w); srcs_save(L"aqi",q); ini_set(L"main",mi>0?SRC[mi-1].id:L"auto");
            ini_set(L"airvisual_station",gPick[0][0]?gPick[0]:0); ini_set(L"waqi_station",gPick[1][0]?gPick[1]:0); ini_set(L"airvisual_plan",0); // key co the da doi goi
            BOOL ok=TRUE; for(int i=0;i<NSRC;i++) if(SRC[i].caps&CAP_KEY) ok&=key_save(i,k[i]);
            SecureZeroMemory(k,sizeof k);
            if(!ok){ MessageBoxW(h,L"Windows không mã hoá được API key nên key chưa được lưu.",SETCAP,MB_ICONERROR); return TRUE; }
            int i=(int)SendDlgItemMessageW(h,ID_IV,CB_GETCURSEL,0,0); ini_seti(L"interval",IV[i<0||i>3?1:i]);
            HWND t=FindWindowW(HOSTCLS,0); if(t) PostMessageW(t,WM_RELOAD,0,0);
            EndDialog(h,1); return TRUE; }
        case ID_WIPE: if(MessageBoxW(h,L"Xoá API key, vị trí, mọi cài đặt và mục khởi động cùng Windows, rồi thoát widget?",
                SETCAP,MB_YESNO|MB_ICONWARNING|MB_DEFBUTTON2)==IDYES){
            HWND t=FindWindowW(HOSTCLS,0); DWORD_PTR r; if(t) SendMessageTimeoutW(t,WM_LEAVE,0,0,SMTO_ABORTIFHUNG,3000,&r);
            wipe(); EndDialog(h,2);
            MessageBoxW(0,L"Đã xoá. Giờ bạn có thể xoá file ThoiTiet.exe.",SETCAP,MB_ICONINFORMATION); } return TRUE;
        case IDCANCEL: EndDialog(h,0); return TRUE; } break;
    }
    return FALSE;
}

int run_settings(void){
    LoadLibraryW(L"comctl32.dll");  // manifest chon ban 6 trong WinSxS
    return DialogBoxParamW(gI,MAKEINTRESOURCEW(100),0,SetProc,0)<0;
}
