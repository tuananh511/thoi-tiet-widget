"""Máy chủ giả cho mọi nguồn thời tiết, AQI và hai dịch vụ tra tên địa danh.

Bản SIM của widget gọi http://127.0.0.1:8099/<tên máy chủ thật>/<đường dẫn thật>.
Cấu trúc JSON viết theo tài liệu công khai và hiểu biết về từng API, KHÔNG phải bản chụp từ máy chủ thật.
Số liệu là bịa.
"""

import json
import threading
from pathlib import Path
from datetime import date, datetime, timedelta, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlsplit

PORT = 8099
KEYS = {n: f"{n}-key-dung" for n in ("google", "accuweather", "openweather", "weatherapi", "airvisual", "waqi")}


def condition(kind, text):
    return {"iconBaseUri": "https://maps.gstatic.com/weather/v1/x",
            "description": {"text": text, "languageCode": "vi"}, "type": kind}


def google_now(kind="PARTLY_CLOUDY", text="Có mây rải rác", temp=31.4, feels=36.8, hum=66, rain=20,
               wind=14, uv=8, day=True):
    out = {"currentTime": "2026-12-30T09:00:00Z", "timeZone": {"id": "Asia/Saigon"},
           "weatherCondition": condition(kind, text),
           "temperature": {"degrees": temp, "unit": "CELSIUS"},
           "feelsLikeTemperature": {"degrees": feels, "unit": "CELSIUS"},
           "relativeHumidity": hum, "uvIndex": uv,
           "precipitation": {"probability": {"percent": rain, "type": "RAIN"},
                             "qpf": {"quantity": 0, "unit": "MILLIMETERS"}},
           "wind": {"direction": {"degrees": 80, "cardinal": "EAST"},
                    "speed": {"value": wind, "unit": "KILOMETERS_PER_HOUR"}},
           "cloudCover": 40}
    if day:
        out["isDaytime"] = True  # false có thể bị lược khỏi JSON
    return out


def google_hours():
    out = []
    for i, t, temp in hours():
        if i < 24:
            local = (t.hour + 7) % 24
            kind = "LIGHT_RAIN" if 14 <= local < 19 else "PARTLY_CLOUDY" if local % 2 else "CLEAR"
            h = {"interval": {"startTime": t.strftime("%Y-%m-%dT%H:%M:%SZ")}, "weatherCondition": condition(kind, "x"),
                 "temperature": {"degrees": temp + 4}, "precipitation": {"probability": {"percent": 60 if kind == "LIGHT_RAIN" else 10}}}
            if 6 <= local < 18:
                h["isDaytime"] = True
            out.append(h)
    return {"forecastHours": out}


def google_days(kinds=("PARTLY_CLOUDY", "LIGHT_RAIN", "SCATTERED_THUNDERSTORMS", "CLOUDY", "CLEAR", "CLEAR", "LIGHT_RAIN"),
                hi=33, lo=24):
    days = []
    for i, kind in enumerate(kinds):
        d = date.today() + timedelta(days=i)
        half = {"weatherCondition": condition(kind, "x"),
                "precipitation": {"probability": {"percent": (10, 60, 85, 30, 5)[i % 5], "type": "RAIN"}}}
        days.append({"displayDate": {"year": d.year, "month": d.month, "day": d.day},
                     "daytimeForecast": half,
                     "nighttimeForecast": {**half, "precipitation": {"probability": {"percent": 15}}},
                     "maxTemperature": {"degrees": hi - i % 3 - (i > 4) * 4, "unit": "CELSIUS"},
                     "minTemperature": {"degrees": lo - i % 2, "unit": "CELSIUS"}})
    return {"forecastDays": days, "timeZone": {"id": "Asia/Saigon"}}


def air(aqi=87, main="p2", city="Quan 1", temp=30, icon="02d"):
    return {"status": "success", "data": {
        "city": city, "state": "Ho Chi Minh City", "country": "Vietnam",
        "location": {"type": "Point", "coordinates": [106.7, 10.77]},
        "current": {"weather": {"ts": "2026-12-30T09:00:00.000Z", "tp": temp, "pr": 1009, "hu": 70,
                                "ws": 3.6, "wd": 90, "ic": icon},
                    "pollution": {"ts": "2026-12-30T09:00:00.000Z", "aqius": aqi, "mainus": main,
                                  "aqicn": 40, "maincn": main}}}}


def hours():
    """Mỗi giờ từ giờ này: nóng nhất 13 giờ, theo giờ UTC+7."""
    start = datetime.now(timezone.utc).replace(minute=0, second=0, microsecond=0)
    for i in range(24 * 5 + 6):
        t = start + timedelta(hours=i)
        yield i, t, 28 - abs((t.hour + 7) % 24 - 13) * 0.6


def yr():
    series = []
    for i, t, temp in hours():
        if i > 54 and t.hour % 6:
            continue  # sau hai ngày rưỡi chỉ còn 6 giờ một mốc
        day = "day" if 6 <= (t.hour + 7) % 24 < 18 else "night"
        data = {"instant": {"details": {"air_temperature": round(temp, 1), "relative_humidity": 71.2,
                                        "wind_speed": 2.5, "wind_from_direction": 95.0, "air_pressure_at_sea_level": 1010.1}},
                "next_6_hours": {"summary": {"symbol_code": f"partlycloudy_{day}"},
                                 "details": {"air_temperature_max": temp + 1, "air_temperature_min": temp - 2,
                                             "precipitation_amount": 0.4}}}
        if i <= 54:
            data["next_1_hours"] = {"summary": {"symbol_code": f"lightrainshowers_{day}"},
                                    "details": {"precipitation_amount": 0.1}}
        series.append({"time": t.strftime("%Y-%m-%dT%H:%M:%SZ"), "data": data})
    return {"type": "Feature", "properties": {"meta": {"updated_at": "x"}, "timeseries": series}}


SAMPLES = Path(__file__).resolve().parents[2] / "tests" / "samples"


def yr_real():
    """Số thật của Yr ở Hải Phòng tối 30/12/2026, dời cho giờ đầu trùng giờ này."""
    start = datetime.now(timezone.utc).replace(minute=0, second=0, microsecond=0)
    series = []
    for line in (SAMPLES / "yr_hai_phong.txt").read_text(encoding="utf-8").splitlines():
        if line.startswith("#"):
            continue
        i, temp, hum, wd, ws, symbol = line.split()
        nxt = {"summary": {"symbol_code": symbol}, "details": {"precipitation_amount": 0}}
        series.append({"time": (start + timedelta(hours=int(i))).strftime("%Y-%m-%dT%H:%M:%SZ"), "data": {
            "instant": {"details": {"air_temperature": float(temp), "relative_humidity": float(hum),
                                    "wind_from_direction": float(wd), "wind_speed": float(ws)}},
            "next_1_hours" if int(i) < 48 else "next_6_hours": nxt}})
    return {"properties": {"timeseries": series}}


def kttv_days(warn=""):
    """Bản tin thật của KTTV cho Hải Phòng ngày 30/12/2026, dời sang hôm nay."""
    out = json.loads((SAMPLES / "kttv_forecast.json").read_text(encoding="utf-8"))
    move = date.today() - date(2026, 12, 30)
    for f in out["Forecasts"]:
        f["ForecastDate"] = f"{date.fromisoformat(f['ForecastDate'][:10]) + move}T00:00:00"
        if f["ForecastHour"] == 99:
            f["Weather_War"] = warn
    return out


def kttv_app(flood=-1, slide=-1, storm=None):
    out = json.loads((SAMPLES / "kttv_app_hai_phong.json").read_text(encoding="utf-8"))
    out["data"][0].update(nguycoluquet=flood, nguycosatlo=slide, giongset=storm)
    return out


def kttv_news():
    """Bản tin thật ngày 30/12/2026 đã cắt ngắn, dời sang hôm nay."""
    out = json.loads((SAMPLES / "kttv_app_news.json").read_text(encoding="utf-8"))
    for n in out["items"]:
        n["News_DatePublished"] = str(date.today()) + n["News_DatePublished"][10:]
    return out


def kttv_now():
    return json.loads((SAMPLES / "kttv_now.json").read_text(encoding="utf-8"))


def owm_now():
    return {"weather": [{"id": 803, "main": "Clouds", "description": "mây cụm", "icon": "04d"}],
            "main": {"temp": 30.2, "feels_like": 34.6, "temp_min": 30, "temp_max": 31, "humidity": 68},
            "wind": {"speed": 4.1, "deg": 90}, "timezone": 25200, "cod": 200}


def owm_days():
    return {"cod": "200", "list": [
        {"dt": int(t.timestamp()), "main": {"temp": temp, "temp_min": temp - 1, "temp_max": temp + 1},
         "weather": [{"id": 500, "icon": "10d"}], "pop": 0.45, "sys": {"pod": "d"}} for i, t, temp in hours() if i % 3 == 0][:40],
        "city": {"timezone": 25200}}


def wapi():
    days = [{"date": (date.today() + timedelta(days=i)).isoformat(),
             "day": {"maxtemp_c": 33.2, "mintemp_c": 24.1, "daily_chance_of_rain": 70 - 20 * i,
                     "condition": {"text": "Mưa", "code": 1183}}} for i in range(3)]
    return {"current": {"temp_c": 32.0, "feelslike_c": 37.4, "humidity": 63, "wind_kph": 13.0, "uv": 7.4, "is_day": 1,
                        "condition": {"text": "Có mây", "code": 1003}}, "forecast": {"forecastday": days}}


def accu_now():
    return [{"WeatherText": "Nhiều mây", "WeatherIcon": 7, "IsDayTime": True, "RelativeHumidity": 65, "UVIndex": 6,
             "Temperature": {"Metric": {"Value": 31.1, "Unit": "C"}},
             "RealFeelTemperature": {"Metric": {"Value": 36.2, "Unit": "C"}},
             "Wind": {"Speed": {"Metric": {"Value": 11.1, "Unit": "km/h"}}}}]


def accu_days():
    return {"DailyForecasts": [
        {"Date": f"{date.today() + timedelta(days=i)}T07:00:00+07:00",
         "Temperature": {"Minimum": {"Value": 24.0}, "Maximum": {"Value": 33.4}},
         "Day": {"Icon": 15, "PrecipitationProbability": 55}, "Night": {"Icon": 35, "PrecipitationProbability": 20}}
        for i in range(5)]}


def accu_hours():
    return [{"EpochDateTime": int(t.timestamp()), "WeatherIcon": 7, "IsDaylight": True, "PrecipitationProbability": 40,
             "Temperature": {"Value": temp + 3}} for i, t, temp in hours() if 0 < i <= 12]


def openmeteo():
    d = [(date.today() + timedelta(days=i)).isoformat() for i in range(7)]
    hs = [x for x in hours() if x[0] < 30]
    local = [t + timedelta(hours=7) for _, t, _ in hs]
    return {"utc_offset_seconds": 25200,
            "current": {"time": "x", "temperature_2m": 30.6, "apparent_temperature": 35.3, "relative_humidity_2m": 67,
                        "is_day": 1, "weather_code": 2, "wind_speed_10m": 12.2, "wind_direction_10m": 62, "uv_index": 7.05, "precipitation_probability": 35},
            "hourly": {"time": [t.strftime("%Y-%m-%dT%H:%M") for t in local], "temperature_2m": [x[2] + 3 for x in hs],
                       "precipitation_probability": [(i * 7) % 90 for i, _, _ in hs], "weather_code": [(2, 80, 3, 95)[i // 6 % 4] for i, _, _ in hs],
                       "is_day": [int(6 <= t.hour < 18) for t in local],
                       "wind_speed_10m": [12.0] * len(hs), "wind_direction_10m": [70] * len(hs)},
            "daily": {"time": d, "weather_code": [80, 95, 61, 3, 0, 1, 2], "temperature_2m_max": [32.9, 32, 31, 33, 34, 29, 26],
                      "temperature_2m_min": [24.2, 24, 23, 23, 24, 20, 17], "precipitation_probability_max": [55, 90, 65, 20, 3, 0, 10]}}


def openmeteo_air():
    return {"current": {"time": "x", "us_aqi": 79, "us_aqi_pm2_5": 79, "us_aqi_pm10": 41, "us_aqi_ozone": 30,
                        "us_aqi_nitrogen_dioxide": 12, "us_aqi_sulphur_dioxide": 9, "us_aqi_carbon_monoxide": 4}}


def stations(search=False):
    """Quanh Hải Phòng: gần nhất thì không có số liệu, kế đó thì đã chết từ hôm trước, thứ ba mới dùng được."""
    now = datetime.now(timezone.utc)
    rows = [(11, "Tram gan nhat (tat)", 20.861, 106.681, "-", 0), (12, "Tram cu", 20.87, 106.69, "55", 30),
            (13, "Le Hong Phong, Hai Phong", 20.845, 106.72, "142", 1), ("A77", "hanh lang (cong dong)", 20.90, 106.60, "97", 0)]
    out = []
    for uid, name, lat, lon, aqi, age in rows:
        t = now - timedelta(hours=age)
        if search:
            out.append({"uid": uid, "aqi": aqi, "time": {"vtime": int(t.timestamp())}, "station": {"name": name, "geo": [lat, lon]}})
        else:
            stamp = (t + timedelta(hours=7)).strftime("%Y-%m-%dT%H:%M:%S+07:00")
            out.append({"lat": lat, "lon": lon, "uid": uid, "aqi": aqi, "station": {"name": name, "time": stamp}})
    return {"status": "ok", "data": out}


class Mock:
    """State đổi được giữa các kịch bản; mọi yêu cầu nhận được nằm trong `log`."""

    def __init__(self):
        self.now, self.days, self.air = google_now(), google_days(), air()
        self.air_plan = "city"  # "station": key được xem từng trạm
        self.yr, self.warn, self.aqi = yr, "", None
        self.hazard, self.mask_ok = (-1, -1, None), True
        self.down = set()  # máy chủ đang trả lỗi 500
        self.log = []  # (máy chủ, đường dẫn đầy đủ, header)
        mock = self

        class Handler(BaseHTTPRequestHandler):
            def log_message(self, *_):
                pass

            def do_GET(self):
                _, host, rest = self.path.split("/", 2)
                mock.log.append((host, "/" + rest, dict(self.headers)))
                code, body = mock.answer(host, "/" + rest, self.headers)
                raw = json.dumps(body, ensure_ascii=False, indent=1).encode()
                self.send_response(code)
                self.send_header("Content-Type", "application/json; charset=UTF-8")
                self.send_header("Content-Length", str(len(raw)))
                self.end_headers()
                self.wfile.write(raw)

        self.server = ThreadingHTTPServer(("127.0.0.1", PORT), Handler)
        threading.Thread(target=self.server.serve_forever, daemon=True).start()

    def close(self):
        self.server.shutdown()
        self.server.server_close()

    def answer(self, host, path, headers):
        url = urlsplit(path)
        q = {k: v[0] for k, v in parse_qs(url.query).items()}
        if host in self.down:
            return 500, {}
        if host == "weather.googleapis.com":
            if headers.get("X-Goog-Api-Key") != KEYS["google"]:
                return 400, {"error": {"code": 400, "status": "INVALID_ARGUMENT",
                                       "message": "API key not valid. Please pass a valid API key."}}
            if "forecast/hours" in url.path:
                return 200, google_hours()
            return 200, self.days if "forecast/days" in url.path else self.now
        if host == "dataservice.accuweather.com":
            if q.get("apikey") != KEYS["accuweather"]:
                return 401, {"Code": "Unauthorized", "Message": "Api Authorization failed"}
            if "geoposition" in url.path:
                return 200, {"Key": "353981", "LocalizedName": "x"}
            if not url.path.endswith("/353981"):
                return 400, {}
            if "12hour" in url.path:
                return 200, accu_hours()
            return 200, accu_now() if "currentconditions" in url.path else accu_days()
        if host == "api.openweathermap.org":
            if q.get("appid") != KEYS["openweather"]:
                return 401, {"cod": 401, "message": "Invalid API key."}
            return 200, owm_now() if url.path.endswith("/weather") else owm_days()
        if host == "api.weatherapi.com":
            if q.get("key") != KEYS["weatherapi"]:
                return 401, {"error": {"code": 2006, "message": "API key is invalid."}}
            return 200, wapi()
        if host == "api.met.no":
            if "github.com/" not in headers.get("User-Agent", "") or len(q["lat"].split(".")[1]) > 4:
                return 403, {}
            return 200, self.yr()
        if host == "api.open-meteo.com":
            return 200, openmeteo()
        if host == "air-quality-api.open-meteo.com":
            body = openmeteo_air()
            if self.aqi:
                body["current"].update(us_aqi=self.aqi, us_aqi_pm2_5=self.aqi)
            return 200, body
        if host == "khituongvietnam.gov.vn":
            return 200, kttv_now() if "wetherlocal" in url.path else kttv_days(self.warn)
        if host == "m.thoitietnguyhiem.gov.vn":
            if "get_mobile_news" in url.path:
                if "X-Fields" in headers and not self.mask_ok:
                    return 400, {"message": "bad mask"}
                return 200, kttv_news()
            return 200, kttv_app(*self.hazard)
        if host == "api.airvisual.com":
            if q.get("key") != KEYS["airvisual"]:
                return 403, {"status": "fail", "data": {"message": "incorrect_api_key"}}
            if "station" in url.path:
                if self.air_plan == "city":
                    return 403, {"status": "fail", "data": {"message": "feature_not_available"}}
                if url.path.endswith("/stations"):
                    return 200, {"status": "success", "data": [{"location": {}, "station": s} for s in ("hanh lang", "DEEP C III")]}
                one = json.loads(json.dumps(self.air))
                one["data"]["name"] = q.get("station", "Nha Rieng")
                return 200, one
            return 200, self.air
        if host == "api.waqi.info":
            if q.get("token") != KEYS["waqi"]:
                return 200, {"status": "error", "data": "Invalid key"}
            if "bounds" in url.path:
                return 200, stations()
            if "search" in url.path:
                return 200, stations(search=True)
            return 200, {"status": "ok", "data": {"aqi": 142, "dominentpol": "pm25", "city": {"name": "x"}}}
        if host == "maps.googleapis.com":
            return 200, {"status": "OK", "results": [{
                "formatted_address": f"{q['address']}, Lâm Đồng, Việt Nam",
                "geometry": {"location": {"lat": 11.9404, "lng": 108.4583}}}]}
        if host == "geocoding-api.open-meteo.com":
            return 200, {"results": [
                {"name": "Đà Lạt", "latitude": 11.94646, "longitude": 108.44193,
                 "country": "Việt Nam", "admin1": "Lâm Đồng"},
                {"name": "Đà Nẵng", "latitude": 16.06778, "longitude": 108.22083,
                 "country": "Việt Nam", "admin1": "Đà Nẵng"}]}
        return 404, {}


if __name__ == "__main__":
    Mock()
    print(f"Máy chủ giả ở http://127.0.0.1:{PORT}. Ctrl+C để dừng.")
    threading.Event().wait()
