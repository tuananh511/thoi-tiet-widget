// Tien trinh con: cua so doc ban tin KTTV. Tai lai khi mo, khong luu gi; dong la giai phong.
#include "../app.h"
#include "../res/res.h"
#define NEWSCAP L"Bản tin của KTTV"
#define WM_GOT  (WM_APP+10)
#define NMAX    12
static News N[NMAX]; static int nN; static char *gJ; static int gCode;

static DWORD WINAPI load(void *h){
    gCode=http_get(L"m.thoitietnguyhiem.gov.vn",L"/api/mobile_app_news/get_mobile_news",0,&gJ);
    PostMessageW((HWND)h,WM_GOT,0,0); return 0; }
static void show(HWND h,int i){ if(i<0||i>=nN) return;
    WCHAR *t=news_body(&N[i]); SetDlgItemTextW(h,ID_NTEXT,t&&t[0]?t:L"Bản tin này không có phần chữ. Hãy mở trang nchmf.gov.vn."); free(t); }
static INT_PTR CALLBACK Proc(HWND h,UINT m,WPARAM w,LPARAM l){ (void)l;
    switch(m){
    case WM_INITDIALOG: { SetWindowTextW(h,NEWSCAP); SendMessageW(h,WM_SETICON,ICON_SMALL,(LPARAM)LoadIconW(gI,MAKEINTRESOURCEW(1)));
        SetDlgItemTextW(h,ID_NTEXT,L"Đang tải…"); HANDLE t=CreateThread(0,0,load,h,0,0); if(t) CloseHandle(t);
        SetForegroundWindow(h); return TRUE; }
    case WM_GOT: nN=parse_news(gCode,gJ,N,NMAX);
        if(nN<=0){ SetDlgItemTextW(h,ID_NTEXT,gCode==0?L"Không kết nối được tới máy chủ của KTTV. Máy chủ này thường chỉ trả lời mạng ở Việt Nam."
            :nN==0?L"Hiện không có bản tin nào.":L"Máy chủ của KTTV trả lời nhưng không đọc được bản tin."); return TRUE; }
        for(int i=0;i<nN;i++){ WCHAR b[240]; SYSTEMTIME t; vn_time(N[i].at,&t);
            if(N[i].at) SP(b,L"%02d/%02d %02d:%02d   %s",t.wDay,t.wMonth,t.wHour,t.wMinute,N[i].title); else SP(b,L"%s",N[i].title);
            SendDlgItemMessageW(h,ID_NLIST,LB_ADDSTRING,0,(LPARAM)b); }
        SendDlgItemMessageW(h,ID_NLIST,LB_SETCURSEL,0,0); show(h,0); return TRUE;
    case WM_COMMAND: switch(LOWORD(w)){
        case ID_NLIST: if(HIWORD(w)==LBN_SELCHANGE) show(h,(int)SendDlgItemMessageW(h,ID_NLIST,LB_GETCURSEL,0,0)); return TRUE;
        case ID_NWEB: open_url(L"https://nchmf.gov.vn/"); return TRUE;
        case IDOK: case IDCANCEL: EndDialog(h,0); return TRUE; } break;
    }
    return FALSE;
}
int run_news(void){
    HWND o=FindWindowW(L"#32770",NEWSCAP); if(o){ SetForegroundWindow(o); return 0; }
    LoadLibraryW(L"comctl32.dll");
    return DialogBoxParamW(gI,MAKEINTRESOURCEW(102),0,Proc,0)<0;
}
