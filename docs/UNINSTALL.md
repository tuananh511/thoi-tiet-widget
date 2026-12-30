# Gỡ và xoá dữ liệu

1. Nhấp phải > **Cài đặt** > **Xoá dữ liệu trên máy** > **Yes**. Ứng dụng xoá API key, vị trí, cài đặt và mục khởi động cùng Windows, rồi thoát.
2. Xoá file `ThoiTiet.exe`. Không có mục nào trong Settings > Apps.
3. **Thu hồi các API key** ở trang của từng nguồn nếu không dùng việc khác. Google: nhớ tắt cả billing của dự án đã tạo.

## Kiểm tra đã sạch chưa

Dán vào PowerShell. Lệnh này chỉ xem, không xoá gì. Không hiện gì là sạch.

```powershell
Get-Process ThoiTiet -ErrorAction SilentlyContinue
Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -Name ThoiTietWidget -ErrorAction SilentlyContinue
Get-Item "$env:LOCALAPPDATA\ThoiTietWidget" -ErrorAction SilentlyContinue
```

## Gỡ tay

Khi ứng dụng không mở được. Không cần quyền quản trị.

```powershell
Stop-Process -Name ThoiTiet -ErrorAction SilentlyContinue
Remove-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' -Name ThoiTietWidget -ErrorAction SilentlyContinue
Remove-Item "$env:LOCALAPPDATA\ThoiTietWidget\config.ini" -ErrorAction SilentlyContinue
```

Thư mục `ThoiTietWidget` còn lại thì trống, xoá đi là xong.
