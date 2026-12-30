# ThoiTiet

Widget thời tiết và chất lượng không khí trên desktop Windows, siêu nhẹ, tự chọn nguồn dữ liệu.

*A tiny native Win32 desktop weather widget for Windows. Pick your sources: Google, AccuWeather, OpenWeather, WeatherAPI, Open-Meteo, Yr, Vietnam's national forecast centre, AirVisual, AQICN. Vietnamese UI.*

![Số thật của Hải Phòng tối 30/12/2026](docs/images/hai-phong-so-that.png) ![Bật tất cả nguồn để so sánh](docs/images/tat-ca.png)

> Ảnh chụp từ chính ứng dụng chạy với máy chủ giả, số liệu là bịa, trừ ảnh Hải Phòng (thời tiết thật của Yr và KTTV tối 30/12/2026, AQI là bịa).

**Trạng thái: 0.1.0, bản thử đầu tiên.** Đã chạy tạm ổn trên máy của tác giả, chưa thử hết từng nguồn. Xem [PROGRESS.md](PROGRESS.md).

## Có gì

| | |
|---|---|
| Chọn nguồn | Chín nguồn, tích nguồn nào hiện nguồn đó. Một nguồn làm chính, các nguồn khác mỗi nguồn một dòng để so sánh |
| Chạy ngay | Open-Meteo, Yr và KTTV Việt Nam không cần API key. Các nguồn khác nhập key của bạn |
| Vị trí tuỳ ý | Tìm theo tên, dán toạ độ hoặc link Google Maps |
| Gió | Hướng, tốc độ, cấp gió, và gió đó thường mang theo thời tiết gì |
| Nhận định | Vài câu dễ hiểu suy ra từ số liệu, bằng luật trên máy, không gọi AI |
| Cảnh báo | Của KTTV cho đúng vị trí: thời tiết nguy hiểm, lũ quét, sạt lở, dông sét, khi có |
| Bản tin | Tiêu đề bản tin mới nhất của KTTV, bấm để đọc trọn phần chữ |
| Dự báo | 24 giờ tới và 7 ngày, bấm để thu gọn |
| Không khí | AQI từ Open-Meteo, AirVisual, AQICN, cùng thang của EPA Mỹ. Chọn được trạm đo |
| Nói rõ khi có lỗi | Mất Internet, nguồn hỏng, số đã cũ: đều ghi ra, kèm giờ của số liệu |
| Nằm trên nền | Kéo thả, khoá vị trí, hoặc cho luôn nổi trên cùng |

## Nhẹ tới đâu

- Một file `.exe` khoảng 290 KB (kể cả font), không cần .NET, WebView hay trình duyệt ngầm.
- Tiến trình chính vẽ một lần rồi **ngủ hẳn tới lần cập nhật sau**. Đo 60 giây lúc nghỉ trong Wine: 0 nhịp CPU, 0 lần thức dậy, 1 luồng, khoảng 6 MB RAM riêng. Chưa đo trên Windows thật.
- Việc tải mạng nằm ở một tiến trình con chạy vài giây rồi thoát, nên thư viện mạng và mã hoá không nằm lại trong RAM.

## Cài đặt

Cần Windows 10 (1607) trở lên hoặc 11, 64-bit. Không cần quyền quản trị.

1. Tải `ThoiTiet.exe` ở [Releases](../../releases), để vào một thư mục cố định, bấm đúp.
2. Gõ tên nơi muốn xem, bấm **Tìm**, chọn trong danh sách.
3. Tích các nguồn muốn hiện. Dán API key cho nguồn cần key, nút **Lấy key** mở đúng trang.
4. **Lưu**. Nhấp phải vào widget để đổi nguồn, chọn nguồn chính, hoặc bật **Khởi động cùng Windows**.

**Từng nguồn cần gì, có mất tiền không: [docs/SOURCES.md](docs/SOURCES.md).** Windows cảnh báo, cập nhật, không có số liệu: [docs/INSTALL.md](docs/INSTALL.md).

## Đọc trước khi dùng

Công cụ cá nhân, viết phần lớn bằng AI, chia sẻ miễn phí và **không bảo hành**.

- Ứng dụng gửi **toạ độ bạn chọn** tới từng nguồn bạn bật, và không gửi đi đâu khác. Không có máy chủ riêng, không thống kê.
- API key được mã hoá bằng Windows rồi cất trên máy bạn.
- **Key của Google và AccuWeather có thể gắn với thẻ thanh toán.** Lộ key là người khác tiêu hạn mức của bạn. Hãy đặt giới hạn, theo [docs/SOURCES.md](docs/SOURCES.md#google).
- **Nhận định là máy suy ra, không phải bản tin.** Bão lũ thì xem cơ quan khí tượng, có sẵn trong menu **Mở trang chính thức**. Không thấy cảnh báo trên widget không có nghĩa là an toàn.

Các trường hợp xấu và cách xử lý: [SECURITY.md](SECURITY.md).

## Gỡ

**Cài đặt > Xoá dữ liệu trên máy**, rồi xoá `ThoiTiet.exe`. Gỡ tay và cách kiểm tra đã sạch: [docs/UNINSTALL.md](docs/UNINSTALL.md).

## Build

Cần Python 3.10 trở lên và gcc của mingw-w64 (Windows: [w64devkit](https://github.com/skeeto/w64devkit/releases) hoặc MSYS2; Ubuntu: `apt install gcc-mingw-w64-x86-64`). Không có thư viện nào phải tải.

```sh
python tools/build.py            # dist/ThoiTiet.exe
python tools/check.py            # test
python tools/sim/run.py          # chạy widget với máy chủ giả, chụp ảnh vào sim-out
```

## Phát triển tiếp

Bắt đầu từ [AGENTS.md](AGENTS.md): dùng được cho cả người mới lẫn AI ở phiên làm việc khác.

| Tài liệu | Trả lời câu hỏi |
|---|---|
| [PROGRESS.md](PROGRESS.md) | Đang ở đâu, còn gì chưa kiểm chứng, làm gì tiếp |
| [SECURITY.md](SECURITY.md) | Ứng dụng nói chuyện với ai, chuyện xấu nào có thể xảy ra |
| [docs/SOURCES.md](docs/SOURCES.md) | Từng nguồn: lấy key, giá, hạn mức, điều khoản |
| [docs/INSTALL.md](docs/INSTALL.md) | Cài, cập nhật, xử lý lỗi, các mục trong `config.ini` |
| [docs/UNINSTALL.md](docs/UNINSTALL.md) | Gỡ sạch |
| [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) | Mã chia thế nào và vì sao |
| [docs/TESTING_WINDOWS.md](docs/TESTING_WINDOWS.md) | Các bước thử trên máy thật |
| [docs/RELEASING.md](docs/RELEASING.md) | Phát hành tự động khi push lên `main` |

## Giấy phép

[MIT](LICENSE). Font nhúng là [Inter](https://github.com/rsms/inter), theo [SIL OFL 1.1](src/res/fonts/OFL-Inter.txt). Dữ liệu thời tiết thuộc về từng nguồn, theo điều khoản của họ. Dự án không liên quan tới Google, AccuWeather, IQAir hay nguồn nào khác.
