@echo off
setlocal
echo === Cai dat UniKey Pro (Game Guard) ===

set "SRC=%~dp0"
set "APP_DIR=%LOCALAPPDATA%\Programs\UniKeyPro"

if not exist "%APP_DIR%" mkdir "%APP_DIR%"

copy /Y "%SRC%UniKeyPro.exe" "%APP_DIR%\UniKeyPro.exe" >nul
if errorlevel 1 (
    echo [LOI] Khong the copy UniKeyPro.exe. Neu UniKeyPro dang chay, hay thoat no truoc.
    pause
    exit /b 1
)

copy /Y "%SRC%UniKeyPro.ini" "%APP_DIR%\UniKeyPro.ini" >nul
copy /Y "%SRC%games.txt" "%APP_DIR%\games.txt" >nul
copy /Y "%SRC%macros.txt" "%APP_DIR%\macros.txt" >nul

echo [OK] Da cai UniKeyPro vao: %APP_DIR%

powershell -NoProfile -Command "$ws = New-Object -ComObject WScript.Shell; $s = $ws.CreateShortcut([Environment]::GetFolderPath('Desktop') + '\UniKeyPro.lnk'); $s.TargetPath = '%APP_DIR%\UniKeyPro.exe'; $s.WorkingDirectory = '%APP_DIR%'; $s.Save()" >nul 2>&1
echo [OK] Da tao shortcut UniKeyPro tren Desktop.

echo.
echo Dang khoi dong UniKeyPro...
start "" "%APP_DIR%\UniKeyPro.exe"
pause >nul
