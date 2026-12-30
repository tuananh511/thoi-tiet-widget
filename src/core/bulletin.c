// App "Thoi tiet Viet Nam KTTV" (m.thoitietnguyhiem.gov.vn): nguy co theo toa do va ban tin chinh thuc.
#include "../app.h"

// Bang ma cua hai muc nguy co khong duoc cong bo. Mau that luc binh thuong la -1, -1, null. Gia tri nao khac thi
// chep nguyen ra, KHONG doan muc nang nhe. Thieu truong thi tra FALSE de widget noi "chua doc duoc", khong im lang.
BOOL parse_hazard(int code,const char *j,Data *d){
    static const struct { const char *k; const WCHAR *n; } H[]={{"nguycoluquet",L"nguy cơ lũ quét"},{"nguycosatlo",L"nguy cơ sạt lở"},{"giongset",L"dông sét"}};
    const char *o=code==200?jfirst(jfind(j,"data")):0; BOOL ok=o!=0; d->hazard[0]=0;
    for(int i=0;i<3&&o;i++){ const char *p=jfind(o,H[i].k); WCHAR v[48],one[96]; if(!p||!*p){ ok=FALSE; continue; }
        if(!strncmp(p,"null",4)||!strncmp(p,"false",5)) continue;
        if(*p=='['||*p=='{'){ const char *q=p+1; while(*q==' '||*q=='\n'||*q=='\r'||*q=='\t') q++; if(*q==']'||*q=='}') continue; SP(one,L"%s",H[i].n); }
        else { if(*p=='"') jstr(o,H[i].k,v,48); else { int k=0; for(;k<47&&p[k]&&!strchr(",}] \r\n\t",p[k]);k++) v[k]=(BYTE)p[k]; v[k]=0; }
            WCHAR *e; double x=wcstod(v,&e); BOOL num=e!=v&&!*e; if(!v[0]||(num&&x==-1)) continue;
            if(!wcscmp(v,L"true")) SP(one,L"%s",H[i].n); else SP(one,num?L"%s (mã %s)":L"%s: %s",H[i].n,v); }
        if(d->hazard[0]) wcsncat(d->hazard,L", ",COUNT(d->hazard)-1-wcslen(d->hazard));
        wcsncat(d->hazard,one,COUNT(d->hazard)-1-wcslen(d->hazard)); }
    WCHAR t[24]; d->hazat[0]=0; if(o&&jstr(o,"valid_time",t,24)&&wcslen(t)>=16){ memcpy(d->hazat,t+11,5*sizeof(WCHAR)); d->hazat[5]=0; }
    return d->hazok=ok;
}

// ───────── HTML thanh chu ─────────
static int ent(const WCHAR *s,WCHAR *o){ // s tai '&'; tra ve so ky tu da doc, 0 la khong phai ma
    static const WCHAR *N=L"nbsp:\x20 amp:& lt:< gt:> quot:\" apos:' ndash:– mdash:— lsquo:‘ rsquo:’ ldquo:“ rdquo:” hellip:… deg:° bull:• middot:· plusmn:± times:× "
        L"agrave:à aacute:á acirc:â atilde:ã egrave:è eacute:é ecirc:ê igrave:ì iacute:í ograve:ò oacute:ó ocirc:ô otilde:õ ugrave:ù uacute:ú yacute:ý "
        L"Agrave:À Aacute:Á Acirc:Â Atilde:Ã Egrave:È Eacute:É Ecirc:Ê Igrave:Ì Iacute:Í Ograve:Ò Oacute:Ó Ocirc:Ô Otilde:Õ Ugrave:Ù Uacute:Ú Yacute:Ý ";
    int n=1; while(n<12&&s[n]&&s[n]!=L';') n++;
    if(s[n]!=L';'||n<2) return 0;
    if(s[1]==L'#'){ BOOL hex=s[2]==L'x'||s[2]==L'X'; unsigned long v=wcstoul(s+2+hex,0,hex?16:10); if(v<32||v>0xFFFF||(v>=0xD800&&v<0xE000)) v=L' '; *o=(WCHAR)v; return n+1; }
    WCHAR k[16]; k[0]=L' '; memcpy(k+1,s+1,(n-1)*sizeof(WCHAR)); k[n]=L':'; k[n+1]=0;
    const WCHAR *p=!wcscmp(k,L" nbsp:")?N-1:wcsstr(N,k); if(!p) return 0;
    *o=p[n+1]; return n+1;
}
typedef struct { WCHAR *b; int n,nl; } Out;                 // nl: so lan xuong dong o cuoi
static void put(Out *o,WCHAR c){ if(c==0xA0||c==L'\t'||c==L'\r'||c==L'\n') c=L' ';
    if(c==L' '&&(!o->n||o->nl||o->b[o->n-1]==L' '||o->b[o->n-1]==0x1F)) return;
    if((c<32&&c!=0x1F)||(c>=0xD800&&c<0xE000)||c==0xFE0F) return; // bo hinh emoji, nhieu font khong co
    o->b[o->n++]=c; o->nl=0; }
static void line(Out *o,int want){ while(o->n&&o->b[o->n-1]==L' ') o->n--;
    if(!o->n) return;
    while(o->nl<want){ o->b[o->n++]=L'\n'; o->nl++; } }
static BOOL tag(const WCHAR *t,const WCHAR *names){ WCHAR k[12]; SP(k,L" %.8s ",t); return wcsstr(names,k)!=0; }
WCHAR *html_text(const WCHAR *s){ // tra ve chu thuan, xuong dong \r\n. Nguoi goi free
    size_t len=wcslen(s); Out o={malloc((len+4)*sizeof(WCHAR)),0,0}; WCHAR *r=malloc((len*3+8)*sizeof(WCHAR)); int row=-1,cell=0;
    if(!o.b||!r){ free(o.b); free(r); return 0; }
    while(*s){
        if(*s==L'<'&&!wcsncmp(s,L"<!--",4)){ const WCHAR *e=wcsstr(s,L"-->"); if(!e) break; s=e+3; continue; }
        if(*s==L'<'&&(s[1]==L'/'||iswalpha(s[1])||s[1]==L'!')){
            BOOL end=s[1]==L'/'; const WCHAR *p=s+1+end; WCHAR t[10]; int k=0; for(;k<9&&iswalnum(p[k]);k++) t[k]=towlower(p[k]);
            t[k]=0; while(*s&&*s!=L'>') s++;
            if(*s) s++;
            if(!end&&tag(t,L" script style ")){ WCHAR c[12]; SP(c,L"</%s",t); while(*s&&_wcsnicmp(s,c,wcslen(c))) s++; continue; }
            if(tag(t,L" td th ")){ if(!end&&row>=0&&cell++){ while(o.n>row&&o.b[o.n-1]==L' ') o.n--; put(&o,0x1F); } }
            else if(tag(t,L" tr ")){ if(!end){ line(&o,1); row=o.n; cell=0; }
                else if(row>=0){ BOOL big=o.n-row>70; for(int i=row;big&&i<o.n;i++) if(o.b[i]==0x1F) o.b[i]=L'\n';
                    line(&o,big?2:1); row=-1; } }
            else if(row>=0){ if(tag(t,L" br p div li ")) put(&o,L' '); }     // trong o cua bang thi khong xuong dong
            else if(tag(t,L" br div ul ol ")) line(&o,1);
            else if(tag(t,L" p h1 h2 h3 h4 table ")) line(&o,2);
            else if(tag(t,L" li ")){ line(&o,1); if(!end){ put(&o,0x2022); put(&o,L' '); } }
            continue; }
        if(*s==L'&'){ WCHAR c; int n=ent(s,&c); if(n){ put(&o,c); s+=n; continue; } }
        put(&o,*s++); }
    while(o.n&&(o.b[o.n-1]==L'\n'||o.b[o.n-1]==L' ')) o.n--;
    o.b[o.n]=0; int k=0;
    for(int i=0;i<o.n;i++){ if(o.b[i]==0x1F){ r[k++]=L' '; r[k++]=0xB7; r[k++]=L' '; } else { if(o.b[i]==L'\n') r[k++]=L'\r'; r[k++]=o.b[i]; } }
    r[k]=0; free(o.b);
    // Ban tin hay go dau roi (E + dau nga): ghep lai, khong thi font thieu chu
    // Lay ham tu kernel32 luc can, de tien trinh chinh khong phai nap them normaliz.dll
    int (WINAPI *norm)(NORM_FORM,LPCWSTR,int,LPWSTR,int)=(void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"NormalizeString"); if(!norm) return r;
    int n=norm(NormalizationC,r,-1,0,0); WCHAR *z=n>0?malloc((n+1)*sizeof(WCHAR)):0;
    if(z&&norm(NormalizationC,r,-1,z,n)>0){ free(r); return z; }
    free(z); return r;
}

// ───────── ban tin ─────────
long long vn_minute(int y,int mo,int d,int h,int mi){ SYSTEMTIME s; FILETIME f; ULARGE_INTEGER u; memset(&s,0,sizeof s);
    s.wYear=(WORD)y; s.wMonth=(WORD)mo; s.wDay=(WORD)d; s.wHour=(WORD)h; s.wMinute=(WORD)mi; if(!SystemTimeToFileTime(&s,&f)) return 0;
    u.LowPart=f.dwLowDateTime; u.HighPart=f.dwHighDateTime; return (long long)(u.QuadPart/600000000ULL)-194074560LL; }
void vn_time(long long m,SYSTEMTIME *s){ ULARGE_INTEGER u; FILETIME f; u.QuadPart=(ULONGLONG)(m+194074560LL)*600000000ULL;
    f.dwLowDateTime=u.LowPart; f.dwHighDateTime=u.HighPart; memset(s,0,sizeof *s); FileTimeToSystemTime(&f,s); }
static int weight(const News *n){ return n->hot?2:!wcsncmp(n->title,L"TIN ",4)||wcsstr(n->title,L"CẢNH BÁO")||wcsstr(n->title,L"Cảnh báo")?1:0; }
int parse_news(int code,const char *j,News *o,int max){ // -1 la loi. Thu tu: tin nong, tin thien tai (TIN BAO, TIN GIO MUA...), roi moi nhat
    const char *a=code==200?jfind(j,"items"):0; int n=0; if(!a||*a!='[') return -1;
    for(const char *q=jfirst(a);q&&n<max;q=jnext(q)){ News *w=&o[n]; WCHAR t[400],*c; int y,mo,d,h,mi; memset(w,0,sizeof *w);
        if(!jstr(q,"News_Tittle",t,400)) jstr(q,"News_Title",t,400);      // ten truong cua ho viet sai chinh ta, phong khi ho sua
        if(!(c=html_text(t))) continue;
        for(WCHAR *x=c;*x;x++) if(*x==L'\r'||*x==L'\n') *x=L' ';
        lstrcpynW(w->title,c,COUNT(w->title)); free(c); if(!w->title[0]) continue;
        if(jstr(q,"News_DatePublished",t,40)&&swscanf(t,L"%d-%d-%dT%d:%d",&y,&mo,&d,&h,&mi)==5) w->at=vn_minute(y,mo,d,h,mi);
        w->hot=jis(q,"News_IsHot","true"); w->item=q; n++; }
    for(int i=1;i<n;i++) for(int k=i;k>0;k--){ int a1=weight(&o[k]),b=weight(&o[k-1]); if(a1<b||(a1==b&&o[k].at<=o[k-1].at)) break;
        News t=o[k]; o[k]=o[k-1]; o[k-1]=t; }
    return n;
}
WCHAR *news_body(const News *n){ size_t len=strlen(n->item)+1; WCHAR *b=malloc(len*sizeof(WCHAR)),*r; if(!b) return 0;
    jstr(n->item,"News_Body",b,(int)len); r=html_text(b); free(b); return r; }
