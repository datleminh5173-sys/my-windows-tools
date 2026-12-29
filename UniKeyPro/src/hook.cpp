#include "hook.h"
#include <vector>

namespace {
// Unique signature so our hook ignores its own SendInput events
constexpr ULONG_PTR kInjectedSignature = 0x554B5052; // "UKPR"
} // namespace

KeyboardHook& KeyboardHook::instance() {
    static KeyboardHook inst;
    return inst;
}

bool KeyboardHook::install(HWND notifyHwnd) {
    notifyHwnd_ = notifyHwnd;
    if (!kbHook_) {
        kbHook_ = SetWindowsHookExW(WH_KEYBOARD_LL, lowLevelKeyboardProc, GetModuleHandleW(nullptr), 0);
    }
    if (!mouseHook_) {
        mouseHook_ = SetWindowsHookExW(WH_MOUSE_LL, lowLevelMouseProc, GetModuleHandleW(nullptr), 0);
    }
    if (!winEventHook_) {
        winEventHook_ = SetWinEventHook(
            EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND,
            nullptr, winEventProc, 0, 0,
            WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    }
    checkForegroundWindow(GetForegroundWindow());
    return kbHook_ != nullptr;
}

void KeyboardHook::uninstall() {
    if (kbHook_) { UnhookWindowsHookEx(kbHook_); kbHook_ = nullptr; }
    if (mouseHook_) { UnhookWindowsHookEx(mouseHook_); mouseHook_ = nullptr; }
    if (winEventHook_) { UnhookWinEvent(winEventHook_); winEventHook_ = nullptr; }
    engine_.reset();
}

void KeyboardHook::setVietnameseEnabled(bool enabled) {
    if (vnEnabled_ != enabled) {
        vnEnabled_ = enabled;
        engine_.reset();
        if (notifyHwnd_) PostMessageW(notifyHwnd_, WM_APP_STATE_CHANGED, 0, 0);
    }
}

void KeyboardHook::toggleVietnamese() {
    if (gameGuard_.isGameModeActive()) {
        if (gameGuard_.getConfig().smartChatOnEnter) {
            gameGuard_.toggleSmartChat();
            engine_.reset();
            if (notifyHwnd_) PostMessageW(notifyHwnd_, WM_APP_STATE_CHANGED, 0, 0);
            return;
        }
        if (gameGuard_.getConfig().lockHotkeyInGame) {
            return; // Locked safely in game
        }
    }
    setVietnameseEnabled(!vnEnabled_);
}

KeyboardHook::EffectiveMode KeyboardHook::getEffectiveMode() const {
    if (gameGuard_.isGameModeActive() && gameGuard_.getConfig().autoSwitchBypass) {
        if (gameGuard_.isSmartChatActive()) return EffectiveMode::GameSmartChat;
        return EffectiveMode::GameBypass;
    }
    return vnEnabled_ ? EffectiveMode::Vietnamese : EffectiveMode::English;
}

void KeyboardHook::checkForegroundWindow(HWND hwnd) {
    if (!hwnd) return;
    bool wasInGame = gameGuard_.isInGame();
    bool changed = gameGuard_.refreshForegroundState(hwnd);
    if (changed) {
        engine_.reset();
        bool nowInGame = gameGuard_.isInGame();
        if (!wasInGame && nowInGame) {
            prevVnBeforeGame_ = vnEnabled_;
        } else if (wasInGame && !nowInGame) {
            vnEnabled_ = prevVnBeforeGame_;
        }
        if (notifyHwnd_) {
            PostMessageW(notifyHwnd_, WM_APP_GAME_CHANGED, nowInGame ? 1 : 0, 0);
            PostMessageW(notifyHwnd_, WM_APP_STATE_CHANGED, 0, 0);
        }
    }
}

void CALLBACK KeyboardHook::winEventProc(HWINEVENTHOOK, DWORD event, HWND hwnd, LONG idObject,
                                         LONG idChild, DWORD, DWORD) {
    if (event == EVENT_SYSTEM_FOREGROUND && idObject == OBJID_WINDOW && idChild == CHILDID_SELF) {
        KeyboardHook::instance().checkForegroundWindow(hwnd);
    }
}

LRESULT CALLBACK KeyboardHook::lowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0) {
        if (wParam == WM_LBUTTONDOWN || wParam == WM_RBUTTONDOWN || wParam == WM_MBUTTONDOWN) {
            // Reset typing buffer on click so old word doesn't bleed into new input box
            KeyboardHook::instance().engine_.reset();
        }
    }
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

LRESULT CALLBACK KeyboardHook::lowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode < 0 || !lParam) {
        return CallNextHookEx(nullptr, nCode, wParam, lParam);
    }

    auto* kb = reinterpret_cast<KBDLLHOOKSTRUCT*>(lParam);
    // Always ignore our own injected events (prevents infinite loops / duplicate chars)
    if (kb->dwExtraInfo == kInjectedSignature) {
        return CallNextHookEx(nullptr, nCode, wParam, lParam);
    }

    auto& self = KeyboardHook::instance();
    bool swallow = false;

    if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
        swallow = self.handleKeyDown(kb);
    } else if (wParam == WM_KEYUP || wParam == WM_SYSKEYUP) {
        swallow = self.handleKeyUp(kb);
    }

    if (swallow) return 1;
    return CallNextHookEx(nullptr, nCode, wParam, lParam);
}

bool KeyboardHook::handleKeyUp(const KBDLLHOOKSTRUCT* kb) {
    DWORD vk = kb->vkCode;
    bool wasModifier = false;
    if (vk == VK_LCONTROL || vk == VK_RCONTROL || vk == VK_CONTROL) { ctrlDown_ = false; wasModifier = true; }
    if (vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_SHIFT)       { shiftDown_ = false; wasModifier = true; }
    if (vk == VK_LMENU || vk == VK_RMENU || vk == VK_MENU)          { altDown_ = false; wasModifier = true; }

    if (wasModifier && toggleOnRelease_ && !ctrlDown_ && !shiftDown_) {
        toggleOnRelease_ = false;
        if (!comboDirty_) {
            bool locked = gameGuard_.isGameModeActive() && gameGuard_.getConfig().lockHotkeyInGame;
            if (!locked && notifyHwnd_) {
                PostMessageW(notifyHwnd_, WM_APP_TOGGLE_VN, 0, 0);
            }
        }
        comboDirty_ = false;
    }
    return false; // NEVER swallow key-up events (prevents stuck keys in games!)
}

bool KeyboardHook::handleKeyDown(const KBDLLHOOKSTRUCT* kb) {
    DWORD vk = kb->vkCode;

    // 1. Update modifier tracking accurately using live key state fallback
    if (vk == VK_LCONTROL || vk == VK_RCONTROL || vk == VK_CONTROL) {
        ctrlDown_ = true;
        if (switchHotkey_ == SwitchHotkey::CtrlShift && shiftDown_) {
            toggleOnRelease_ = true;
            comboDirty_ = false;
        }
        engine_.reset();
        return false;
    }
    if (vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_SHIFT) {
        shiftDown_ = true;
        if (switchHotkey_ == SwitchHotkey::CtrlShift && ctrlDown_) {
            toggleOnRelease_ = true;
            comboDirty_ = false;
        }
        return false;
    }
    if (vk == VK_LMENU || vk == VK_RMENU || vk == VK_MENU) {
        altDown_ = true;
        engine_.reset();
        return false;
    }

    // Any non-modifier cancels Ctrl+Shift tap
    if (toggleOnRelease_) {
        comboDirty_ = true;
        toggleOnRelease_ = false;
    }

    // 2. Refresh foreground check only if HWND actually changed (ultra fast, O(1))
    HWND fg = GetForegroundWindow();
    if (fg && fg != gameGuard_.currentHwnd()) {
        checkForegroundWindow(fg);
    }

    bool inGame = gameGuard_.isGameModeActive();
    const auto& gcfg = gameGuard_.getConfig();

    // 3. Dedicated Game-Safe Manual Toggle: Ctrl + Alt + G
    bool liveCtrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
    bool liveAlt  = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
    if (liveCtrl && liveAlt && vk == 'G') {
        engine_.reset();
        if (notifyHwnd_) PostMessageW(notifyHwnd_, WM_APP_TOGGLE_MANUAL_GAME, 0, 0);
        return true;
    }

    // 4. Optional Windows key block inside games
    if (inGame && gcfg.blockWinKeyInGame && (vk == VK_LWIN || vk == VK_RWIN)) {
        return true;
    }

    // 5. Switch hotkey: Alt + Z (locked inside games if lockHotkeyInGame is true)
    if (switchHotkey_ == SwitchHotkey::AltZ && liveAlt && !liveCtrl && vk == 'Z') {
        bool locked = inGame && gcfg.lockHotkeyInGame;
        if (!locked) {
            engine_.reset();
            if (notifyHwnd_) PostMessageW(notifyHwnd_, WM_APP_TOGGLE_VN, 0, 0);
            return true;
        }
    }

    // 6. ScrollLock always works as emergency VN/EN toggle inside games if user wants
    if (inGame && vk == VK_SCROLL && gcfg.smartChatOnEnter) {
        gameGuard_.toggleSmartChat();
        engine_.reset();
        if (notifyHwnd_) PostMessageW(notifyHwnd_, WM_APP_STATE_CHANGED, 0, 0);
        return false;
    }

    // 7. In-Game Smart Chat Mode (Enter activates/deactivates VN chat; Esc cancels back to Game Bypass)
    if (inGame && gcfg.autoSwitchBypass) {
        if (gcfg.smartChatOnEnter) {
            if (vk == VK_RETURN) {
                gameGuard_.toggleSmartChat();
                engine_.reset();
                if (notifyHwnd_) PostMessageW(notifyHwnd_, WM_APP_STATE_CHANGED, 0, 0);
                return false; // Let game receive Enter to open/send chat!
            }
            if (vk == VK_ESCAPE && gameGuard_.isSmartChatActive()) {
                gameGuard_.setSmartChatActive(false);
                engine_.reset();
                if (notifyHwnd_) PostMessageW(notifyHwnd_, WM_APP_STATE_CHANGED, 0, 0);
                return false;
            }
            if (!gameGuard_.isSmartChatActive()) {
                return false; // ZERO-LAG pure bypass for WASD / gameplay!
            }
        } else {
            return false; // ZERO-LAG pure bypass for WASD / gameplay!
        }
    }

    // 8. Normal English mode bypass
    if (!inGame && !vnEnabled_) {
        return false;
    }

    // 9. Never interfere with shortcuts (Ctrl+*, Alt+*, Win+*)
    bool liveWin = ((GetAsyncKeyState(VK_LWIN) & 0x8000) != 0) || ((GetAsyncKeyState(VK_RWIN) & 0x8000) != 0);
    if (liveCtrl || liveAlt || liveWin) {
        engine_.reset();
        return false;
    }

    // 10. Handle Backspace
    if (vk == VK_BACK) {
        engine_.processBackspace();
        return false;
    }

    // 11. Reset buffer on navigation / editing keys
    if (vk == VK_TAB || vk == VK_ESCAPE || vk == VK_DELETE ||
        vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN ||
        vk == VK_HOME || vk == VK_END || vk == VK_PRIOR || vk == VK_NEXT ||
        (vk >= VK_F1 && vk <= VK_F24)) {
        engine_.reset();
        return false;
    }

    // 12. Word boundaries: Space, Enter, common punctuation
    if (vk == VK_SPACE || vk == VK_RETURN) {
        wchar_t bch = (vk == VK_SPACE) ? L' ' : L'\r';
        // Check macro expansion first on Space/Enter
        if (engine_.getConfig().macroEnabled && engine_.hasBuffer()) {
            std::wstring expansion;
            if (macros_.lookup(engine_.getRawKeys(), expansion)) {
                int bs = static_cast<int>(engine_.getComposedUnicode().size());
                engine_.reset();
                std::wstring encoded = VietEngine::encodeFromUnicode(expansion, engine_.getConfig().charset);
                if (vk == VK_SPACE) encoded.push_back(L' ');
                sendEdits(bs, encoded);
                return (vk == VK_SPACE); // Swallow space since we sent it; Enter handled if needed
            }
        }
        auto res = engine_.commitWordBoundary(vk == VK_SPACE ? L' ' : 0);
        if (res.handled && vk == VK_SPACE) {
            sendEdits(res.backspaces, res.textToSend);
            return true;
        }
        if (res.handled && vk == VK_RETURN) {
            sendEdits(res.backspaces, res.textToSend);
            return false;
        }
        (void)bch;
        return false;
    }

    // 13. Translate virtual key to Unicode character
    wchar_t ch = vkToUnicodeChar(vk, kb->scanCode);
    if (ch == 0) {
        return false;
    }

    // Word boundary punctuation
    bool isTelexBracket = (engine_.getConfig().method == InputMethod::Telex) &&
                          (ch == L'[' || ch == L']' || ch == L'{' || ch == L'}');
    bool isWordChar = (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z') ||
                      (ch >= L'0' && ch <= L'9') || isTelexBracket ||
                      ch == L'\'' || ch == L'`' || ch == L'?' || ch == L'~' ||
                      ch == L'.' || ch == L'^' || ch == L'+' || ch == L'*' || ch == L'(';
    if (!isWordChar) {
        auto res = engine_.commitWordBoundary(ch);
        if (res.handled) {
            sendEdits(res.backspaces, res.textToSend);
            return true;
        }
        return false;
    }

    // For non-VIQR methods, punctuation should commit word boundary
    if (engine_.getConfig().method != InputMethod::VIQR &&
        (ch == L'\'' || ch == L'`' || ch == L'?' || ch == L'~' ||
         ch == L'.' || ch == L'^' || ch == L'+' || ch == L'*' || ch == L'(')) {
        auto res = engine_.commitWordBoundary(ch);
        if (res.handled) {
            sendEdits(res.backspaces, res.textToSend);
            return true;
        }
        return false;
    }

    // 14. Process through Vietnamese Engine
    auto res = engine_.processChar(ch);
    if (!res.handled) {
        return false; // Zero unnecessary SendInput!
    }

    sendEdits(res.backspaces, res.textToSend);
    return true;
}

wchar_t KeyboardHook::vkToUnicodeChar(DWORD vk, DWORD scanCode) const {
    BYTE keyState[256] = {};
    if ((GetKeyState(VK_SHIFT) & 0x8000) || shiftDown_) keyState[VK_SHIFT] = 0x80;
    if (GetKeyState(VK_CAPITAL) & 0x0001) keyState[VK_CAPITAL] = 0x01;

    HKL layout = GetKeyboardLayout(GetWindowThreadProcessId(GetForegroundWindow(), nullptr));
    wchar_t buf[4] = {};
    int rc = ToUnicodeEx(vk, scanCode, keyState, buf, 4, 0, layout);
    if (rc == 1) return buf[0];
    return 0;
}

void KeyboardHook::sendEdits(int backspaces, const std::wstring& text) {
    if (backspaces <= 0 && text.empty()) return;

    std::vector<INPUT> inputs;
    inputs.reserve(static_cast<size_t>(backspaces + text.size()) * 2);

    for (int i = 0; i < backspaces; ++i) {
        INPUT down = {};
        down.type = INPUT_KEYBOARD;
        down.ki.wVk = VK_BACK;
        down.ki.dwExtraInfo = kInjectedSignature;
        inputs.push_back(down);

        INPUT up = down;
        up.ki.dwFlags = KEYEVENTF_KEYUP;
        inputs.push_back(up);
    }

    for (wchar_t c : text) {
        INPUT down = {};
        down.type = INPUT_KEYBOARD;
        down.ki.wScan = c;
        down.ki.dwFlags = KEYEVENTF_UNICODE;
        down.ki.dwExtraInfo = kInjectedSignature;
        inputs.push_back(down);

        INPUT up = down;
        up.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
        inputs.push_back(up);
    }

    if (!inputs.empty()) {
        SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
    }
}
