// Toa do va ma hoa dia chi.
#include "../app.h"

void urlenc(const WCHAR *s,WCHAR *o,int n){
    char u[1024]; int l=WideCharToMultiByte(CP_UTF8,0,s,-1,u,sizeof u,0,0); int k=0;
    for(int i=0;i<l-1&&k<n-4;i++){ BYTE c=(BYTE)u[i];
        if((c>='0'&&c<='9')||(c>='A'&&c<='Z')||(c>='a'&&c<='z')||c=='-'||c=='_'||c=='.') o[k++]=c;
        else { _snwprintf(o+k,4,L"%%%02X",c); k+=3; } }
    o[k]=0;
}
// Nhan "10.77, 106.69" hoac link Google Maps (…/@10.77,106.69,15z  hoac  !3d10.77!4d106.69)
BOOL parse_coord(const WCHAR *s,double *la,double *lo){
    WCHAR *e; const WCHAR *p; 
    if((p=wcsstr(s,L"!3d"))){ *la=wcstod(p+3,&e); if(!wcsncmp(e,L"!4d",3)){ *lo=wcstod(e+3,0); return TRUE; } }
    BOOL url=wcsstr(s,L"://")!=0;
    if(url){ p=wcschr(s,L'@'); if(!p) return FALSE; s=p+1; }
    *la=wcstod(s,&e); if(e==s) return FALSE;
    while(*e==L' ') e++;
    if(*e!=L','&&*e!=L';') return FALSE;
    s=e+1; *lo=wcstod(s,&e); if(e==s) return FALSE;
    while(*e==L' ') e++;
    return (url||!*e)&&fabs(*la)<=90&&fabs(*lo)<=180;
}
double dist_km(double a,double b,double c,double d){ // du dung cho vai tram km
    double x=(d-b)*cosf((float)((a+c)*M_PI/360)),y=c-a; return 111.2*sqrt(x*x+y*y);
}
