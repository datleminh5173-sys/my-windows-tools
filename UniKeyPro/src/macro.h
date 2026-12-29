#pragma once
#include <string>
#include <vector>

struct MacroEntry {
    std::wstring key;
    std::wstring expansion;
};

class MacroTable {
public:
    void clear();
    bool loadFromFile(const std::wstring& path);
    bool saveToFile(const std::wstring& path) const;
    void setEntries(const std::vector<MacroEntry>& entries);
    const std::vector<MacroEntry>& getEntries() const { return entries_; }
    void addOrUpdate(const std::wstring& key, const std::wstring& expansion);
    void removeKey(const std::wstring& key);
    bool lookup(const std::wstring& key, std::wstring& outExpansion) const;

private:
    std::vector<MacroEntry> entries_;
};
