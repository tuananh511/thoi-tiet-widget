# Cài, cập nhật, xử lý lỗi

## Cài

1. Tải `ThoiTiet.exe` ở [Releases](../../../releases). Để vào thư mục cố định, ví dụ `C:\Apps`, đừng để ở Downloads nếu muốn bật khởi động cùng Windows.
2. Bấm đúp. SmartScreen có thể cảnh báo vì file chưa ký số: **More info > Run anyway**, nếu bạn tin nguồn tải.
3. Cài đặt tự mở. Tìm vị trí, tích nguồn, **Lưu**.

Tìm vị trí được bằng: tên (`Đà Lạt`), toạ độ (`11.94, 108.44`), hoặc link Google Maps có toạ độ trong địa chỉ. Link rút gọn `maps.app.goo.gl` thì mở bằng trình duyệt trước rồi chép địa chỉ dài.

## Cập nhật

Nhấp phải > **Thoát**, chép `ThoiTiet.exe` mới đè lên, mở lại. Cài đặt được giữ nguyên. Đổi sang thư mục khác thì tắt rồi bật lại **Khởi động cùng Windows**, vì Windows nhớ đường dẫn cũ.

## Thao tác

| Làm | Được gì |
|---|---|
| Kéo | Đổi chỗ |
| Bấm vào dòng **Dự báo** | Mở rộng hoặc thu gọn. Widget chạm đáy màn hình thì tự đẩy lên |
| Bấm đúp | Làm mới ngay |
| Nhấp phải | Chọn nguồn thời tiết, nguồn chính, nguồn AQI, cài đặt, thoát |
| Mở `ThoiTiet.exe` lần nữa | Mở Cài đặt |

Nguồn chính hỏng hoặc quá cũ thì widget tự lấy nguồn kế tiếp; tên nguồn đang dùng nằm ở góc trên bên phải.

## Khi có lỗi

| Thấy gì | Thử gì |
|---|---|
| `API key không hợp lệ` | Chép lại key, coi chừng thiếu ký tự. OpenWeather: key mới phải chờ |
| `chưa bật Weather API, billing` | Google: làm đủ bước ở [SOURCES.md](SOURCES.md#google), kể cả giới hạn key |
| `đã hết hạn mức` | Tăng khoảng làm mới, hoặc chờ sang ngày hay tháng mới |
| `không có dữ liệu ở đây` | Nguồn không phủ nơi đó. Chọn nguồn khác |
| `Không có Internet`, `Mất kết nối Internet` | Không nguồn nào trả lời. Widget tự thử lại mỗi 30 giây trong 5 phút đầu, sau đó mỗi 2 phút |
| `không kết nối được` ở một dòng | Chỉ nguồn đó đang sập, hoặc bị tường lửa chặn |
| `lỗi, số lúc 17:30` | Lần gọi vừa rồi hỏng, đang hiện số cũ của giờ đó |
| `không có trạm nào có số liệu gần đây`, `trạm này đang không có số liệu` | AQICN: chọn trạm khác bằng nút **Trạm…**, hoặc dùng AQI của Open-Meteo |
| `dữ liệu trả về lạ` | Có thể nguồn đã đổi API. Mở issue |
| `key không mở được, nhập lại` | `config.ini` chép từ máy khác, hoặc tài khoản Windows bị đặt lại mật khẩu |
| Không thấy widget | Nó nằm dưới các cửa sổ khác. Bấm `Win+D`. Muốn luôn thấy thì bật **Luôn nổi trên cùng** |

## `config.ini`

Ở `%LOCALAPPDATA%\ThoiTietWidget`. Nên chỉnh trong Cài đặt. Sửa tay thì thoát widget trước.

| Khoá | Mặc định | Ý nghĩa |
|---|---|---|
| `lat`, `lon`, `name` | | Vị trí và tên hiển thị. Tên trống thì dùng tên của AirVisual |
| `weather`, `aqi` | `openmeteo,yr,kttv`, `openmeteo` | Nguồn đang hiện. `-` là không chọn nguồn nào |
| `main` | `auto` | Nguồn chính |
| `forecast` | `2` | Dự báo: `0` ẩn, `1` gọn, `2` chi tiết |
| `explain` | `1` | Hộp Nhận định: `0` là tắt |
| `waqi_station`, `airvisual_station` | | Trạm đã chọn. Trống là tự động |
| `airvisual_plan` | | Key AirVisual xem được `station` hay chỉ `city`, tự dò rồi nhớ. Lưu Cài đặt thì dò lại |
| `interval` | `30` | Phút giữa hai lần làm mới, 15 đến 720 |
| `top`, `lock` | `0` | Luôn nổi, khoá vị trí |
| `font` | | Tên font đã cài trên máy, thay cho Inter nhúng sẵn. Ví dụ `Segoe UI Variable Text` |
| `x`, `y` | góc trên bên phải | Chỗ đặt, tính bằng pixel |
| `key_<nguồn>` | | API key đã mã hoá. Chép sang máy khác thì không dùng được |
| `accuweather_location` | | Mã địa điểm của AccuWeather, nhớ lại để đỡ tốn lượt gọi |
