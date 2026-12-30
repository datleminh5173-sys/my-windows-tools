#include "viet_engine.h"
#include <algorithm>
#include <cctype>
#include <cwctype>
#include <unordered_map>

namespace {

struct VowelEntry {
    wchar_t base;   // 'a','e','i','o','u','y'
    int shape;      // 0=plain, 1=circumflex (^), 2=breve/horn (ă/ơ/ư)
    wchar_t forms[6]; // tone: 0=none, 1=sắc, 2=huyền, 3=hỏi, 4=ngã, 5=nặng
};

static const VowelEntry kVowelTable[] = {
    { L'a', 0, { L'a', 0x00E1, 0x00E0, 0x1EA3, 0x00E3, 0x1EA1 } }, // a, á, à, ả, ã, ạ
    { L'a', 1, { 0x00E2, 0x1EA5, 0x1EA7, 0x1EA9, 0x1EAB, 0x1EAD } }, // â, ấ, ầ, ẩ, ẫ, ậ
    { L'a', 2, { 0x0103, 0x1EAF, 0x1EB1, 0x1EB3, 0x1EB5, 0x1EB7 } }, // ă, ắ, ằ, ẳ, ẵ, ặ
    { L'e', 0, { L'e', 0x00E9, 0x00E8, 0x1EBB, 0x1EBD, 0x1EB9 } }, // e, é, è, ẻ, ẽ, ẹ
    { L'e', 1, { 0x00EA, 0x1EBF, 0x1EC1, 0x1EC3, 0x1EC5, 0x1EC7 } }, // ê, ế, ề, ể, ễ, ệ
    { L'i', 0, { L'i', 0x00ED, 0x00EC, 0x1EC9, 0x0129, 0x1ECB } }, // i, í, ì, ỉ, ĩ, ị
    { L'o', 0, { L'o', 0x00F3, 0x00F2, 0x1ECF, 0x00F5, 0x1ECD } }, // o, ó, ò, ỏ, õ, ọ
    { L'o', 1, { 0x00F4, 0x1ED1, 0x1ED3, 0x1ED5, 0x1ED7, 0x1ED9 } }, // ô, ố, ồ, ổ, ỗ, ộ
    { L'o', 2, { 0x01A1, 0x1EDB, 0x1EDD, 0x1EDF, 0x1EE1, 0x1EE3 } }, // ơ, ớ, ờ, ở, ỡ, ợ
    { L'u', 0, { L'u', 0x00FA, 0x00F9, 0x1EE7, 0x0169, 0x1EE5 } }, // u, ú, ù, ủ, ũ, ụ
    { L'u', 2, { 0x01B0, 0x1EE9, 0x1EEB, 0x1EED, 0x1EEF, 0x1EF1 } }, // ư, ứ, ừ, ử, ữ, ự
    { L'y', 0, { L'y', 0x00FD, 0x1EF3, 0x1EF7, 0x1EF9, 0x1EF5 } }, // y, ý, ỳ, ỷ, ỹ, ỵ
};

static const wchar_t kDLower = 0x0111; // đ
static const wchar_t kDUpper = 0x0110; // Đ

wchar_t toUpperUni(wchar_t c) {
    if (c >= L'a' && c <= L'z') return c - L'a' + L'A';
    if (c == kDLower) return kDUpper;
    // Vietnamese precomposed lower -> upper
    switch (c) {
        case 0x00E1: return 0x00C1; case 0x00E0: return 0x00C0; case 0x1EA3: return 0x1EA2; case 0x00E3: return 0x00C3; case 0x1EA1: return 0x1EA0;
        case 0x00E2: return 0x00C2; case 0x1EA5: return 0x1EA4; case 0x1EA7: return 0x1EA6; case 0x1EA9: return 0x1EA8; case 0x1EAB: return 0x1EAA; case 0x1EAD: return 0x1EAC;
        case 0x0103: return 0x0102; case 0x1EAF: return 0x1EAE; case 0x1EB1: return 0x1EB0; case 0x1EB3: return 0x1EB2; case 0x1EB5: return 0x1EB4; case 0x1EB7: return 0x1EB6;
        case 0x00E9: return 0x00C9; case 0x00E8: return 0x00C8; case 0x1EBB: return 0x1EBA; case 0x1EBD: return 0x1EBC; case 0x1EB9: return 0x1EB8;
        case 0x00EA: return 0x00CA; case 0x1EBF: return 0x1EBE; case 0x1EC1: return 0x1EC0; case 0x1EC3: return 0x1EC2; case 0x1EC5: return 0x1EC4; case 0x1EC7: return 0x1EC6;
        case 0x00ED: return 0x00CD; case 0x00EC: return 0x00CC; case 0x1EC9: return 0x1EC8; case 0x0129: return 0x0128; case 0x1ECB: return 0x1ECA;
        case 0x00F3: return 0x00D3; case 0x00F2: return 0x00D2; case 0x1ECF: return 0x1ECE; case 0x00F5: return 0x00D5; case 0x1ECD: return 0x1ECC;
        case 0x00F4: return 0x00D4; case 0x1ED1: return 0x1ED0; case 0x1ED3: return 0x1ED2; case 0x1ED5: return 0x1ED4; case 0x1ED7: return 0x1ED6; case 0x1ED9: return 0x1ED8;
        case 0x01A1: return 0x01A0; case 0x1EDB: return 0x1EDA; case 0x1EDD: return 0x1EDC; case 0x1EDF: return 0x1EDE; case 0x1EE1: return 0x1EE0; case 0x1EE3: return 0x1EE2;
        case 0x00FA: return 0x00DA; case 0x00F9: return 0x00D9; case 0x1EE7: return 0x1EE6; case 0x0169: return 0x0168; case 0x1EE5: return 0x1EE4;
        case 0x01B0: return 0x01AF; case 0x1EE9: return 0x1EE8; case 0x1EEB: return 0x1EEA; case 0x1EED: return 0x1EEC; case 0x1EEF: return 0x1EEE; case 0x1EF1: return 0x1EF0;
        case 0x00FD: return 0x00DD; case 0x1EF3: return 0x1EF2; case 0x1EF7: return 0x1EF6; case 0x1EF9: return 0x1EF8; case 0x1EF5: return 0x1EF4;
        default: return c;
    }
}

wchar_t toLowerUni(wchar_t c) {
    if (c >= L'A' && c <= L'Z') return c - L'A' + L'a';
    if (c == kDUpper) return kDLower;
    switch (c) {
        case 0x00C1: return 0x00E1; case 0x00C0: return 0x00E0; case 0x1EA2: return 0x1EA3; case 0x00C3: return 0x00E3; case 0x1EA0: return 0x1EA1;
        case 0x00C2: return 0x00E2; case 0x1EA4: return 0x1EA5; case 0x1EA6: return 0x1EA7; case 0x1EA8: return 0x1EA9; case 0x1EAA: return 0x1EAB; case 0x1EAC: return 0x1EAD;
        case 0x0102: return 0x0103; case 0x1EAE: return 0x1EAF; case 0x1EB0: return 0x1EB1; case 0x1EB2: return 0x1EB3; case 0x1EB4: return 0x1EB5; case 0x1EB6: return 0x1EB7;
        case 0x00C9: return 0x00E9; case 0x00C8: return 0x00E8; case 0x1EBA: return 0x1EBB; case 0x1EBC: return 0x1EBD; case 0x1EB8: return 0x1EB9;
        case 0x00CA: return 0x00EA; case 0x1EBE: return 0x1EBF; case 0x1EC0: return 0x1EC1; case 0x1EC2: return 0x1EC3; case 0x1EC4: return 0x1EC5; case 0x1EC6: return 0x1EC7;
        case 0x00CD: return 0x00ED; case 0x00CC: return 0x00EC; case 0x1EC8: return 0x1EC9; case 0x0128: return 0x0129; case 0x1ECA: return 0x1ECB;
        case 0x00D3: return 0x00F3; case 0x00D2: return 0x00F2; case 0x1ECE: return 0x1ECF; case 0x00D5: return 0x00F5; case 0x1ECC: return 0x1ECD;
        case 0x00D4: return 0x00F4; case 0x1ED0: return 0x1ED1; case 0x1ED2: return 0x1ED3; case 0x1ED4: return 0x1ED5; case 0x1ED6: return 0x1ED7; case 0x1ED8: return 0x1ED9;
        case 0x01A0: return 0x01A1; case 0x1EDA: return 0x1EDB; case 0x1EDC: return 0x1EDD; case 0x1EDE: return 0x1EDF; case 0x1EE0: return 0x1EE1; case 0x1EE2: return 0x1EE3;
        case 0x00DA: return 0x00FA; case 0x00D9: return 0x00F9; case 0x1EE6: return 0x1EE7; case 0x0168: return 0x0169; case 0x1EE4: return 0x1EE5;
        case 0x01AF: return 0x01B0; case 0x1EE8: return 0x1EE9; case 0x1EEA: return 0x1EEB; case 0x1EEC: return 0x1EED; case 0x1EEE: return 0x1EEF; case 0x1EF0: return 0x1EF1;
        case 0x00DD: return 0x00FD; case 0x1EF2: return 0x1EF3; case 0x1EF6: return 0x1EF7; case 0x1EF8: return 0x1EF9; case 0x1EF4: return 0x1EF5;
        default: return c;
    }
}

// Compute common prefix length between two strings
size_t commonPrefixLen(const std::wstring& a, const std::wstring& b) {
    size_t n = std::min(a.size(), b.size());
    size_t i = 0;
    while (i < n && a[i] == b[i]) ++i;
    return i;
}

// Valid Vietnamese initial consonants (lowercase, with 'đ' as 'd')
const wchar_t* kValidInitials[] = {
    L"", L"b", L"c", L"d", L"\x0111", L"g", L"h", L"k", L"l", L"m", L"n",
    L"p", L"q", L"r", L"s", L"t", L"v", L"x",
    L"ch", L"gh", L"gi", L"kh", L"ng", L"nh", L"ph", L"qu", L"th", L"tr",
    L"ngh"
};

const wchar_t* kValidCodas[] = {
    L"", L"c", L"ch", L"m", L"n", L"ng", L"nh", L"p", L"t"
};

} // namespace

VietEngine::VietEngine() {}

void VietEngine::setConfig(const EngineConfig& cfg) {
    cfg_ = cfg;
    reset();
}

void VietEngine::reset() {
    rawKeys_.clear();
    lastUnicode_.clear();
    lastEmitted_.clear();
}

bool VietEngine::isBaseVowel(wchar_t c) {
    wchar_t lc = toLowerUni(c);
    return lc == L'a' || lc == L'e' || lc == L'i' || lc == L'o' || lc == L'u' || lc == L'y';
}

bool VietEngine::isAsciiLetter(wchar_t c) {
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z');
}

bool VietEngine::isUpperChar(wchar_t c) {
    if (c >= L'A' && c <= L'Z') return true;
    return toLowerUni(c) != c;
}

wchar_t VietEngine::toLowerAscii(wchar_t c) {
    if (c >= L'A' && c <= L'Z') return c - L'A' + L'a';
    return c;
}

wchar_t VietEngine::toUpperAscii(wchar_t c) {
    if (c >= L'a' && c <= L'z') return c - L'a' + L'A';
    return c;
}

bool VietEngine::decomposeVowel(wchar_t c, wchar_t& base, int& shape, int& tone, bool& upper) {
    upper = isUpperChar(c);
    wchar_t lc = toLowerUni(c);
    for (const auto& entry : kVowelTable) {
        for (int t = 0; t < 6; ++t) {
            if (entry.forms[t] == lc) {
                base = entry.base;
                shape = entry.shape;
                tone = t;
                return true;
            }
        }
    }
    return false;
}

wchar_t VietEngine::composeVowel(wchar_t base, int shape, int tone, bool upper) {
    wchar_t b = toLowerUni(base);
    if (tone < 0 || tone > 5) tone = 0;
    for (const auto& entry : kVowelTable) {
        if (entry.base == b && entry.shape == shape) {
            return upper ? toUpperUni(entry.forms[tone]) : entry.forms[tone];
        }
    }
    // Fallback to plain vowel
    for (const auto& entry : kVowelTable) {
        if (entry.base == b && entry.shape == 0) {
            return upper ? toUpperUni(entry.forms[tone]) : entry.forms[tone];
        }
    }
    return upper ? toUpperUni(b) : b;
}

int VietEngine::findTonePosition(const std::wstring& buf) const {
    std::vector<int> vIdx;
    for (int i = 0; i < static_cast<int>(buf.size()); ++i) {
        wchar_t base; int shape, tone; bool upper;
        if (decomposeVowel(buf[i], base, shape, tone, upper)) {
            vIdx.push_back(i);
        }
    }
    if (vIdx.empty()) return -1;

    // Exclude 'u' in 'qu' and 'i' in 'gi' if another vowel follows
    if (vIdx.size() >= 2) {
        int first = vIdx[0];
        if (first > 0) {
            wchar_t prev = toLowerUni(buf[first - 1]);
            wchar_t cur = toLowerUni(buf[first]);
            if ((prev == L'q' && cur == L'u') || (prev == L'g' && cur == L'i')) {
                vIdx.erase(vIdx.begin());
            }
        }
    }
    if (vIdx.size() == 1) return vIdx[0];

    // If any vowel already has circumflex/breve/horn, prefer it (especially if 2 vowels)
    for (int idx : vIdx) {
        wchar_t base; int shape, tone; bool upper;
        decomposeVowel(buf[idx], base, shape, tone, upper);
        if (shape != 0) {
            // Special case: ươ -> tone goes on ơ
            if (base == L'u' && shape == 2) {
                for (int idx2 : vIdx) {
                    wchar_t b2; int s2, t2; bool u2;
                    decomposeVowel(buf[idx2], b2, s2, t2, u2);
                    if (b2 == L'o' && s2 == 2 && idx2 == idx + 1) return idx2;
                }
            }
            return idx;
        }
    }

    bool hasCoda = (vIdx.back() + 1 < static_cast<int>(buf.size()));

    if (vIdx.size() == 2) {
        wchar_t b0, b1; int s0, s1, t0, t1; bool u0, u1;
        decomposeVowel(buf[vIdx[0]], b0, s0, t0, u0);
        decomposeVowel(buf[vIdx[1]], b1, s1, t1, u1);
        if (hasCoda) {
            return vIdx[1];
        }
        // Open syllable: oa, oe, uy
        if ((b0 == L'o' && (b1 == L'a' || b1 == L'e')) || (b0 == L'u' && b1 == L'y')) {
            return cfg_.modernTonePlacement ? vIdx[1] : vIdx[0];
        }
        return vIdx[0];
    }

    // 3+ vowels: middle vowel (e.g., oai -> a, uye -> y)
    return vIdx[1];
}

bool VietEngine::applyTone(std::wstring& buf, int tone) const {
    int pos = findTonePosition(buf);
    if (pos < 0) return false;

    // Check if any vowel currently carries a tone
    int existingPos = -1;
    int existingTone = 0;
    for (int i = 0; i < static_cast<int>(buf.size()); ++i) {
        wchar_t base; int shape, t; bool upper;
        if (decomposeVowel(buf[i], base, shape, t, upper) && t != 0) {
            existingPos = i;
            existingTone = t;
            break;
        }
    }

    // Pressing same tone again undoes it (double-tap escape like UniKey)
    if (existingPos >= 0 && existingTone == tone) {
        wchar_t base; int shape, t; bool upper;
        decomposeVowel(buf[existingPos], base, shape, t, upper);
        buf[existingPos] = composeVowel(base, shape, 0, upper);
        return false; // signal to append literal tone key
    }

    // Remove old tone if moved
    if (existingPos >= 0) {
        wchar_t base; int shape, t; bool upper;
        decomposeVowel(buf[existingPos], base, shape, t, upper);
        buf[existingPos] = composeVowel(base, shape, 0, upper);
    }

    wchar_t base; int shape, t; bool upper;
    decomposeVowel(buf[pos], base, shape, t, upper);
    buf[pos] = composeVowel(base, shape, tone, upper);
    return true;
}

bool VietEngine::removeTone(std::wstring& buf) const {
    bool removed = false;
    for (size_t i = 0; i < buf.size(); ++i) {
        wchar_t base; int shape, tone; bool upper;
        if (decomposeVowel(buf[i], base, shape, tone, upper) && tone != 0) {
            buf[i] = composeVowel(base, shape, 0, upper);
            removed = true;
        }
    }
    return removed;
}

bool VietEngine::applyShape(std::wstring& buf, wchar_t targetBase, int newShape) const {
    // Search from back to front for matching base vowel
    for (int i = static_cast<int>(buf.size()) - 1; i >= 0; --i) {
        wchar_t base; int shape, tone; bool upper;
        if (decomposeVowel(buf[i], base, shape, tone, upper) && base == targetBase) {
            // Skip 'u' in 'qu' when applying horn (quw must not turn into qư)
            if (newShape == 2 && targetBase == L'u' && i > 0 && toLowerUni(buf[i - 1]) == L'q') {
                continue;
            }
            if (shape == newShape) {
                // Double press undoes shape (e.g., aaa -> aa)
                buf[i] = composeVowel(base, 0, tone, upper);
                return false;
            }
            buf[i] = composeVowel(base, newShape, tone, upper);
            // Special handling: uo + w -> ươ (skip 'u' in 'qu' so quow -> quơ, NOT qươ!)
            if (newShape == 2 && targetBase == L'o' && i > 0) {
                bool isQu = (i >= 2 && toLowerUni(buf[i - 2]) == L'q');
                wchar_t pb; int ps, pt; bool pu;
                if (!isQu && decomposeVowel(buf[i - 1], pb, ps, pt, pu) && pb == L'u' && ps == 0) {
                    buf[i - 1] = composeVowel(L'u', 2, pt, pu);
                }
            }
            return true;
        }
    }
    return false;
}

bool VietEngine::applyDStroke(std::wstring& buf) const {
    for (int i = static_cast<int>(buf.size()) - 1; i >= 0; --i) {
        if (buf[i] == L'd') { buf[i] = kDLower; return true; }
        if (buf[i] == L'D') { buf[i] = kDUpper; return true; }
        if (buf[i] == kDLower) { buf[i] = L'd'; return false; }
        if (buf[i] == kDUpper) { buf[i] = L'D'; return false; }
    }
    return false;
}

bool VietEngine::isValidVietnameseSyllable(const std::wstring& word) {
    if (word.empty()) return true;

    std::wstring low;
    low.reserve(word.size());
    int firstVowel = -1, lastVowel = -1;
    int vowelCount = 0;
    for (size_t i = 0; i < word.size(); ++i) {
        wchar_t lc = toLowerUni(word[i]);
        low.push_back(lc);
        wchar_t b; int s, t; bool u;
        if (decomposeVowel(lc, b, s, t, u)) {
            if (firstVowel < 0) firstVowel = static_cast<int>(i);
            lastVowel = static_cast<int>(i);
            ++vowelCount;
        }
    }
    if (vowelCount == 0) {
        // Only consonants (e.g., đ, or abbreviations)
        return true;
    }

    std::wstring initial = low.substr(0, firstVowel);
    std::wstring vowels  = low.substr(firstVowel, lastVowel - firstVowel + 1);
    std::wstring coda    = low.substr(lastVowel + 1);

    // Check initial consonant
    bool initOk = false;
    for (const wchar_t* ini : kValidInitials) {
        if (initial == ini) { initOk = true; break; }
    }
    if (!initOk) return false;

    // Check coda consonant
    bool codaOk = false;
    for (const wchar_t* cod : kValidCodas) {
        if (coda == cod) { codaOk = true; break; }
    }
    if (!codaOk) return false;

    // Check vowels are contiguous (no consonant sandwiched inside vowel cluster)
    for (wchar_t c : vowels) {
        wchar_t b; int s, t; bool u;
        if (!decomposeVowel(c, b, s, t, u)) return false;
    }
    if (vowels.size() > 3) return false;

    // Tone restrictions for stop codas (c, ch, p, t) -> only sắc(1) or nặng(5)
    bool isStopCoda = (coda == L"c" || coda == L"ch" || coda == L"p" || coda == L"t");
    if (isStopCoda) {
        for (wchar_t c : vowels) {
            wchar_t b; int s, t; bool u;
            if (decomposeVowel(c, b, s, t, u) && t != 0) {
                if (t != 1 && t != 5) return false;
            }
        }
    }

    return true;
}

std::wstring VietEngine::composeFromRaw(const std::wstring& raw, bool& validVietnamese) const {
    std::wstring buf;
    buf.reserve(raw.size());
    bool lastWasStandaloneW = false;
    bool literalWMode = false;

    auto hasVowelInBuf = [&]() {
        for (wchar_t c : buf) {
            wchar_t b; int s, t; bool u;
            if (decomposeVowel(c, b, s, t, u)) return true;
        }
        return false;
    };

    auto applyTelexW = [&](wchar_t rawCh) -> bool {
        // Try ư/ơ first: uo (not after q) -> ươ, uu -> ưu, o -> ơ, u -> ư, a -> ă
        if (!buf.empty()) {
            // Check uo pattern (skip 'u' in 'qu' so quow -> quơ, NOT qươ!)
            for (int i = static_cast<int>(buf.size()) - 1; i >= 1; --i) {
                wchar_t b1, b0; int s1, s0, t1, t0; bool u1, u0;
                if (decomposeVowel(buf[i], b1, s1, t1, u1) &&
                    decomposeVowel(buf[i - 1], b0, s0, t0, u0) &&
                    b0 == L'u' && b1 == L'o') {
                    bool isQu = (i >= 2 && toLowerUni(buf[i - 2]) == L'q');
                    if (!isQu) {
                        if (s0 == 2 && s1 == 2) {
                            buf[i - 1] = composeVowel(L'u', 0, t0, u0);
                            buf[i] = composeVowel(L'o', 0, t1, u1);
                            return false;
                        }
                        buf[i - 1] = composeVowel(L'u', 2, t0, u0);
                        buf[i] = composeVowel(L'o', 2, t1, u1);
                        return true;
                    }
                }
            }
            // Check uu pattern -> ưu (e.g. luuw -> lưu, cuuws -> cứu)
            for (int i = static_cast<int>(buf.size()) - 1; i >= 1; --i) {
                wchar_t b1, b0; int s1, s0, t1, t0; bool u1, u0;
                if (decomposeVowel(buf[i], b1, s1, t1, u1) &&
                    decomposeVowel(buf[i - 1], b0, s0, t0, u0) &&
                    b0 == L'u' && b1 == L'u') {
                    if (s0 == 2 && s1 == 0) {
                        buf[i - 1] = composeVowel(L'u', 0, t0, u0);
                        return false;
                    }
                    buf[i - 1] = composeVowel(L'u', 2, t0, u0);
                    return true;
                }
            }
            // In Telex, 'oa' + w -> 'oă' (never 'ơa' — fixes hoawcj/hoacwj -> hoặc)
            // and 'qua' + w -> 'quă' (since 'u' belongs to 'qu' initial).
            if (cfg_.method == InputMethod::Telex || cfg_.method == InputMethod::SimpleTelex) {
                for (int i = static_cast<int>(buf.size()) - 1; i >= 1; --i) {
                    wchar_t b1, b0; int s1, s0, t1, t0; bool u1, u0;
                    if (decomposeVowel(buf[i], b1, s1, t1, u1) &&
                        decomposeVowel(buf[i - 1], b0, s0, t0, u0) &&
                        b1 == L'a') {
                        bool isOA = (b0 == L'o' && s0 == 0);
                        bool isQUA = (b0 == L'u' && s0 == 0 && i >= 2 && toLowerUni(buf[i - 2]) == L'q');
                        if (isOA || isQUA) {
                            if (s1 == 2) {
                                buf[i] = composeVowel(L'a', 0, t1, u1);
                                return false;
                            }
                            buf[i] = composeVowel(L'a', 2, t1, u1);
                            return true;
                        }
                    }
                }
            }
            // Check o -> ơ (handles quow -> quơ too)
            if (applyShape(buf, L'o', 2)) return true;
            if (applyShape(buf, L'u', 2)) return true;
            if (applyShape(buf, L'a', 2)) return true;
        }
        if (cfg_.method == InputMethod::Telex && cfg_.standaloneWAsU) {
            // Standalone w -> ư
            bool up = isUpperChar(rawCh);
            buf.push_back(composeVowel(L'u', 2, 0, up));
            return true;
        }
        return false;
    };

    for (size_t i = 0; i < raw.size(); ++i) {
        wchar_t ch = raw[i];
        wchar_t lc = toLowerAscii(ch);
        bool handled = false;

        if (cfg_.method == InputMethod::Telex || cfg_.method == InputMethod::SimpleTelex) {
            if (lc == L's' && hasVowelInBuf()) { handled = applyTone(buf, 1); }
            else if (lc == L'f' && hasVowelInBuf()) { handled = applyTone(buf, 2); }
            else if (lc == L'r' && hasVowelInBuf()) { handled = applyTone(buf, 3); }
            else if (lc == L'x' && hasVowelInBuf()) { handled = applyTone(buf, 4); }
            else if (lc == L'j' && hasVowelInBuf()) { handled = applyTone(buf, 5); }
            else if (lc == L'z' && hasVowelInBuf()) { handled = removeTone(buf); }
            else if (lc == L'a' && !buf.empty()) {
                // Only merge aa -> â if 'a' is adjacent or separated only by vowels (not consonant like 'p' in đapa)
                bool canMerge = false;
                for (int k = static_cast<int>(buf.size()) - 1; k >= 0; --k) {
                    wchar_t b; int s, t; bool u;
                    if (!decomposeVowel(buf[k], b, s, t, u)) break;
                    if (b == L'a') { canMerge = true; break; }
                }
                if (canMerge) handled = applyShape(buf, L'a', 1);
            }
            else if (lc == L'e' && !buf.empty()) {
                bool canMerge = false;
                for (int k = static_cast<int>(buf.size()) - 1; k >= 0; --k) {
                    wchar_t b; int s, t; bool u;
                    if (!decomposeVowel(buf[k], b, s, t, u)) break;
                    if (b == L'e') { canMerge = true; break; }
                }
                if (canMerge) handled = applyShape(buf, L'e', 1);
            }
            else if (lc == L'o' && !buf.empty()) {
                bool canMerge = false;
                for (int k = static_cast<int>(buf.size()) - 1; k >= 0; --k) {
                    wchar_t b; int s, t; bool u;
                    if (!decomposeVowel(buf[k], b, s, t, u)) break;
                    if (b == L'o') { canMerge = true; break; }
                }
                if (canMerge) handled = applyShape(buf, L'o', 1);
            }
            else if (lc == L'w') {
                if (literalWMode) {
                    // Already escaped ww -> w: keep outputting literal w for www, wwww, ...
                    buf.push_back(ch);
                    handled = true;
                } else if (lastWasStandaloneW && !buf.empty()) {
                    // ww -> w (escape standalone w -> ư back to literal w)
                    bool up = isUpperChar(buf.back());
                    buf.back() = up ? L'W' : L'w';
                    lastWasStandaloneW = false;
                    literalWMode = true;
                    handled = true;
                } else {
                    size_t beforeSz = buf.size();
                    handled = applyTelexW(ch);
                    lastWasStandaloneW = (handled && buf.size() == beforeSz + 1 &&
                                          (buf.back() == composeVowel(L'u', 2, 0, false) ||
                                           buf.back() == composeVowel(L'u', 2, 0, true)));
                }
            }
            else if (cfg_.method == InputMethod::Telex && (ch == L'[' || ch == L'{' || ch == L']' || ch == L'}')) {
                // Classic UniKey Telex shortcuts: [ -> ư, ] -> ơ, { -> Ư, } -> Ơ
                if (ch == L'[')      buf.push_back(composeVowel(L'u', 2, 0, false));
                else if (ch == L'{') buf.push_back(composeVowel(L'u', 2, 0, true));
                else if (ch == L']') buf.push_back(composeVowel(L'o', 2, 0, false));
                else                 buf.push_back(composeVowel(L'o', 2, 0, true));
                handled = true;
            }
            else if (lc == L'd' && !buf.empty()) {
                // Allow 'dd' immediately OR free 'd' stroke on leading 'd'/'đ' (like classic UniKey: dapsd -> đáp)
                wchar_t last = buf.back();
                wchar_t first = buf.front();
                if (last == L'd' || last == L'D' || last == kDLower || last == kDUpper ||
                    first == L'd' || first == L'D' || first == kDLower || first == kDUpper) {
                    handled = applyDStroke(buf);
                }
            }
        }
        else if (cfg_.method == InputMethod::VNI) {
            if (ch == L'1' && hasVowelInBuf()) handled = applyTone(buf, 1);
            else if (ch == L'2' && hasVowelInBuf()) handled = applyTone(buf, 2);
            else if (ch == L'3' && hasVowelInBuf()) handled = applyTone(buf, 3);
            else if (ch == L'4' && hasVowelInBuf()) handled = applyTone(buf, 4);
            else if (ch == L'5' && hasVowelInBuf()) handled = applyTone(buf, 5);
            else if (ch == L'0' && hasVowelInBuf()) handled = removeTone(buf);
            else if (ch == L'6' && hasVowelInBuf()) {
                if (!applyShape(buf, L'a', 1))
                    if (!applyShape(buf, L'e', 1))
                        handled = applyShape(buf, L'o', 1);
                    else handled = true;
                else handled = true;
            }
            else if (ch == L'7' && hasVowelInBuf()) {
                handled = applyTelexW(ch);
            }
            else if (ch == L'8' && hasVowelInBuf()) {
                handled = applyShape(buf, L'a', 2);
            }
            else if (ch == L'9' && !buf.empty()) {
                handled = applyDStroke(buf);
            }
        }
        else if (cfg_.method == InputMethod::VIQR) {
            if (ch == L'\'' && hasVowelInBuf()) handled = applyTone(buf, 1);
            else if (ch == L'`' && hasVowelInBuf()) handled = applyTone(buf, 2);
            else if (ch == L'?' && hasVowelInBuf()) handled = applyTone(buf, 3);
            else if (ch == L'~' && hasVowelInBuf()) handled = applyTone(buf, 4);
            else if (ch == L'.' && hasVowelInBuf()) handled = applyTone(buf, 5);
            else if (ch == L'^' && hasVowelInBuf()) {
                if (!applyShape(buf, L'a', 1))
                    if (!applyShape(buf, L'e', 1))
                        handled = applyShape(buf, L'o', 1);
                    else handled = true;
                else handled = true;
            }
            else if ((ch == L'+' || ch == L'*') && hasVowelInBuf()) handled = applyTelexW(ch);
            else if (ch == L'(' && hasVowelInBuf()) handled = applyShape(buf, L'a', 2);
            else if (lc == L'd' && !buf.empty() && (buf.back() == L'd' || buf.back() == L'D' || buf.back() == kDLower || buf.back() == kDUpper)) {
                handled = applyDStroke(buf);
            }
        }

        if (!handled) {
            buf.push_back(ch);
        }
        if (lc != L'w') {
            lastWasStandaloneW = false;
            literalWMode = false;
        }
    }

    // Re-adjust tone position if vowels changed after tone was applied
    int existingTone = 0;
    for (size_t i = 0; i < buf.size(); ++i) {
        wchar_t base; int shape, tone; bool upper;
        if (decomposeVowel(buf[i], base, shape, tone, upper) && tone != 0) {
            existingTone = tone;
            buf[i] = composeVowel(base, shape, 0, upper);
            break;
        }
    }
    if (existingTone != 0) {
        int newPos = findTonePosition(buf);
        if (newPos >= 0) {
            wchar_t base; int shape, tone; bool upper;
            decomposeVowel(buf[newPos], base, shape, tone, upper);
            buf[newPos] = composeVowel(base, shape, existingTone, upper);
        }
    }

    validVietnamese = isValidVietnameseSyllable(buf);
    return buf;
}

ProcessKeyResult VietEngine::processChar(wchar_t ch) {
    ProcessKeyResult res;
    rawKeys_.push_back(ch);

    bool valid = true;
    std::wstring composedUni = composeFromRaw(rawKeys_, valid);

    // Real-time English / non-Vietnamese word bypass:
    // Once a word has an invalid Vietnamese initial consonant (e.g. w, f, j, z, sh, st, chr, ...)
    // or a consonant sandwiched between vowels (e.g. disco, githu, code, serve, ...),
    // typing more characters at the end can never make it a valid Vietnamese syllable.
    // Stop applying tone/shape marks immediately instead of waiting until Space.
    if (cfg_.spellCheck && cfg_.autoRestoreInvalid) {
        std::wstring low;
        low.reserve(composedUni.size());
        int firstVowel = -1, lastVowel = -1;
        for (size_t i = 0; i < composedUni.size(); ++i) {
            wchar_t lc = toLowerUni(composedUni[i]);
            low.push_back(lc);
            wchar_t b; int s, t; bool u;
            if (decomposeVowel(lc, b, s, t, u)) {
                if (firstVowel < 0) firstVowel = static_cast<int>(i);
                lastVowel = static_cast<int>(i);
            }
        }
        if (firstVowel >= 0) {
            std::wstring initial = low.substr(0, firstVowel);
            bool initOk = false;
            for (const wchar_t* ini : kValidInitials) {
                if (initial == ini) { initOk = true; break; }
            }
            bool gapInVowels = false;
            for (int i = firstVowel; i <= lastVowel; ++i) {
                wchar_t b; int s, t; bool u;
                if (!decomposeVowel(low[i], b, s, t, u)) { gapInVowels = true; break; }
            }
            if (!initOk || gapInVowels) {
                composedUni = rawKeys_;
            }
        }
    }

    std::wstring encoded = encodeFromUnicode(composedUni, cfg_.charset);

    // If nothing changed vs appending ch directly to previous output
    std::wstring expectedAppend = lastEmitted_ + encodeFromUnicode(std::wstring(1, ch), cfg_.charset);
    if (encoded == expectedAppend) {
        lastUnicode_ = composedUni;
        lastEmitted_ = encoded;
        res.handled = false; // Let OS pass through normal keystroke!
        return res;
    }

    size_t lcp = commonPrefixLen(lastEmitted_, encoded);
    res.handled = true;
    res.backspaces = static_cast<int>(lastEmitted_.size() - lcp);
    res.textToSend = encoded.substr(lcp);

    lastUnicode_ = composedUni;
    lastEmitted_ = encoded;
    return res;
}

std::wstring VietEngine::rawFromUnicode(const std::wstring& uni) const {
    std::wstring out;
    out.reserve(uni.size() * 2);
    int pendingTone = 0;

    for (wchar_t c : uni) {
        if (c == kDLower) {
            if (cfg_.method == InputMethod::VNI) out += L"d9";
            else out += L"dd";
            continue;
        }
        if (c == kDUpper) {
            if (cfg_.method == InputMethod::VNI) out += L"D9";
            else out += L"DD";
            continue;
        }
        wchar_t base; int shape, tone; bool upper;
        if (decomposeVowel(c, base, shape, tone, upper)) {
            if (tone != 0) pendingTone = tone;
            wchar_t b = upper ? toUpperAscii(base) : base;
            out.push_back(b);
            if (shape == 1) {
                if (cfg_.method == InputMethod::VNI) out.push_back(L'6');
                else if (cfg_.method == InputMethod::VIQR) out.push_back(L'^');
                else out.push_back(b); // Telex: aa, ee, oo
            } else if (shape == 2) {
                if (cfg_.method == InputMethod::VNI) out.push_back(base == L'a' ? L'8' : L'7');
                else if (cfg_.method == InputMethod::VIQR) out.push_back(base == L'a' ? L'(' : L'+');
                else out.push_back(upper ? L'W' : L'w'); // Telex: aw, ow, uw
            }
        } else {
            out.push_back(c);
        }
    }

    if (pendingTone != 0) {
        if (cfg_.method == InputMethod::VNI) {
            out.push_back(static_cast<wchar_t>(L'0' + pendingTone));
        } else if (cfg_.method == InputMethod::VIQR) {
            static const wchar_t kViqrTones[6] = { 0, L'\'', L'`', L'?', L'~', L'.' };
            out.push_back(kViqrTones[pendingTone]);
        } else {
            static const wchar_t kTelexTones[6] = { 0, L's', L'f', L'r', L'x', L'j' };
            out.push_back(kTelexTones[pendingTone]);
        }
    }
    return out;
}

void VietEngine::processBackspace() {
    if (lastUnicode_.empty()) {
        rawKeys_.clear();
        lastEmitted_.clear();
        return;
    }
    // Delete by visible character (matching what the OS actually erased)
    lastUnicode_.pop_back();
    if (lastUnicode_.empty()) {
        rawKeys_.clear();
        lastEmitted_.clear();
        return;
    }
    rawKeys_ = rawFromUnicode(lastUnicode_);
    lastEmitted_ = encodeFromUnicode(lastUnicode_, cfg_.charset);
}

ProcessKeyResult VietEngine::commitWordBoundary(wchar_t boundaryChar) {
    ProcessKeyResult res;
    if (!rawKeys_.empty() && cfg_.spellCheck && cfg_.autoRestoreInvalid) {
        bool valid = true;
        composeFromRaw(rawKeys_, valid);
        if (!valid && lastEmitted_ != rawKeys_) {
            size_t lcp = commonPrefixLen(lastEmitted_, rawKeys_);
            res.handled = true;
            res.backspaces = static_cast<int>(lastEmitted_.size() - lcp);
            res.textToSend = rawKeys_.substr(lcp);
            if (boundaryChar != 0) {
                res.textToSend.push_back(boundaryChar);
            }
        }
    }
    reset();
    return res;
}

// ============================================================
// Charset conversion helpers
// ============================================================
namespace {

// Mapping for Unicode Compound (NFD)
std::wstring toUnicodeCompound(const std::wstring& input) {
    std::wstring out;
    out.reserve(input.size() * 2);
    static const wchar_t kToneMarks[6] = { 0, 0x0301, 0x0300, 0x0309, 0x0303, 0x0323 };
    for (wchar_t c : input) {
        wchar_t base; int shape, tone; bool upper;
        if (c == kDLower) { out.push_back(kDLower); continue; }
        if (c == kDUpper) { out.push_back(kDUpper); continue; }
        // Decompose manually using table
        bool found = false;
        upper = (c >= L'A' && c <= L'Z');
        wchar_t lc = toLowerUni(c);
        if (lc != c) upper = true;
        for (const auto& entry : kVowelTable) {
            for (int t = 0; t < 6; ++t) {
                if (entry.forms[t] == lc) {
                    base = entry.base;
                    shape = entry.shape;
                    tone = t;
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
        if (!found) {
            out.push_back(c);
            continue;
        }
        if (shape == 0) out.push_back(upper ? toUpperUni(base) : base);
        else if (shape == 1) {
            wchar_t b = base;
            out.push_back(upper ? toUpperUni(b) : b);
            out.push_back(0x0302); // combining circumflex
        } else {
            wchar_t b = base;
            out.push_back(upper ? toUpperUni(b) : b);
            out.push_back(base == L'a' ? 0x0306 : 0x031B); // breve / horn
        }
        if (tone != 0) out.push_back(kToneMarks[tone]);
    }
    return out;
}

std::wstring toVIQR(const std::wstring& input) {
    std::wstring out;
    out.reserve(input.size() * 2);
    static const wchar_t kToneChars[6] = { 0, L'\'', L'`', L'?', L'~', L'.' };
    for (wchar_t c : input) {
        if (c == kDLower) { out += L"dd"; continue; }
        if (c == kDUpper) { out += L"DD"; continue; }
        bool found = false;
        bool upper = (toLowerUni(c) != c);
        wchar_t lc = toLowerUni(c);
        for (const auto& entry : kVowelTable) {
            for (int t = 0; t < 6; ++t) {
                if (entry.forms[t] == lc) {
                    out.push_back(upper ? toUpperUni(entry.base) : entry.base);
                    if (entry.shape == 1) out.push_back(L'^');
                    else if (entry.shape == 2) out.push_back(entry.base == L'a' ? L'(' : L'+');
                    if (t != 0) out.push_back(kToneChars[t]);
                    found = true;
                    break;
                }
            }
            if (found) break;
        }
        if (!found) out.push_back(c);
    }
    return out;
}

// TCVN3 (ABC) mapping (lowercase single-byte codes projected into wchar_t)
struct CharMap { wchar_t uni; const wchar_t* enc; };
static const CharMap kTCVN3Map[] = {
    { 0x00E0, L"\x00B5" }, { 0x1EA3, L"\x00B6" }, { 0x00E3, L"\x00B7" }, { 0x00E1, L"\x00B8" }, { 0x1EA1, L"\x00B9" },
    { 0x0103, L"\x00A8" }, { 0x1EB1, L"\x00BB" }, { 0x1EB3, L"\x00BC" }, { 0x1EB5, L"\x00BD" }, { 0x1EAF, L"\x00BE" }, { 0x1EB7, L"\x00C6" },
    { 0x00E2, L"\x00A9" }, { 0x1EA7, L"\x00C7" }, { 0x1EA9, L"\x00C8" }, { 0x1EAB, L"\x00C9" }, { 0x1EA5, L"\x00CA" }, { 0x1EAD, L"\x00CB" },
    { 0x00E8, L"\x00CC" }, { 0x1EBB, L"\x00CE" }, { 0x1EBD, L"\x00CF" }, { 0x00E9, L"\x00D0" }, { 0x1EB9, L"\x00D1" },
    { 0x00EA, L"\x00AA" }, { 0x1EC1, L"\x00D2" }, { 0x1EC3, L"\x00D3" }, { 0x1EC5, L"\x00D4" }, { 0x1EBF, L"\x00D5" }, { 0x1EC7, L"\x00D6" },
    { 0x00EC, L"\x00D7" }, { 0x1EC9, L"\x00D8" }, { 0x0129, L"\x00DC" }, { 0x00ED, L"\x00DD" }, { 0x1ECB, L"\x00DE" },
    { 0x00F2, L"\x00DF" }, { 0x1ECF, L"\x00E1" }, { 0x00F5, L"\x00E2" }, { 0x00F3, L"\x00E3" }, { 0x1ECD, L"\x00E4" },
    { 0x00F4, L"\x00AB" }, { 0x1ED3, L"\x00E5" }, { 0x1ED5, L"\x00E6" }, { 0x1ED7, L"\x00E7" }, { 0x1ED1, L"\x00E8" }, { 0x1ED9, L"\x00E9" },
    { 0x01A1, L"\x00AC" }, { 0x1EDD, L"\x00EA" }, { 0x1EDF, L"\x00EB" }, { 0x1EE1, L"\x00EC" }, { 0x1EDB, L"\x00ED" }, { 0x1EE3, L"\x00EE" },
    { 0x00F9, L"\x00EF" }, { 0x1EE7, L"\x00F1" }, { 0x0169, L"\x00F2" }, { 0x00FA, L"\x00F3" }, { 0x1EE5, L"\x00F4" },
    { 0x01B0, L"\x00AD" }, { 0x1EEB, L"\x00F5" }, { 0x1EED, L"\x00F6" }, { 0x1EEF, L"\x00F7" }, { 0x1EE9, L"\x00F8" }, { 0x1EF1, L"\x00F9" },
    { 0x1EF3, L"\x00FA" }, { 0x1EF7, L"\x00FB" }, { 0x1EF9, L"\x00FC" }, { 0x00FD, L"\x00FD" }, { 0x1EF5, L"\x00FE" },
    { 0x0111, L"\x00AE" }, { 0x0110, L"\x00A7" },
    { 0x0102, L"\x00A1" }, { 0x00C2, L"\x00A2" }, { 0x00CA, L"\x00A3" }, { 0x00D4, L"\x00A4" }, { 0x01A0, L"\x00A5" }, { 0x01AF, L"\x00A6" },
};

static const CharMap kVNIWinMap[] = {
    { 0x00E0, L"a\x00F8" }, { 0x1EA3, L"a\x00FB" }, { 0x00E3, L"a\x00F5" }, { 0x00E1, L"a\x00F9" }, { 0x1EA1, L"a\x00EF" },
    { 0x0103, L"a\x00EA" }, { 0x1EB1, L"a\x00E8" }, { 0x1EB3, L"a\x00FA" }, { 0x1EB5, L"a\x00FC" }, { 0x1EAF, L"a\x00E9" }, { 0x1EB7, L"a\x00EB" },
    { 0x00E2, L"a\x00E2" }, { 0x1EA7, L"a\x00E0" }, { 0x1EA9, L"a\x00E5" }, { 0x1EAB, L"a\x00E3" }, { 0x1EA5, L"a\x00E1" }, { 0x1EAD, L"a\x00E4" },
    { 0x00E8, L"e\x00F8" }, { 0x1EBB, L"e\x00FB" }, { 0x1EBD, L"e\x00F5" }, { 0x00E9, L"e\x00F9" }, { 0x1EB9, L"e\x00EF" },
    { 0x00EA, L"e\x00E2" }, { 0x1EC1, L"e\x00E0" }, { 0x1EC3, L"e\x00E5" }, { 0x1EC5, L"e\x00E3" }, { 0x1EBF, L"e\x00E1" }, { 0x1EC7, L"e\x00E4" },
    { 0x00EC, L"\x00EC" },  { 0x1EC9, L"\x00E6" },  { 0x0129, L"\x00F3" },  { 0x00ED, L"\x00ED" },  { 0x1ECB, L"\x00F2" },
    { 0x00F2, L"o\x00F8" }, { 0x1ECF, L"o\x00FB" }, { 0x00F5, L"o\x00F5" }, { 0x00F3, L"o\x00F9" }, { 0x1ECD, L"o\x00EF" },
    { 0x00F4, L"o\x00E2" }, { 0x1ED3, L"o\x00E0" }, { 0x1ED5, L"o\x00E5" }, { 0x1ED7, L"o\x00E3" }, { 0x1ED1, L"o\x00E1" }, { 0x1ED9, L"o\x00E4" },
    { 0x01A1, L"\x00F4" },  { 0x1EDD, L"\x00F4\x00F8" }, { 0x1EDF, L"\x00F4\x00FB" }, { 0x1EE1, L"\x00F4\x00F5" }, { 0x1EDB, L"\x00F4\x00F9" }, { 0x1EE3, L"\x00F4\x00EF" },
    { 0x00F9, L"u\x00F8" }, { 0x1EE7, L"u\x00FB" }, { 0x0169, L"u\x00F5" }, { 0x00FA, L"u\x00F9" }, { 0x1EE5, L"u\x00EF" },
    { 0x01B0, L"\x00F6" },  { 0x1EEB, L"\x00F6\x00F8" }, { 0x1EED, L"\x00F6\x00FB" }, { 0x1EEF, L"\x00F6\x00F5" }, { 0x1EE9, L"\x00F6\x00F9" }, { 0x1EF1, L"\x00F6\x00EF" },
    { 0x1EF3, L"y\x00F8" }, { 0x1EF7, L"y\x00FB" }, { 0x1EF9, L"y\x00F5" }, { 0x00FD, L"y\x00F9" }, { 0x1EF5, L"y\x00EF" },
    { 0x0111, L"\x00F1" },  { 0x0110, L"\x00D1" },
};

std::wstring applyTable(const std::wstring& input, const CharMap* table, size_t count) {
    std::wstring out;
    out.reserve(input.size() * 2);
    for (wchar_t c : input) {
        bool matched = false;
        wchar_t lc = toLowerUni(c);
        for (size_t i = 0; i < count; ++i) {
            if (table[i].uni == c || table[i].uni == lc) {
                out += table[i].enc;
                matched = true;
                break;
            }
        }
        if (!matched) out.push_back(c);
    }
    return out;
}

} // namespace

std::wstring VietEngine::encodeFromUnicode(const std::wstring& unicodeText, Charset to) {
    switch (to) {
        case Charset::Unicode: return unicodeText;
        case Charset::UnicodeCompound: return toUnicodeCompound(unicodeText);
        case Charset::VIQR: return toVIQR(unicodeText);
        case Charset::TCVN3: return applyTable(unicodeText, kTCVN3Map, sizeof(kTCVN3Map) / sizeof(CharMap));
        case Charset::VNIWindows: return applyTable(unicodeText, kVNIWinMap, sizeof(kVNIWinMap) / sizeof(CharMap));
        default: return unicodeText;
    }
}

std::wstring VietEngine::decodeToUnicode(const std::wstring& text, Charset from) {
    if (from == Charset::Unicode) return text;
    // Basic reverse mapping for TCVN3 and VNI-Windows (for Clipboard converter)
    std::wstring out;
    if (from == Charset::TCVN3) {
        for (wchar_t c : text) {
            bool matched = false;
            for (const auto& m : kTCVN3Map) {
                if (m.enc[0] == c && m.enc[1] == 0) {
                    out.push_back(m.uni);
                    matched = true;
                    break;
                }
            }
            if (!matched) out.push_back(c);
        }
        return out;
    }
    return text;
}

std::wstring VietEngine::convertCharset(const std::wstring& input, Charset from, Charset to) {
    if (from == to) return input;
    return encodeFromUnicode(decodeToUnicode(input, from), to);
}
