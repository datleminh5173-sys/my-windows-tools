#pragma once
#include <windows.h>
#include <string>
#include <vector>

struct GameGuardConfig {
    bool enabled = true;               // Master toggle for Game Mode protection
    bool autoDetectFullscreen = true;  // Treat fullscreen windows as games
    bool autoSwitchBypass = true;      // Auto bypass Vietnamese typing inside games
    bool lockHotkeyInGame = true;      // Ignore Ctrl+Shift / Alt+Z inside games
    bool blockWinKeyInGame = false;    // Swallow Windows key inside games
    bool smartChatOnEnter = false;     // Press Enter in game to temporarily chat in VN; Enter/Esc returns to bypass
    std::vector<std::wstring> gameExeList; // Lowercase exe names e.g. "valorant-win64-shipping.exe"
    std::vector<std::wstring> excludedExeList; // Non-game fullscreen apps (browsers, players)
};

class GameGuard {
public:
    GameGuard();

    void setConfig(const GameGuardConfig& cfg);
    const GameGuardConfig& getConfig() const { return cfg_; }

    void loadDefaultPresets();
    void addGameExe(const std::wstring& exeName);
    void removeGameExe(const std::wstring& exeName);
    bool isExeInList(const std::wstring& exeName) const;

    // Evaluates current foreground window and updates cached game state.
    // Returns true if state changed.
    bool refreshForegroundState(HWND hwnd);

    bool isInGame() const { return inGame_; }
    bool isSmartChatActive() const { return inGame_ && smartChatActive_; }
    void setSmartChatActive(bool active) { smartChatActive_ = active; }
    void toggleSmartChat() { if (inGame_) smartChatActive_ = !smartChatActive_; }

    const std::wstring& currentExeName() const { return currentExe_; }
    const std::wstring& currentReason() const { return currentReason_; }
    HWND currentHwnd() const { return currentHwnd_; }

    // Manual override (e.g. user toggles Game Mode lock from tray or Ctrl+Alt+G)
    void setManualGameMode(bool enabled) { manualGameMode_ = enabled; }
    bool isManualGameMode() const { return manualGameMode_; }
    bool isGameModeActive() const { return cfg_.enabled && (inGame_ || manualGameMode_); }

    // Utility: get executable basename (lowercase) from HWND
    static std::wstring getProcessExeNameFromHwnd(HWND hwnd);
    static bool isWindowFullscreen(HWND hwnd);
    static std::wstring normalizeExeName(const std::wstring& name);

    // Load/save game list file (UTF-8 text, one exe per line)
    bool loadGameList(const std::wstring& path);
    bool saveGameList(const std::wstring& path) const;

    // List currently visible app windows (for UI "Add running game" picker)
    struct RunningApp {
        HWND hwnd;
        std::wstring title;
        std::wstring exeName;
    };
    static std::vector<RunningApp> enumerateVisibleApps();

private:
    GameGuardConfig cfg_;
    HWND currentHwnd_ = nullptr;
    std::wstring currentExe_;
    std::wstring currentReason_;
    bool inGame_ = false;
    bool smartChatActive_ = false;
    bool manualGameMode_ = false;

    bool isExcludedExe(const std::wstring& exeName) const;
};
