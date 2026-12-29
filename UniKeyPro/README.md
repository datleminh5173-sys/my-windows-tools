# UniKey Pro 1.0 (Game Guard)

Bản bộ gõ tiếng Việt phong cách **UniKey cổ điển**, viết bằng **C++ Win32 thuần** (siêu nhẹ, không phụ thuộc .NET/runtime ngoài), bổ sung **Game Guard Pro** chống loạn phím và nhầm phím khi chơi game.

## Tính năng chính

### Giống UniKey cũ
- **Kiểu gõ**: Telex, VNI, VIQR, Simple Telex
- **Bảng mã**: Unicode (dựng sẵn), TCVN3 (ABC), VNI Windows, VIQR, Unicode tổ hợp
- **Phím chuyển**: `Ctrl + Shift` hoặc `Alt + Z`
- **Tùy chọn quen thuộc**:
  - Đặt dấu kiểu mới (`oà, uý`) / kiểu cũ (`òa, úy`)
  - Kiểm tra chính tả + tự động khôi phục từ tiếng Anh/sai chính tả (`file`, `discord`, `shift`, ...)
  - Bảng gõ tắt (Macro) lưu tại `macros.txt`
  - Chuyển mã nhanh Clipboard (TCVN3 ↔ Unicode) từ menu khay hệ thống
  - Khởi động cùng Windows (tùy chọn)
  - Thu gọn / Mở rộng bảng điều khiển, đóng cửa sổ `X` thu xuống khay hệ thống

### Tính năng PRO: Chống loạn phím khi chơi Game (Game Guard)
- **Tự động phát hiện Game**:
  - Có sẵn danh sách hơn 45 game phổ biến (Valorant, CS2, League of Legends, Dota 2, PUBG, Genshin Impact, Minecraft, Roblox, GTA V, Apex Legends, Fortnite, FC Online, Elden Ring, ...)
  - Tự động nhận diện cửa sổ **Fullscreen / Borderless Fullscreen** (loại trừ trình duyệt, Explorer, Discord, VS Code, ...)
  - Cho phép thêm/xóa game thủ công hoặc **Chọn từ ứng dụng đang chạy...**
- **Bypass 0ms chống loạn phím WASD**: Khi vào game, hook bàn phím tự động nhả thẳng (`CallNextHookEx`) — không giữ bộ đệm, không gửi Backspace giả, không gửi Unicode giả, không nuốt `KEYUP` → không kẹt phím, không trễ input.
- **Khóa phím chuyển `Ctrl + Shift` / `Alt + Z` trong game**: Tránh bấm nhầm khi ngồi (`Ctrl`) + chạy (`Shift`) hoặc bấm `Alt` trong combat.
- **Khóa phím Windows trong game** (tùy chọn): Không bị văng ra Desktop khi ấn nhầm nút Win.
- **Khóa Game Mode thủ công nhanh**: `Ctrl + Alt + G` hoạt động mọi lúc.
- **Smart Chat trong game** (tùy chọn): Nhấn `Enter` trong game để tạm bật gõ tiếng Việt chat với đồng đội; nhấn `Enter` gửi hoặc `Esc` hủy là tự trả ngay về **E (Bypass)**.
- **Tự động xóa bộ đệm gõ** khi Alt+Tab, click chuột, nhấn `Esc`/`Tab`/phím mũi tên để không bao giờ bị thừa chữ cũ.

### Màu icon ở khay hệ thống (System Tray)
- **V** (Đỏ): Đang gõ Tiếng Việt
- **E** (Xanh dương): Đang gõ Tiếng Anh
- **G** (Xanh lá): **Game Mode** — đang bảo vệ, Bypass 0ms
- **V có chấm xanh lá**: Smart Chat tiếng Việt trong Game

## Build & Chạy

```bat
cd d:\code_lab\test\UniKeyPro
build.bat
UniKeyPro.exe
```

Cấu hình được lưu portable ngay cạnh file `.exe`:
- `UniKeyPro.ini`
- `games.txt`
- `macros.txt`

> **Lưu ý với game chạy quyền Administrator** (như Valorant, một số launcher): Windows UIPI sẽ chặn ứng dụng quyền thường đọc phím trong cửa sổ Admin. Nếu muốn Game Guard nhận diện tự động trong các game đó, hãy chạy `UniKeyPro.exe` bằng **Run as administrator**.
