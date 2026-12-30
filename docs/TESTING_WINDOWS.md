# Thử trên Windows

Chủ repo đã chạy trên máy mình và báo tạm ổn, chưa đi qua từng bước dưới đây. Trong Wine với máy chủ giả thì mọi thứ đã đạt, nên ở đây tập trung vào những gì Wine không trả lời được.

## Nguồn thật

1. Mở lần đầu, chọn thành phố của bạn, giữ mặc định, **Lưu**. Open-Meteo và Yr phải có số trong vài giây.
2. Thêm từng key một. Mỗi nguồn: so với trang web của chính nó, lệch không quá 1 đến 2 độ, biểu tượng hợp lý.
3. AccuWeather: xem key có được nhận không. Cách gửi key là **phỏng đoán**, xem `accu` trong `src/app/fetch.c`.
4. Nhập sai một key: chỉ dòng đó báo lỗi.
5. Trạm AQI ở Hải Phòng: AQICN tự chọn trạm nào, danh sách ở nút **Trạm…** có khớp trang aqicn.org không. AirVisual báo được hay không được xem trạm. Ghi lại vào `PROGRESS.md`.
6. Dự báo theo giờ và 7 ngày của từng nguồn: khớp trang web của họ, giờ không lệch múi.
7. Rút mạng khi đang có số: có dòng báo. Mở widget lúc không có mạng: có màn hình "Không có Internet". Cắm lại: có số trong khoảng nửa phút.
8. KTTV: tên trạm và số có khớp trang khituongvietnam.gov.vn không. Hướng gió có hợp với bên ngoài không.
9. Bản tin KTTV: có dòng tiêu đề, bấm vào thì đọc được, giờ khớp app Thời tiết Việt Nam KTTV. Dòng "Chưa đọc được cảnh báo…" không được hiện khi mạng bình thường.
10. Nhận định: đọc vài ngày liền, ghi lại câu nào sai hoặc nghe kỳ.
11. Tìm bằng tên có dấu, toạ độ, link Google Maps dài.

## Desktop

1. `Win+D`: widget vẫn còn. Mở cửa sổ đè lên: widget nằm dưới. **Biểu tượng trên desktop vẫn bấm được.**
2. Bật **Luôn nổi trên cùng**, rồi tắt.
3. Task Manager > Windows Explorer > **Restart**. Widget phải tự trở lại trong khoảng 10 giây.
4. Kéo sang màn hình có tỉ lệ khác, thử 125% và 150%: chữ nét, không bị cắt. Rút màn hình đó: widget về màn hình chính.
5. Chữ phải là Inter, nét mịn. Xem có dòng nào tràn hay bị `...` không, nhất là khi bật tất cả nguồn. Thử một nơi có tên chữ Hán.
6. Cài đặt có vừa màn hình không ở độ phân giải thấp.

## Nhẹ

1. Để yên 10 phút, xem Task Manager: CPU 0%. Ghi lại cột **Memory** (private) vào `PROGRESS.md`.
2. Lúc làm mới có thêm một `ThoiTiet.exe` rồi biến mất sau vài giây.
3. Ngủ máy, mở lại: số liệu mới trong khoảng nửa phút.
4. Tắt mạng, làm mới, bật mạng: tự có lại.

## Gỡ

Bật khởi động cùng Windows, khởi động lại máy, widget phải tự hiện. Rồi làm theo [UNINSTALL.md](UNINSTALL.md), chạy phần kiểm tra.

Khi báo lỗi, gửi phiên bản Windows, ứng dụng, tỉ lệ màn hình và tên nguồn. **Đừng gửi `config.ini`.**
