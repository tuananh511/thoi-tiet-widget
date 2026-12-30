// Noi DUY NHAT mo ket noi mang. winhttp chi duoc nap trong tien trinh con va hop thoai cai dat.
#include "../app.h"
#include <winhttp.h>

#define WH(r,n,a) typedef r (WINAPI *PF_##n) a; static PF_##n p##n
WH(HINTERNET,WinHttpOpen,(LPCWSTR,DWORD,LPCWSTR,LPCWSTR,DWORD));
WH(HINTERNET,WinHttpConnect,(HINTERNET,LPCWSTR,INTERNET_PORT,DWORD));
WH(HINTERNET,WinHttpOpenRequest,(HINTERNET,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR*,DWORD));
WH(BOOL,WinHttpSetTimeouts,(HINTERNET,int,int,int,int));
WH(BOOL,WinHttpSendRequest,(HINTERNET,LPCWSTR,DWORD,LPVOID,DWORD,DWORD,DWORD_PTR));
WH(BOOL,WinHttpReceiveResponse,(HINTERNET,LPVOID));
WH(BOOL,WinHttpQueryHeaders,(HINTERNET,DWORD,LPCWSTR,LPVOID,LPDWORD,LPDWORD));
WH(BOOL,WinHttpReadData,(HINTERNET,LPVOID,DWORD,LPDWORD));
WH(BOOL,WinHttpSetOption,(HINTERNET,DWORD,LPVOID,DWORD));
WH(BOOL,WinHttpCloseHandle,(HINTERNET));
static HINTERNET gSes;
BOOL http_init(void){
    if(gSes) return TRUE;
    HMODULE h=sysdll(L"winhttp.dll"); if(!h) return FALSE;
#define L_(n) if(!(p##n=(PF_##n)(void*)GetProcAddress(h,#n))) return FALSE
    L_(WinHttpOpen);L_(WinHttpConnect);L_(WinHttpOpenRequest);L_(WinHttpSetTimeouts);L_(WinHttpSendRequest);
    L_(WinHttpReceiveResponse);L_(WinHttpQueryHeaders);L_(WinHttpReadData);L_(WinHttpSetOption);L_(WinHttpCloseHandle);
    gSes=pWinHttpOpen(L"ThoiTietWidget/" TEXT(APP_VERSION) L" " TEXT(APP_CONTACT),WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,0,0,0);
    if(!gSes) gSes=pWinHttpOpen(L"ThoiTietWidget/" TEXT(APP_VERSION) L" " TEXT(APP_CONTACT),WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,0,0,0);
    if(gSes) pWinHttpSetTimeouts(gSes,5000,5000,8000,8000);
    return gSes!=0;
}
// Tra ve ma HTTP (0 = khong ket noi duoc); *out cap phat bang malloc
int http_get(const WCHAR *host,const WCHAR *path,const WCHAR *hdr,char **out){
    *out=0; if(!http_init()) return 0;
    int code=0; HINTERNET c,r=0; char *buf=0; DWORD len=0;
#ifdef SIM
    WCHAR tp[1024]; SP(tp,L"/%s%s",host,path);
    c=pWinHttpConnect(gSes,L"127.0.0.1",8099,0);
    if(c) r=pWinHttpOpenRequest(c,L"GET",tp,0,0,0,0);
#else
    c=pWinHttpConnect(gSes,host,INTERNET_DEFAULT_HTTPS_PORT,0);
    if(c) r=pWinHttpOpenRequest(c,L"GET",path,0,0,0,WINHTTP_FLAG_SECURE);
#endif
    // Khong theo chuyen huong: key khong bao gio di toi may chu khac
    DWORD off=WINHTTP_DISABLE_REDIRECTS; if(r) pWinHttpSetOption(r,WINHTTP_OPTION_DISABLE_FEATURE,&off,sizeof off);
    if(r&&pWinHttpSendRequest(r,hdr,hdr?(DWORD)-1:0,0,0,0,0)&&pWinHttpReceiveResponse(r,0)){
        DWORD st=0,sz=4,got;
        pWinHttpQueryHeaders(r,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&st,&sz,0);
        BOOL ok=TRUE;
        for(;;){ char *n=realloc(buf,len+16385); if(!n){ ok=FALSE; break; }
            buf=n; if(!pWinHttpReadData(r,buf+len,16384,&got)){ ok=FALSE; break; }
            if(!got) break;
            len+=got; if(len>1u<<20){ ok=FALSE; break; } }
        if(ok&&buf){ buf[len]=0; code=(int)st; *out=buf; buf=0; }
    }
    free(buf);
    if(r) pWinHttpCloseHandle(r);
    if(c) pWinHttpCloseHandle(c);
    return code;
}
