// Doc JSON toi gian: tra gia tri theo duong dan "a.b.0.c", khong cap phat bo nho.
#include "../app.h"

static const char *jws(const char *p){ while(*p==' '||*p=='\n'||*p=='\r'||*p=='\t') p++; return p; }
static const char *jskipstr(const char *p){ // p tai dau "
    for(p++;*p&&*p!='"';p++) if(*p=='\\'&&p[1]) p++;
    return *p?p+1:p;
}
static const char *jskip(const char *p){
    p=jws(p);
    if(*p=='"') return jskipstr(p);
    if(*p=='{'||*p=='['){ int d=0;
        while(*p){ if(*p=='"'){ p=jskipstr(p); continue; }
            if(*p=='{'||*p=='[') d++; else if(*p=='}'||*p==']'){ if(!--d) return p+1; }
            p++; }
        return p; }
    while(*p&&*p!=','&&*p!='}'&&*p!=']') p++;
    return p;
}
const char *jfind(const char *p,const char *path){
    if(!p) return 0;
    while(*path){
        size_t n=strcspn(path,"."); p=jws(p);
        if(*p=='['){ int i=atoi(path); p=jws(p+1);
            while(*p&&*p!=']'&&i--){ p=jws(jskip(p)); if(*p==',') p=jws(p+1); }
            if(!*p||*p==']') return 0;
        } else if(*p=='{'){ BOOL hit=FALSE; p=jws(p+1);
            while(*p=='"'){ const char *k=p+1; p=jskipstr(p); size_t kn=(size_t)(p-k-1);
                p=jws(p); if(*p!=':') return 0;
                p=jws(p+1);
                if(kn==n&&!memcmp(k,path,n)){ hit=TRUE; break; }
                p=jws(jskip(p)); if(*p==',') p=jws(p+1); }
            if(!hit) return 0;
        } else return 0;
        path+=n; if(*path=='.') path++;
    }
    return jws(p);
}
double jnum(const char *j,const char *path,double d){
    const char *p=jfind(j,path); if(!p) return d;
    if(*p=='-'||(*p>='0'&&*p<='9')) return strtod(p,0);
    return d;
}
int jint(const char *j,const char *path,int d){ return (int)lround(jnum(j,path,d)); }
BOOL jstr(const char *j,const char *path,WCHAR *o,int n){
    o[0]=0; const char *p=jfind(j,path); if(!p||*p!='"') return FALSE;
    const char *e=jskipstr(p)-1; int k=0; p++;
    while(p<e&&k<n-1){
        if(*p=='\\'){ p++;
            if(*p=='u'&&e-p>=5){ char h[5]={p[1],p[2],p[3],p[4],0}; o[k++]=(WCHAR)strtoul(h,0,16); p+=5; }
            else { o[k++]=strchr("ntrbf",*p)?' ':*p; p++; }
        } else { int l=(BYTE)*p<0x80?1:(BYTE)*p<0xE0?2:(BYTE)*p<0xF0?3:4; if(l>e-p) break;
            int r=MultiByteToWideChar(CP_UTF8,0,p,l,o+k,n-1-k); if(!r) break;
            k+=r; p+=l; }
    }
    o[k]=0; return TRUE;
}
BOOL jis(const char *j,const char *path,const char *v){
    const char *p=jfind(j,path); return p&&!strncmp(p,v,strlen(v)); }

const char *jfirst(const char *a){
    if(!a||*a!='[') return 0;
    a=jws(a+1); return *a&&*a!=']'?a:0;
}
const char *jnext(const char *p){
    p=jws(jskip(p)); if(*p!=',') return 0;
    p=jws(p+1); return *p&&*p!=']'?p:0;
}
