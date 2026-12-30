"""Mỗi test ở đây giữ một lời hứa trong SECURITY.md. Test đỏ thì sửa mã, đừng sửa test."""

import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / "src"
SOURCES = {p.relative_to(SRC).as_posix(): p.read_text(encoding="utf-8") for p in SRC.rglob("*.[ch]")}


def users(pattern):
    return {name for name, text in SOURCES.items() if re.search(pattern, text)}


class Promises(unittest.TestCase):
    def test_one_file_opens_connections(self):
        self.assertEqual(users(r"WinHttp\w+|InternetOpen|WSAStartup|\bsocket\(|URLDownload|IXMLHTTP"), {"win/http.c"})
        self.assertEqual(users(r"\bhttp_get\("), {"app.h", "win/http.c", "app/fetch.c", "app/settings.c", "app/reader.c"})

    def test_every_server_is_known(self):
        hosts = {h for n in ("app/fetch.c", "app/settings.c", "app/reader.c")
                 for h in re.findall(r'(?:http_get|call)\(L"([\w.-]+)"', SOURCES[n])}
        self.assertEqual(hosts, {
            "weather.googleapis.com", "dataservice.accuweather.com", "api.openweathermap.org", "api.weatherapi.com",
            "api.met.no", "khituongvietnam.gov.vn", "m.thoitietnguyhiem.gov.vn", "api.open-meteo.com", "air-quality-api.open-meteo.com", "api.airvisual.com", "api.waqi.info",
            "maps.googleapis.com", "geocoding-api.open-meteo.com"})
        for host in hosts:
            self.assertIn(host, (ROOT / "SECURITY.md").read_text(encoding="utf-8"))

    def test_https_only_and_no_redirects(self):
        real = re.sub(r"#ifdef SIM.*?#else", "", SOURCES["win/http.c"], flags=re.S)
        self.assertEqual(real.count("pWinHttpOpenRequest(c"), 1)
        self.assertIn("WINHTTP_FLAG_SECURE", real)
        self.assertIn("WINHTTP_DISABLE_REDIRECTS", real)
        self.assertEqual(users(r"SECURITY_FLAG_IGNORE|OPTION_SECURITY_FLAGS"), set())

    def test_keys_are_encrypted_on_disk(self):
        self.assertEqual(users(r"CryptProtectData"), {"win/config.c"})
        self.assertEqual(users(r'L"key_'), {"win/config.c"})

    def test_weather_data_is_not_written_to_disk(self):
        for name in ("app/fetch.c", "app/reader.c", "core/parse.c", "core/bulletin.c", "win/http.c"):
            self.assertNotRegex(SOURCES[name], r"CreateFile|fopen|WriteFile")

    def test_no_admin_no_port_no_injection(self):
        self.assertEqual(users(r"HKEY_LOCAL_MACHINE|runas|\blisten\(|\bbind\("), set())
        self.assertEqual(users(r"SetWindowsHook|WriteProcessMemory|CreateRemoteThread|GetAsyncKeyState"), set())
        self.assertIn('level="asInvoker"', (SRC / "res" / "app.manifest").read_text(encoding="utf-8"))


if __name__ == "__main__":
    unittest.main()
