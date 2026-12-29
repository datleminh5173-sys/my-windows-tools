#pragma once
#include <windows.h>
#include "viet_engine.h"
#include "game_guard.h"
#include "macro.h"

enum class SwitchHotkey {
    CtrlShift = 0,
    AltZ = 1
};

// Custom window messages posted from hook to main UI thread
constexpr UINT WM_APP_STATE_CHANGED = WM_APP + 10;
constexpr UINT WM_APP_TOGGLE_VN     = WM_APP + 11;
constexpr UINT WM_APP_GAME_CHANGED  = WM_APP + 12;
constexpr UINT WM_APP_TOGGLE_MANUAL_GAME = WM_APP + 13;

class KeyboardHook {
public:
    static KeyboardHook& instance();

    bool install(HWND notifyHwnd);
    void uninstall();

    void setVietnameseEnabled(bool enabled);
    bool isVietnameseEnabled() const { return vnEnabled_; }
    void toggleVietnamese();

    void setSwitchHotkey(SwitchHotkey hk) { switchHotkey_ = hk; }
    SwitchHotkey getSwitchHotkey() const { return switchHotkey_; }

    VietEngine& engine() { return engine_; }
    GameGuard& gameGuard() { return gameGuard_; }
    MacroTable& macros() { return macros_; }

    // Effective mode for tray icon / UI display
    enum class EffectiveMode {
        English = 0,
        Vietnamese = 1,
        GameBypass = 2,
        GameSmartChat = 3
    };
    EffectiveMode getEffectiveMode() const;

    // Force immediate foreground check (e.g. from timer or WinEvent)
    void checkForegroundWindow(HWND hwnd);

private:
    KeyboardHook() = default;

    static LRESULT CALLBACK lowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK lowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam);
    static void CALLBACK winEventProc(HWINEVENTHOOK hHook, DWORD event, HWND hwnd, LONG idObject,
                                      LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime);

    bool handleKeyDown(const KBDLLHOOKSTRUCT* kb);
    bool handleKeyUp(const KBDLLHOOKSTRUCT* kb);
    void sendEdits(int backspaces, const std::wstring& text);
    wchar_t vkToUnicodeChar(DWORD vk, DWORD scanCode) const;

    HWND notifyHwnd_ = nullptr;
    HHOOK kbHook_ = nullptr;
    HHOOK mouseHook_ = nullptr;
    HWINEVENTHOOK winEventHook_ = nullptr;

    VietEngine engine_;
    GameGuard gameGuard_;
    MacroTable macros_;

    bool vnEnabled_ = true;
    bool prevVnBeforeGame_ = true;
    SwitchHotkey switchHotkey_ = SwitchHotkey::CtrlShift;

    // Hotkey tracking (for Ctrl+Shift tap without other keys)
    bool ctrlDown_ = false;
    bool shiftDown_ = false;
    bool altDown_ = false;
    bool comboDirty_ = false;
    bool toggleOnRelease_ = false;
};
