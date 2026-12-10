#include "Console.h"

#include <istream>
#include <ostream>

#include "TextUtil.h"

// ---- Input ------------------------------------------------------------------

Input::Input(std::istream& in, std::ostream& out, const Style& style, bool echo)
    : in_(in), out_(out), style_(style), echo_(echo) {}

std::string Input::readLine(const std::string& prompt) {
    out_ << prompt << std::flush;
    std::string line;
    if (!std::getline(in_, line)) {
        out_ << '\n';
        throw InputClosed();
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (echo_) out_ << line << '\n';
    return text::trim(line);
}

void Input::error(const std::string& message) { out_ << "  " << style_.error("x " + message) << '\n'; }

std::string Input::askText(const std::string& prompt, const Check& check, const std::string* current) {
    const std::string full = current ? prompt + " [" + *current + "]: " : prompt + ": ";
    while (true) {
        std::string answer = readLine(full);
        if (current && answer.empty()) return *current;
        const std::string problem = check(answer);
        if (problem.empty()) return answer;
        error(problem);
    }
}

int Input::askInt(const std::string& prompt, int min, int max, const int* current) {
    const std::string full = current ? prompt + " [" + std::to_string(*current) + "]: " : prompt + ": ";
    while (true) {
        const std::string answer = readLine(full);
        if (current && answer.empty()) return *current;
        int value = 0;
        if (!text::parseInt(answer, value)) {
            error("Please enter a whole number");
        } else if (value < min || value > max) {
            error("Please enter a number between " + std::to_string(min) + " and " + std::to_string(max));
        } else {
            return value;
        }
    }
}

bool Input::confirm(const std::string& prompt, bool defaultAnswer) {
    while (true) {
        const std::string answer = text::toLower(readLine(prompt + (defaultAnswer ? " [Y/n]: " : " [y/N]: ")));
        if (answer.empty()) return defaultAnswer;
        if (answer == "y" || answer == "yes") return true;
        if (answer == "n" || answer == "no") return false;
        error("Please answer y or n");
    }
}

// ---- BookTable --------------------------------------------------------------

namespace {
struct Column {
    const char* name;
    std::size_t width;
};
const Column kColumns[] = {{"ID", 4}, {"Title", 34}, {"Author", 22}, {"Year", 5}, {"Genre", 16}, {"Copies", 6}};
}  // namespace

void BookTable::print(std::ostream& out, const std::vector<Book>& books) const {
    std::string header, rule;
    for (const Column& c : kColumns) {
        header += text::padRight(c.name, c.width) + "  ";
        rule += std::string(c.width, '-') + "  ";
    }
    out << style_.bold(text::trim(header)) << '\n' << text::trim(rule) << '\n';
    for (const Book& b : books) {
        std::string row;
        row += text::padRight(std::to_string(b.id), kColumns[0].width) + "  ";
        row += text::padRight(b.title, kColumns[1].width) + "  ";
        row += text::padRight(b.author, kColumns[2].width) + "  ";
        row += text::padRight(std::to_string(b.year), kColumns[3].width) + "  ";
        row += text::padRight(b.genre.empty() ? "-" : b.genre, kColumns[4].width) + "  ";
        row += std::to_string(b.copies);
        out << row << '\n';
    }
}

void BookTable::printDetails(std::ostream& out, const Book& b) const {
    out << "  " << style_.dim("ID:     ") << b.id << '\n'
        << "  " << style_.dim("Title:  ") << style_.bold(b.title) << '\n'
        << "  " << style_.dim("Author: ") << b.author << '\n'
        << "  " << style_.dim("Year:   ") << b.year << '\n'
        << "  " << style_.dim("Genre:  ") << (b.genre.empty() ? "-" : b.genre) << '\n'
        << "  " << style_.dim("Copies: ") << b.copies << '\n';
}
