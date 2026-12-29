@echo off
setlocal
echo === Cai dat Smooth (ban da tinh chinh) ===

set "SRC=%~dp0"
set "APP_DIR=%LOCALAPPDATA%\Programs\Smooth"
set "CFG_DIR=%LOCALAPPDATA%\smooth"

if not exist "%APP_DIR%" mkdir "%APP_DIR%"
if not exist "%CFG_DIR%" mkdir "%CFG_DIR%"

copy /Y "%SRC%smooth.exe" "%APP_DIR%\smooth.exe" >nul
if errorlevel 1 (
    echo [LOI] Khong the copy smooth.exe. Neu Smooth dang chay, hay dong no truoc.
    pause
    exit /b 1
)

if exist "%CFG_DIR%\config.toml" (
    copy /Y "%CFG_DIR%\config.toml" "%CFG_DIR%\config.toml.bak" >nul
)
copy /Y "%SRC%config.toml" "%CFG_DIR%\config.toml" >nul

echo [OK] Da cai smooth.exe vao: %APP_DIR%
echo [OK] Da chep config.toml vao: %CFG_DIR%

powershell -NoProfile -Command "$ws = New-Object -ComObject WScript.Shell; $s = $ws.CreateShortcut([Environment]::GetFolderPath('Desktop') + '\Smooth.lnk'); $s.TargetPath = '%APP_DIR%\smooth.exe'; $s.WorkingDirectory = '%APP_DIR%'; $s.Save()" >nul 2>&1
echo [OK] Da tao shortcut Smooth tren Desktop.

echo.
echo Goi y: Chay thu an toan bang: "%APP_DIR%\smooth.exe" --try
echo Nhan phim bat ky de tiep tuc...
pause >nul
