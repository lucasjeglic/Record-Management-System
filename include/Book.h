#pragma once

#include <stdexcept>
#include <string>
#include <vector>

// One record in the library.
struct Book {
    int id = 0;          // unique, assigned by RecordManager
    std::string title;   // required
    std::string author;  // required
    int year = 0;        // year of publication
    std::string genre;   // optional
    int copies = 1;      // copies the library owns

    bool operator==(const Book& other) const;
    bool operator!=(const Book& other) const { return !(*this == other); }
};

class ValidationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Rules for what a valid Book looks like. Each check returns an empty
// string when the value is fine, otherwise a message for the user.
class BookValidator {
public:
    static constexpr std::size_t kMaxTitle = 120;
    static constexpr std::size_t kMaxAuthor = 80;
    static constexpr std::size_t kMaxGenre = 40;
    static constexpr int kMinYear = 1;
    static constexpr int kMaxCopies = 9999;

    static int currentYear();

    static std::string checkTitle(const std::string& value);
    static std::string checkAuthor(const std::string& value);
    static std::string checkGenre(const std::string& value);
    static std::string checkYear(int year);
    static std::string checkCopies(int copies);

    // All problems with a book (empty when valid).
    static std::vector<std::string> validate(const Book& book);
    // Throws ValidationError listing every problem.
    static void require(const Book& book);

private:
    static std::string checkText(const std::string& field, const std::string& value,
                                 std::size_t maxLength, bool required);
};
