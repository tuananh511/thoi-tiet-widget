// Ve bang bo dem BGRA va ham khoang cach (SDF), khong can GDI+ hay Direct2D.
#include "draw.h"

DWORD *gPx,*gTx; int gW,gH,gDpi=96,gTw,gTh,gSS=4,gTall; HDC gTdc;
void blend(int x,int y,COLORREF c,float a){
    if(a<=0||x<0||y<0||x>=gW||y>=gH) return;
    if(a>1) a=1;
    BYTE *p=(BYTE*)&gPx[y*gW+x]; float k=1-a;
    p[0]=(BYTE)(GetBValue(c)*a+p[0]*k+.5f); p[1]=(BYTE)(GetGValue(c)*a+p[1]*k+.5f);
    p[2]=(BYTE)(GetRValue(c)*a+p[2]*k+.5f); p[3]=(BYTE)(255*a+p[3]*k+.5f);
}
float cov(float d){ return d<-.5f?1:d>.5f?0:.5f-d; }
float seg(float x,float y,float ax,float ay,float bx,float by){
    float dx=bx-ax,dy=by-ay,l=dx*dx+dy*dy,t=l>0?((x-ax)*dx+(y-ay)*dy)/l:0; t=t<0?0:t>1?1:t;
    return hypotf(x-ax-t*dx,y-ay-t*dy);
}
float rrect(float x,float y,float cx,float cy,float hw,float hh,float r){
    float qx=fabsf(x-cx)-hw+r,qy=fabsf(y-cy)-hh+r;
    return hypotf(qx>0?qx:0,qy>0?qy:0)+fminf(fmaxf(qx,qy),0)-r;
}
void round_fill(int x,int y,int w,int h,int r,COLORREF c,float a){
    for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++)
        blend(i,j,c,a*cov(rrect(i+.5f,j+.5f,x+w/2.f,y+h/2.f,w/2.f,h/2.f,(float)r)));
}
static float d_cloud(float x,float y,float ox,float oy,float s){
    x=(x-ox)/s; y=(y-oy)/s;
    float d=hypotf(x-.40f,y-.42f)-.20f; d=fminf(d,hypotf(x-.62f,y-.50f)-.16f);
    d=fminf(d,hypotf(x-.24f,y-.56f)-.135f); d=fminf(d,seg(x,y,.24f,.58f,.70f,.58f)-.115f);
    return d*s;
}
void icon(int X,int Y,int sz,int kind,BOOL night){
    const COLORREF sun=RGB(255,200,61),moon=RGB(238,232,200),cl=RGB(240,244,250),cld=RGB(196,206,222),
        rain=RGB(110,190,255),bolt=RGB(255,214,70);
    for(int j=0;j<sz;j++) for(int i=0;i<sz;i++){
        float x=(i+.5f)/sz,y=(j+.5f)/sz,d; int px=X+i,py=Y+j;
#define PUT(dist,c) blend(px,py,c,cov((dist)*sz))
        if(kind==K_CLEAR||kind==K_PARTLY){
            float cx=.5f,cy=.5f,k=1; if(kind==K_PARTLY){ cx=.66f; cy=.34f; k=.72f; }
            if(night){ d=fmaxf(hypotf(x-cx,y-cy)-.33f*k,.30f*k-hypotf(x-cx-.17f*k,y-cy+.12f*k)); PUT(d,moon); }
            else { d=hypotf(x-cx,y-cy)-.21f*k;
                float a=atan2f(y-cy,x-cx),q=(float)M_PI/4; a-=q*roundf(a/q);
                float r=hypotf(x-cx,y-cy);
                d=fminf(d,seg(r*cosf(a),r*sinf(a),.31f*k,0,.42f*k,0)-.032f); PUT(d,sun); }
        }
        if(kind==K_PARTLY) PUT(d_cloud(x,y,.0f,.22f,.92f),cl);
        if(kind==K_CLOUDY){ PUT(d_cloud(x,y,.26f,.04f,.72f),cld); PUT(d_cloud(x,y,.02f,.16f,.92f),cl); }
        if(kind==K_RAIN||kind==K_STORM||kind==K_SNOW){
            if(kind==K_RAIN){ d=9; for(int n=0;n<3;n++) d=fminf(d,seg(x,y,.30f+n*.20f,.74f,.25f+n*.20f,.90f)-.032f); PUT(d,rain); }
            if(kind==K_SNOW){ d=9; for(int n=0;n<3;n++) d=fminf(d,hypotf(x-.28f-n*.20f,y-.78f-(n&1)*.10f)-.045f); PUT(d,RGB(225,240,255)); }
            if(kind==K_STORM){ d=seg(x,y,.26f,.74f,.21f,.90f)-.032f; d=fminf(d,seg(x,y,.76f,.74f,.71f,.90f)-.032f); PUT(d,rain); }
            PUT(d_cloud(x,y,.03f,-.06f,1.f),kind==K_STORM?cld:cl);
            if(kind==K_STORM){ d=fminf(seg(x,y,.54f,.56f,.44f,.75f),fminf(seg(x,y,.44f,.75f,.57f,.75f),seg(x,y,.57f,.75f,.47f,.95f)))-.036f; PUT(d,bolt); }
        }
        if(kind==K_FOG){ d=fminf(seg(x,y,.22f,.30f,.78f,.30f),seg(x,y,.12f,.47f,.66f,.47f));
            d=fminf(d,fminf(seg(x,y,.32f,.64f,.88f,.64f),seg(x,y,.20f,.81f,.70f,.81f)))-.04f; PUT(d,cld); }
        if(kind==K_WIND){ d=fminf(seg(x,y,.10f,.42f,.66f,.42f),seg(x,y,.10f,.58f,.80f,.58f)); d=fminf(d,seg(x,y,.22f,.74f,.58f,.74f));
            if(x>.66f||y<.30f) d=fminf(d,fabsf(hypotf(x-.66f,y-.30f)-.12f));
            PUT(d-.035f,cl); }
#undef PUT
    }
}
// ───────── chu ─────────
// Chu duoc ve lon gap gSS lan roi thu nho, thay vi de GDI ep net vao luoi diem anh: giu dung hinh va khoang cach
// cua font nhu tren macOS. GDI khong ghi kenh alpha, nen ve trang tren nen den va lay do sang lam do phu.
static WCHAR gFont[LF_FACESIZE];
void fonts_init(const WCHAR *custom){ // font nhung chi tien trinh nay thay, khong cai vao may
    lstrcpynW(gFont,custom,LF_FACESIZE);
    for(int i=1;i<=3&&!gFont[0];i++){ HRSRC r=FindResourceW(gI,MAKEINTRESOURCEW(i),MAKEINTRESOURCEW(10)); DWORD n;
        if(r) AddFontMemResourceEx(LockResource(LoadResource(gI,r)),SizeofResource(gI,r),0,&n); }
}
static HFONT font(int px,int weight,const WCHAR *face){
    if(!face) face=gFont[0]?gFont:weight==300?L"ThoiTiet Light":weight==600?L"ThoiTiet Semibold":L"ThoiTiet Text";
    return CreateFontW(-px,0,0,0,gFont[0]||face[0]=='S'?weight:400,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
}
static HFONT font_for(const WCHAR *s,int size,int weight){ // font nhung thieu chu (Han, Nga...) thi dung Segoe UI
    int px=MulDiv(size*gSS,gDpi,96); HFONT f=font(px,weight,0); HGDIOBJ o=SelectObject(gTdc,f); WORD g[256]; int n=(int)wcslen(s); if(n>256) n=256;
    BOOL miss=FALSE; if(GetGlyphIndicesW(gTdc,s,n,g,GGI_MARK_NONEXISTING_GLYPHS)!=GDI_ERROR) for(int i=0;i<n;i++) miss|=g[i]==0xFFFF&&s[i]>=32;
    SelectObject(gTdc,o); if(miss){ DeleteObject(f); f=font(px,weight,L"Segoe UI"); }
    return f;
}
int text_h(const WCHAR *s,int w,int size){ // chieu cao khi xuong dong, tinh ra pixel
    HGDIOBJ f=font_for(s,size,400),o=SelectObject(gTdc,f); RECT r={0,0,w*gSS,0};
    DrawTextW(gTdc,s,-1,&r,DT_WORDBREAK|DT_NOPREFIX|DT_CALCRECT); SelectObject(gTdc,o); DeleteObject(f);
    int h=(r.bottom+gSS-1)/gSS; if(h>gTall) gTall=h; // bo dem chu cap phat vua cho doan cao nhat
    return h;
}
void text(const WCHAR *s,int x,int y,int w,int size,int weight,int al,COLORREF c,float a){
    if(!*s||!gPx) return;
    HFONT f=font_for(s,size,weight); HGDIOBJ o=SelectObject(gTdc,f); TEXTMETRICW m; GetTextMetricsW(gTdc,&m);
    BOOL wrap=al&AL_WRAP; al&=~AL_WRAP; const int SS=gSS,pad=S(6)*SS,top=S(6)*SS;
    if((w+2*S(6))*SS>gTw) w=gTw/SS-2*S(6);
    RECT r={pad,top,pad+w*SS,wrap?gTh:top+m.tmHeight};
    DrawTextW(gTdc,s,-1,&r,(wrap?DT_WORDBREAK:DT_SINGLELINE|DT_END_ELLIPSIS)|DT_NOPREFIX|DT_NOCLIP|(al==AL_C?DT_CENTER:al==AL_R?DT_RIGHT:0));
    GdiFlush();
    // Chan chu dat dung mot hang diem anh, cung mot cho voi moi font. off: hang con dau tien cua bo dem chu tren widget
    int base=y+MulDiv(size*97,gDpi,9600),off=base*SS-(top+m.tmAscent),y0=off>=0?off/SS:-((-off+SS-1)/SS);
    for(int j=y0;j*SS-off<gTh;j++) for(int i=0;i<w+2*S(6);i++){ int v=0;
        for(int k=0;k<SS;k++){ int q=j*SS-off+k; if(q<0||q>=gTh) continue;
            BYTE *p=(BYTE*)&gTx[q*gTw+i*SS]; for(int n=0;n<SS;n++) v+=p[n*4+1]; }
        if(v) blend(x-S(6)+i,j,c,a*v/(255.f*SS*SS)); }
    memset(gTx,0,(size_t)gTw*gTh*4);
    SelectObject(gTdc,o); DeleteObject(f);
}
