# Kiến trúc

```
ThoiTiet.exe ─────── tiến trình chính: giữ số liệu, vẽ, ngủ
   │  tới giờ                      ^
   ├──> ThoiTiet.exe --fetch ──────┘ WM_COPYDATA (struct Data), rồi thoát
   │       mỗi nguồn một luồng ──HTTPS──> Google, Yr, AirVisual...
   │                               ^
   ├──> ThoiTiet.exe --settings ───┘ WM_RELOAD sau khi Lưu
   └──> ThoiTiet.exe --news           tải và hiện bản tin KTTV, đóng là thoát
```

Một file `.exe`, bốn chế độ. Tách tiến trình là để **nhẹ**: `winhttp`, `crypt32`, `comctl32` và mọi thứ chúng kéo theo biến mất khi tiến trình con thoát, thay vì nằm lại trong RAM của widget.

| Đường dẫn (trong `src`) | Vai trò |
|---|---|
| `main.c` | Chọn chế độ |
| `app.h` | Kiểu dữ liệu và hàm dùng chung |
| `core/sources.c` | Bảng nguồn: tên, khả năng, nơi lấy key, lời ghi nguồn |
| `core/parse.c` | JSON của từng nguồn thành `struct Data`. Không đụng mạng |
| `core/explain.c` | Hướng gió mang theo gì, và hộp Nhận định: luật cố định, không AI |
| `core/bulletin.c` | App KTTV: nguy cơ tại toạ độ, danh sách bản tin, đổi HTML thành chữ |
| `core/json.c`, `core/geo.c` | Đọc JSON theo đường dẫn, đọc toạ độ và link |
| `app/fetch.c` | Tiến trình con: địa chỉ và tham số của từng API |
| `app/widget.c` | Cửa sổ, menu, hẹn giờ, chọn nguồn chính, bố cục |
| `app/draw.c` | Vẽ hình và chữ vào bộ đệm có độ trong suốt |
| `app/reader.c` | Cửa sổ đọc bản tin |
| `app/settings.c` | Hộp thoại Cài đặt, tìm vị trí |
| `res/` | Hộp thoại, icon, manifest, font Inter đã cắt gọn |
| `win/http.c` | **File duy nhất mở kết nối mạng** |
| `win/config.c` | `config.ini`, DPAPI, khởi động cùng Windows, xoá dữ liệu |

| Ngoài `src` | |
|---|---|
| `tests/test_core.c` | Test `core/`: JSON hỏng, lỗi của từng nguồn, gộp ngày, múi giờ |
| `tests/test_security.py` | Giữ các lời hứa trong `SECURITY.md` |
| `tools/sim/` | Máy chủ giả cho mọi nguồn, và kịch bản chạy widget thật rồi chụp ảnh |

Bản `SIM` (`tools/build.py --sim`) gọi `127.0.0.1:8099` thay cho máy chủ thật, và dùng tên riêng cho cửa sổ, thư mục cấu hình, registry, nên không đụng bản đang cài.

## Thêm một nguồn

1. `app.h`: thêm `S_TEN` vào enum. Thứ tự là thứ tự hiện và ưu tiên. Đổi `MAGIC`.
2. `core/sources.c`: thêm một dòng, đúng thứ tự.
3. `core/parse.c`: hàm đọc JSON, không có số nào thì để `-1` hoặc `NODATA`. Khai báo trong `app.h`.
4. `app/fetch.c`: thêm `case` trong `worker`.
5. `res/app.rc`: thêm một hàng, id cộng theo `S_TEN`.
6. Test trong `tests/test_core.c`, máy chủ giả trong `tools/sim/mock_api.py`, danh sách máy chủ trong `tests/test_security.py`, `SECURITY.md`, và `docs/SOURCES.md`.

## Hộp Nhận định

`explain` nhận `Facts` và ghép tối đa bốn đoạn: sắp tới (xếp theo giờ), mấy ngày tới, không khí và những điều đáng lưu ý, lời khuyên. Quy tắc khi sửa:

- Chỉ nói điều suy ra được từ số đang có. Không có số thì im lặng.
- Suy luận thì dùng "có thể", "dễ", "hợp với". Không khẳng định.
- Luật mùa gió chỉ áp dụng trong `in_vietnam`.
- Rét đậm: trung bình ngày từ 15° trở xuống, rét hại: 13°. Nắng nóng: cao nhất 35°, gay gắt 37°, đặc biệt gay gắt 39°.
- Cảnh báo, nguy cơ và bản tin của KTTV hiện ở khối riêng, không đi qua đây.

## Những chỗ dễ sửa hỏng

- **Tiến trình chính không được chờ gì.** Cửa sổ widget có chủ là `Progman` (nền desktop) để `Win+D` không giấu nó, nên hai bên dùng chung hàng đợi nhập. Widget treo là desktop treo theo.
- **Explorer khởi động lại thì widget bị huỷ cùng `Progman`.** Cửa sổ ẩn `gHost` sống riêng để dựng lại nó khi nhận `TaskbarCreated`.
- **Không thêm timer ngắn, đồng hồ giây hay hiệu ứng động.** Chúng làm mất toàn bộ lý do widget này nhẹ.
- **`UpdateLayeredWindow` giữ hình hộ**, nên không có `WM_PAINT`, và bộ đệm được trả lại ngay sau khi vẽ.
- **Chữ được vẽ lớn gấp bốn rồi thu nhỏ** (gấp đôi ở màn hình từ 175%), trắng trên nền đen ở bộ đệm riêng, rồi lấy độ sáng làm độ phủ. GDI không ghi kênh alpha, và vẽ thẳng cỡ nhỏ thì nó ép nét vào lưới điểm ảnh, chữ xấu và lệch khoảng cách.
- **`paint` chạy hai lần**: lần đầu `gPx` rỗng nên chỉ cộng chiều cao, lần sau mới vẽ. Mọi thứ đụng tới bộ đệm phải qua `text`, `blend`, hoặc kiểm tra `gPx`.
- **`gC.x, gC.y` là chỗ người dùng đặt, `gAt` là chỗ đang hiện.** Dự báo mở ra chạm đáy thì widget bị đẩy lên, nhưng không được lưu chỗ đó.
- **Dự báo theo giờ lưu theo giờ UTC tuyệt đối** (`hr0`), hiện các mốc chia hết cho 3 giờ UTC để nguồn 3 giờ một mốc cũng khớp.
- **Font nhúng chỉ có chữ Latin và tiếng Việt.** Tên có chữ khác (Hán, Nga) thì cả dòng đó chuyển sang Segoe UI. Thêm ký tự bằng `tools/make_font.py`.
- **Yr: tối đa 4 số lẻ trong toạ độ, 3 giờ một lần, `User-Agent` phải có liên hệ thật** (`APP_CONTACT` trong `version.h`). Sai là bị chặn. Vài giờ tới được giữ trong `Data.yr`.
- **`config.ini` phải có BOM UTF-16**, nếu không `WritePrivateProfileString` ghi theo bảng mã cũ và mất dấu tiếng Việt.
- **Thử lại sau khi mất mạng chỉ gọi nguồn bị lỗi**, để không đốt hạn mức của nguồn đang tốt. Xem `refresh`.
- **Không đi theo chuyển hướng HTTP**: header có key sẽ đi theo.
- **OpenWeather và Yr không cho cao/thấp của hôm nay** khi ngày đã qua một phần, nên để trống chứ không lấy phần còn lại của ngày.
