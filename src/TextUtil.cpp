#include "TextUtil.h"

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdlib>

namespace text {

std::string trim(const std::string& s) {
    const char* ws = " \t\r\n\f\v";
    const auto start = s.find_first_not_of(ws);
    if (start == std::string::npos) return "";
    const auto end = s.find_last_not_of(ws);
    return s.substr(start, end - start + 1);
}

std::string toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

bool containsIgnoreCase(const std::string& haystack, const std::string& needle) {
    return toLower(haystack).find(toLower(needle)) != std::string::npos;
}

int compareIgnoreCase(const std::string& a, const std::string& b) {
    const std::string la = toLower(a), lb = toLower(b);
    return la < lb ? -1 : (lb < la ? 1 : 0);
}

static bool isContinuationByte(unsigned char c) { return (c & 0xC0) == 0x80; }

std::size_t displayWidth(const std::string& utf8) {
    std::size_t n = 0;
    for (unsigned char c : utf8) {
        if (!isContinuationByte(c)) ++n;
    }
    return n;
}

std::string truncate(const std::string& utf8, std::size_t width) {
    if (displayWidth(utf8) <= width) return utf8;
    if (width <= 3) return std::string(width, '.');
    std::size_t keep = width - 3, count = 0, i = 0;
    for (; i < utf8.size(); ++i) {
        if (!isContinuationByte(static_cast<unsigned char>(utf8[i]))) {
            if (count == keep) break;
            ++count;
        }
    }
    return utf8.substr(0, i) + "...";
}

std::string padRight(const std::string& utf8, std::size_t width) {
    const std::string cut = truncate(utf8, width);
    return cut + std::string(width - displayWidth(cut), ' ');
}

bool hasControlChars(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](unsigned char c) { return c < 0x20 || c == 0x7F; });
}

bool parseInt(const std::string& s, int& out) {
    const std::string t = trim(s);
    if (t.empty()) return false;
    errno = 0;
    char* end = nullptr;
    const long value = std::strtol(t.c_str(), &end, 10);
    if (errno == ERANGE || *end != '\0' || value < INT_MIN || value > INT_MAX) return false;
    out = static_cast<int>(value);
    return true;
}

}  // namespace text
