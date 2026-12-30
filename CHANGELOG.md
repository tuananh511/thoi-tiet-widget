# Nhật ký thay đổi

Phiên bản theo [SemVer](https://semver.org/lang/vi/).

## 0.1.0 - bản thử

Bản đầu tiên. Đã chạy tạm ổn trên máy Windows của tác giả, chưa thử hết từng nguồn và từng tình huống.

- Widget thời tiết trên nền desktop, một file `.exe` khoảng 290 KB, không cần cài thêm gì. Lúc nghỉ không tốn CPU.
- **Chín nguồn**, tích nguồn nào hiện nguồn đó: Google, AccuWeather, OpenWeather, WeatherAPI, Open-Meteo, Yr, KTTV Việt Nam, AirVisual, AQICN. Open-Meteo, Yr và KTTV không cần API key.
- **Nguồn chính** cho số lớn, các nguồn còn lại mỗi nguồn một dòng để so sánh.
- **Dự báo** 24 giờ tới và tối đa 7 ngày, bấm để thu gọn.
- **Hướng gió**: la bàn, tốc độ, cấp gió, và gió đó thường mang theo gì ở vùng đó, mùa đó.
- **Nhận định**: vài câu giải thích sắp tới có gì, nên chuẩn bị gì. Chạy bằng luật trên máy, không gọi AI.
- **KTTV Việt Nam**: cảnh báo thời tiết nguy hiểm, nguy cơ lũ quét, sạt lở, dông sét tại vị trí của bạn, và bản tin chính thức bấm là đọc. KTTV không công bố bảng mã nguy cơ, nên widget ghi nguyên mã họ gửi thay vì tự đoán mức.
- **AQI** từ một hoặc nhiều nguồn, cùng thang của EPA Mỹ. Chọn được trạm đo.
- **Báo rõ khi có lỗi**: mất Internet, nguồn hỏng, số đã cũ.
- Tìm vị trí theo tên, toạ độ hoặc link Google Maps.
- Chữ dùng font Inter, vẽ mịn kiểu macOS.
- API key được mã hoá bằng Windows. Có nút xoá dữ liệu trên máy.
