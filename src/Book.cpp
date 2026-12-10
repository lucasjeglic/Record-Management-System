#include "Book.h"

#include <ctime>

#include "TextUtil.h"

bool Book::operator==(const Book& o) const {
    return id == o.id && title == o.title && author == o.author && year == o.year &&
           genre == o.genre && copies == o.copies;
}

int BookValidator::currentYear() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    return local.tm_year + 1900;
}

std::string BookValidator::checkText(const std::string& field, const std::string& value,
                                     std::size_t maxLength, bool required) {
    if (required && text::trim(value).empty()) return field + " is required";
    if (value != text::trim(value)) return field + " must not start or end with spaces";
    if (text::displayWidth(value) > maxLength)
        return field + " is too long (max " + std::to_string(maxLength) + " characters)";
    if (text::hasControlChars(value)) return field + " contains invalid characters";
    return "";
}

std::string BookValidator::checkTitle(const std::string& v) { return checkText("Title", v, kMaxTitle, true); }
std::string BookValidator::checkAuthor(const std::string& v) { return checkText("Author", v, kMaxAuthor, true); }
std::string BookValidator::checkGenre(const std::string& v) { return checkText("Genre", v, kMaxGenre, false); }

std::string BookValidator::checkYear(int year) {
    if (year < kMinYear || year > currentYear())
        return "Year must be between " + std::to_string(kMinYear) + " and " + std::to_string(currentYear());
    return "";
}

std::string BookValidator::checkCopies(int copies) {
    if (copies < 0 || copies > kMaxCopies)
        return "Copies must be between 0 and " + std::to_string(kMaxCopies);
    return "";
}

std::vector<std::string> BookValidator::validate(const Book& b) {
    std::vector<std::string> problems;
    for (const std::string& p : {checkTitle(b.title), checkAuthor(b.author), checkYear(b.year),
                                 checkGenre(b.genre), checkCopies(b.copies)}) {
        if (!p.empty()) problems.push_back(p);
    }
    return problems;
}

void BookValidator::require(const Book& book) {
    const auto problems = validate(book);
    if (problems.empty()) return;
    std::string message;
    for (const auto& p : problems) message += (message.empty() ? "" : "; ") + p;
    throw ValidationError(message);
}
