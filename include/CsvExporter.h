#pragma once

#include <filesystem>
#include <ostream>
#include <string>
#include <vector>

#include "Book.h"

// Writes books as CSV (RFC 4180): comma-separated, values with commas, quotes
// or line breaks are quoted, CRLF line endings, and a UTF-8 byte order mark so
// that Excel shows accented characters correctly.
class CsvExporter {
public:
    static std::string escape(const std::string& value);
    static void write(const std::vector<Book>& books, std::ostream& out);
    // Throws StorageError if the file cannot be written.
    static void exportToFile(const std::vector<Book>& books, const std::filesystem::path& path);
};
