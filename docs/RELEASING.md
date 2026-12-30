# Phát hành tự động

## Đưa lên GitHub lần đầu

Tạo repo **trống, công khai** tên `thoi-tiet-widget` (đừng tích thêm README hay license), rồi trong thư mục này:

```sh
git init -b main
git add .
git commit -m "0.1.0: widget thoi tiet nhieu nguon"
git remote add origin https://github.com/tuananh511/thoi-tiet-widget.git
git push -u origin main
```

Vài phút sau có release `v0.1.0` gắn nhãn **Pre-release**. Đặt tên repo khác thì sửa lệnh `gh attestation` trong `SECURITY.md`.

## Về sau

**Không đẩy tag, không tải `.exe` lên bằng tay.** Push lên `main` là đủ: GitHub Actions build, tạo tag và tạo release theo `.github/workflows/build.yml`. Cả hai việc bạn cần làm đều là sửa chữ, làm được ngay trên trang GitHub.

### Ra một phiên bản

1. **Bản thử.** Tăng `APP_VERSION` trong `src/version.h`, và thêm mục vào đầu `CHANGELOG.md`:

   ```
   ## 0.1.1 - bản thử
   ```

   Push lên `main`. Action tạo release `v0.1.1` gắn nhãn **Pre-release**.

2. **Thử** `ThoiTiet.exe` tải từ release đó, theo [TESTING_WINDOWS.md](TESTING_WINDOWS.md). Có lỗi thì sửa rồi quay lại bước 1 với số phiên bản mới.

3. **Bản chính thức.** Đổi chữ `bản thử` thành ngày, sửa những câu "chưa thử" trong `CHANGELOG.md` và `README.md` cho đúng, rồi push:

   ```
   ## 0.1.1 - 2027-01-05
   ```

   Action đổi chính release đó thành **Latest**. File `.exe` giữ nguyên, đúng file bạn đã thử, không build lại.

Ghi ngày ngay từ đầu thì bỏ qua bước thử, release ra thẳng bản chính thức.

### Action làm gì

| Khi push lên `main` | Kết quả |
|---|---|
| Phiên bản chưa có release | Tạo tag và release, kèm `ThoiTiet.exe`, `SHA256SUMS.txt` và chứng nhận nguồn gốc. Nội dung lấy từ `CHANGELOG.md` |
| Đang là bản thử, `CHANGELOG.md` đã ghi ngày | Chuyển thành bản chính thức |
| Còn lại, ví dụ chỉ sửa tài liệu | Chỉ test và build, không đụng tới release |
| `CHANGELOG.md` thiếu mục của phiên bản, hoặc ghi sai dạng | Báo đỏ, không phát hành |

Pull request chỉ test và build. Test, mô phỏng hay build hỏng thì không có release. Muốn chạy lại thì vào **Actions > build > Run workflow**.

Đã sửa mã thì phải tăng phiên bản mới có `.exe` mới ở Releases. Quên tăng thì Action vẫn xanh nhưng không phát hành gì; trang tóm tắt của lần chạy có ghi nó đã quyết định thế nào. Muốn thử mà chưa phát hành thì tải ở mục **Artifacts** cuối trang của lần chạy.

### An toàn

- Job build chỉ có quyền đọc repo. Chỉ job phát hành mới được ghi, và nó không chạy mã của dự án.
- Các Action được ghim theo commit; muốn nâng thì đổi cả mã commit lẫn ghi chú phiên bản cạnh nó.
- **Ai push được lên `main` là phát hành được bản cho người dùng.** Hãy bật xác thực hai lớp cho tài khoản GitHub, và xem kỹ pull request của người lạ trước khi gộp.
- Chứng nhận nguồn gốc cần repo công khai.

### Khi Action báo đỏ

- Mở lần chạy, bấm vào bước có dấu đỏ để xem log, rồi chạy lại đúng lệnh đó trên máy.
- Bước chạy widget hỏng: tải Artifacts, xem ảnh trong `ket-qua-thu`. Đây cũng là chỗ xem widget chạy trên Windows thật mà không cần cài.
- "Đã có tag nhưng chưa có release": tăng phiên bản, hoặc xoá tag đó trên GitHub rồi chạy lại.
- Lỡ phát hành bản hỏng: đừng thay file trong release cũ. Tăng phiên bản, sửa, push. Cần gấp thì vào release đó, **Edit**, tích **Set as a pre-release**.
