// Cau hinh trong %LOCALAPPDATA%/ThoiTietWidget/config.ini, API key ma hoa bang DPAPI.
#include "../app.h"
#include <wincrypt.h>

static WCHAR gIni[MAX_PATH],gDir[MAX_PATH];
WCHAR gExe[MAX_PATH];

HMODULE sysdll(const WCHAR *n){ return LoadLibraryExW(n,0,LOAD_LIBRARY_SEARCH_SYSTEM32); }

void ini_init(void){
    WCHAR *d=gDir; DWORD n=GetEnvironmentVariableW(L"LOCALAPPDATA",d,MAX_PATH-40);
    if(!n||n>MAX_PATH-40) GetTempPathW(MAX_PATH-40,d);
    wcscat(d,L"\\" APPDIR); CreateDirectoryW(d,0);
    SP(gIni,L"%s\\config.ini",d);
    // Co BOM UTF-16 thi WritePrivateProfileStringW moi giu duoc tieng Viet
    HANDLE f=CreateFileW(gIni,GENERIC_WRITE,0,0,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,0);
    if(f!=INVALID_HANDLE_VALUE){ DWORD w; WriteFile(f,"\xFF\xFE",2,&w,0); CloseHandle(f); }
    GetModuleFileNameW(0,gExe,MAX_PATH);
}
void ini_set(const WCHAR *k,const WCHAR *v){ WritePrivateProfileStringW(L"widget",k,v,gIni); }
void ini_seti(const WCHAR *k,int v){ WCHAR b[16]; SP(b,L"%d",v); ini_set(k,b); }
void ini_get(const WCHAR *k,WCHAR *o,int n){ GetPrivateProfileStringW(L"widget",k,L"",o,n,gIni); }
static int  ini_geti(const WCHAR *k,int d){ return (int)GetPrivateProfileIntW(L"widget",k,d,gIni); }

// API key duoc ma hoa bang DPAPI: chi tai khoan Windows nay giai ma duoc
typedef BOOL (WINAPI *PFProt)(DATA_BLOB*,LPCWSTR,DATA_BLOB*,PVOID,PVOID,DWORD,DATA_BLOB*);
static void key_name(int s,WCHAR *o){ _snwprintf(o,31,L"key_%s",SRC[s].id); o[31]=0; }
BOOL key_save(int src,const WCHAR *v){
    WCHAR k[32]; key_name(src,k);
    if(!*v){ ini_set(k,NULL); return TRUE; }
    HMODULE h=sysdll(L"crypt32.dll"); PFProt p=h?(PFProt)(void*)GetProcAddress(h,"CryptProtectData"):0;
    DATA_BLOB in={(DWORD)((wcslen(v)+1)*2),(BYTE*)v},out={0};
    if(!p||!p(&in,0,0,0,0,CRYPTPROTECT_UI_FORBIDDEN,&out)){ ini_set(k,NULL); return FALSE; } // khong bao gio ghi dang doc duoc
    WCHAR *s=malloc((out.cbData*2+1)*2);
    if(s){ for(DWORD i=0;i<out.cbData;i++) _snwprintf(s+i*2,3,L"%02x",out.pbData[i]);
        s[out.cbData*2]=0; ini_set(k,s); free(s); }
    LocalFree(out.pbData); return s!=0;
}
static BOOL key_load(const WCHAR *k,WCHAR *o,int n){ // FALSE: co key nhung khong giai ma duoc
    static WCHAR s[4096]; BYTE b[2048]; o[0]=0; ini_get(k,s,4096);
    int c=(int)wcslen(s)/2; if(!c) return TRUE;
    for(int i=0;i<c;i++){ WCHAR t[3]={s[i*2],s[i*2+1],0}; b[i]=(BYTE)wcstoul(t,0,16); }
    HMODULE h=sysdll(L"crypt32.dll");
    typedef BOOL (WINAPI *PFUn)(DATA_BLOB*,LPWSTR*,DATA_BLOB*,PVOID,PVOID,DWORD,DATA_BLOB*);
    PFUn p=h?(PFUn)(void*)GetProcAddress(h,"CryptUnprotectData"):0;
    DATA_BLOB in={(DWORD)c,b},out={0};
    if(p&&p(&in,0,0,0,0,CRYPTPROTECT_UI_FORBIDDEN,&out)){
        lstrcpynW(o,(WCHAR*)out.pbData,n); SecureZeroMemory(out.pbData,out.cbData); LocalFree(out.pbData); return TRUE; }
    return FALSE;
}
// Danh sach nguon luu bang ten ("google,yr") de them bot nguon khong lam lech cau hinh cu
static unsigned srcs_load(const WCHAR *k,unsigned def){
    WCHAR b[160],t[24]; GetPrivateProfileStringW(L"widget",k,L"?",b,160,gIni); if(b[0]==L'?') return def;
    unsigned m=0; const WCHAR *p=b;
    while(*p){ int n=(int)wcscspn(p,L","); if(n<24){ wcsncpy(t,p,n); t[n]=0;
            for(int i=0;i<NSRC;i++) if(!wcscmp(t,SRC[i].id)) m|=1u<<i; }
        p+=n; if(*p) p++; }
    return m;
}
void srcs_save(const WCHAR *k,unsigned m){
    WCHAR b[160]=L""; for(int i=0;i<NSRC;i++) if(m>>i&1){ if(b[0]) wcscat(b,L","); wcscat(b,SRC[i].id); }
    ini_set(k,b[0]?b:L"-");
}
void cfg_load(Cfg *c,BOOL keys){
    WCHAR b[64]; memset(c,0,sizeof *c);
    ini_get(L"lat",b,64); c->have=b[0]!=0; c->lat=wcstod(b,0);
    ini_get(L"lon",b,64); c->have&=b[0]!=0; c->lon=wcstod(b,0);
    ini_get(L"name",c->name,64); ini_get(L"font",c->font,LF_FACESIZE);
    c->interval=ini_geti(L"interval",30); if(c->interval<15) c->interval=15; if(c->interval>720) c->interval=720;
    c->top=ini_geti(L"top",0); c->lock=ini_geti(L"lock",0);
    ini_get(L"x",b,64); c->havexy=b[0]!=0; c->x=ini_geti(L"x",0); c->y=ini_geti(L"y",0);
    for(int i=0;i<NSRC;i++) if(SRC[i].caps&CAP_KEY){ WCHAR k[32]; key_name(i,k);
        ini_get(k,b,8); if(b[0]) c->haskey|=1u<<i;
        if(keys&&!key_load(k,c->key[i],160)) c->lost|=1u<<i; }
    // Mac dinh la hai nguon khong can key, de mo len la chay
    c->wsrc=srcs_load(L"weather",1u<<S_YR|1u<<S_OM|1u<<S_KTTV); c->asrc=srcs_load(L"aqi",1u<<S_OM);
    for(int i=0;i<NSRC;i++){ if(!(SRC[i].caps&CAP_W)) c->wsrc&=~(1u<<i); if(!(SRC[i].caps&CAP_Q)) c->asrc&=~(1u<<i); }
    c->forecast=ini_geti(L"forecast",2); c->talk=ini_geti(L"explain",1);
    ini_get(L"waqi_station",c->waqist,160); ini_get(L"airvisual_station",c->airst,240); ini_get(L"airvisual_plan",c->airplan,8);
    c->main=-1; ini_get(L"main",b,64); for(int i=0;i<NSRC;i++) if(!wcscmp(b,SRC[i].id)&&(SRC[i].caps&CAP_W)) c->main=i;
    ini_get(L"accuweather_location",c->accloc,64);
}

#define RUNKEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
BOOL autorun(int set){ // -1: doc, 0/1: ghi
    HKEY k; WCHAR v[MAX_PATH+8]; BOOL on=FALSE;
    if(RegCreateKeyExW(HKEY_CURRENT_USER,RUNKEY,0,0,0,KEY_READ|KEY_WRITE,0,&k,0)) return FALSE;
    if(set==1){ SP(v,L"\"%s\"",gExe); on=!RegSetValueExW(k,APPDIR,0,REG_SZ,(BYTE*)v,(DWORD)((wcslen(v)+1)*2)); }
    else if(set==0) RegDeleteValueW(k,APPDIR);
    else on=!RegQueryValueExW(k,APPDIR,0,0,0,0);
    RegCloseKey(k); return on;
}

void wipe(void){ // xoa moi thu ung dung da tao tren may; them cho ghi moi thi them vao day va docs/UNINSTALL.md
    autorun(0); WritePrivateProfileStringW(0,0,0,gIni); DeleteFileW(gIni); RemoveDirectoryW(gDir);
}

void open_url(const WCHAR *u){
    typedef HINSTANCE (WINAPI *PFSE)(HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,INT);
    HMODULE m=sysdll(L"shell32.dll"); PFSE f=m?(PFSE)(void*)GetProcAddress(m,"ShellExecuteW"):0; if(f) f(0,L"open",u,0,0,SW_SHOWNORMAL);
}
