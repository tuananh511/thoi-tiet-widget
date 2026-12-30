# Cách hoạt động và rủi ro

ThoiTiet là công cụ cá nhân, viết phần lớn bằng AI ("vibe code"), chia sẻ miễn phí. **Không có công ty nào đứng sau, chưa ai kiểm định bảo mật, và không có bảo hành.** Trang này để bạn hiểu rõ rồi tự quyết định có dùng hay không.

## Ứng dụng hoạt động thế nào

1. Bạn chọn vị trí, nguồn và nhập API key. Key được mã hoá bằng Windows (DPAPI) và cất ở `%LOCALAPPDATA%\ThoiTietWidget\config.ini`. Vị trí nằm cùng file, **không mã hoá**.
2. Tới giờ, ứng dụng mở một tiến trình con, gọi thẳng tới từng nguồn đã bật qua HTTPS, rồi tiến trình con thoát.
3. Số liệu và bản tin chỉ nằm trong RAM. Không có nhật ký, không có bản lưu.
4. Hộp **Nhận định** được ghép câu bằng luật trong `src/core/explain.c`, ngay trên máy. Không có AI, không gửi gì thêm.

Ứng dụng không có máy chủ, không thống kê, không tự kiểm tra cập nhật, không đọc vị trí của Windows, không mở cổng, không đọc bàn phím.

## Ứng dụng nói chuyện với ai

Chỉ những máy chủ này, và chỉ nguồn bạn bật. Mỗi nơi nhận được toạ độ bạn chọn, địa chỉ IP của bạn, và key của riêng nó.

| Khi nào | Máy chủ |
|---|---|
| Google | `weather.googleapis.com` |
| AccuWeather | `dataservice.accuweather.com` |
| OpenWeather | `api.openweathermap.org` |
| WeatherAPI | `api.weatherapi.com` |
| Open-Meteo | `api.open-meteo.com`, `air-quality-api.open-meteo.com` |
| Yr | `api.met.no` |
| KTTV | `khituongvietnam.gov.vn` và `m.thoitietnguyhiem.gov.vn` (cơ quan khí tượng quốc gia) |
| AirVisual | `api.airvisual.com` |
| AQICN | `api.waqi.info` |
| Bấm **Tìm** vị trí | `maps.googleapis.com` nếu đã nhập key Google, và `geocoding-api.open-meteo.com` khi Google không trả lời được |

Nút **Lấy key** và menu **Mở trang chính thức** mở trang web bằng trình duyệt. Ứng dụng không đi theo chuyển hướng, nên key không bị dẫn sang máy chủ khác.

## Trường hợp xấu có thể xảy ra

| Chuyện gì | Hậu quả với bạn | Làm gì |
|---|---|---|
| **Lộ API key** | Người khác tiêu hạn mức. Với Google và AccuWeather có thể **thành tiền thật** | Thu hồi key ở trang của nguồn. Đặt giới hạn trước, theo [docs/SOURCES.md](docs/SOURCES.md#google) |
| **Máy tính nhiễm mã độc** | Lấy được key và vị trí, vì mã độc chạy bằng tài khoản của bạn cũng nhờ Windows giải mã được | Diệt mã độc, thu hồi các key |
| **Tải nhầm `ThoiTiet.exe` giả** | Nặng nhất: một file `.exe` làm được mọi thứ tài khoản Windows của bạn làm được | Chỉ tải ở trang Releases của repo này |
| **Chọn đúng toạ độ nhà** | Các nguồn biết toạ độ đó, và ai đọc được `config.ini` cũng biết | Chọn tên quận hay thành phố, số liệu gần như không đổi |
| **Mạng công ty soi HTTPS** | Người quản trị thấy key. Trừ Google, các nguồn nhận key ngay trong địa chỉ | Dùng nguồn không cần key |
| **Số liệu sai hoặc cũ** | Ướt mưa, hoặc tệ hơn nếu bạn tin nó lúc có bão | Widget ghi giờ cập nhật và làm mờ số cũ. Chuyện an toàn thì xem cơ quan khí tượng |
| **Thiếu cảnh báo thiên tai** | Khối đỏ không hiện vì KTTV chưa cập nhật, máy chủ hỏng, hoặc họ đổi định dạng, mà bạn tưởng là an toàn | Đừng coi widget là hệ thống cảnh báo. Xem nchmf.gov.vn, VNDMS và chính quyền địa phương |
| **Nguồn đổi API hoặc giá** | Dòng của nguồn đó báo lỗi, nguồn khác vẫn chạy | Bỏ chọn nguồn đó, hoặc cập nhật bản mới |

## Tự kiểm tra

- [`src/win/http.c`](src/win/http.c) là file duy nhất mở kết nối, [`src/win/config.c`](src/win/config.c) là nơi cất key. `tests/test_security.py` giữ các lời hứa ở trang này.
- Muốn chắc `.exe` được build từ repo này: `gh attestation verify .\ThoiTiet.exe --repo tuananh511/thoi-tiet-widget` (cần [GitHub CLI](https://cli.github.com)).

Thấy lỗi thì mở issue. **Đừng dán API key hay `config.ini`.**
