#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <string>
#include <vector>
#include <algorithm>

#include "hook.h"
#include "viet_engine.h"
#include "game_guard.h"
#include "macro.h"

namespace {

// ============================================================
// Neo-Brutalist Approva Palette (Mint-Sage + Ink + Emerald/Amber/Red)
// ============================================================
constexpr COLORREF COL_MINT_BG   = RGB(218, 240, 222); // Main grid canvas #DAF0DE
constexpr COLORREF COL_SIDEBAR   = RGB(207, 233, 212); // Sidebar #CFE9D4
constexpr COLORREF COL_GRID_LINE = RGB(196, 224, 201); // Subtle graph grid #C4E0C9
constexpr COLORREF COL_CARD      = RGB(255, 255, 255); // Crisp white cards
constexpr COLORREF COL_INK       = RGB(21, 27, 22);    // #151B16 border, text, shadow
constexpr COLORREF COL_MUTED     = RGB(88, 108, 92);   // Muted label text
constexpr COLORREF COL_GREEN     = RGB(32, 138, 62);   // Game Guard / OK emerald
constexpr COLORREF COL_GREEN_DK  = RGB(22, 108, 46);
constexpr COLORREF COL_AMBER     = RGB(242, 174, 56);  // Highlight / Escalation amber
constexpr COLORREF COL_AMBER_DK  = RGB(220, 150, 32);
constexpr COLORREF COL_RED       = RGB(192, 46, 40);   // Vietnamese V / Alert red
constexpr COLORREF COL_RED_DK    = RGB(158, 34, 30);
constexpr COLORREF COL_BLUE      = RGB(37, 99, 235);   // English E
constexpr COLORREF COL_TAG_BG    = RGB(226, 241, 228); // Chip background

// ============================================================
// Tabs & Layout Metrics (96 DPI base)
// ============================================================
enum TabPage {
    TAB_OVERVIEW = 0,
    TAB_TYPING   = 1,
    TAB_GAME     = 2,
    TAB_SYSTEM   = 3
};

constexpr int kWinW = 820;
constexpr int kWinH = 548;
constexpr int kSidebarW = 196;
constexpr int kHeaderH  = 78;

// ============================================================
// Control IDs
// ============================================================
constexpr UINT WM_TRAYICON  = WM_APP + 1;
constexpr UINT ID_TIMER_FG  = 1001;
constexpr UINT TRAY_ICON_ID = 1;

enum ControlId {
    // Sidebar nav
    IDC_NAV_OVERVIEW = 1901,
    IDC_NAV_TYPING,
    IDC_NAV_GAME,
    IDC_NAV_SYSTEM,

    // Header buttons
    IDC_BTN_HIDE = 1951,
    IDC_BTN_EXIT,

    // Overview quick controls
    IDC_BTN_TOGGLE_VN = 2001,
    IDC_BTN_MANUAL_GAME,
    IDC_CHK_AUTOSTART,
    IDC_CMB_CHARSET,
    IDC_CMB_METHOD,
    IDC_RAD_CTRLSHIFT,
    IDC_RAD_ALTZ,

    // Typing options
    IDC_CHK_MODERN_TONE = 2101,
    IDC_CHK_SPELL_CHECK,
    IDC_CHK_AUTO_RESTORE,
    IDC_CHK_STANDALONE_W,
    IDC_CHK_MACRO,
    IDC_BTN_EDIT_MACRO,

    // Game Guard controls
    IDC_CHK_GAME_ENABLED = 2201,
    IDC_CHK_GAME_FULLSCREEN,
    IDC_CHK_GAME_LOCK_HOTKEY,
    IDC_CHK_GAME_BLOCK_WIN,
    IDC_CHK_GAME_SMART_CHAT,
    IDC_LIST_GAMES,
    IDC_EDT_GAME_EXE,
    IDC_BTN_GAME_ADD,
    IDC_BTN_GAME_REMOVE,
    IDC_BTN_GAME_PICK,

    // System controls
    IDC_BTN_CONV_TCVN_UNI = 2301,
    IDC_BTN_CONV_UNI_TCVN,
    IDC_BTN_OPEN_FOLDER,
    IDC_BTN_SYS_AUTOSTART,

    // Tray menu
    IDM_OPEN_PANEL = 3001,
    IDM_TOGGLE_VN,
    IDM_TOGGLE_MANUAL_GAME,
    IDM_TOGGLE_AUTOSTART,
    IDM_METHOD_TELEX,
    IDM_METHOD_VNI,
    IDM_METHOD_VIQR,
    IDM_METHOD_SIMPLE_TELEX,
    IDM_CONVERT_CLIPBOARD_TCVN3_TO_UNI,
    IDM_CONVERT_CLIPBOARD_UNI_TO_TCVN3,
    IDM_EXIT,
};

// ============================================================
// Globals
// ============================================================
HINSTANCE g_hInst = nullptr;
HWND g_hWnd = nullptr;
HFONT g_fRegular = nullptr;
HFONT g_fBold = nullptr;
HFONT g_fTitle = nullptr;
HFONT g_fBig = nullptr;
HFONT g_fSmall = nullptr;
HFONT g_fSmallBold = nullptr;
HFONT g_fMono = nullptr;

HBRUSH g_brCard = nullptr;
HBRUSH g_brSidebar = nullptr;

int g_dpi = 96;
int S(int px) { return MulDiv(px, g_dpi, 96); }

TabPage g_activeTab = TAB_OVERVIEW;
int g_hoverId = 0;

HICON g_iconV = nullptr;
HICON g_iconE = nullptr;
HICON g_iconG = nullptr;
HICON g_iconVGame = nullptr;

// Page control groups
std::vector<HWND> g_tabCtrls[4];

// Control handles
HWND g_hNavOverview = nullptr;
HWND g_hNavTyping = nullptr;
HWND g_hNavGame = nullptr;
HWND g_hNavSystem = nullptr;
HWND g_hBtnHide = nullptr;
HWND g_hBtnExit = nullptr;

HWND g_hBtnToggleVn = nullptr;
HWND g_hBtnManualGame = nullptr;
HWND g_hChkAutostart = nullptr;
HWND g_hCmbCharset = nullptr;
HWND g_hCmbMethod = nullptr;
HWND g_hRadCtrlShift = nullptr;
HWND g_hRadAltZ = nullptr;

HWND g_hChkModernTone = nullptr;
HWND g_hChkSpellCheck = nullptr;
HWND g_hChkAutoRestore = nullptr;
HWND g_hChkStandaloneW = nullptr;
HWND g_hChkMacro = nullptr;
HWND g_hBtnEditMacro = nullptr;

HWND g_hChkGameEnabled = nullptr;
HWND g_hChkGameFullscreen = nullptr;
HWND g_hChkGameLockHotkey = nullptr;
HWND g_hChkGameBlockWin = nullptr;
HWND g_hChkGameSmartChat = nullptr;
HWND g_hListGames = nullptr;
HWND g_hEdtGameExe = nullptr;
HWND g_hBtnGameAdd = nullptr;
HWND g_hBtnGameRemove = nullptr;
HWND g_hBtnGamePick = nullptr;

HWND g_hBtnConvTcvnUni = nullptr;
HWND g_hBtnConvUniTcvn = nullptr;
HWND g_hBtnOpenFolder = nullptr;
HWND g_hBtnSysAutostart = nullptr;

// ============================================================
// Paths & Registry
// ============================================================
std::wstring getExeDir() {
    wchar_t buf[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring p(buf);
    size_t pos = p.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? p.substr(0, pos) : L".";
}
std::wstring getIniPath()   { return getExeDir() + L"\\UniKeyPro.ini"; }
std::wstring getGamesPath() { return getExeDir() + L"\\games.txt"; }
std::wstring getMacroPath() { return getExeDir() + L"\\macros.txt"; }

bool isAutostartEnabled() {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_READ, &hKey) != ERROR_SUCCESS)
        return false;
    DWORD type = 0, sz = 0;
    bool exists = (RegQueryValueExW(hKey, L"UniKeyPro", nullptr, &type, nullptr, &sz) == ERROR_SUCCESS);
    RegCloseKey(hKey);
    return exists;
}

void setAutostartEnabled(bool enable) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Run",
                      0, KEY_WRITE, &hKey) != ERROR_SUCCESS)
        return;
    if (enable) {
        wchar_t exePath[MAX_PATH] = {};
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        std::wstring val = L"\"" + std::wstring(exePath) + L"\" /minimized";
        RegSetValueExW(hKey, L"UniKeyPro", 0, REG_SZ,
                       reinterpret_cast<const BYTE*>(val.c_str()),
                       static_cast<DWORD>((val.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(hKey, L"UniKeyPro");
    }
    RegCloseKey(hKey);
}

// ============================================================
// Dynamic Tray Icons (Neo-brutalist crisp square badges)
// ============================================================
HICON createBadgeIcon(wchar_t letter, COLORREF bgColor, bool greenDot) {
    const int size = 32;
    BITMAPV5HEADER bi = {};
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = size;
    bi.bV5Height = -size;
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask   = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask  = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    HDC hdcScreen = GetDC(nullptr);
    void* bits = nullptr;
    HBITMAP hColor = CreateDIBSection(hdcScreen, reinterpret_cast<BITMAPINFO*>(&bi), DIB_RGB_COLORS, &bits, nullptr, 0);
    HBITMAP hMask = CreateBitmap(size, size, 1, 1, nullptr);

    HDC hdcMem = CreateCompatibleDC(hdcScreen);
    HGDIOBJ oldBmp = SelectObject(hdcMem, hColor);

    HBRUSH hBrush = CreateSolidBrush(bgColor);
    HPEN hPen = CreatePen(PS_SOLID, 2, COL_INK);
    SelectObject(hdcMem, hBrush);
    SelectObject(hdcMem, hPen);
    Rectangle(hdcMem, 0, 0, size, size);
    DeleteObject(hBrush);
    DeleteObject(hPen);

    HFONT hFont = CreateFontW(-22, 0, 0, 0, FW_HEAVY, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ oldF = SelectObject(hdcMem, hFont);
    SetBkMode(hdcMem, TRANSPARENT);
    SetTextColor(hdcMem, RGB(255, 255, 255));
    RECT rc = { 0, -1, size, size };
    wchar_t txt[2] = { letter, 0 };
    DrawTextW(hdcMem, txt, 1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdcMem, oldF);
    DeleteObject(hFont);

    if (greenDot) {
        HBRUSH hDot = CreateSolidBrush(COL_AMBER);
        HPEN hDotPen = CreatePen(PS_SOLID, 2, COL_INK);
        SelectObject(hdcMem, hDot);
        SelectObject(hdcMem, hDotPen);
        Ellipse(hdcMem, 19, 19, 31, 31);
        DeleteObject(hDot);
        DeleteObject(hDotPen);
    }

    DWORD* px = static_cast<DWORD*>(bits);
    for (int i = 0; i < size * size; ++i) px[i] |= 0xFF000000;

    SelectObject(hdcMem, oldBmp);
    DeleteDC(hdcMem);
    ReleaseDC(nullptr, hdcScreen);

    ICONINFO ii = { TRUE, 0, 0, hMask, hColor };
    HICON hIcon = CreateIconIndirect(&ii);
    DeleteObject(hColor);
    DeleteObject(hMask);
    return hIcon;
}

void addTrayIcon() {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hWnd;
    nid.uID = TRAY_ICON_ID;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = g_iconV;
    wcscpy_s(nid.szTip, L"UniKey Pro - Ti\u1EBFng Vi\u1EC7t");
    Shell_NotifyIconW(NIM_ADD, &nid);
}

void removeTrayIcon() {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hWnd;
    nid.uID = TRAY_ICON_ID;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

// ============================================================
// Neo-Brutalist Drawing Primitives
// ============================================================
void fillRectColor(HDC hdc, int x, int y, int w, int h, COLORREF col) {
    RECT rc = { S(x), S(y), S(x + w), S(y + h) };
    HBRUSH br = CreateSolidBrush(col);
    FillRect(hdc, &rc, br);
    DeleteObject(br);
}

void drawBrutalBox(HDC hdc, int x, int y, int w, int h, COLORREF fill, COLORREF border = COL_INK, int shadowOff = 3, int borderW = 2) {
    if (shadowOff > 0) {
        fillRectColor(hdc, x + shadowOff, y + shadowOff, w, h, COL_INK);
    }
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, std::max(1, S(borderW)), border);
    HGDIOBJ oldBr = SelectObject(hdc, br);
    HGDIOBJ oldPn = SelectObject(hdc, pen);
    Rectangle(hdc, S(x), S(y), S(x + w), S(y + h));
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPn);
    DeleteObject(br);
    DeleteObject(pen);
}

void drawTxt(HDC hdc, const wchar_t* text, int x, int y, int w, int h, HFONT font, COLORREF color, UINT fmt = DT_LEFT | DT_VCENTER | DT_SINGLELINE) {
    HGDIOBJ oldF = SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, color);
    RECT rc = { S(x), S(y), S(x + w), S(y + h) };
    DrawTextW(hdc, text, -1, &rc, fmt | DT_NOPREFIX);
    SelectObject(hdc, oldF);
}

void drawTagTab(HDC hdc, const wchar_t* label, int x, int y, int w, COLORREF bg, COLORREF fg) {
    drawBrutalBox(hdc, x, y, w, 20, bg, COL_INK, 0, 1);
    drawTxt(hdc, label, x, y, w, 20, g_fSmallBold, fg, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

// ============================================================
// Config Persistence
// ============================================================
void saveConfig() {
    auto& hook = KeyboardHook::instance();
    const auto& ec = hook.engine().getConfig();
    const auto& gc = hook.gameGuard().getConfig();
    std::wstring ini = getIniPath();
    auto writeInt = [&](const wchar_t* sec, const wchar_t* key, int val) {
        WritePrivateProfileStringW(sec, key, std::to_wstring(val).c_str(), ini.c_str());
    };
    writeInt(L"General", L"Method", static_cast<int>(ec.method));
    writeInt(L"General", L"Charset", static_cast<int>(ec.charset));
    writeInt(L"General", L"ModernTone", ec.modernTonePlacement ? 1 : 0);
    writeInt(L"General", L"SpellCheck", ec.spellCheck ? 1 : 0);
    writeInt(L"General", L"AutoRestore", ec.autoRestoreInvalid ? 1 : 0);
    writeInt(L"General", L"MacroEnabled", ec.macroEnabled ? 1 : 0);
    writeInt(L"General", L"StandaloneW", ec.standaloneWAsU ? 1 : 0);
    writeInt(L"General", L"SwitchHotkey", static_cast<int>(hook.getSwitchHotkey()));
    writeInt(L"GameGuard", L"Enabled", gc.enabled ? 1 : 0);
    writeInt(L"GameGuard", L"AutoDetectFullscreen", gc.autoDetectFullscreen ? 1 : 0);
    writeInt(L"GameGuard", L"LockHotkeyInGame", gc.lockHotkeyInGame ? 1 : 0);
    writeInt(L"GameGuard", L"BlockWinKeyInGame", gc.blockWinKeyInGame ? 1 : 0);
    writeInt(L"GameGuard", L"SmartChatOnEnter", gc.smartChatOnEnter ? 1 : 0);
    hook.gameGuard().saveGameList(getGamesPath());
    hook.macros().saveToFile(getMacroPath());
}

void loadConfig() {
    auto& hook = KeyboardHook::instance();
    std::wstring ini = getIniPath();
    auto readInt = [&](const wchar_t* sec, const wchar_t* key, int def) {
        return GetPrivateProfileIntW(sec, key, def, ini.c_str());
    };
    EngineConfig ec;
    ec.method = static_cast<InputMethod>(readInt(L"General", L"Method", 0));
    ec.charset = static_cast<Charset>(readInt(L"General", L"Charset", 0));
    ec.modernTonePlacement = readInt(L"General", L"ModernTone", 1) != 0;
    ec.spellCheck = readInt(L"General", L"SpellCheck", 1) != 0;
    ec.autoRestoreInvalid = readInt(L"General", L"AutoRestore", 1) != 0;
    ec.macroEnabled = readInt(L"General", L"MacroEnabled", 0) != 0;
    ec.standaloneWAsU = readInt(L"General", L"StandaloneW", 1) != 0;
    hook.engine().setConfig(ec);
    hook.setSwitchHotkey(static_cast<SwitchHotkey>(readInt(L"General", L"SwitchHotkey", 0)));

    GameGuardConfig gc = hook.gameGuard().getConfig();
    gc.enabled = readInt(L"GameGuard", L"Enabled", 1) != 0;
    gc.autoDetectFullscreen = readInt(L"GameGuard", L"AutoDetectFullscreen", 1) != 0;
    gc.lockHotkeyInGame = readInt(L"GameGuard", L"LockHotkeyInGame", 1) != 0;
    gc.blockWinKeyInGame = readInt(L"GameGuard", L"BlockWinKeyInGame", 0) != 0;
    gc.smartChatOnEnter = readInt(L"GameGuard", L"SmartChatOnEnter", 0) != 0;
    hook.gameGuard().setConfig(gc);

    if (GetFileAttributesW(getGamesPath().c_str()) != INVALID_FILE_ATTRIBUTES) {
        hook.gameGuard().loadGameList(getGamesPath());
    }
    hook.macros().loadFromFile(getMacroPath());
}

void refreshGameListBox() {
    if (!g_hListGames) return;
    SendMessageW(g_hListGames, LB_RESETCONTENT, 0, 0);
    for (const auto& exe : KeyboardHook::instance().gameGuard().getConfig().gameExeList) {
        SendMessageW(g_hListGames, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(exe.c_str()));
    }
}

void setActiveTab(TabPage tab) {
    g_activeTab = tab;
    for (int t = 0; t < 4; ++t) {
        bool vis = (t == static_cast<int>(tab));
        for (HWND hw : g_tabCtrls[t]) {
            ShowWindow(hw, vis ? SW_SHOW : SW_HIDE);
        }
    }
    InvalidateRect(g_hNavOverview, nullptr, FALSE);
    InvalidateRect(g_hNavTyping, nullptr, FALSE);
    InvalidateRect(g_hNavGame, nullptr, FALSE);
    InvalidateRect(g_hNavSystem, nullptr, FALSE);
    InvalidateRect(g_hWnd, nullptr, TRUE);
}

void updateStatusAndTray() {
    auto& hook = KeyboardHook::instance();
    auto mode = hook.getEffectiveMode();
    HICON icon = g_iconE;
    std::wstring tip;

    switch (mode) {
        case KeyboardHook::EffectiveMode::Vietnamese:
            icon = g_iconV;
            tip = L"UniKey Pro - Ti\u1EBFng Vi\u1EC7t (V)";
            if (g_hBtnToggleVn) SetWindowTextW(g_hBtnToggleVn, L"CHUY\u1EC2N SANG ANH (E)");
            break;
        case KeyboardHook::EffectiveMode::English:
            icon = g_iconE;
            tip = L"UniKey Pro - Ti\u1EBFng Anh (E)";
            if (g_hBtnToggleVn) SetWindowTextW(g_hBtnToggleVn, L"CHUY\u1EC2N SANG VI\u1EC6T (V)");
            break;
        case KeyboardHook::EffectiveMode::GameBypass:
            icon = g_iconG;
            tip = L"UniKey Pro - GAME MODE (Bypass 0ms)";
            if (g_hBtnToggleVn) SetWindowTextW(g_hBtnToggleVn, L"GAME BYPASS 0MS");
            break;
        case KeyboardHook::EffectiveMode::GameSmartChat:
            icon = g_iconVGame;
            tip = L"UniKey Pro - Chat trong Game";
            if (g_hBtnToggleVn) SetWindowTextW(g_hBtnToggleVn, L"THO\u00C1T CHAT V\u1EC0 E");
            break;
    }

    if (g_hBtnManualGame) {
        SetWindowTextW(g_hBtnManualGame, hook.gameGuard().isManualGameMode()
            ? L"T\u1EAET KH\u00D3A GAME"
            : L"KH\u00D3A GAME (CTRL+ALT+G)");
    }
    if (g_hChkAutostart) {
        SendMessageW(g_hChkAutostart, BM_SETCHECK, isAutostartEnabled() ? BST_CHECKED : BST_UNCHECKED, 0);
    }
    if (g_hBtnSysAutostart) {
        SetWindowTextW(g_hBtnSysAutostart, isAutostartEnabled()
            ? L"KH\u1EDEI \u0110\u1ED8NG C\u00D9NG WIN: \u0110ANG B\u1EACT"
            : L"B\u1EACT KH\u1EDEI \u0110\u1ED8NG C\u00D9NG WINDOWS");
        InvalidateRect(g_hBtnSysAutostart, nullptr, FALSE);
    }

    InvalidateRect(g_hWnd, nullptr, FALSE);
    if (g_hBtnToggleVn) InvalidateRect(g_hBtnToggleVn, nullptr, FALSE);
    if (g_hBtnManualGame) InvalidateRect(g_hBtnManualGame, nullptr, FALSE);
    if (g_hNavGame) InvalidateRect(g_hNavGame, nullptr, FALSE);

    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hWnd;
    nid.uID = TRAY_ICON_ID;
    nid.uFlags = NIF_ICON | NIF_TIP;
    nid.hIcon = icon;
    wcsncpy_s(nid.szTip, tip.c_str(), _TRUNCATE);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

// ============================================================
// Actions
// ============================================================
void convertClipboard(Charset from, Charset to) {
    if (!OpenClipboard(g_hWnd)) return;
    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData) {
        wchar_t* txt = static_cast<wchar_t*>(GlobalLock(hData));
        if (txt) {
            std::wstring converted = VietEngine::convertCharset(txt, from, to);
            GlobalUnlock(hData);
            size_t bytes = (converted.size() + 1) * sizeof(wchar_t);
            HGLOBAL hNew = GlobalAlloc(GMEM_MOVEABLE, bytes);
            if (hNew) {
                memcpy(GlobalLock(hNew), converted.c_str(), bytes);
                GlobalUnlock(hNew);
                EmptyClipboard();
                SetClipboardData(CF_UNICODETEXT, hNew);
            }
        }
    }
    CloseClipboard();
    MessageBoxW(g_hWnd, L"\u0110\u00E3 chuy\u1EC3n m\u00E3 Clipboard th\u00E0nh c\u00F4ng!", L"UniKey Pro", MB_OK | MB_ICONINFORMATION);
}

void showRunningAppPicker() {
    auto apps = GameGuard::enumerateVisibleApps();
    if (apps.empty()) {
        MessageBoxW(g_hWnd, L"Kh\u00F4ng t\u00ECm th\u1EA5y \u1EE9ng d\u1EE5ng n\u00E0o \u0111ang m\u1EDF.", L"Th\u00EAm Game", MB_OK | MB_ICONINFORMATION);
        return;
    }
    HMENU hMenu = CreatePopupMenu();
    for (size_t i = 0; i < apps.size() && i < 25; ++i) {
        std::wstring label = apps[i].exeName + L"  \u2014  " + apps[i].title.substr(0, 48);
        AppendMenuW(hMenu, MF_STRING, 4000 + i, label.c_str());
    }
    POINT pt;
    GetCursorPos(&pt);
    UINT cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, pt.x, pt.y, 0, g_hWnd, nullptr);
    DestroyMenu(hMenu);
    if (cmd >= 4000 && cmd < 4000 + apps.size()) {
        KeyboardHook::instance().gameGuard().addGameExe(apps[cmd - 4000].exeName);
        refreshGameListBox();
        saveConfig();
        KeyboardHook::instance().checkForegroundWindow(GetForegroundWindow());
        updateStatusAndTray();
    }
}

void openMacroEditor() {
    std::wstring path = getMacroPath();
    if (GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        auto& m = KeyboardHook::instance().macros();
        m.addOrUpdate(L"btw", L"nh\u00E2n ti\u1EC7n");
        m.addOrUpdate(L"ko", L"kh\u00F4ng");
        m.addOrUpdate(L"dc", L"\u0111\u01B0\u1EE3c");
        m.saveToFile(path);
    }
    ShellExecuteW(g_hWnd, L"open", L"notepad.exe", path.c_str(), nullptr, SW_SHOW);
}

void syncUiToConfig() {
    auto& hook = KeyboardHook::instance();

    EngineConfig ec = hook.engine().getConfig();
    ec.charset = static_cast<Charset>(SendMessageW(g_hCmbCharset, CB_GETCURSEL, 0, 0));
    ec.method  = static_cast<InputMethod>(SendMessageW(g_hCmbMethod, CB_GETCURSEL, 0, 0));
    ec.modernTonePlacement = (SendMessageW(g_hChkModernTone, BM_GETCHECK, 0, 0) == BST_CHECKED);
    ec.spellCheck          = (SendMessageW(g_hChkSpellCheck, BM_GETCHECK, 0, 0) == BST_CHECKED);
    ec.autoRestoreInvalid  = (SendMessageW(g_hChkAutoRestore, BM_GETCHECK, 0, 0) == BST_CHECKED);
    ec.macroEnabled        = (SendMessageW(g_hChkMacro, BM_GETCHECK, 0, 0) == BST_CHECKED);
    ec.standaloneWAsU      = (SendMessageW(g_hChkStandaloneW, BM_GETCHECK, 0, 0) == BST_CHECKED);
    hook.engine().setConfig(ec);

    bool useCtrlShift = (SendMessageW(g_hRadCtrlShift, BM_GETCHECK, 0, 0) == BST_CHECKED);
    hook.setSwitchHotkey(useCtrlShift ? SwitchHotkey::CtrlShift : SwitchHotkey::AltZ);

    GameGuardConfig gc = hook.gameGuard().getConfig();
    gc.enabled              = (SendMessageW(g_hChkGameEnabled, BM_GETCHECK, 0, 0) == BST_CHECKED);
    gc.autoDetectFullscreen = (SendMessageW(g_hChkGameFullscreen, BM_GETCHECK, 0, 0) == BST_CHECKED);
    gc.lockHotkeyInGame     = (SendMessageW(g_hChkGameLockHotkey, BM_GETCHECK, 0, 0) == BST_CHECKED);
    gc.blockWinKeyInGame    = (SendMessageW(g_hChkGameBlockWin, BM_GETCHECK, 0, 0) == BST_CHECKED);
    gc.smartChatOnEnter     = (SendMessageW(g_hChkGameSmartChat, BM_GETCHECK, 0, 0) == BST_CHECKED);
    hook.gameGuard().setConfig(gc);

    hook.checkForegroundWindow(GetForegroundWindow());
    saveConfig();
    updateStatusAndTray();
}

// ============================================================
// Owner-Drawn Neo-Brutalist Buttons & Nav Items
// ============================================================
WNDPROC g_origBtnProc = nullptr;
LRESULT CALLBACK hoverBtnProc(HWND hw, UINT msg, WPARAM wp, LPARAM lp) {
    int id = GetDlgCtrlID(hw);
    if (msg == WM_MOUSEMOVE && g_hoverId != id) {
        g_hoverId = id;
        InvalidateRect(hw, nullptr, FALSE);
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hw, 0 };
        TrackMouseEvent(&tme);
    } else if (msg == WM_MOUSELEAVE && g_hoverId == id) {
        g_hoverId = 0;
        InvalidateRect(hw, nullptr, FALSE);
    }
    return CallWindowProcW(g_origBtnProc, hw, msg, wp, lp);
}

void drawBrutalButton(const DRAWITEMSTRUCT* dis) {
    HDC hdc = dis->hDC;
    RECT rc = dis->rcItem;
    int id = static_cast<int>(dis->CtlID);
    bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    bool hover = (g_hoverId == id);
    auto& hook = KeyboardHook::instance();
    auto mode = hook.getEffectiveMode();

    bool isNav = (id >= IDC_NAV_OVERVIEW && id <= IDC_NAV_SYSTEM);
    COLORREF parentBg = isNav ? COL_SIDEBAR : (id == IDC_BTN_HIDE || id == IDC_BTN_EXIT ? COL_MINT_BG : COL_CARD);

    // Clear area with parent bg
    HBRUSH pBr = CreateSolidBrush(parentBg);
    FillRect(hdc, &rc, pBr);
    DeleteObject(pBr);

    int sh = pressed ? 1 : S(3);
    int ox = pressed ? S(2) : 0;
    int oy = pressed ? S(2) : 0;
    RECT box = { rc.left + ox, rc.top + oy, rc.right - S(3) + ox, rc.bottom - S(3) + oy };

    COLORREF bg = COL_CARD;
    COLORREF fg = COL_INK;
    bool drawBadge = false;
    std::wstring badgeText;
    COLORREF badgeBg = COL_INK;

    if (isNav) {
        bool active = (id - IDC_NAV_OVERVIEW == static_cast<int>(g_activeTab));
        if (active) {
            bg = (id == IDC_NAV_GAME) ? COL_AMBER : COL_INK;
            fg = (id == IDC_NAV_GAME) ? COL_INK : RGB(255, 255, 255);
        } else {
            bg = hover ? RGB(240, 249, 241) : COL_CARD;
            fg = COL_INK;
        }
        if (id == IDC_NAV_GAME) {
            drawBadge = true;
            badgeText = std::to_wstring(hook.gameGuard().getConfig().gameExeList.size());
            badgeBg = active ? COL_RED : COL_INK;
        } else if (id == IDC_NAV_OVERVIEW) {
            drawBadge = true;
            badgeText = (mode == KeyboardHook::EffectiveMode::GameBypass) ? L"G" :
                        (mode == KeyboardHook::EffectiveMode::English) ? L"E" : L"V";
            badgeBg = (mode == KeyboardHook::EffectiveMode::GameBypass) ? COL_GREEN :
                      (mode == KeyboardHook::EffectiveMode::English) ? COL_BLUE : COL_RED;
        }
    } else if (id == IDC_BTN_HIDE) {
        bg = hover ? RGB(40, 50, 42) : COL_INK;
        fg = RGB(255, 255, 255);
    } else if (id == IDC_BTN_EXIT) {
        bg = hover ? COL_RED : COL_CARD;
        fg = hover ? RGB(255, 255, 255) : COL_RED;
    } else if (id == IDC_BTN_TOGGLE_VN) {
        if (mode == KeyboardHook::EffectiveMode::GameBypass) {
            bg = hover ? COL_GREEN_DK : COL_GREEN;
        } else if (mode == KeyboardHook::EffectiveMode::English) {
            bg = hover ? RGB(29, 78, 216) : COL_BLUE;
        } else {
            bg = hover ? COL_RED_DK : COL_RED;
        }
        fg = RGB(255, 255, 255);
    } else if (id == IDC_BTN_MANUAL_GAME) {
        if (hook.gameGuard().isManualGameMode()) {
            bg = hover ? COL_GREEN_DK : COL_GREEN;
            fg = RGB(255, 255, 255);
        } else {
            bg = hover ? COL_AMBER_DK : COL_AMBER;
            fg = COL_INK;
        }
    } else if (id == IDC_BTN_GAME_ADD || id == IDC_BTN_CONV_TCVN_UNI) {
        bg = hover ? COL_GREEN_DK : COL_GREEN;
        fg = RGB(255, 255, 255);
    } else if (id == IDC_BTN_SYS_AUTOSTART) {
        bg = isAutostartEnabled() ? (hover ? COL_GREEN_DK : COL_GREEN) : (hover ? COL_AMBER_DK : COL_AMBER);
        fg = isAutostartEnabled() ? RGB(255, 255, 255) : COL_INK;
    } else if (id == IDC_BTN_GAME_REMOVE) {
        bg = hover ? COL_RED : COL_CARD;
        fg = hover ? RGB(255, 255, 255) : COL_RED;
    } else {
        bg = hover ? COL_TAG_BG : COL_CARD;
        fg = COL_INK;
    }

    // Draw hard offset shadow
    RECT shadow = { box.left + sh, box.top + sh, box.right + sh, box.bottom + sh };
    HBRUSH sBr = CreateSolidBrush(COL_INK);
    FillRect(hdc, &shadow, sBr);
    DeleteObject(sBr);

    // Draw crisp bordered box
    HBRUSH br = CreateSolidBrush(bg);
    HPEN pen = CreatePen(PS_SOLID, std::max(1, S(2)), COL_INK);
    HGDIOBJ oldBr = SelectObject(hdc, br);
    HGDIOBJ oldPn = SelectObject(hdc, pen);
    Rectangle(hdc, box.left, box.top, box.right, box.bottom);
    SelectObject(hdc, oldBr);
    SelectObject(hdc, oldPn);
    DeleteObject(br);
    DeleteObject(pen);

    wchar_t text[128] = {};
    GetWindowTextW(dis->hwndItem, text, 128);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, fg);
    HGDIOBJ oldF = SelectObject(hdc, isNav ? g_fBold : g_fSmallBold);

    if (isNav) {
        RECT tRc = { box.left + S(14), box.top, box.right - S(42), box.bottom };
        DrawTextW(hdc, text, -1, &tRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        if (drawBadge) {
            RECT bRc = { box.right - S(38), box.top + S(10), box.right - S(10), box.bottom - S(10) };
            HBRUSH bBr = CreateSolidBrush(badgeBg);
            FillRect(hdc, &bRc, bBr);
            DeleteObject(bBr);
            SetTextColor(hdc, RGB(255, 255, 255));
            SelectObject(hdc, g_fSmallBold);
            DrawTextW(hdc, badgeText.c_str(), -1, &bRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
    } else {
        DrawTextW(hdc, text, -1, &box, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(hdc, oldF);
}

// ============================================================
// Control Factory
// ============================================================
HWND mkCtrl(int tabIdx, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h,
            int id, bool bold = false, DWORD exStyle = 0) {
    HWND hw = CreateWindowExW(exStyle, cls, text, WS_CHILD | WS_VISIBLE | style,
                              S(x), S(y), S(w), S(h), g_hWnd,
                              reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                              g_hInst, nullptr);
    SendMessageW(hw, WM_SETFONT, reinterpret_cast<WPARAM>(bold ? g_fBold : g_fRegular), TRUE);
    if ((style & BS_OWNERDRAW) == BS_OWNERDRAW) {
        WNDPROC prev = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hw, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(hoverBtnProc)));
        if (!g_origBtnProc) g_origBtnProc = prev;
    }
    if (tabIdx >= 0 && tabIdx < 4) g_tabCtrls[tabIdx].push_back(hw);
    return hw;
}

void buildControls() {
    auto& hook = KeyboardHook::instance();
    const auto& ec = hook.engine().getConfig();
    const auto& gc = hook.gameGuard().getConfig();

    // ---- Sidebar Navigation (always visible: tabIdx = -1) ----
    g_hNavOverview = mkCtrl(-1, L"BUTTON", L"T\u1ED5ng quan",     BS_OWNERDRAW | WS_TABSTOP, 16, 114, 166, 46, IDC_NAV_OVERVIEW);
    g_hNavTyping   = mkCtrl(-1, L"BUTTON", L"B\u1ED9 g\u00F5 & M\u00E3", BS_OWNERDRAW | WS_TABSTOP, 16, 170, 166, 46, IDC_NAV_TYPING);
    g_hNavGame     = mkCtrl(-1, L"BUTTON", L"Game Guard",         BS_OWNERDRAW | WS_TABSTOP, 16, 226, 166, 46, IDC_NAV_GAME);
    g_hNavSystem   = mkCtrl(-1, L"BUTTON", L"H\u1EC7 th\u1ED1ng", BS_OWNERDRAW | WS_TABSTOP, 16, 282, 166, 46, IDC_NAV_SYSTEM);

    // ---- Header Right Actions (always visible) ----
    g_hBtnHide = mkCtrl(-1, L"BUTTON", L"\u1EA8N KHAY", BS_OWNERDRAW | WS_TABSTOP, 616, 20, 102, 38, IDC_BTN_HIDE);
    g_hBtnExit = mkCtrl(-1, L"BUTTON", L"THO\u00C1T",   BS_OWNERDRAW | WS_TABSTOP, 726, 20, 74, 38, IDC_BTN_EXIT);

    // ================= TAB 0: TỔNG QUAN =================
    // Card A: Quick Switch & Status (x=218, y=110, w=580, h=152)
    g_hBtnToggleVn   = mkCtrl(0, L"BUTTON", L"CHUY\u1EC2N SANG ANH (E)",      BS_OWNERDRAW | WS_TABSTOP, 238, 198, 250, 42, IDC_BTN_TOGGLE_VN);
    g_hBtnManualGame = mkCtrl(0, L"BUTTON", L"KH\u00D3A GAME (CTRL+ALT+G)",   BS_OWNERDRAW | WS_TABSTOP, 502, 198, 274, 42, IDC_BTN_MANUAL_GAME);

    // Card B: Cấu hình nhanh (x=218, y=296, w=580, h=218)
    g_hCmbCharset = mkCtrl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 344, 326, 430, 180, IDC_CMB_CHARSET);
    SendMessageW(g_hCmbCharset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Unicode (d\u1EF1ng s\u1EB5n)"));
    SendMessageW(g_hCmbCharset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"TCVN3 (ABC)"));
    SendMessageW(g_hCmbCharset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"VNI Windows"));
    SendMessageW(g_hCmbCharset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"VIQR"));
    SendMessageW(g_hCmbCharset, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Unicode t\u1ED5 h\u1EE3p"));
    SendMessageW(g_hCmbCharset, CB_SETCURSEL, static_cast<WPARAM>(ec.charset), 0);

    g_hCmbMethod = mkCtrl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 344, 368, 430, 180, IDC_CMB_METHOD);
    SendMessageW(g_hCmbMethod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Telex"));
    SendMessageW(g_hCmbMethod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"VNI"));
    SendMessageW(g_hCmbMethod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"VIQR"));
    SendMessageW(g_hCmbMethod, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Simple Telex"));
    SendMessageW(g_hCmbMethod, CB_SETCURSEL, static_cast<WPARAM>(ec.method), 0);

    g_hRadCtrlShift = mkCtrl(0, L"BUTTON", L"Ctrl + Shift", BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 344, 412, 130, 24, IDC_RAD_CTRLSHIFT, true);
    g_hRadAltZ      = mkCtrl(0, L"BUTTON", L"Alt + Z",      BS_AUTORADIOBUTTON | WS_TABSTOP,            486, 412, 110, 24, IDC_RAD_ALTZ, true);
    SendMessageW(hook.getSwitchHotkey() == SwitchHotkey::CtrlShift ? g_hRadCtrlShift : g_hRadAltZ, BM_SETCHECK, BST_CHECKED, 0);

    // Prominent "Khởi động cùng Windows" right in Overview card!
    g_hChkAutostart = mkCtrl(0, L"BUTTON", L"Kh\u1EDFi \u0111\u1ED9ng c\u00F9ng Windows khi m\u1EDF m\u00E1y", BS_AUTOCHECKBOX | WS_TABSTOP,
                             240, 462, 390, 26, IDC_CHK_AUTOSTART, true);
    SendMessageW(g_hChkAutostart, BM_SETCHECK, isAutostartEnabled() ? BST_CHECKED : BST_UNCHECKED, 0);

    // ================= TAB 1: BỘ GÕ & MÃ =================
    g_hChkModernTone  = mkCtrl(1, L"BUTTON", L"\u0110\u1EB7t d\u1EA5u ki\u1EC3u m\u1EDBi (o\u00E0, u\u00FD thay v\u00EC \u00F2a, \u00FAy)", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 138, 480, 26, IDC_CHK_MODERN_TONE);
    g_hChkSpellCheck  = mkCtrl(1, L"BUTTON", L"B\u1EADt ki\u1EC3m tra ch\u00EDnh t\u1EA3 ti\u1EBFng Vi\u1EC7t", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 174, 480, 26, IDC_CHK_SPELL_CHECK);
    g_hChkAutoRestore = mkCtrl(1, L"BUTTON", L"T\u1EF1 kh\u00F4i ph\u1EE5c ph\u00EDm v\u1EDBi t\u1EEB ti\u1EBFng Anh / sai ch\u00EDnh t\u1EA3", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 210, 500, 26, IDC_CHK_AUTO_RESTORE);
    g_hChkStandaloneW = mkCtrl(1, L"BUTTON", L"Telex: g\u00F5 ph\u00EDm W \u0111\u01A1n l\u1EBB th\u00E0nh \u01B0", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 246, 480, 26, IDC_CHK_STANDALONE_W);

    g_hChkMacro     = mkCtrl(1, L"BUTTON", L"Cho ph\u00E9p g\u00F5 t\u1EAFt (Macro t\u1EEB macros.txt)", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 356, 360, 26, IDC_CHK_MACRO, true);
    g_hBtnEditMacro = mkCtrl(1, L"BUTTON", L"M\u1EDE B\u1EA2NG G\u00D5 T\u1EAET...", BS_OWNERDRAW | WS_TABSTOP, 240, 398, 220, 40, IDC_BTN_EDIT_MACRO);

    SendMessageW(g_hChkModernTone,  BM_SETCHECK, ec.modernTonePlacement ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkSpellCheck,  BM_SETCHECK, ec.spellCheck ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkAutoRestore, BM_SETCHECK, ec.autoRestoreInvalid ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkStandaloneW, BM_SETCHECK, ec.standaloneWAsU ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkMacro,       BM_SETCHECK, ec.macroEnabled ? BST_CHECKED : BST_UNCHECKED, 0);

    // ================= TAB 2: GAME GUARD =================
    g_hChkGameEnabled    = mkCtrl(2, L"BUTTON", L"T\u1EF1 b\u1EADt Game Mode (Bypass 0ms, kh\u00F4ng lo\u1EA1n WASD)", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 132, 520, 24, IDC_CHK_GAME_ENABLED, true);
    g_hChkGameFullscreen = mkCtrl(2, L"BUTTON", L"T\u1EF1 nh\u1EADn di\u1EC7n \u1EE9ng d\u1EE5ng to\u00E0n m\u00E0n h\u00ECnh (Fullscreen)", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 162, 520, 24, IDC_CHK_GAME_FULLSCREEN);
    g_hChkGameLockHotkey = mkCtrl(2, L"BUTTON", L"Kh\u00F3a Ctrl+Shift / Alt+Z trong Game (tr\u00E1nh b\u1EA5m nh\u1EA7m)", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 192, 520, 24, IDC_CHK_GAME_LOCK_HOTKEY);
    g_hChkGameBlockWin   = mkCtrl(2, L"BUTTON", L"Kh\u00F3a ph\u00EDm Windows khi \u0111ang trong Game", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 222, 520, 24, IDC_CHK_GAME_BLOCK_WIN);
    g_hChkGameSmartChat  = mkCtrl(2, L"BUTTON", L"Smart Chat: nh\u1EA5n Enter g\u00F5 TV (Enter/Esc t\u1EF1 v\u1EC1 E)", BS_AUTOCHECKBOX | WS_TABSTOP, 240, 252, 520, 24, IDC_CHK_GAME_SMART_CHAT);

    SendMessageW(g_hChkGameEnabled,    BM_SETCHECK, gc.enabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkGameFullscreen, BM_SETCHECK, gc.autoDetectFullscreen ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkGameLockHotkey, BM_SETCHECK, gc.lockHotkeyInGame ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkGameBlockWin,   BM_SETCHECK, gc.blockWinKeyInGame ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_hChkGameSmartChat,  BM_SETCHECK, gc.smartChatOnEnter ? BST_CHECKED : BST_UNCHECKED, 0);

    g_hListGames = mkCtrl(2, L"LISTBOX", L"", LBS_NOTIFY | WS_VSCROLL | WS_TABSTOP, 240, 336, 310, 160, IDC_LIST_GAMES, false, WS_EX_CLIENTEDGE);
    refreshGameListBox();

    g_hEdtGameExe    = mkCtrl(2, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP, 566, 336, 212, 30, IDC_EDT_GAME_EXE, false, WS_EX_CLIENTEDGE);
    SendMessageW(g_hEdtGameExe, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"v\u00ED d\u1EE5: valorant.exe"));
    g_hBtnGameAdd    = mkCtrl(2, L"BUTTON", L"+ TH\u00CAM", BS_OWNERDRAW | WS_TABSTOP, 566, 376, 102, 36, IDC_BTN_GAME_ADD);
    g_hBtnGameRemove = mkCtrl(2, L"BUTTON", L"X\u00D3A",    BS_OWNERDRAW | WS_TABSTOP, 676, 376, 102, 36, IDC_BTN_GAME_REMOVE);
    g_hBtnGamePick   = mkCtrl(2, L"BUTTON", L"CH\u1ECCN APP \u0110ANG CH\u1EA0Y...", BS_OWNERDRAW | WS_TABSTOP, 566, 422, 212, 38, IDC_BTN_GAME_PICK);

    // ================= TAB 3: HỆ THỐNG =================
    g_hBtnConvTcvnUni  = mkCtrl(3, L"BUTTON", L"CLIPBOARD: TCVN3 \u2192 UNICODE", BS_OWNERDRAW | WS_TABSTOP, 240, 152, 258, 42, IDC_BTN_CONV_TCVN_UNI);
    g_hBtnConvUniTcvn  = mkCtrl(3, L"BUTTON", L"CLIPBOARD: UNICODE \u2192 TCVN3", BS_OWNERDRAW | WS_TABSTOP, 514, 152, 258, 42, IDC_BTN_CONV_UNI_TCVN);
    g_hBtnOpenFolder   = mkCtrl(3, L"BUTTON", L"M\u1EDE TH\u01AF M\u1EE4C C\u1EA4U H\u00CCNH (.INI)", BS_OWNERDRAW | WS_TABSTOP, 240, 326, 260, 42, IDC_BTN_OPEN_FOLDER);
    g_hBtnSysAutostart = mkCtrl(3, L"BUTTON", L"B\u1EACT KH\u1EDEI \u0110\u1ED8NG C\u00D9NG WINDOWS", BS_OWNERDRAW | WS_TABSTOP, 514, 326, 258, 42, IDC_BTN_SYS_AUTOSTART);
}

// ============================================================
// Paint Neo-Brutalist Mint Grid Dashboard
// ============================================================
void paintMainWindow(HDC hdc) {
    RECT client = {};
    GetClientRect(g_hWnd, &client);
    auto& hook = KeyboardHook::instance();
    auto mode = hook.getEffectiveMode();

    // 1. Main Mint Canvas + Subtle Graph Grid
    HBRUSH bgBr = CreateSolidBrush(COL_MINT_BG);
    FillRect(hdc, &client, bgBr);
    DeleteObject(bgBr);

    HPEN gridPen = CreatePen(PS_SOLID, 1, COL_GRID_LINE);
    HGDIOBJ oldP = SelectObject(hdc, gridPen);
    int step = S(28);
    for (int gx = S(kSidebarW); gx < client.right; gx += step) {
        MoveToEx(hdc, gx, S(kHeaderH), nullptr);
        LineTo(hdc, gx, client.bottom);
    }
    for (int gy = S(kHeaderH); gy < client.bottom; gy += step) {
        MoveToEx(hdc, S(kSidebarW), gy, nullptr);
        LineTo(hdc, client.right, gy);
    }
    SelectObject(hdc, oldP);
    DeleteObject(gridPen);

    // 2. Left Sidebar
    fillRectColor(hdc, 0, 0, kSidebarW, kWinH, COL_SIDEBAR);
    HPEN inkPen = CreatePen(PS_SOLID, std::max(1, S(2)), COL_INK);
    oldP = SelectObject(hdc, inkPen);
    MoveToEx(hdc, S(kSidebarW), 0, nullptr);
    LineTo(hdc, S(kSidebarW), client.bottom);
    // Header bottom rule
    MoveToEx(hdc, S(kSidebarW), S(kHeaderH), nullptr);
    LineTo(hdc, client.right, S(kHeaderH));
    SelectObject(hdc, oldP);
    DeleteObject(inkPen);

    // Sidebar brand badge
    COLORREF badgeCol = (mode == KeyboardHook::EffectiveMode::GameBypass) ? COL_GREEN :
                        (mode == KeyboardHook::EffectiveMode::English) ? COL_BLUE : COL_GREEN;
    wchar_t badgeCh[2] = { (mode == KeyboardHook::EffectiveMode::GameBypass) ? L'G' :
                           (mode == KeyboardHook::EffectiveMode::English) ? L'E' : L'V', 0 };
    drawBrutalBox(hdc, 18, 18, 40, 40, badgeCol, COL_INK, 2, 2);
    drawTxt(hdc, badgeCh, 18, 17, 40, 40, g_fTitle, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    drawTxt(hdc, L"UNIKEY PRO", 68, 18, 120, 22, g_fBold, COL_INK);
    drawTxt(hdc, L"v1.0 \u2022 LEDGER", 68, 39, 120, 18, g_fSmall, COL_MUTED);
    drawTxt(hdc, L"WORKSPACE", 18, 86, 140, 20, g_fSmallBold, COL_MUTED);

    // Sidebar footer tip
    drawBrutalBox(hdc, 16, 444, 166, 82, COL_CARD, COL_INK, 2, 2);
    drawTagTab(hdc, L"HOTKEY", 26, 434, 62, COL_AMBER, COL_INK);
    drawTxt(hdc, L"Ctrl + Alt + G", 28, 462, 142, 22, g_fMono, COL_INK);
    drawTxt(hdc, L"Kh\u00F3a Game Mode", 28, 486, 142, 20, g_fSmall, COL_MUTED);
    drawTxt(hdc, L"m\u1ECDi l\u00FAc (0ms)", 28, 502, 142, 18, g_fSmall, COL_MUTED);

    // 3. Top Header Bar
    const wchar_t* pageTitle =
        (g_activeTab == TAB_OVERVIEW) ? L"T\u1ED5ng quan" :
        (g_activeTab == TAB_TYPING)   ? L"B\u1ED9 g\u00F5 & M\u00E3" :
        (g_activeTab == TAB_GAME)     ? L"Game Guard" :
                                        L"H\u1EC7 th\u1ED1ng";
    drawTxt(hdc, pageTitle, 218, 16, 175, 32, g_fBig, COL_INK);

    // Status pill chips next to title (generous gap, zero overlap)
    if (mode == KeyboardHook::EffectiveMode::Vietnamese) {
        drawBrutalBox(hdc, 398, 22, 92, 24, COL_RED, COL_INK, 0, 1);
        drawTxt(hdc, L"VI\u1EC6T \u2022 V", 398, 22, 92, 24, g_fSmallBold, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else if (mode == KeyboardHook::EffectiveMode::English) {
        drawBrutalBox(hdc, 398, 22, 92, 24, COL_BLUE, COL_INK, 0, 1);
        drawTxt(hdc, L"ANH \u2022 E", 398, 22, 92, 24, g_fSmallBold, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    } else {
        drawBrutalBox(hdc, 398, 22, 102, 24, COL_GREEN, COL_INK, 0, 1);
        drawTxt(hdc, L"GAME \u2022 0ms", 398, 22, 102, 24, g_fSmallBold, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    drawBrutalBox(hdc, 508, 22, 96, 24, isAutostartEnabled() ? COL_AMBER : COL_CARD, COL_INK, 0, 1);
    drawTxt(hdc, isAutostartEnabled() ? L"AUTO: B\u1EACT" : L"AUTO: T\u1EAET", 508, 22, 96, 24, g_fSmallBold, COL_INK, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    std::wstring sub = L"HOOK: WH_KEYBOARD_LL  \u2022  GAME BYPASS: " +
                       std::wstring(hook.gameGuard().getConfig().enabled ? L"ON" : L"OFF");
    drawTxt(hdc, sub.c_str(), 218, 48, 390, 20, g_fSmall, COL_MUTED);

    // 4. Active Tab Cards
    if (g_activeTab == TAB_OVERVIEW) {
        // Card A: Live Status & Instant Controls
        drawBrutalBox(hdc, 218, 110, 580, 148, COL_CARD, COL_INK, 3, 2);
        COLORREF tagCol = (mode == KeyboardHook::EffectiveMode::GameBypass) ? COL_GREEN :
                          (mode == KeyboardHook::EffectiveMode::English) ? COL_BLUE : COL_RED;
        drawTagTab(hdc, L"LIVE STATUS", 232, 99, 98, tagCol, RGB(255, 255, 255));

        std::wstring bigMode =
            (mode == KeyboardHook::EffectiveMode::Vietnamese)    ? L"\u0110ang g\u00F5 Ti\u1EBFng Vi\u1EC7t" :
            (mode == KeyboardHook::EffectiveMode::English)       ? L"\u0110ang g\u00F5 Ti\u1EBFng Anh" :
            (mode == KeyboardHook::EffectiveMode::GameBypass)    ? L"GAME MODE \u2014 Bypass 0ms" :
                                                                   L"Chat Ti\u1EBFng Vi\u1EC7t trong Game";
        drawTxt(hdc, bigMode.c_str(), 238, 128, 380, 32, g_fBig, COL_INK);

        std::wstring desc = (mode == KeyboardHook::EffectiveMode::GameBypass)
            ? (hook.gameGuard().isManualGameMode() ? L"Kh\u00F3a th\u1EE7 c\u00F4ng \u2022 Nh\u1EA3 th\u1EB3ng ph\u00EDm WASD"
                                                   : L"Ph\u00E1t hi\u1EC7n: " + hook.gameGuard().currentReason())
            : L"Kh\u00F4ng lo\u1EA1n ph\u00EDm khi ch\u01A1i game \u2022 Chuy\u1EC3n nhanh b\u1EB1ng Ctrl+Shift / Alt+Z";
        drawTxt(hdc, desc.c_str(), 238, 160, 540, 22, g_fSmall, COL_MUTED);

        // Card B: Core Typing Config + Autostart
        drawBrutalBox(hdc, 218, 294, 580, 222, COL_CARD, COL_INK, 3, 2);
        drawTagTab(hdc, L"QUICK CONFIG", 232, 283, 108, COL_INK, RGB(255, 255, 255));

        drawTxt(hdc, L"B\u1EA3ng m\u00E3:",      240, 326, 98, 28, g_fBold, COL_INK);
        drawTxt(hdc, L"Ki\u1EC3u g\u00F5:",       240, 368, 98, 28, g_fBold, COL_INK);
        drawTxt(hdc, L"Ph\u00EDm chuy\u1EC3n:",   240, 412, 98, 24, g_fBold, COL_INK);

        // Divider above Autostart
        oldP = SelectObject(hdc, inkPen);
        MoveToEx(hdc, S(240), S(448), nullptr);
        LineTo(hdc, S(774), S(448));
        SelectObject(hdc, oldP);
    }
    else if (g_activeTab == TAB_TYPING) {
        drawBrutalBox(hdc, 218, 110, 580, 186, COL_CARD, COL_INK, 3, 2);
        drawTagTab(hdc, L"SPELL & TONE", 232, 99, 108, COL_INK, RGB(255, 255, 255));

        drawBrutalBox(hdc, 218, 326, 580, 146, COL_CARD, COL_INK, 3, 2);
        drawTagTab(hdc, L"MACRO TABLE", 232, 315, 108, COL_AMBER, COL_INK);
        drawTxt(hdc, L"T\u1EF1 \u0111\u1ED9ng m\u1EDF r\u1ED9ng ch\u1EEF t\u1EAFt khi b\u1EA5m Space (l\u01B0u trong macros.txt)",
                240, 444, 520, 20, g_fSmall, COL_MUTED);
    }
    else if (g_activeTab == TAB_GAME) {
        drawBrutalBox(hdc, 218, 110, 580, 180, COL_CARD, COL_INK, 3, 2);
        drawTagTab(hdc, L"GAME GUARD PRO", 232, 99, 128, COL_GREEN, RGB(255, 255, 255));

        drawBrutalBox(hdc, 218, 316, 580, 202, COL_CARD, COL_INK, 3, 2);
        drawTagTab(hdc, L"GAME LIST (.EXE)", 232, 305, 128, COL_INK, RGB(255, 255, 255));
        drawTxt(hdc, L"Th\u00EAm t\u00EAn file .exe c\u1EE7a game ho\u1EB7c ch\u1ECDn t\u1EEB app \u0111ang m\u1EDF.",
                566, 468, 214, 34, g_fSmall, COL_MUTED, DT_LEFT | DT_WORDBREAK);
    }
    else if (g_activeTab == TAB_SYSTEM) {
        drawBrutalBox(hdc, 218, 110, 580, 118, COL_CARD, COL_INK, 3, 2);
        drawTagTab(hdc, L"CLIPBOARD CONVERT", 232, 99, 146, COL_AMBER, COL_INK);
        drawTxt(hdc, L"Chuy\u1EC3n m\u00E3 nhanh v\u0103n b\u1EA3n \u0111ang copy trong Clipboard:", 240, 124, 500, 22, g_fSmall, COL_MUTED);

        drawBrutalBox(hdc, 218, 258, 580, 140, COL_CARD, COL_INK, 3, 2);
        drawTagTab(hdc, L"PORTABLE CONFIG", 232, 247, 134, COL_INK, RGB(255, 255, 255));
        std::wstring info = L"Th\u01B0 m\u1EE5c l\u01B0u: " + getExeDir();
        drawTxt(hdc, info.c_str(), 240, 280, 540, 22, g_fMono, COL_INK);
        drawTxt(hdc, L"G\u1ED3m UniKeyPro.ini, games.txt, macros.txt.", 240, 302, 540, 20, g_fSmall, COL_MUTED);
    }
}

void showTrayMenu() {
    auto& hook = KeyboardHook::instance();
    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING | MF_DEFAULT, IDM_OPEN_PANEL, L"M\u1EDF b\u1EA3ng \u0111i\u1EC1u khi\u1EC3n UniKey Pro");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING | (hook.isVietnameseEnabled() ? MF_CHECKED : 0),
                IDM_TOGGLE_VN, L"Ch\u1EBF \u0111\u1ED9 Ti\u1EBFng Vi\u1EC7t (V)");
    AppendMenuW(hMenu, MF_STRING | (hook.gameGuard().isManualGameMode() ? MF_CHECKED : 0),
                IDM_TOGGLE_MANUAL_GAME, L"Kh\u00F3a Game Mode th\u1EE7 c\u00F4ng (Ctrl+Alt+G)");
    AppendMenuW(hMenu, MF_STRING | (isAutostartEnabled() ? MF_CHECKED : 0),
                IDM_TOGGLE_AUTOSTART, L"Kh\u1EDFi \u0111\u1ED9ng c\u00F9ng Windows");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    InputMethod m = hook.engine().getConfig().method;
    AppendMenuW(hMenu, MF_STRING | (m == InputMethod::Telex ? MF_CHECKED : 0), IDM_METHOD_TELEX, L"Telex");
    AppendMenuW(hMenu, MF_STRING | (m == InputMethod::VNI ? MF_CHECKED : 0), IDM_METHOD_VNI, L"VNI");
    AppendMenuW(hMenu, MF_STRING | (m == InputMethod::VIQR ? MF_CHECKED : 0), IDM_METHOD_VIQR, L"VIQR");
    AppendMenuW(hMenu, MF_STRING | (m == InputMethod::SimpleTelex ? MF_CHECKED : 0), IDM_METHOD_SIMPLE_TELEX, L"Simple Telex");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_CONVERT_CLIPBOARD_TCVN3_TO_UNI, L"Clipboard: TCVN3 \u2192 Unicode");
    AppendMenuW(hMenu, MF_STRING, IDM_CONVERT_CLIPBOARD_UNI_TO_TCVN3, L"Clipboard: Unicode \u2192 TCVN3");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, IDM_EXIT, L"K\u1EBFt th\u00FAc");

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(g_hWnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, g_hWnd, nullptr);
    DestroyMenu(hMenu);
}

void showMainPanel() {
    ShowWindow(g_hWnd, SW_SHOW);
    ShowWindow(g_hWnd, SW_RESTORE);
    SetForegroundWindow(g_hWnd);
}

// ============================================================
// WndProc
// ============================================================
LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            g_hWnd = hwnd;
            buildControls();
            setActiveTab(TAB_OVERVIEW);
            addTrayIcon();
            KeyboardHook::instance().install(hwnd);
            SetTimer(hwnd, ID_TIMER_FG, 500, nullptr);
            updateStatusAndTray();
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            paintMainWindow(hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DRAWITEM:
            drawBrutalButton(reinterpret_cast<const DRAWITEMSTRUCT*>(lParam));
            return TRUE;

        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            SetBkMode(hdc, TRANSPARENT);
            HWND hCtl = reinterpret_cast<HWND>(lParam);
            if (hCtl == g_hChkGameEnabled) SetTextColor(hdc, COL_GREEN);
            else SetTextColor(hdc, COL_INK);
            return reinterpret_cast<LRESULT>(g_brCard);
        }

        case WM_TIMER:
            if (wParam == ID_TIMER_FG) {
                KeyboardHook::instance().checkForegroundWindow(GetForegroundWindow());
            }
            return 0;

        case WM_APP_TOGGLE_VN:
            KeyboardHook::instance().toggleVietnamese();
            return 0;

        case WM_APP_TOGGLE_MANUAL_GAME: {
            auto& gg = KeyboardHook::instance().gameGuard();
            gg.setManualGameMode(!gg.isManualGameMode());
            KeyboardHook::instance().engine().reset();
            updateStatusAndTray();
            return 0;
        }

        case WM_APP_STATE_CHANGED:
        case WM_APP_GAME_CHANGED:
            updateStatusAndTray();
            return 0;

        case WM_TRAYICON:
            if (lParam == WM_LBUTTONUP) KeyboardHook::instance().toggleVietnamese();
            else if (lParam == WM_LBUTTONDBLCLK) showMainPanel();
            else if (lParam == WM_RBUTTONUP) showTrayMenu();
            return 0;

        case WM_COMMAND: {
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);
            auto& hook = KeyboardHook::instance();

            switch (id) {
                case IDC_NAV_OVERVIEW: setActiveTab(TAB_OVERVIEW); return 0;
                case IDC_NAV_TYPING:   setActiveTab(TAB_TYPING);   return 0;
                case IDC_NAV_GAME:     setActiveTab(TAB_GAME);     return 0;
                case IDC_NAV_SYSTEM:   setActiveTab(TAB_SYSTEM);   return 0;

                case IDC_BTN_HIDE: ShowWindow(hwnd, SW_HIDE); return 0;
                case IDC_BTN_EXIT:
                case IDM_EXIT:
                    saveConfig();
                    DestroyWindow(hwnd);
                    return 0;

                case IDC_BTN_TOGGLE_VN:
                    hook.toggleVietnamese();
                    return 0;
                case IDC_BTN_MANUAL_GAME:
                case IDM_TOGGLE_MANUAL_GAME:
                    hook.gameGuard().setManualGameMode(!hook.gameGuard().isManualGameMode());
                    hook.engine().reset();
                    updateStatusAndTray();
                    return 0;
                case IDC_CHK_AUTOSTART:
                    setAutostartEnabled(SendMessageW(g_hChkAutostart, BM_GETCHECK, 0, 0) == BST_CHECKED);
                    updateStatusAndTray();
                    return 0;
                case IDC_BTN_SYS_AUTOSTART:
                case IDM_TOGGLE_AUTOSTART:
                    setAutostartEnabled(!isAutostartEnabled());
                    updateStatusAndTray();
                    return 0;
                case IDC_BTN_EDIT_MACRO:
                    openMacroEditor();
                    return 0;
                case IDC_BTN_GAME_ADD: {
                    wchar_t buf[256] = {};
                    GetWindowTextW(g_hEdtGameExe, buf, 256);
                    std::wstring exe = GameGuard::normalizeExeName(buf);
                    if (!exe.empty()) {
                        if (exe.find(L".exe") == std::wstring::npos) exe += L".exe";
                        hook.gameGuard().addGameExe(exe);
                        SetWindowTextW(g_hEdtGameExe, L"");
                        refreshGameListBox();
                        saveConfig();
                        hook.checkForegroundWindow(GetForegroundWindow());
                        updateStatusAndTray();
                    }
                    return 0;
                }
                case IDC_BTN_GAME_REMOVE: {
                    int sel = static_cast<int>(SendMessageW(g_hListGames, LB_GETCURSEL, 0, 0));
                    if (sel >= 0) {
                        wchar_t buf[256] = {};
                        SendMessageW(g_hListGames, LB_GETTEXT, sel, reinterpret_cast<LPARAM>(buf));
                        hook.gameGuard().removeGameExe(buf);
                        refreshGameListBox();
                        saveConfig();
                        hook.checkForegroundWindow(GetForegroundWindow());
                        updateStatusAndTray();
                    }
                    return 0;
                }
                case IDC_BTN_GAME_PICK:
                    showRunningAppPicker();
                    return 0;
                case IDC_BTN_CONV_TCVN_UNI:
                case IDM_CONVERT_CLIPBOARD_TCVN3_TO_UNI:
                    convertClipboard(Charset::TCVN3, Charset::Unicode);
                    return 0;
                case IDC_BTN_CONV_UNI_TCVN:
                case IDM_CONVERT_CLIPBOARD_UNI_TO_TCVN3:
                    convertClipboard(Charset::Unicode, Charset::TCVN3);
                    return 0;
                case IDC_BTN_OPEN_FOLDER:
                    ShellExecuteW(hwnd, L"open", getExeDir().c_str(), nullptr, nullptr, SW_SHOW);
                    return 0;

                case IDC_CMB_CHARSET:
                case IDC_CMB_METHOD:
                    if (code == CBN_SELCHANGE) syncUiToConfig();
                    return 0;

                case IDC_RAD_CTRLSHIFT:
                case IDC_RAD_ALTZ:
                case IDC_CHK_MODERN_TONE:
                case IDC_CHK_SPELL_CHECK:
                case IDC_CHK_AUTO_RESTORE:
                case IDC_CHK_MACRO:
                case IDC_CHK_STANDALONE_W:
                case IDC_CHK_GAME_ENABLED:
                case IDC_CHK_GAME_FULLSCREEN:
                case IDC_CHK_GAME_LOCK_HOTKEY:
                case IDC_CHK_GAME_BLOCK_WIN:
                case IDC_CHK_GAME_SMART_CHAT:
                    syncUiToConfig();
                    return 0;

                case IDM_OPEN_PANEL: showMainPanel(); return 0;
                case IDM_TOGGLE_VN:  hook.setVietnameseEnabled(!hook.isVietnameseEnabled()); return 0;
                case IDM_METHOD_TELEX:
                    SendMessageW(g_hCmbMethod, CB_SETCURSEL, static_cast<int>(InputMethod::Telex), 0);
                    syncUiToConfig(); return 0;
                case IDM_METHOD_VNI:
                    SendMessageW(g_hCmbMethod, CB_SETCURSEL, static_cast<int>(InputMethod::VNI), 0);
                    syncUiToConfig(); return 0;
                case IDM_METHOD_VIQR:
                    SendMessageW(g_hCmbMethod, CB_SETCURSEL, static_cast<int>(InputMethod::VIQR), 0);
                    syncUiToConfig(); return 0;
                case IDM_METHOD_SIMPLE_TELEX:
                    SendMessageW(g_hCmbMethod, CB_SETCURSEL, static_cast<int>(InputMethod::SimpleTelex), 0);
                    syncUiToConfig(); return 0;
            }
            return 0;
        }

        case WM_CLOSE:
            ShowWindow(hwnd, SW_HIDE);
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, ID_TIMER_FG);
            KeyboardHook::instance().uninstall();
            removeTrayIcon();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR lpCmdLine, int) {
    SetProcessDPIAware();

    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\UniKeyPro_SingleInstance_Mutex");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        HWND existing = FindWindowW(L"UniKeyProMainWnd", nullptr);
        if (existing) {
            ShowWindow(existing, SW_SHOW);
            ShowWindow(existing, SW_RESTORE);
            SetForegroundWindow(existing);
        }
        return 0;
    }

    g_hInst = hInstance;
    HDC hdcScreen = GetDC(nullptr);
    g_dpi = GetDeviceCaps(hdcScreen, LOGPIXELSX);
    ReleaseDC(nullptr, hdcScreen);

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);
    loadConfig();

    g_brCard    = CreateSolidBrush(COL_CARD);
    g_brSidebar = CreateSolidBrush(COL_SIDEBAR);

    g_fRegular   = CreateFontW(-S(14), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_fBold      = CreateFontW(-S(14), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_fTitle     = CreateFontW(-S(20), 0, 0, 0, FW_HEAVY, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_fBig       = CreateFontW(-S(22), 0, 0, 0, FW_HEAVY, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_fSmall     = CreateFontW(-S(12), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_fSmallBold = CreateFontW(-S(12), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_fMono      = CreateFontW(-S(13), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Consolas");

    g_iconV     = createBadgeIcon(L'V', COL_RED, false);
    g_iconE     = createBadgeIcon(L'E', COL_BLUE, false);
    g_iconG     = createBadgeIcon(L'G', COL_GREEN, false);
    g_iconVGame = createBadgeIcon(L'V', COL_RED, true);

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = wndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = g_iconV;
    wc.hIconSm = g_iconV;
    wc.hbrBackground = CreateSolidBrush(COL_MINT_BG);
    wc.lpszClassName = L"UniKeyProMainWnd";
    RegisterClassExW(&wc);

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc = { 0, 0, S(kWinW), S(kWinH) };
    AdjustWindowRect(&rc, style, FALSE);

    int winW = rc.right - rc.left;
    int winH = rc.bottom - rc.top;
    int sx = (GetSystemMetrics(SM_CXSCREEN) - winW) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - winH) / 2;

    HWND hwnd = CreateWindowExW(0, L"UniKeyProMainWnd", L"UniKey Pro 1.0  \u2014  Game Guard Dashboard",
                                style, sx, sy, winW, winH, nullptr, nullptr, hInstance, nullptr);

    bool startMinimized = (lpCmdLine && wcsstr(lpCmdLine, L"/minimized") != nullptr);
    ShowWindow(hwnd, startMinimized ? SW_HIDE : SW_SHOW);
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (g_iconV) DestroyIcon(g_iconV);
    if (g_iconE) DestroyIcon(g_iconE);
    if (g_iconG) DestroyIcon(g_iconG);
    if (g_iconVGame) DestroyIcon(g_iconVGame);
    if (g_fRegular) DeleteObject(g_fRegular);
    if (g_fBold) DeleteObject(g_fBold);
    if (g_fTitle) DeleteObject(g_fTitle);
    if (g_fBig) DeleteObject(g_fBig);
    if (g_fSmall) DeleteObject(g_fSmall);
    if (g_fSmallBold) DeleteObject(g_fSmallBold);
    if (g_fMono) DeleteObject(g_fMono);
    if (g_brCard) DeleteObject(g_brCard);
    if (g_brSidebar) DeleteObject(g_brSidebar);
    if (hMutex) CloseHandle(hMutex);
    return 0;
}
