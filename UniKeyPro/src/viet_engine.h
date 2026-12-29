#pragma once
#include <string>
#include <vector>

enum class InputMethod {
    Telex = 0,
    VNI = 1,
    VIQR = 2,
    SimpleTelex = 3
};

enum class Charset {
    Unicode = 0,        // Precomposed NFC
    TCVN3 = 1,          // ABC
    VNIWindows = 2,     // VNI Windows
    VIQR = 3,           // VIQR ASCII
    UnicodeCompound = 4 // NFD
};

struct EngineConfig {
    InputMethod method = InputMethod::Telex;
    Charset charset = Charset::Unicode;
    bool modernTonePlacement = true; // oà, uý (true) vs òa, úy (false)
    bool freeToneMarking = true;     // Allow placing tone anywhere in syllable
    bool spellCheck = true;          // Prevent mangling English words
    bool autoRestoreInvalid = true;  // Restore raw keys if syllable is invalid VN
    bool allowZJWFConsonant = false; // Allow z/j/w/f as normal letters without eating
    bool standaloneWAsU = true;      // Telex: 'w' alone -> 'ư' (disabled in SimpleTelex)
    bool macroEnabled = false;
};

struct ProcessKeyResult {
    bool handled = false;
    int backspaces = 0;
    std::wstring textToSend; // Encoded in target charset (or Unicode)
};

class VietEngine {
public:
    VietEngine();

    void setConfig(const EngineConfig& cfg);
    const EngineConfig& getConfig() const { return cfg_; }

    void reset();
    bool hasBuffer() const { return !rawKeys_.empty(); }
    const std::wstring& getRawKeys() const { return rawKeys_; }
    const std::wstring& getComposedUnicode() const { return lastUnicode_; }

    // Process a printable character with shift/caps state
    ProcessKeyResult processChar(wchar_t ch);
    // Handle physical backspace
    void processBackspace();
    // Called when word boundary (space, enter, punctuation) is pressed.
    // Returns restoration edit if autoRestoreInvalid is enabled and word is invalid VN.
    ProcessKeyResult commitWordBoundary(wchar_t boundaryChar);

    // Static helpers for clipboard conversion
    static std::wstring convertCharset(const std::wstring& input, Charset from, Charset to);
    static std::wstring encodeFromUnicode(const std::wstring& unicodeText, Charset to);
    static std::wstring decodeToUnicode(const std::wstring& text, Charset from);

private:
    EngineConfig cfg_;
    std::wstring rawKeys_;       // Raw ASCII keys typed in current word
    std::wstring lastUnicode_;   // Last emitted Unicode string
    std::wstring lastEmitted_;   // Last emitted target-charset string

    // Build composed Unicode from current rawKeys_
    std::wstring composeFromRaw(const std::wstring& raw, bool& validVietnamese) const;
    // Rebuild rawKeys_ from a Unicode string so Backspace deletes by visible character
    std::wstring rawFromUnicode(const std::wstring& uni) const;

    // Tone & diacritic helpers
    static bool isBaseVowel(wchar_t c);
    static bool isAsciiLetter(wchar_t c);
    static bool isUpperChar(wchar_t c);
    static wchar_t toLowerAscii(wchar_t c);
    static wchar_t toUpperAscii(wchar_t c);

    // Decompose a Vietnamese vowel char into (baseVowel, shape, tone, isUpper)
    // shape: 0=none, 1=circumflex(^), 2=breve/horn(ă,ơ,ư)
    // tone:  0=none, 1=sắc, 2=huyền, 3=hỏi, 4=ngã, 5=nặng
    static bool decomposeVowel(wchar_t c, wchar_t& base, int& shape, int& tone, bool& upper);
    static wchar_t composeVowel(wchar_t base, int shape, int tone, bool upper);

    // Apply tone / shape to current syllable buffer
    bool applyTone(std::wstring& buf, int tone) const;
    bool applyShape(std::wstring& buf, wchar_t targetBase, int shape) const;
    bool applyDStroke(std::wstring& buf) const;
    bool removeTone(std::wstring& buf) const;
    int findTonePosition(const std::wstring& buf) const;

    // Basic Vietnamese phonotactics spell check
    static bool isValidVietnameseSyllable(const std::wstring& unicodeWord);
    static bool isLikelyForeignWord(const std::wstring& rawAscii);
};
