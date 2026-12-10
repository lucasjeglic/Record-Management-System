#pragma once

#include <exception>
#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

#include "Book.h"

// Thrown when the input stream ends (Ctrl+D / Ctrl+Z or end of a piped file).
class InputClosed : public std::exception {
public:
    const char* what() const noexcept override { return "input closed"; }
};

// ANSI colours for terminals that support them; plain text otherwise.
class Style {
public:
    explicit Style(bool enabled = false) : enabled_(enabled) {}
    bool enabled() const { return enabled_; }
    std::string ok(const std::string& s) const { return wrap("32", s); }
    std::string error(const std::string& s) const { return wrap("31", s); }
    std::string warn(const std::string& s) const { return wrap("33", s); }
    std::string bold(const std::string& s) const { return wrap("1", s); }
    std::string dim(const std::string& s) const { return wrap("2", s); }
    std::string accent(const std::string& s) const { return wrap("36", s); }

private:
    std::string wrap(const char* code, const std::string& s) const {
        return enabled_ ? "\033[" + std::string(code) + "m" + s + "\033[0m" : s;
    }
    bool enabled_;
};

// Reads and validates user input. Every ask* method repeats the question
// until the answer is valid.
class Input {
public:
    using Check = std::function<std::string(const std::string&)>;  // "" = valid, else error

    // `echo`: print what was read. Used when input comes from a file or pipe,
    // so that the transcript shows the answers next to the questions.
    Input(std::istream& in, std::ostream& out, const Style& style, bool echo = false);

    std::string readLine(const std::string& prompt);
    // Text answer. If `current` is given, an empty answer keeps it.
    std::string askText(const std::string& prompt, const Check& check, const std::string* current = nullptr);
    int askInt(const std::string& prompt, int min, int max, const int* current = nullptr);
    bool confirm(const std::string& prompt, bool defaultAnswer = false);

    void error(const std::string& message);

private:
    std::istream& in_;
    std::ostream& out_;
    const Style& style_;
    bool echo_;
};

// Prints books as an aligned table.
class BookTable {
public:
    explicit BookTable(const Style& style) : style_(style) {}
    void print(std::ostream& out, const std::vector<Book>& books) const;
    void printDetails(std::ostream& out, const Book& book) const;

private:
    const Style& style_;
};
