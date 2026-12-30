#pragma once
#include "../app.h"
// Bo dem dang ve. render() trong widget.c cap phat va giai phong moi lan ve.
extern DWORD *gPx,*gTx; extern int gW,gH,gDpi,gTw,gTh,gSS,gTall; extern HDC gTdc;
#define S(v) MulDiv((v),gDpi,96)
enum { AL_L, AL_C, AL_R, AL_WRAP=8 };
int text_h(const WCHAR *s,int w,int size);
void fonts_init(const WCHAR *custom);
void blend(int x,int y,COLORREF c,float a);
float cov(float d);
float seg(float x,float y,float ax,float ay,float bx,float by);
float rrect(float x,float y,float cx,float cy,float hw,float hh,float r);
void round_fill(int x,int y,int w,int h,int r,COLORREF c,float a);
void icon(int X,int Y,int sz,int kind,BOOL night);
void text(const WCHAR *s,int x,int y,int w,int size,int weight,int al,COLORREF c,float a);
