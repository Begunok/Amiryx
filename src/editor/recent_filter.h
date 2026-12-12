#pragma once
#include <algorithm>
#include <string>

// Compare ASCII without depending on locale; preserve UTF-8 bytes verbatim.
inline bool RecentPathMatches(const std::string& path, const std::string& query) {
    if (query.empty()) return true;
    const auto fold = [](char c) {
        if (c == '\\') return '/';
        return c >= 'A' && c <= 'Z' ? static_cast<char>(c + ('a' - 'A')) : c;
    };
    return std::search(path.begin(), path.end(), query.begin(), query.end(),
                       [fold](char a, char b) { return fold(a) == fold(b); }) != path.end();
}
