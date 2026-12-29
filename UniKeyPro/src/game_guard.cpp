#include "game_guard.h"
#include <algorithm>
#include <cwctype>
#include <cstdio>

namespace {

std::wstring toLowerW(std::wstring s) {
    std::transform(s.begin(), s.end(), s.begin(), [](wchar_t c) { return towlower(c); });
    return s;
}

std::string toUtf8(const std::wstring& ws) {
    if (ws.empty()) return {};
    int sz = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (sz <= 1) return {};
    std::string out(sz - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &out[0], sz, nullptr, nullptr);
    return out;
}

std::wstring fromUtf8(const std::string& s) {
    if (s.empty()) return {};
    int sz = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    if (sz <= 1) return {};
    std::wstring out(sz - 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &out[0], sz);
    return out;
}

const wchar_t* kDefaultGames[] = {
    L"valorant-win64-shipping.exe",
    L"valorant.exe",
    L"cs2.exe",
    L"csgo.exe",
    L"league of legends.exe",
    L"teamfighttactics.exe",
    L"tft.exe",
    L"dota2.exe",
    L"tslgame.exe",
    L"genshinimpact.exe",
    L"starrail.exe",
    L"zenlesszonezero.exe",
    L"minecraft.windows.exe",
    L"javaw.exe",
    L"robloxplayerbeta.exe",
    L"gta5.exe",
    L"r5apex.exe",
    L"fortniteclient-win64-shipping.exe",
    L"overwatch.exe",
    L"rocketleague.exe",
    L"eldenring.exe",
    L"cyberpunk2077.exe",
    L"narakabladepoint.exe",
    L"crossfire.exe",
    L"audition.exe",
    L"fclauncher.exe",
    L"fconline.exe",
    L"fifa23.exe",
    L"fc24.exe",
    L"fc25.exe",
    L"cod.exe",
    L"modernwarfare.exe",
    L"pubglite-win64-shipping.exe",
    L"destiny2.exe",
    L"warframe.x64.exe",
    L"pathofexile.exe",
    L"pathofexile2.exe",
    L"blackdesert64.exe",
    L"honkai.exe",
    L"wuthering waves.exe",
    L"client-win64-shipping.exe",
    L"palworld-win64-shipping.exe",
    L"terraria.exe",
    L"stardew valley.exe",
    L"osu!.exe",
    L"left4dead2.exe",
    L"hl2.exe",
    L"deadbydaylight-win64-shipping.exe",
    L"rainbowsix.exe",
    L"brawlhalla.exe",
    // Remote desktop apps (pass raw physical keys so the remote PC's own UniKey handles Vietnamese cleanly)
    L"crossdesk.exe",
    L"ultraviewer_desktop.exe",
    L"rustdesk.exe",
    L"anydesk.exe",
    L"teamviewer.exe",
    L"parsec.exe",
    L"mstsc.exe",
};

const wchar_t* kDefaultExcludedFullscreen[] = {
    L"explorer.exe",
    L"chrome.exe",
    L"msedge.exe",
    L"firefox.exe",
    L"brave.exe",
    L"opera.exe",
    L"vlc.exe",
    L"mpv.exe",
    L"potplayermini64.exe",
    L"code.exe",
    L"devenv.exe",
    L"windowsterminal.exe",
    L"powershell.exe",
    L"cmd.exe",
    L"notepad.exe",
    L"notepad++.exe",
    L"winword.exe",
    L"excel.exe",
    L"powerpnt.exe",
    L"discord.exe",
    L"telegram.exe",
    L"zalo.exe",
    L"unikeypro.exe",
    L"searchhost.exe",
    L"shellexperiencehost.exe",
    L"startmenuexperiencehost.exe",
    L"lockapp.exe",
};

} // namespace

GameGuard::GameGuard() {
    loadDefaultPresets();
}

void GameGuard::setConfig(const GameGuardConfig& cfg) {
    cfg_ = cfg;
    for (auto& e : cfg_.gameExeList) e = normalizeExeName(e);
    for (auto& e : cfg_.excludedExeList) e = normalizeExeName(e);
}

void GameGuard::loadDefaultPresets() {
    cfg_.gameExeList.clear();
    for (const wchar_t* g : kDefaultGames) {
        cfg_.gameExeList.push_back(g);
    }
    cfg_.excludedExeList.clear();
    for (const wchar_t* ex : kDefaultExcludedFullscreen) {
        cfg_.excludedExeList.push_back(ex);
    }
}

std::wstring GameGuard::normalizeExeName(const std::wstring& name) {
    std::wstring s = name;
    // Strip path if present
    size_t slash = s.find_last_of(L"\\/");
    if (slash != std::wstring::npos) {
        s = s.substr(slash + 1);
    }
    // Trim whitespace
    while (!s.empty() && (s.front() == L' ' || s.front() == L'\t' || s.front() == L'"')) s.erase(s.begin());
    while (!s.empty() && (s.back() == L' ' || s.back() == L'\t' || s.back() == L'"' || s.back() == L'\r' || s.back() == L'\n')) s.pop_back();
    return toLowerW(s);
}

void GameGuard::addGameExe(const std::wstring& exeName) {
    std::wstring norm = normalizeExeName(exeName);
    if (norm.empty()) return;
    if (!isExeInList(norm)) {
        cfg_.gameExeList.push_back(norm);
    }
}

void GameGuard::removeGameExe(const std::wstring& exeName) {
    std::wstring norm = normalizeExeName(exeName);
    cfg_.gameExeList.erase(
        std::remove(cfg_.gameExeList.begin(), cfg_.gameExeList.end(), norm),
        cfg_.gameExeList.end());
}

bool GameGuard::isExeInList(const std::wstring& exeName) const {
    std::wstring norm = normalizeExeName(exeName);
    for (const auto& g : cfg_.gameExeList) {
        if (g == norm) return true;
    }
    return false;
}

bool GameGuard::isExcludedExe(const std::wstring& exeName) const {
    std::wstring norm = normalizeExeName(exeName);
    for (const auto& ex : cfg_.excludedExeList) {
        if (ex == norm) return true;
    }
    return false;
}

std::wstring GameGuard::getProcessExeNameFromHwnd(HWND hwnd) {
    if (!hwnd) return {};
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (!pid) return {};

    HANDLE hProc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!hProc) return {};

    wchar_t path[MAX_PATH * 2] = {};
    DWORD sz = MAX_PATH * 2;
    std::wstring result;
    if (QueryFullProcessImageNameW(hProc, 0, path, &sz) && sz > 0) {
        result = normalizeExeName(path);
    }
    CloseHandle(hProc);
    return result;
}

bool GameGuard::isWindowFullscreen(HWND hwnd) {
    if (!hwnd || !IsWindowVisible(hwnd) || IsIconic(hwnd)) return false;

    wchar_t cls[128] = {};
    GetClassNameW(hwnd, cls, 128);
    std::wstring clsName = toLowerW(cls);
    if (clsName == L"progman" || clsName == L"workerw" || clsName == L"shell_traywnd" ||
        clsName == L"shell_secondarytraywnd" || clsName == L"dv2controlhost") {
        return false;
    }

    RECT wr = {};
    if (!GetWindowRect(hwnd, &wr)) return false;

    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONULL);
    if (!mon) return false;
    MONITORINFO mi = {};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return false;

    // Allow small border tolerance
    bool coversMonitor =
        wr.left <= mi.rcMonitor.left + 2 &&
        wr.top <= mi.rcMonitor.top + 2 &&
        wr.right >= mi.rcMonitor.right - 2 &&
        wr.bottom >= mi.rcMonitor.bottom - 2;

    if (!coversMonitor) return false;

    // Ignore normal maximized windows with standard caption/border unless borderless
    LONG style = GetWindowLongW(hwnd, GWL_STYLE);
    bool isMaximized = (style & WS_MAXIMIZE) != 0;
    bool hasCaption = (style & WS_CAPTION) == WS_CAPTION;
    if (isMaximized && hasCaption) return false;

    return true;
}

bool GameGuard::refreshForegroundState(HWND hwnd) {
    bool prevInGame = inGame_;
    std::wstring prevExe = currentExe_;
    currentHwnd_ = hwnd;
    currentExe_ = getProcessExeNameFromHwnd(hwnd);

    bool detected = false;
    std::wstring reason;

    if (cfg_.enabled && !currentExe_.empty()) {
        if (isExeInList(currentExe_)) {
            detected = true;
            reason = L"Danh s\u00E1ch game: " + currentExe_;
        } else if (cfg_.autoDetectFullscreen && !isExcludedExe(currentExe_) && isWindowFullscreen(hwnd)) {
            detected = true;
            reason = L"To\u00E0n m\u00E0n h\u00ECnh: " + currentExe_;
        }
    }

    inGame_ = detected;
    currentReason_ = reason;

    if (prevInGame != inGame_ || prevExe != currentExe_) {
        smartChatActive_ = false; // Always reset smart chat when switching app
        return true;
    }
    return false;
}

bool GameGuard::loadGameList(const std::wstring& path) {
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return true; }
    std::string data(sz, 0);
    fread(&data[0], 1, sz, f);
    fclose(f);

    cfg_.gameExeList.clear();
    size_t pos = 0;
    if (data.size() >= 3 && (unsigned char)data[0] == 0xEF && (unsigned char)data[1] == 0xBB && (unsigned char)data[2] == 0xBF) {
        pos = 3;
    }
    while (pos < data.size()) {
        size_t eol = data.find('\n', pos);
        if (eol == std::string::npos) eol = data.size();
        std::string line = data.substr(pos, eol - pos);
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        pos = eol + 1;
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        std::wstring exe = normalizeExeName(fromUtf8(line));
        if (!exe.empty()) addGameExe(exe);
    }
    return true;
}

bool GameGuard::saveGameList(const std::wstring& path) const {
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    fwrite(bom, 1, 3, f);
    const char* header = "; UniKey Pro Game List (one exe per line)\r\n";
    fwrite(header, 1, strlen(header), f);
    for (const auto& exe : cfg_.gameExeList) {
        std::string line = toUtf8(exe) + "\r\n";
        fwrite(line.c_str(), 1, line.size(), f);
    }
    fclose(f);
    return true;
}

struct EnumData {
    std::vector<GameGuard::RunningApp>* apps;
    DWORD selfPid;
};

BOOL CALLBACK enumWindowsProc(HWND hwnd, LPARAM lParam) {
    auto* data = reinterpret_cast<EnumData*>(lParam);
    if (!IsWindowVisible(hwnd)) return TRUE;
    int len = GetWindowTextLengthW(hwnd);
    if (len <= 0) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == data->selfPid) return TRUE;

    LONG exStyle = GetWindowLongW(hwnd, GWL_EXSTYLE);
    if (exStyle & WS_EX_TOOLWINDOW) return TRUE;

    std::wstring exe = GameGuard::getProcessExeNameFromHwnd(hwnd);
    if (exe.empty() || exe == L"explorer.exe" || exe == L"applicationframehost.exe") return TRUE;

    std::wstring title(len + 1, 0);
    GetWindowTextW(hwnd, &title[0], len + 1);
    title.resize(wcslen(title.c_str()));

    // Deduplicate by exe
    for (const auto& existing : *data->apps) {
        if (existing.exeName == exe) return TRUE;
    }
    data->apps->push_back({ hwnd, title, exe });
    return TRUE;
}

std::vector<GameGuard::RunningApp> GameGuard::enumerateVisibleApps() {
    std::vector<GameGuard::RunningApp> apps;
    EnumData data{ &apps, GetCurrentProcessId() };
    EnumWindows(enumWindowsProc, reinterpret_cast<LPARAM>(&data));
    return apps;
}
