#include "macro.h"
#include <fstream>
#include <algorithm>
#include <windows.h>

namespace {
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
} // namespace

void MacroTable::clear() {
    entries_.clear();
}

bool MacroTable::loadFromFile(const std::wstring& path) {
    entries_.clear();
    FILE* f = _wfopen(path.c_str(), L"rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 0) { fclose(f); return true; }
    std::string data(sz, 0);
    fread(&data[0], 1, sz, f);
    fclose(f);

    // Strip UTF-8 BOM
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
        size_t sep = line.find(':');
        if (sep == std::string::npos) continue;
        std::wstring k = fromUtf8(line.substr(0, sep));
        std::wstring v = fromUtf8(line.substr(sep + 1));
        if (!k.empty()) entries_.push_back({ k, v });
    }
    return true;
}

bool MacroTable::saveToFile(const std::wstring& path) const {
    FILE* f = _wfopen(path.c_str(), L"wb");
    if (!f) return false;
    // UTF-8 BOM
    const unsigned char bom[3] = { 0xEF, 0xBB, 0xBF };
    fwrite(bom, 1, 3, f);
    const char* header = "; UniKey Pro Macro Table (key:expansion)\r\n";
    fwrite(header, 1, strlen(header), f);
    for (const auto& e : entries_) {
        std::string line = toUtf8(e.key) + ":" + toUtf8(e.expansion) + "\r\n";
        fwrite(line.c_str(), 1, line.size(), f);
    }
    fclose(f);
    return true;
}

void MacroTable::setEntries(const std::vector<MacroEntry>& entries) {
    entries_ = entries;
}

void MacroTable::addOrUpdate(const std::wstring& key, const std::wstring& expansion) {
    for (auto& e : entries_) {
        if (e.key == key) {
            e.expansion = expansion;
            return;
        }
    }
    entries_.push_back({ key, expansion });
}

void MacroTable::removeKey(const std::wstring& key) {
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(),
        [&](const MacroEntry& e) { return e.key == key; }), entries_.end());
}

bool MacroTable::lookup(const std::wstring& key, std::wstring& outExpansion) const {
    for (const auto& e : entries_) {
        if (e.key == key) {
            outExpansion = e.expansion;
            return true;
        }
    }
    return false;
}
