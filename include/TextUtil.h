#pragma once

#include <cstddef>
#include <string>

// Small string helpers used across the program.
namespace text {

std::string trim(const std::string& s);
std::string toLower(const std::string& s);  // ASCII letters only
bool containsIgnoreCase(const std::string& haystack, const std::string& needle);
int compareIgnoreCase(const std::string& a, const std::string& b);

// Width on screen of a UTF-8 string (number of code points), so that
// titles like "Cien años de soledad" line up in tables.
std::size_t displayWidth(const std::string& utf8);
std::string truncate(const std::string& utf8, std::size_t width);  // adds "..." if cut
std::string padRight(const std::string& utf8, std::size_t width);

bool hasControlChars(const std::string& s);
bool parseInt(const std::string& s, int& out);  // whole string must be an integer

}  // namespace text
