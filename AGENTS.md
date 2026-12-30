# Hướng dẫn cho người (hoặc AI) tiếp quản repo

Đọc theo thứ tự: file này, `PROGRESS.md`, `docs/ARCHITECTURE.md`. Ba file là đủ để bắt đầu; các tài liệu khác mở khi cần.

## Dự án là gì

Widget thời tiết cho desktop Windows, viết bằng C và Win32 thuần. Mục tiêu, theo thứ tự:

1. **Nhẹ nhất có thể.** Lúc nghỉ không tốn CPU, RAM vài MB. Tính năng nào làm mất điều này thì không thêm.
2. Người dùng tự chọn vị trí và nguồn, xem được nhiều nguồn cạnh nhau.
3. Nói thật: nguồn nào hỏng thì báo, số nào không có thì để trống, số cũ thì ghi giờ.
4. Repo công khai, ai clone về cũng làm tiếp được mà không cần hỏi lại.

Đây là công cụ cá nhân, không phải sản phẩm thương mại: ưu tiên đơn giản và nói thật hơn là làm cho đủ quy trình.

## Kiểm tra trước khi sửa

```sh
python tools/build.py            # không được có cảnh báo
python tools/check.py            # phải đạt hết
python tools/sim/run.py          # phải "Đạt hết", rồi nhìn ảnh trong sim-out bằng mắt
```

Trên Linux cần `gcc-mingw-w64-x86-64`, `wine`, `xvfb`, và chạy lệnh cuối trong `xvfb-run -a`. Wine báo `free(): invalid pointer` thì bỏ các biến môi trường `MALLOC_*`. Không có cả hai thì đẩy lên GitHub, Action chạy đủ trên Windows.

## Nguyên tắc bắt buộc

- **Không đưa API key, `config.ini` hay toạ độ nhà thật vào repo**, kể cả trong test hay ảnh. Ảnh chỉ lấy từ `tools/sim`.
- **API key không bao giờ nằm trên đĩa ở dạng đọc được**, không vào nhật ký hay thông báo lỗi. Mã hoá hỏng thì bỏ key.
- **Những gì `SECURITY.md` hứa phải luôn đúng.** `tests/test_security.py` giữ các lời hứa đó: test đỏ thì sửa mã, không sửa test cho qua. Thêm máy chủ mới thì ghi vào `SECURITY.md`.
- **Chỉ dùng API công khai, theo điều khoản của nguồn.** Không cào trang web, không dùng key bí mật của app khác, không giả làm trình duyệt. Dòng ghi nguồn ở chân widget là bắt buộc.
- **Không bịa số.** Nguồn không cho thì để `-1` hoặc `NODATA`.
- **AQI chỉ nhận thang EPA Mỹ**, để các dòng so được với nhau.
- **Không cần quyền quản trị.** Chỉ ghi vào `%LOCALAPPDATA%\ThoiTietWidget` và khoá Run của `HKCU`. Thêm chỗ mới thì thêm vào `wipe` và `docs/UNINSTALL.md`.
- Không thêm thư viện ngoài. `src/core` không đụng mạng hay cửa sổ, để test được.
- Chú thích trong mã C viết không dấu; chữ hiện cho người dùng thì có dấu.

## Việc thường gặp

| Muốn | Làm |
|---|---|
| Thêm nguồn | Sáu bước trong `docs/ARCHITECTURE.md` |
| Nguồn đổi API | Địa chỉ ở `app/fetch.c`, JSON ở `core/parse.c`, máy chủ giả ở `tools/sim/mock_api.py` |
| Sửa giao diện | `render` trong `app/widget.c`, hình vẽ trong `app/draw.c` |
| Thêm tuỳ chọn | `Cfg` trong `app.h`, `cfg_load`, `app/settings.c`, `res/app.rc`, `docs/INSTALL.md` |
| Ra phiên bản mới | `src/version.h` và mục mới trong `CHANGELOG.md`, cùng một lần push |
| Cập nhật ảnh trong README | Chép từ `sim-out/` sang `docs/images/` |

Đừng đổi `APPDIR` trong `src/app.h`: nó là tên thư mục cấu hình và khoá registry của người đang dùng.

## Phát hành và đóng gói

Push lên `main` với `APP_VERSION` mới là GitHub Actions **tự phát hành**, theo [docs/RELEASING.md](docs/RELEASING.md). Mặc định ghi `bản thử` trong `CHANGELOG.md`; chỉ chủ repo mới đổi thành ngày, sau khi đã thử trên máy thật. Không đẩy tag, không commit `.exe`.

Đóng gói mã nguồn để chuyển sang phiên làm việc khác: `git archive --format=zip -o thoi-tiet-widget.zip HEAD`.

## Khi kết thúc một phiên làm việc

Cập nhật `PROGRESS.md`: việc đã xong, điều đã **kiểm chứng** (bằng cách nào) và điều mới chỉ **suy đoán**. Không ghi "chạy được với Google" nếu mới chỉ chạy với máy chủ giả.
