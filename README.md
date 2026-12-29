# My Windows Tools (Smooth tinh chỉnh + UniKey Pro)

Repo tổng hợp hai công cụ Windows đã build sẵn và cấu hình sẵn để tải về cài nhanh lên laptop:

1. **Smooth `v0.7.0`** (fork tinh chỉnh từ [fursonek/smooth](https://github.com/fursonek/smooth), giấy phép GPL-3.0)
   - `Smooth/smooth.exe`: bản build release **`v0.7.0`** đã tinh chỉnh:
     - Đổi icon nút **Show Desktop** thành hình **cánh cửa** rõ nét (`crates/shell/src/views/bar.rs`).
     - Fallback `foreground(w)` đầy đủ (`AttachThreadInput` + `BringWindowToTop` + `SetForegroundWindow` + `SwitchToThisWindow`) khi Windows chặn đưa cửa sổ lên trước (`crates/platform/src/util.rs`).
     - *(Đã bỏ đoạn ép `SW_MINIMIZE` khi chuyển khỏi game fullscreen/borderless và đặt `alt_tab = false` để Alt+Tab mượt, không bị giật/màn đen.)*
   - `Smooth/config.toml`: cấu hình cá nhân đã tinh chỉnh (ngôn ngữ tiếng Việt, theme tối, accent `#f472b6`, glass wallpaper, hiệu ứng `springy`/`snappy`, thứ tự island trên thanh bar, icon size `26`,...).
   - `Smooth/custom-changes.patch`: file patch git diff để áp dụng lại lên mã nguồn gốc nếu muốn tự build lại bằng Cargo.
2. **UniKey Pro 1.0 (Game Guard)**
   - Bộ gõ tiếng Việt viết bằng C++ Win32 thuần, kèm chế độ Game Guard chống loạn phím khi chơi game.
   - Đầy đủ file chạy (`UniKeyPro.exe`), cấu hình (`UniKeyPro.ini`, `games.txt`, `macros.txt`) và mã nguồn (`src/`, `build.bat`, `tests/test_engine.cpp`).

## Cách cài nhanh trên laptop

1. Tải toàn bộ repo về (hoặc `git clone`):
   - **Tải ZIP trực tiếp**: bấm nút **Code → Download ZIP** trên GitHub rồi giải nén.
   - **Hoặc Git clone**:
     ```powershell
     git clone https://github.com/datleminh5173-sys/my-windows-tools.git
     ```
2. Chạy **`install-all.bat`** để cài cả hai cùng lúc, **hoặc** chạy riêng:
   - `Smooth\install-smooth.bat` → cài vào `%LOCALAPPDATA%\Programs\Smooth\` và chép `config.toml` vào `%LOCALAPPDATA%\smooth\` (tạo backup `config.toml.bak` nếu đã có).
   - `UniKeyPro\install-unikeypro.bat` → cài vào `%LOCALAPPDATA%\Programs\UniKeyPro\`.
3. Chạy thử Smooth an toàn trước khi thay taskbar mặc định:
   ```bat
   "%LOCALAPPDATA%\Programs\Smooth\smooth.exe" --try
   ```
   > **Lưu ý**: Trên laptop, các app ghim (`pins`) trong `config.toml` (như UltraViewer, CrossDesk, Zalo,...) có thể không trùng nếu laptop chưa cài ứng dụng đó — bạn có thể ghim/bỏ ghim lại ngay trên thanh Smooth.
   > Với game chạy quyền Admin (ví dụ Valorant), hãy chạy `UniKeyPro.exe` bằng **Run as administrator**.
