@echo off
setlocal
echo Building UniKeyPro.exe...
g++ -std=c++17 -O2 -mwindows -municode -static ^
    src\main.cpp ^
    src\viet_engine.cpp ^
    src\game_guard.cpp ^
    src\hook.cpp ^
    src\macro.cpp ^
    -o UniKeyPro.exe ^
    -luser32 -lgdi32 -lcomctl32 -lshell32 -ladvapi32

if %ERRORLEVEL% neq 0 (
    echo [ERROR] Build failed!
    exit /b 1
)

echo [OK] Built UniKeyPro.exe successfully!
echo Building unit test runner...
g++ -std=c++17 -O2 -static ^
    tests\test_engine.cpp ^
    src\viet_engine.cpp ^
    src\game_guard.cpp ^
    src\macro.cpp ^
    -o tests\test_engine.exe ^
    -luser32 -lgdi32

if %ERRORLEVEL% neq 0 (
    echo [ERROR] Test build failed!
    exit /b 1
)

echo [OK] Built tests\test_engine.exe successfully!
