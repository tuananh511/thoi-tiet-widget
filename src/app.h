// Kieu du lieu va ham dung chung.
#pragma once
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "version.h"

// Ban SIM noi chuyen voi may chu gia o 127.0.0.1 va dung ten rieng, khong dung cham ban dang cai.
#ifdef SIM
#define SUF L"Sim"
#else
#define SUF L""
#endif
#define HOSTCLS  L"ThoiTietHost" SUF
#define WIDCLS   L"ThoiTietWidget" SUF
#define APPDIR   L"ThoiTietWidget" SUF      // ten thu muc cau hinh va khoa Run cua nguoi dang dung, dung doi
#define SETCAP   L"Cài đặt - Thời tiết"

#define WM_RELOAD   (WM_APP+1)
#define WM_OPENSET  (WM_APP+2)
#define WM_LEAVE    (WM_APP+3)
#define MAGIC    0x54545734                 // doi khi sua struct Data
#define NDAY     7
#define NHR      30                         // so gio du bao giu lai, ke tu luc goi
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
#define SP(b, ...) (_snwprintf((b), COUNT(b)-1, __VA_ARGS__), (b)[COUNT(b)-1]=0)

enum { K_NONE, K_CLEAR, K_PARTLY, K_CLOUDY, K_RAIN, K_STORM, K_SNOW, K_FOG, K_WIND };
#define NODATA (-999)

// Nguon. Thu tu la thu tu uu tien khi chon "Tu dong" va thu tu hien tren widget.
enum { S_GOOGLE, S_ACCU, S_OWM, S_WAPI, S_OM, S_YR, S_KTTV, S_AIR, S_WAQI, NSRC };
enum { CAP_W=1, CAP_Q=2, CAP_KEY=4, CAP_DAYCALL=8 };        // thoi tiet, AQI, can key, du bao ngay la loi goi rieng
enum { HAVE_NOW=1, HAVE_DAYS=2, HAVE_AQI=4, NETFAIL=8, HAVE_HOURS=16 };
typedef struct { const WCHAR *id,*name,*credit,*keyurl,*hint; int caps,minage; } SrcInfo; // minage: phut
extern const SrcInfo SRC[NSRC];
extern const WCHAR *KINDNAME[];

typedef struct { int temp, feels, hum, wind, uv, rain, kind, night, dir, at; WCHAR desc[64]; } Cur; // dir: gio thoi TU huong nay (do), -1 la khong ro; at: so do luc may gio, -1 la bay gio
typedef struct { int dow, hi, lo, rain, kind; } Day;
typedef struct { short temp; signed char rain, kind, night, dir; unsigned char wind; } Hour; // dir: 0..15 (B, BDB, DB...), -1;      // temp NODATA: gio nay nguon khong cho
typedef struct { WCHAR uid[24], name[80]; double lat, lon, km; int aqi, age; } Station; // age: gio, -1 la khong ro
typedef struct {
    int flags; Cur now; Day day[NDAY]; int ndays;           // day[0] la hom nay
    int aqi; WCHAR pol[12], place[80], err[64];             // place: tram nao, cach bao xa
    Hour hr[NHR]; long long hr0;                            // hr[i] la gio hr0+i, tinh nhu Data.hour
} Src;
#define NHOUR 6
typedef struct {
    DWORD magic; unsigned mask;                             // mask: nhung nguon vua duoc goi
    double lat, lon; int tz;                                // tz: phut lech UTC cua dia diem (uoc luong)
    long long hour;                                         // gio hien tai, tinh tu 1970 theo UTC
    Src s[NSRC];
    Cur yr[NHOUR]; long long yrhour; int nyr;               // Yr: vai gio toi, de khong phai goi lai truoc 3 gio
    WCHAR city[64], ward[80], warn[240], mai[80];           // KTTV: phuong/xa, canh bao, loi du bao ngay mai
    int tzx, zoned;                                         // mui gio chinh xac, khi nguon co cho
    BOOL asked, hazok, newsok;                              // asked: co hoi app KTTV; hazok: doc duoc ca ba muc nguy co
    WCHAR hazard[240], hazat[8], news[200]; long long newsat; // hazard: rong la KTTV khong bao gi; newsat: phut tu 1970, gio VN
} Data;
typedef struct { WCHAR title[200]; long long at; BOOL hot; const char *item; } News; // item tro vao JSON goc
typedef struct {
    double lat, lon; int have, interval, top, lock, x, y, havexy, forecast, talk, main; // forecast: 0 an, 1 gon, 2 chi tiet. main: -1 la tu dong
    unsigned wsrc, asrc, haskey, lost;                      // bit theo S_*
    WCHAR name[64], font[LF_FACESIZE], accloc[64], waqist[160], airst[240], airplan[8], key[NSRC][160];
} Cfg;

extern HINSTANCE gI;
extern WCHAR gExe[MAX_PATH];

// core/json.c
const char *jfind(const char *p,const char *path);
double jnum(const char *j,const char *path,double d);
int  jint(const char *j,const char *path,int d);
BOOL jstr(const char *j,const char *path,WCHAR *o,int n);
BOOL jis(const char *j,const char *path,const char *v);
const char *jfirst(const char *arr);                        // duyet mang: for(p=jfirst(a);p;p=jnext(p))
const char *jnext(const char *item);
// core/parse.c
typedef BOOL (*Parser)(int code,const char *j,Data *d);
BOOL parse_google_now(int code,const char *j,Data *d);
BOOL parse_google_days(int code,const char *j,Data *d);
BOOL parse_accu_loc(int code,const char *j,Data *d,WCHAR *key,int n);
BOOL parse_accu_now(int code,const char *j,Data *d);
BOOL parse_accu_days(int code,const char *j,Data *d);
BOOL parse_owm_now(int code,const char *j,Data *d);
BOOL parse_owm_days(int code,const char *j,Data *d);
BOOL parse_wapi(int code,const char *j,Data *d);
BOOL parse_yr(int code,const char *j,Data *d);
BOOL parse_om(int code,const char *j,Data *d);
BOOL parse_om_air(int code,const char *j,Data *d);
BOOL parse_air(int code,const char *j,Data *d);
BOOL parse_waqi(int code,const char *j,Data *d);
int  parse_stations(int code,const char *j,double lat,double lon,long long hour,Station *o,int max); // AQICN; -1 la loi
int  nearest_live(const Station *s,int n);
BOOL parse_google_hours(int code,const char *j,Data *d);
BOOL parse_accu_hours(int code,const char *j,Data *d);
BOOL parse_kttv(int code,const char *j,Data *d);
BOOL parse_kttv_now(int code,const char *j,Data *d);
BOOL air_denied(int code,const char *j);
void sanitize(Data *d);
long long utc_hour(void);
// core/bulletin.c
BOOL parse_hazard(int code,const char *j,Data *d);
WCHAR *html_text(const WCHAR *s);
int  parse_news(int code,const char *j,News *o,int max);
WCHAR *news_body(const News *n);
long long vn_minute(int y,int mo,int d,int h,int mi);
void vn_time(long long m,SYSTEMTIME *s);
// core/explain.c
typedef struct {
    double lat, lon; int month, hour;                       // gio dia phuong
    Cur c; const Src *days,*hours; long long now;           // now: gio UTC tu 1970
    int aqi, lo, hi;                                        // lo, hi: nhiet do thap/cao nhat giua cac nguon
    const WCHAR *mai;
} Facts;
extern const WCHAR *DIR8[],*DIR8S[];
int  beaufort(int kmh);
BOOL in_vietnam(double lat,double lon);
const WCHAR *wind_tip(double lat,double lon,int month,int dir,int kmh);
void explain(const Facts *f,WCHAR *o,int n);
// core/geo.c
double dist_km(double la1,double lo1,double la2,double lo2);
void urlenc(const WCHAR *s,WCHAR *o,int n);
BOOL parse_coord(const WCHAR *s,double *la,double *lo);
// win/config.c
HMODULE sysdll(const WCHAR *n);
void ini_init(void);
void ini_get(const WCHAR *k,WCHAR *o,int n);
void ini_set(const WCHAR *k,const WCHAR *v);
void ini_seti(const WCHAR *k,int v);
BOOL key_save(int src,const WCHAR *v);
void srcs_save(const WCHAR *k,unsigned mask);
void cfg_load(Cfg *c,BOOL keys);
BOOL autorun(int set);
void wipe(void);
void open_url(const WCHAR *u);
// win/http.c
BOOL http_init(void);
int http_get(const WCHAR *host,const WCHAR *path,const WCHAR *hdr,char **out);
// app/
int run_fetch(const WCHAR *args);
int run_settings(void);
int run_main(void);
int run_open(int i);
int run_news(void);
