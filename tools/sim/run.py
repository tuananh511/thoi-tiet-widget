"""Chạy widget thật với máy chủ giả, qua từng tình huống, kiểm tra và chụp ảnh.

    python tools/sim/run.py [thư mục ảnh, mặc định sim-out]

Windows chạy thẳng. Linux cần Wine và một màn hình (xvfb-run).
Ảnh là đúng vùng hình widget đưa cho Windows, đặt lên một nền vẽ.
"""

import os
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools"), str(ROOT / "tools" / "sim")]
import build  # noqa: E402
import mock_api as api  # noqa: E402

WINE = [] if sys.platform == "win32" else ["wine"]
SHOT = "shot.bgra"
failures = []
PLACE = ("10.776900", "106.700900", "TP. Hồ Chí Minh")


def check(name, ok):
    print(f"  {'đạt ' if ok else 'HỎNG'} {name}")
    if not ok:
        failures.append(name)


def png(raw: bytes, out: Path, pad=20):
    w, h = struct.unpack("<ii", raw[:8])
    px, rows = raw[8:], []
    for y in range(-pad, h + pad):
        row = bytearray([0])
        for x in range(-pad, w + pad):
            t = (x + y + 2 * pad) / (w + h + 4 * pad)
            c = [int(92 + 90 * t), int(126 + 60 * t), int(150 + 20 * t)]
            if 0 <= x < w and 0 <= y < h:
                b, g, r, a = px[(y * w + x) * 4:(y * w + x) * 4 + 4]
                c = [min(255, v + c[i] * (255 - a) // 255) for i, v in enumerate((r, g, b))]
            row += bytes(c)
        rows.append(bytes(row))
    chunk = lambda t, d: struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d))  # noqa: E731
    out.write_bytes(b"\x89PNG\r\n\x1a\n"
                    + chunk(b"IHDR", struct.pack(">IIBBBBB", w + 2 * pad, h + 2 * pad, 8, 2, 0, 0, 0))
                    + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))
    return w, h


class Sim:
    def __init__(self, exe: Path, out: Path):
        self.exe, self.out = exe, out
        self.shot = out / SHOT

    def tool(self, *args):
        subprocess.run([*WINE, str(self.exe), *args], check=False, timeout=60, stderr=subprocess.DEVNULL)

    def run(self, name, weather="", aqi="", keys=None, dpi=96, place=PLACE, main="auto", extra=(), cut=None, forecast=2):
        """Mở widget, chờ nó vẽ xong lần cuối, chụp rồi tắt. Trả về kích thước."""
        print(name)
        self.shot.unlink(missing_ok=True)
        if place:
            used = [s for s in dict.fromkeys(f"{weather},{aqi}".split(",")) if s in api.KEYS]
            given = {n: (keys or {}).get(n, api.KEYS[n] if n in used else "") for n in api.KEYS}
            lat, lon, label = place
            self.tool("--sim-set", "|".join([f"lat={lat}", f"lon={lon}", f"name={label}", f"weather={weather or '-'}",
                                              f"aqi={aqi or '-'}", f"main={main}", f"forecast={forecast}",
                                              *extra] + [f"key:{n}={k}" for n, k in given.items()]))
        env = {**os.environ, "SIM_SHOT": SHOT, "SIM_DPI": str(dpi), **({"SIM_TICK": "4000"} if cut else {})}
        p = subprocess.Popen([*WINE, str(self.exe)], cwd=self.out, env=env, stderr=subprocess.DEVNULL)
        end, seen, still = time.time() + 45, None, 0
        while time.time() < end and still < 12:  # hình đứng yên 3 giây là xong
            time.sleep(.25)
            now = self.shot.read_bytes() if self.shot.exists() else None
            still = still + 1 if now and now == seen else 0
            seen = now
            if cut and still == 6:  # có số liệu rồi mới rút mạng
                cut()
                cut, still = None, -14
        self.alive = p.poll() is None
        p.terminate()
        p.wait()
        check("vẽ được và không tự thoát", bool(seen) and self.alive)
        return png(seen, self.out / f"{name}.png") if seen else (0, 0)


def main() -> int:
    out = Path(sys.argv[1] if len(sys.argv) > 1 else "sim-out").resolve()
    out.mkdir(exist_ok=True)
    exe = build.build(sim=True)
    s = Sim(exe, out)
    every = "google,accuweather,openweather,weatherapi,yr,openmeteo,airvisual"
    owner = {"weather.googleapis.com": "google", "dataservice.accuweather.com": "accuweather",
             "api.openweathermap.org": "openweather", "api.weatherapi.com": "weatherapi",
             "api.airvisual.com": "airvisual", "api.waqi.info": "waqi"}

    def hosts():
        found = sorted(h for h, _, _ in m.log)
        m.log.clear()
        return found

    s.tool("--sim-wipe")  # bắt đầu từ máy sạch
    m = api.Mock()
    full = s.run("mac-dinh", "yr,openmeteo", "openmeteo")
    check("mặc định chạy được không cần key", hosts() == ["air-quality-api.open-meteo.com", "api.met.no", "api.open-meteo.com"])
    check("có hàng dự báo", full[0] == 320 and full[1] > 220)
    s.run("google-airvisual", "google", "airvisual")
    check("chỉ gọi nguồn được chọn", hosts() == ["api.airvisual.com"] * 2 + ["weather.googleapis.com"] * 3)
    s.run("tat-ca", every, "openmeteo,airvisual,waqi")
    check("key chỉ tới đúng chủ của nó", all(
        (key in path or key in str(head)) <= (owner.get(host) == name)
        for host, path, head in m.log for name, key in api.KEYS.items()))
    check("key Google không nằm trong địa chỉ", all(api.KEYS["google"] not in p for _, p, _ in m.log))
    check("đủ tám nguồn, mười sáu lời gọi", len(hosts()) == 16)
    s.run("tat-ca-lan-hai", every, "openmeteo,airvisual,waqi")
    check("mã địa điểm AccuWeather được nhớ lại", len(hosts()) == 15)
    s.run("chinh-la-accuweather", "google,accuweather,yr", "waqi", main="accuweather")
    s.run("chi-aqi", "", "openmeteo,waqi")

    m.now = api.google_now("THUNDERSTORM", "Mưa dông", 26, 29, 94, 90, 22, 0)
    m.days, m.air = api.google_days(("THUNDERSTORM", "RAIN", "HEAVY_RAIN", "FOG", "WINDY")), api.air(38, "p1")
    s.run("mua-dong", "google", "airvisual")
    m.now = api.google_now("CLEAR", "Trời quang", 19, 19, 81, 0, 6, 0, day=False)
    m.days, m.air = api.google_days(("CLEAR", "CLEAR", "MOSTLY_CLOUDY", "LIGHT_RAIN", "SNOW"), 24, 15), api.air(168)
    s.run("ban-dem", "google,openweather", "airvisual", place=("11.940400", "108.458300", "Đà Lạt"))
    m.now = api.google_now("SNOW", "Tuyết rơi dày kèm gió giật mạnh", -12.6, -21, 100, 100, 104, 0)
    m.days, m.air = api.google_days(("SNOW",) * 5, -10, -25), api.air(312)
    s.run("am-do-va-chu-dai", "google", "airvisual",
          place=("47.9", "106.9", "Một cái tên địa điểm rất dài không thể nào hiện hết được"))
    m.now, m.days, m.air = api.google_now(), api.google_days(), api.air()
    big = s.run("man-hinh-150", "google,yr,openmeteo", "airvisual", dpi=144)
    check("tỉ lệ 150% thì to gấp rưỡi", big[0] == 480)

    hp = ("20.8600", "106.6800", "Hải Phòng")
    s.run("tram-aqicn-tu-dong", "openmeteo", "waqi", place=hp, extra=["waqi_station="])
    check("bỏ qua trạm không có số liệu và trạm đã chết, hỏi đúng trạm sống", any("/feed/@13/" in p for _, p, _ in m.log))
    s.run("tram-aqicn-da-chon", "openmeteo", "waqi", place=hp, extra=["waqi_station=A77~20.9~106.6~hanh lang (cong dong)"])
    m.yr, m.aqi = api.yr_real, 118
    m.log.clear()
    s.run("hai-phong-so-that", "yr,kttv", "openmeteo", place=hp, extra=["waqi_station="])
    app = [(p, h) for host, p, h in m.log if host == "m.thoitietnguyhiem.gov.vn"]
    check("hỏi nguy cơ một lần, và chỉ xin tiêu đề bản tin", len(app) == 2 and "/20.8600/106.6800" in app[0][0]
          and app[1][1].get("X-Fields", "").startswith("items{News_Tittle"))
    m.hazard, m.mask_ok = (3, -1, "Cao"), False
    m.log.clear()
    s.run("nguy-co-tai-cho", "yr,kttv", "", place=hp)
    check("máy chủ không nhận bộ lọc thì xin cả bản tin", sum("get_mobile_news" in p for _, p, _ in m.log) == 2)
    m.hazard, m.mask_ok = (-1, -1, None), True
    m.down = {"m.thoitietnguyhiem.gov.vn"}
    s.run("khong-doc-duoc-nguy-co", "yr,kttv", "", place=hp)
    m.down = set()
    m.warn = "Đề phòng gió giật mạnh trên vịnh Bắc Bộ"
    s.run("canh-bao-kttv", "yr,kttv", "", place=hp)
    m.log.clear()
    s.run("kttv-ngoai-viet-nam", "openmeteo,kttv", "", place=("35.68", "139.69", "Tokyo"))
    check("ngoài Việt Nam thì không hỏi nguy cơ", "m.thoitietnguyhiem.gov.vn" not in hosts())
    m.yr, m.aqi, m.warn = api.yr, None, ""
    m.air_plan = "station"
    m.log.clear()
    s.run("tram-airvisual-da-chon", "openmeteo", "airvisual", place=hp, extra=["waqi_station=", "airvisual_station=hanh lang~Haiphong~Hai Phong~Vietnam"])
    check("hỏi đúng trạm đã chọn", any("station=hanh%20lang" in p for _, p, _ in m.log))
    m.air_plan = "city"
    s.run("du-bao-gon", "openmeteo", "openmeteo", forecast=1, extra=["airvisual_station="])
    s.run("du-bao-muon", "airvisual,yr", "airvisual", main="airvisual")
    s.run("khong-co-du-bao", "airvisual", "airvisual")

    bad = {n: "sai" for n in api.KEYS}
    s.run("sai-key", every, "airvisual,waqi", keys=bad)
    s.run("chua-co-key", "google,yr", "airvisual", keys={"google": "", "airvisual": ""})
    m.down = {"weather.googleapis.com", "air-quality-api.open-meteo.com"}
    s.run("google-hong", "google,openmeteo", "openmeteo")
    m.down = set()
    s.run("mat-mang-giua-chung", "yr,openmeteo", "openmeteo", cut=m.close)
    s.run("mat-mang", "yr,openmeteo", "openmeteo")

    s.tool("--sim-wipe")
    s.run("chua-cai-dat", place=None)
    s.tool("--sim-wipe")
    s.shot.unlink(missing_ok=True)

    print(f"Ảnh ở {out}")
    print("HỎNG: " + "; ".join(failures) if failures else "Đạt hết")
    return bool(failures)


if __name__ == "__main__":
    sys.stdout.reconfigure(encoding="utf-8")
    sys.exit(main())
