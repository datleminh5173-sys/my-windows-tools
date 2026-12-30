#include <iostream>
#include <string>
#include <cassert>
#include <windows.h>

#include "../src/viet_engine.h"
#include "../src/game_guard.h"
#include "../src/macro.h"

namespace {
int g_passed = 0;
int g_failed = 0;

std::string toUtf8(const std::wstring& ws) {
    if (ws.empty()) return {};
    int sz = WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string out(sz - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, ws.c_str(), -1, &out[0], sz, nullptr, nullptr);
    return out;
}

std::wstring typeWord(VietEngine& eng, const std::wstring& keys) {
    eng.reset();
    std::wstring screen;
    for (wchar_t c : keys) {
        auto r = eng.processChar(c);
        if (!r.handled) {
            screen.push_back(c);
        } else {
            for (int i = 0; i < r.backspaces && !screen.empty(); ++i) screen.pop_back();
            screen += r.textToSend;
        }
    }
    return screen;
}

std::wstring typeWordAndCommit(VietEngine& eng, const std::wstring& keys, wchar_t boundary = L' ') {
    std::wstring screen = typeWord(eng, keys);
    auto r = eng.commitWordBoundary(boundary);
    if (!r.handled) {
        if (boundary) screen.push_back(boundary);
    } else {
        for (int i = 0; i < r.backspaces && !screen.empty(); ++i) screen.pop_back();
        screen += r.textToSend;
    }
    return screen;
}

void checkEq(const char* name, const std::wstring& actual, const std::wstring& expected) {
    if (actual == expected) {
        ++g_passed;
        std::cout << "[PASS] " << name << "\n";
    } else {
        ++g_failed;
        std::cout << "[FAIL] " << name << " | expected: '" << toUtf8(expected)
                  << "' got: '" << toUtf8(actual) << "'\n";
    }
}

void checkBool(const char* name, bool actual, bool expected) {
    if (actual == expected) {
        ++g_passed;
        std::cout << "[PASS] " << name << "\n";
    } else {
        ++g_failed;
        std::cout << "[FAIL] " << name << " | expected: " << expected << " got: " << actual << "\n";
    }
}
} // namespace

int main() {
    SetConsoleOutputCP(CP_UTF8);

    // 1. Telex tests
    {
        VietEngine eng;
        EngineConfig cfg;
        cfg.method = InputMethod::Telex;
        cfg.charset = Charset::Unicode;
        cfg.modernTonePlacement = true;
        cfg.spellCheck = true;
        cfg.autoRestoreInvalid = true;
        eng.setConfig(cfg);

        checkEq("Telex: vieetj -> vi\u1EC7t", typeWord(eng, L"vieetj"), L"vi\u1EC7t");
        checkEq("Telex: tieengs -> ti\u1EBFng", typeWord(eng, L"tieengs"), L"ti\u1EBFng");
        checkEq("Telex: dduowngf -> \u0111\u01B0\u1EDDng", typeWord(eng, L"dduowngf"), L"\u0111\u01B0\u1EDDng");
        checkEq("Telex: nguowif -> ng\u01B0\u1EDDi", typeWord(eng, L"nguowif"), L"ng\u01B0\u1EDDi");
        checkEq("Telex: dd -> \u0111", typeWord(eng, L"dd"), L"\u0111");
        checkEq("Telex: ddaps -> \u0111\u00E1p", typeWord(eng, L"ddaps"), L"\u0111\u00E1p");
        checkEq("Telex: dapsd -> \u0111\u00E1p (free d)", typeWord(eng, L"dapsd"), L"\u0111\u00E1p");
        checkEq("Telex: duowngfd -> \u0111\u01B0\u1EDDng (free d)", typeWord(eng, L"duowngfd"), L"\u0111\u01B0\u1EDDng");
        checkEq("Telex: luuw -> l\u01B0u", typeWord(eng, L"luuw"), L"l\u01B0u");
        checkEq("Telex: luwu -> l\u01B0u", typeWord(eng, L"luwu"), L"l\u01B0u");
        checkEq("Telex: cuuws -> c\u1EE9u", typeWord(eng, L"cuuws"), L"c\u1EE9u");
        checkEq("Telex: huuw -> h\u01B0u", typeWord(eng, L"huuw"), L"h\u01B0u");
        checkEq("Telex: quow -> qu\u01A1 (not q\u01B0\u01A1)", typeWord(eng, L"quow"), L"qu\u01A1");
        checkEq("Telex: quowf -> qu\u1EDD", typeWord(eng, L"quowf"), L"qu\u1EDD");
        checkEq("Telex: [ -> \u01B0", typeWord(eng, L"["), L"\u01B0");
        checkEq("Telex: ] -> \u01A1", typeWord(eng, L"]"), L"\u01A1");
        checkEq("Telex: l[u -> l\u01B0u", typeWord(eng, L"l[u"), L"l\u01B0u");
        checkEq("Telex: dduowcj -> \u0111\u01B0\u1EE3c", typeWord(eng, L"dduowcj"), L"\u0111\u01B0\u1EE3c");
        checkEq("Telex: truowcs -> tr\u01B0\u1EDBc", typeWord(eng, L"truowcs"), L"tr\u01B0\u1EDBc");
        checkEq("Telex: ruouwj -> r\u01B0\u1EE3u", typeWord(eng, L"ruouwj"), L"r\u01B0\u1EE3u");
        checkEq("Telex: muowif -> m\u01B0\u1EDDi", typeWord(eng, L"muowif"), L"m\u01B0\u1EDDi");
        checkEq("Telex: nhuw -> nh\u01B0", typeWord(eng, L"nhuw"), L"nh\u01B0");
        checkEq("Telex: chuwx -> ch\u1EEF", typeWord(eng, L"chuwx"), L"ch\u1EEF");
        checkEq("Telex: dapa -> dapa (no merge across p)", typeWord(eng, L"dapa"), L"dapa");
        checkEq("Telex: ddd -> dd (escape)", typeWord(eng, L"ddd"), L"dd");
        checkEq("Telex: aaa -> aa (escape)", typeWord(eng, L"aaa"), L"aa");
        checkEq("Telex: ass -> as (undo tone)", typeWord(eng, L"ass"), L"as");
        checkEq("Telex: hoaf (modern) -> ho\u00E0", typeWord(eng, L"hoaf"), L"ho\u00E0");
        checkEq("Telex: hoawcj -> ho\u1EB7c", typeWord(eng, L"hoawcj"), L"ho\u1EB7c");
        checkEq("Telex: hoacwj -> ho\u1EB7c", typeWord(eng, L"hoacwj"), L"ho\u1EB7c");
        checkEq("Telex: hoajcw -> ho\u1EB7c", typeWord(eng, L"hoajcw"), L"ho\u1EB7c");
        checkEq("Telex: hoaww -> hoaw (escape)", typeWord(eng, L"hoaww"), L"hoaw");
        checkEq("Telex: hoangw -> ho\u0103ng", typeWord(eng, L"hoangw"), L"ho\u0103ng");
        checkEq("Telex: quacwj -> qu\u1EB7c", typeWord(eng, L"quacwj"), L"qu\u1EB7c");
        checkEq("Telex: muaw -> m\u01B0a", typeWord(eng, L"muaw"), L"m\u01B0a");
        checkEq("Telex: chuaw -> ch\u01B0a", typeWord(eng, L"chuaw"), L"ch\u01B0a");
        checkEq("Telex: w standalone -> \u01B0", typeWord(eng, L"w"), L"\u01B0");
        checkEq("Telex: ww -> w (escape)", typeWord(eng, L"ww"), L"w");
        checkEq("Telex: WW -> W (escape)", typeWord(eng, L"WW"), L"W");
        checkEq("Telex: chuwa -> ch\u01B0a", typeWord(eng, L"chuwa"), L"ch\u01B0a");
        checkEq("Telex: aw -> \u0103", typeWord(eng, L"aw"), L"\u0103");
        checkEq("Telex: anw -> \u0103n", typeWord(eng, L"anw"), L"\u0103n");
        checkEq("Telex: Vieetj -> Vi\u1EC7t (uppercase)", typeWord(eng, L"Vieetj"), L"Vi\u1EC7t");
        // Character-by-character Backspace tests
        {
            std::wstring screen = typeWord(eng, L"vieetj");
            eng.processBackspace(); screen.pop_back(); // delete 't' -> việ
            checkEq("Backspace: vi\u1EC7t -> vi\u1EC7", eng.getComposedUnicode(), L"vi\u1EC7");
            // Retype 't' -> việt again
            auto r = eng.processChar(L't');
            if (!r.handled) screen.push_back(L't');
            else { for (int i = 0; i < r.backspaces && !screen.empty(); ++i) screen.pop_back(); screen += r.textToSend; }
            checkEq("Backspace+retype: vi\u1EC7 + t -> vi\u1EC7t", screen, L"vi\u1EC7t");
            eng.processBackspace(); // delete 't' -> việ
            eng.processBackspace(); // delete 'ệ' -> vi
            checkEq("Backspace x2: vi\u1EC7t -> vi", eng.getComposedUnicode(), L"vi");
        }
        checkEq("Telex: auto-restore 'discord '", typeWordAndCommit(eng, L"discord"), L"discord ");
        checkEq("Telex: auto-restore 'file '", typeWordAndCommit(eng, L"file"), L"file ");
        checkEq("Telex: auto-restore 'shift '", typeWordAndCommit(eng, L"shift"), L"shift ");

        // Classic tone placement
        cfg.modernTonePlacement = false;
        eng.setConfig(cfg);
        checkEq("Telex: hoaf (classic) -> h\u00F2a", typeWord(eng, L"hoaf"), L"h\u00F2a");
    }

    // 2. VNI tests
    {
        VietEngine eng;
        EngineConfig cfg;
        cfg.method = InputMethod::VNI;
        cfg.charset = Charset::Unicode;
        eng.setConfig(cfg);

        checkEq("VNI: vie65t -> vi\u1EC7t", typeWord(eng, L"vie65t"), L"vi\u1EC7t");
        checkEq("VNI: tie61ng -> ti\u1EBFng", typeWord(eng, L"tie61ng"), L"ti\u1EBFng");
        checkEq("VNI: d9u7o72ng -> \u0111\u01B0\u1EDDng", typeWord(eng, L"d9u7o72ng"), L"\u0111\u01B0\u1EDDng");
        checkEq("VNI: a81 -> \u1EAF", typeWord(eng, L"a81"), L"\u1EAF");
    }

    // 3. VIQR tests
    {
        VietEngine eng;
        EngineConfig cfg;
        cfg.method = InputMethod::VIQR;
        cfg.charset = Charset::Unicode;
        eng.setConfig(cfg);

        checkEq("VIQR: vie^t. -> vi\u1EC7t", typeWord(eng, L"vie^t."), L"vi\u1EC7t");
        checkEq("VIQR: tie^'ng -> ti\u1EBFng", typeWord(eng, L"tie^'ng"), L"ti\u1EBFng");
    }

    // 3b. Repeated standalone 'w' tests (Telex)
    {
        VietEngine eng;
        EngineConfig cfg;
        cfg.method = InputMethod::Telex;
        cfg.charset = Charset::Unicode;
        cfg.standaloneWAsU = true;
        cfg.spellCheck = false;
        eng.setConfig(cfg);

        checkEq("Telex: w -> \u01B0", typeWord(eng, L"w"), L"\u01B0");
        checkEq("Telex: ww -> w", typeWord(eng, L"ww"), L"w");
        checkEq("Telex: www -> ww", typeWord(eng, L"www"), L"ww");
        checkEq("Telex: wwww -> www", typeWord(eng, L"wwww"), L"www");
        checkEq("Telex: wwwww -> wwww", typeWord(eng, L"wwwww"), L"wwww");
    }

    // 3c. Real-time English word bypass tests (no Space needed!)
    {
        VietEngine eng;
        EngineConfig cfg;
        cfg.method = InputMethod::Telex;
        cfg.charset = Charset::Unicode;
        cfg.standaloneWAsU = false;
        cfg.spellCheck = true;
        cfg.autoRestoreInvalid = true;
        eng.setConfig(cfg);

        checkEq("English live: winrust -> winrust", typeWord(eng, L"winrust"), L"winrust");
        checkEq("English live: discord -> discord", typeWord(eng, L"discord"), L"discord");
        checkEq("English live: chrome -> chrome", typeWord(eng, L"chrome"), L"chrome");
        checkEq("English live: steam -> steam", typeWord(eng, L"steam"), L"steam");
        checkEq("English live: github -> github", typeWord(eng, L"github"), L"github");
        checkEq("English live: windows -> windows", typeWord(eng, L"windows"), L"windows");
        checkEq("English live: file -> file", typeWord(eng, L"file"), L"file");
        checkEq("English live: shift -> shift", typeWord(eng, L"shift"), L"shift");
    }

    // 4. Charset conversion tests
    {
        std::wstring uni = L"Ti\u1EBFng Vi\u1EC7t";
        std::wstring tcvn = VietEngine::encodeFromUnicode(uni, Charset::TCVN3);
        std::wstring back = VietEngine::decodeToUnicode(tcvn, Charset::TCVN3);
        checkEq("Charset: Unicode <-> TCVN3 roundtrip", back, uni);

        std::wstring viqr = VietEngine::encodeFromUnicode(L"Vi\u1EC7t", Charset::VIQR);
        checkEq("Charset: Unicode -> VIQR", viqr, L"Vie^.t");
    }

    // 5. Macro table tests
    {
        MacroTable mt;
        mt.addOrUpdate(L"ko", L"kh\u00F4ng");
        mt.addOrUpdate(L"dc", L"\u0111\u01B0\u1EE3c");
        std::wstring out;
        checkBool("Macro: lookup 'ko'", mt.lookup(L"ko", out) && out == L"kh\u00F4ng", true);
        mt.removeKey(L"ko");
        checkBool("Macro: removed 'ko'", mt.lookup(L"ko", out), false);
    }

    // 6. Game Guard tests
    {
        GameGuard gg;
        checkBool("GameGuard: preset valorant", gg.isExeInList(L"C:\\Riot Games\\VALORANT\\VALORANT-Win64-Shipping.exe"), true);
        checkBool("GameGuard: preset cs2", gg.isExeInList(L"cs2.exe"), true);
        checkBool("GameGuard: preset LoL", gg.isExeInList(L"League of Legends.exe"), true);
        checkBool("GameGuard: chrome not in list", gg.isExeInList(L"chrome.exe"), false);

        gg.addGameExe(L"D:\\Games\\MyAwesomeGame.EXE");
        checkBool("GameGuard: custom added normalized", gg.isExeInList(L"myawesomegame.exe"), true);
        gg.removeGameExe(L"myawesomegame.exe");
        checkBool("GameGuard: custom removed", gg.isExeInList(L"myawesomegame.exe"), false);

        gg.setManualGameMode(true);
        checkBool("GameGuard: manual mode active", gg.isGameModeActive(), true);
        gg.setManualGameMode(false);
    }

    std::cout << "\nSummary: " << g_passed << " passed, " << g_failed << " failed.\n";
    return g_failed == 0 ? 0 : 1;
}
