# Tiến độ

Cập nhật: 2026-12-30. Phiên bản: 0.1.0. Nền tảng: Windows 10 (1607) trở lên và 11, 64-bit.

## Tình trạng một câu

Bản đầu tiên, chưa đưa lên GitHub. Chủ repo đã chạy trên máy mình và báo tạm ổn (30/12/2026), chưa nói rõ đã thử những nguồn và tình huống nào. **Việc còn lại trước khi đổi `bản thử` thành ngày: đi hết `docs/TESTING_WINDOWS.md`.**

## Đã kiểm chứng

| Điều | Bằng cách nào |
|---|---|
| Đọc JSON của chín nguồn, lỗi từng nguồn, JSON bị cắt ngang, gộp giờ thành ngày, toạ độ và link | `tests/test_core.c`, hơn 4.000 kiểm tra, trong Wine 9 |
| Hai mươi bảy tình huống: đủ nguồn, thiếu key, sai key, nguồn hỏng, mất mạng lúc mở và giữa chừng, chọn trạm, dự báo mượn, chữ dài, âm độ, 150% | `tools/sim/run.py` trong Wine 9, đã nhìn ảnh |
| Bộ đọc của KTTV và AQI Open-Meteo khớp câu trả lời thật; Yr khớp tên trường và đơn vị | Mở thẳng địa chỉ API bằng trình duyệt ngày 30/12/2026, lưu mẫu ở `tests/samples` |
| Bộ đọc nguy cơ (lúc không có cảnh báo) và bản tin khớp câu trả lời thật của app KTTV; `khituongvietnam.gov.vn` nhận `User-Agent` của widget | Chủ repo gọi bằng `curl` từ Việt Nam ngày 30/12/2026, mẫu ở `tests/samples` (bản tin đã cắt ngắn) |
| Key chỉ tới đúng máy chủ của nó, chỉ gọi nguồn được chọn, nhớ mã địa điểm AccuWeather | `tools/sim/run.py`, xem nhật ký của máy chủ giả |
| Cài đặt, tìm vị trí, bật tắt nguồn trong menu, đổi nguồn chính, kéo, mở lần hai, xoá sạch dữ liệu, chọn trạm AQICN, thu gọn dự báo, mở bản tin và đổi bản tin | Bấm chuột thật trong Wine 9 |
| Lúc nghỉ 45 đến 60 giây: 0 nhịp CPU, 0 lần thức dậy, 1 luồng, khoảng 5,9 MB RAM riêng, không nạp `winhttp`, `crypt32`, `shell32`, `comctl32` | `/proc` trong Wine 9, **không phải Windows thật** |
| Các lời hứa về an toàn | `tests/test_security.py`. Do chính tác giả viết, **không phải kiểm định độc lập** |

## Chưa kiểm chứng

- [ ] **Widget gọi thẳng máy chủ thật, từng nguồn một.** Máy viết mã không ra được các địa chỉ này. Cấu trúc JSON lấy từ tài liệu (Google, và một phần Open-Meteo) và hiểu biết sẵn có (các nguồn còn lại).
- [ ] **AccuWeather nhận key ở đâu.** Tài liệu công khai không nói rõ, đang gửi cả header `Authorization` lẫn tham số `apikey`.
- [ ] Ô cảnh báo `Weather_War` của KTTV: chưa thấy lần nào có chữ, nên chưa biết trông ra sao.
- [ ] **Mã nguy cơ của app KTTV lúc có cảnh báo thật**: chưa thấy lần nào, không có tài liệu. Widget chép nguyên mã. Gặp thì so với app của họ rồi bổ sung.
- [ ] Bộ lọc `X-Fields` của app KTTV (để chỉ tải tiêu đề bản tin): `swagger.json` có ghi, chưa thử thật. Bị từ chối thì widget tự tải cả bản tin.
- [ ] Luật mùa gió và Nhận định do AI viết từ kiến thức chung, **chưa có người ngành khí tượng xem**.
- [ ] **Danh sách trạm của AQICN** (`/v2/map/bounds`, `/search`), nhất là mã của trạm cộng đồng.
- [ ] **Key AirVisual miễn phí có xem được từng trạm không.** Các trang của IQAir ghi khác nhau.
- [ ] Dự báo theo giờ của Google, AccuWeather, WeatherAPI.
- [ ] Đường dẫn tìm địa điểm và thời tiết hiện tại của AccuWeather trên cổng mới.
- [ ] `Win+D`, Explorer khởi động lại, nhiều màn hình, đổi tỉ lệ màn hình, ngủ rồi thức: Wine không có những thứ này.
- [ ] RAM và CPU trên Windows thật.
- [ ] Chữ vẽ trên Windows thật có giống ảnh chụp trong Wine không. Hộp thoại Cài đặt vẫn dùng Segoe UI của Windows.
- [ ] GitHub Actions: build bằng gcc trên máy Windows của GitHub, tự tạo release.
- [ ] Phần mềm diệt virus phản ứng thế nào với `.exe` nhỏ, chưa ký.

## Hạn chế đã biết

- Mỗi lần chỉ một vị trí.
- Chỉ độ C và km/h, chỉ tiếng Việt.
- Yr ngoài Bắc Âu không cho khả năng mưa theo phần trăm, và không có "cảm giác như".
- OpenWeather và Yr để trống cao/thấp của hôm nay.
- Múi giờ dùng để chia ngày cho Yr được ước theo kinh độ khi vị trí ở xa máy bạn.
- AirVisual với key miễn phí thường chỉ là số chung của thành phố.

## Việc tiếp theo, theo thứ tự

1. **Thử trên Windows với nguồn thật**, sửa những gì vỡ, đánh dấu danh sách trên.
2. Thay JSON trong `tools/sim/mock_api.py` bằng cấu trúc chụp từ máy chủ thật, đã bỏ key.
3. Bật quét bí mật (secret scanning) trong phần cài đặt repo trên GitHub.
4. Bổ sung ý nghĩa mã nguy cơ khi có mẫu lúc đang cảnh báo. Có thể dùng thêm dự báo 3 giờ một mốc của app KTTV, đã có hướng gió đúng.
5. Tuỳ chọn viết lại Nhận định bằng AI. Chủ repo để sau, thử bản này đã: gửi các ý đã tính sẵn, AI chỉ diễn đạt, và kiểm lại mọi con số trước khi hiện.
6. Nhiều vị trí, đổi nhanh trong menu.

## Quyết định đã chốt

| Quyết định | Vì sao |
|---|---|
| C và Win32 thuần, không .NET, Electron, WebView | Yêu cầu số một là ít tốn tài nguyên |
| Tải mạng trong tiến trình con | Thư viện mạng chiếm nhiều RAM hơn cả widget, và chỉ cần vài giây mỗi nửa giờ |
| Bật sẵn Open-Meteo và Yr | Mở lên là có số, không phải đăng ký gì |
| Tích để chọn nguồn, kèm một nguồn chính | Người dùng muốn nhiều nguồn đông người dùng và tự chọn nguồn hiện |
| Không có The Weather Channel, MSN | Không có API công khai cho cá nhân dùng lâu dài, và không cào trang web |
| Nhúng Inter thay vì SF Pro | Giấy phép của Apple không cho kèm SF Pro vào phần mềm Windows. Inter là font mở, dáng gần giống |
| Nhận định bằng luật, không AI | Chạy ngoại tuyến, không tốn lượt gọi, không bịa số. AI nếu có thì chỉ để viết cho mượt |
| Không đọc số liệu của VNDMS | Máy chủ từ chối yêu cầu không đến từ trang của họ. Không giả làm trang đó |
| Không lưu số liệu ra đĩa | Google không cho lưu lại tuỳ ý, và mở lên tải lại chỉ mất vài giây |
