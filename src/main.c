// Mot file .exe, bon che do:
//   ThoiTiet.exe             tien trinh chinh: ve widget roi ngu, khong nap thu vien mang
//   ThoiTiet.exe --fetch     tien trinh con: tai du lieu, gui ve qua WM_COPYDATA roi thoat
//   ThoiTiet.exe --news      cua so doc ban tin KTTV
//   ThoiTiet.exe --settings  hop thoai cai dat, dong la giai phong
#include "app.h"
HINSTANCE gI;

int WINAPI wWinMain(HINSTANCE i,HINSTANCE p,LPWSTR cmd,int s){
    (void)p; (void)s; gI=i; ini_init();
#ifdef SIM  // --sim-set muc=gia tri|key:nguon=...|...  : cau hinh san cho tools/sim, qua dung duong luu that
    if(!wcsncmp(cmd,L"--sim-set ",10)){
        WCHAR *a=cmd+10; if(*a==L'"') a++;
        if(*a&&a[wcslen(a)-1]==L'"') a[wcslen(a)-1]=0;
        while(a){ WCHAR *e=wcschr(a,L'|'),*v; if(e) *e++=0;
            if((v=wcschr(a,L'='))){ *v++=0;
                if(wcsncmp(a,L"key:",4)) ini_set(a,v);
                else for(int i=0;i<NSRC;i++) if(!wcscmp(a+4,SRC[i].id)) key_save(i,v); }
            a=e; }
        return 0; }
    if(wcsstr(cmd,L"--sim-wipe")){ HWND h=FindWindowW(L"#32770",SETCAP); if(h) SendMessageW(h,WM_COMMAND,IDCANCEL,0);
        autorun(1); wipe(); return 0; }
#endif
    if(wcsstr(cmd,L"--fetch")) return run_fetch(wcsstr(cmd,L"--fetch")+7);
    if(wcsstr(cmd,L"--open ")) return run_open(_wtoi(wcsstr(cmd,L"--open ")+7));
    if(wcsstr(cmd,L"--news")) return run_news();
    if(wcsstr(cmd,L"--settings")) return run_settings();
    return run_main();
}
