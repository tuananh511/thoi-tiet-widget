# Các nguồn

Tra cứu ngày 2026-12-30. Giá và hạn mức có thể đổi, hãy xem lại trang của nguồn trước khi nhập thẻ.

| Nguồn | Cho gì | API key | Chi phí và hạn mức |
|---|---|---|---|
| **Google** | Thời tiết, 24 giờ, 7 ngày | Có | Phải bật billing. Mỗi tháng miễn phí 10.000 lần (bậc Essentials) hoặc 5.000 lần (bậc Pro) |
| **AccuWeather** | Thời tiết, 12 giờ, 5 ngày | Có | **Chỉ miễn phí 14 ngày**, 500 lần mỗi ngày. Sau đó gói rẻ nhất từ 2 USD mỗi tháng |
| **OpenWeather** | Thời tiết, 3 giờ một mốc, 5 ngày | Có | Miễn phí 60 lần mỗi phút, 1 triệu lần mỗi tháng |
| **WeatherAPI** | Thời tiết, theo giờ, số ngày tuỳ gói | Có | Có gói miễn phí |
| **Open-Meteo** | Thời tiết, theo giờ, 7 ngày, AQI | Không | Miễn phí cho mục đích phi thương mại |
| **Yr** (MET Norway) | Thời tiết, theo giờ, 7 ngày | Không | Miễn phí, giấy phép CC BY 4.0 |
| **KTTV** (Trung tâm Dự báo KTTV quốc gia) | Số đo trạm, 7 ngày, cảnh báo. Chỉ ở Việt Nam | Không | API mở nhưng **không có tài liệu hay điều khoản công bố**, có thể đổi bất cứ lúc nào |
| **AirVisual** (IQAir) | AQI, thời tiết hiện tại | Có | Gói Community miễn phí: 5 lần mỗi phút, 500 mỗi ngày, 10.000 mỗi tháng |
| **AQICN** (WAQI) | AQI | Có | Miễn phí, phải ghi nguồn, không được bán dữ liệu |

**The Weather Channel (weather.com)** cũng rất đông người dùng, nhưng API của họ chỉ cho dùng thử 30 ngày rồi bán cho doanh nghiệp, nên chưa đưa vào.

## Widget gọi bao nhiêu lần

Để mặc định 30 phút, mỗi nguồn khoảng **1.500 lần mỗi tháng**. OpenWeather thêm khoảng 250 lần cho dự báo, Google và AccuWeather khoảng 500, chỉ gọi 3 giờ một lần. AQICN gọi hai lần mỗi lượt. Đặt 15 phút thì Google khoảng 3.500, vẫn trong mức miễn phí của Google. Yr chỉ được gọi 3 giờ một lần theo yêu cầu của họ; giữa hai lần gọi, widget dùng dự báo theo giờ đã tải.

Lấy key ở nơi khác dùng chung thì cộng cả phần đó vào.

## Google

1. Vào [Weather API trên Google Cloud](https://console.cloud.google.com/apis/library/weather.googleapis.com), tạo dự án, bật billing, bấm **Enable**.
2. **APIs & Services > Credentials > Create credentials > API key**.
3. **Giới hạn key**: mục **API restrictions**, chỉ cho phép *Weather API*. Muốn tìm vị trí bằng Google thì bật và cho phép thêm *Geocoding API*; không thì ứng dụng tự tìm bằng Open-Meteo.
4. **Chặn vượt mức**: trong **Quotas** của Weather API, hạ số lần gọi mỗi ngày xuống khoảng 150. Đặt thêm **Budget alert**. Đây là cách chắc nhất để không bị tính tiền.

Tên mục trên trang Google có thể đổi. Google cũng có [Maps Demo Key](https://developers.google.com/maps/documentation/weather/usage-and-billing) không cần thẻ, chỉ để thử, có giới hạn theo ngày; chưa thử với widget này.

## Nguồn chính thức của Việt Nam

| Nơi | Widget dùng thế nào | Vì sao |
|---|---|---|
| **KTTV quốc gia**, `khituongvietnam.gov.vn` | Đọc trực tiếp | Trả JSON cho mọi người, nhận cả `User-Agent` của widget |
| **VNDMS**, `vndms.gov.vn` | Chỉ mở trang | Địa chỉ số liệu trả về `Forbidden` nếu không giả làm chính trang đó, và widget không lách. Trang này cũng ghi phần dự báo lấy từ mô hình GFS của Mỹ |
| **Dự báo AQI Envisoft**, Cục Môi trường | Chỉ mở trang | Từ máy viết mã thì bị từ chối (403), nên chưa biết có số liệu đọc được không. Cổng số liệu trạm thì cần tài khoản |
| **Thời tiết nguy hiểm**, `m.thoitietnguyhiem.gov.vn` | Đọc trực tiếp | API của app **Thời tiết Việt Nam KTTV**, có `swagger.json` công khai và không cần key. Gọi từ ngoài Việt Nam thì không thấy trả lời |

Về số của KTTV:

- Số đo hiện tại là của trạm gần nhất, thường ba giờ một lần, nên widget ghi rõ `đo 16 giờ` và không dùng nó để so độ lệch với nguồn khác.
- Trường `PoP` **không phải** xác suất mưa (ghi 96 cho cả ngày không mưa), và hướng gió trong bản ghi ngày không khớp Yr. Widget bỏ cả hai.
- AQI của Việt Nam (VN_AQI) dùng thang khác thang Mỹ, đừng so trực tiếp với số trên widget.

### Nguy cơ lũ quét, sạt lở, dông sét

Ba trường `nguycoluquet`, `nguycosatlo`, `giongset` **không có tài liệu nào nói các mã nghĩa là gì**. Hai mẫu thật lúc trời yên (Hải Phòng và Sa Pa, 30/12/2026) đều là `-1`, `-1`, `null`. Widget làm thế này:

- `-1` hoặc trống: không hiện gì, và không nói là an toàn.
- Giá trị khác: hiện khối đỏ với nguyên giá trị đó, ví dụ `nguy cơ lũ quét (mã 2)`.
- Không gọi được, hoặc thiếu trường: ghi "Chưa đọc được cảnh báo…". Cảnh báo cũ được giữ tối đa 3 giờ, kèm giờ của nó.

Gặp khối đỏ thì chụp lại, so với app của KTTV để biết mã nào ứng với mức nào, rồi sửa `parse_hazard` trong `src/core/bulletin.c`.

## AirVisual

Đăng ký ở [dashboard.iqair.com](https://dashboard.iqair.com/), mục **Air quality API > Create an API key**, chọn gói **Community**. Key có ngày hết hạn; widget báo "API key đã hết hạn" thì vào đó gia hạn.

### Vì sao không thấy đúng trạm tôi thấy trên app IQAir

App và trang web IQAir hiện từng trạm, ví dụ ở Hải Phòng có "hanh lang", "Nha Rieng". Còn key miễn phí thì theo trang giá chính của IQAir chỉ có **số liệu cấp thành phố**, nên widget nhận một số chung cho cả thành phố và ghi "số chung của ...".

Widget vẫn thử hỏi theo trạm trước, vì có trang của IQAir lại ghi gói miễn phí được xem trạm. Key của bạn được phép thì nút **Trạm…** ở hàng AirVisual hiện danh sách để chọn. Không được phép thì nó nói thẳng. Widget không lấy số từ trang web của họ, vì đó không phải API công khai.

## AQICN

Mặc định widget lấy trạm gần nhất **đang có số liệu**, trong khoảng 40 km rồi 130 km, kể cả trạm cộng đồng (thường là cảm biến rẻ, sai số lớn hơn trạm nhà nước). Muốn một trạm cố định thì bấm **Trạm…**, gõ tên như trên trang aqicn.org.

AQICN và IQAir là hai mạng khác nhau: trạm có ở bên này chưa chắc có ở bên kia.

## Nguồn khác

- **OpenWeather**: key ở [home.openweathermap.org/api_keys](https://home.openweathermap.org/api_keys). Key mới tạo có thể phải chờ một lúc mới dùng được, trong lúc đó widget báo key không hợp lệ.
- **WeatherAPI**: key ở [weatherapi.com/my](https://www.weatherapi.com/my/).
- **AccuWeather**: key ở [developer.accuweather.com](https://developer.accuweather.com/).
- **AQICN**: token ở [aqicn.org/data-platform/token](https://aqicn.org/data-platform/token/).

## Vì sao các nguồn lệch nhau

Mỗi nguồn dùng mô hình và trạm đo khác nhau; lệch 1 đến 3 độ là bình thường. AQI lệch nhiều hơn: AirVisual và AQICN dựa vào trạm gần nhất, Open-Meteo tính từ mô hình. AQI của OpenWeather và WeatherAPI dùng thang khác nên không đưa vào, để khỏi so nhầm.

Khả năng mưa ở dòng so sánh là của cả ngày. "Mưa" ở nguồn chính là của lúc này. Nguồn không cho số nào thì widget để trống, không tự đoán.
