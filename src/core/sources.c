// Bang cac nguon. Them nguon moi: S_* trong app.h, mot dong o day, ham doc trong parse.c, loi goi trong app/fetch.c.
#include "../app.h"

const SrcInfo SRC[NSRC]={
  {L"google",L"Google",L"Includes weather data from Google",L"https://console.cloud.google.com/apis/library/weather.googleapis.com",
      L"cần bật billing",CAP_W|CAP_KEY|CAP_DAYCALL,0},
  {L"accuweather",L"AccuWeather",L"AccuWeather",L"https://developer.accuweather.com/",
      L"thử 14 ngày, sau đó trả phí",CAP_W|CAP_KEY|CAP_DAYCALL,0},
  {L"openweather",L"OpenWeather",L"OpenWeather",L"https://home.openweathermap.org/api_keys",
      L"miễn phí",CAP_W|CAP_KEY|CAP_DAYCALL,0},
  {L"weatherapi",L"WeatherAPI",L"Powered by WeatherAPI.com",L"https://www.weatherapi.com/my/",
      L"miễn phí",CAP_W|CAP_KEY,0},
  {L"openmeteo",L"Open-Meteo",L"Open-Meteo.com (CC BY 4.0)",0,0,CAP_W|CAP_Q,0},
  // MET Norway: ngoai Bac Au khong goi lai truoc 3 gio
  {L"yr",L"Yr",L"MET Norway (CC BY 4.0)",0,0,CAP_W,180},
  // Trung tam Du bao KTTV quoc gia. API mo, khong co tai lieu va dieu khoan cong bo
  {L"kttv",L"KTTV",L"Trung tâm Dự báo KTTV quốc gia",0,0,CAP_W,0},
  {L"airvisual",L"AirVisual",L"IQAir AirVisual",L"https://dashboard.iqair.com/",
      L"miễn phí",CAP_W|CAP_Q|CAP_KEY,0},
  {L"waqi",L"AQICN",L"World Air Quality Index Project",L"https://aqicn.org/data-platform/token/",
      L"miễn phí",CAP_Q|CAP_KEY,0},
};
const WCHAR *KINDNAME[]={L"",L"Trời quang",L"Có mây rải rác",L"Nhiều mây",L"Có mưa",L"Mưa dông",L"Có tuyết",L"Sương mù",L"Có gió"};
