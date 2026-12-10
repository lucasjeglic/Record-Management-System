#include <fstream>
#include <set>
#include <system_error>
#include <utility>

#include "RecordStore.h"
#include "TextUtil.h"

namespace fs = std::filesystem;

FileRecordStore::FileRecordStore(fs::path path) : path_(std::move(path)) {}

std::string FileRecordStore::escape(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (char c : value) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '|': out += "\\|"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            default: out += c;
        }
    }
    return out;
}

std::vector<std::string> FileRecordStore::splitEscaped(const std::string& line) {
    std::vector<std::string> fields(1);
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (c == '\\' && i + 1 < line.size()) {
            const char next = line[++i];
            fields.back() += next == 'n' ? '\n' : next == 'r' ? '\r' : next;
        } else if (c == '|') {
            fields.emplace_back();
        } else {
            fields.back() += c;
        }
    }
    return fields;
}

std::string FileRecordStore::serialize(const Book& b) {
    return std::to_string(b.id) + "|" + escape(b.title) + "|" + escape(b.author) + "|" +
           std::to_string(b.year) + "|" + escape(b.genre) + "|" + std::to_string(b.copies);
}

bool FileRecordStore::parse(const std::string& line, Book& out, std::string& error) {
    const auto fields = splitEscaped(line);
    if (fields.size() != 6) {
        error = "expected 6 fields, found " + std::to_string(fields.size());
        return false;
    }
    Book b;
    if (!text::parseInt(fields[0], b.id) || b.id <= 0) {
        error = "invalid ID '" + fields[0] + "'";
        return false;
    }
    b.title = fields[1];
    b.author = fields[2];
    if (!text::parseInt(fields[3], b.year)) {
        error = "invalid year '" + fields[3] + "'";
        return false;
    }
    b.genre = fields[4];
    if (!text::parseInt(fields[5], b.copies)) {
        error = "invalid number of copies '" + fields[5] + "'";
        return false;
    }
    const auto problems = BookValidator::validate(b);
    if (!problems.empty()) {
        error = problems.front();
        return false;
    }
    out = b;
    return true;
}

LoadResult FileRecordStore::load() {
    LoadResult result;
    std::error_code ec;
    if (!fs::exists(path_, ec)) return result;  // first run: no file yet
    if (fs::is_directory(path_, ec)) throw StorageError(path_.string() + " is a folder, not a data file");

    std::ifstream in(path_, std::ios::binary);
    if (!in) throw StorageError("Cannot open " + path_.string() + " (permission denied?)");

    std::set<int> seen;
    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();  // file edited on Windows
        if (lineNo == 1 && line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);  // UTF-8 BOM
        if (text::trim(line).empty() || line[0] == '#') continue;

        Book book;
        std::string error;
        if (!parse(line, book, error)) {
            result.warnings.push_back("Line " + std::to_string(lineNo) + " skipped: " + error);
            continue;
        }
        if (!seen.insert(book.id).second) {
            result.warnings.push_back("Line " + std::to_string(lineNo) + " skipped: duplicate ID " +
                                      std::to_string(book.id));
            continue;
        }
        result.books.push_back(book);
    }
    if (in.bad()) throw StorageError("Error while reading " + path_.string());
    backupBeforeSave_ = !result.warnings.empty();
    return result;
}

void FileRecordStore::save(const std::vector<Book>& books) {
    std::error_code ec;
    if (path_.has_parent_path() && !fs::exists(path_.parent_path(), ec)) {
        fs::create_directories(path_.parent_path(), ec);
        if (ec) throw StorageError("Cannot create folder " + path_.parent_path().string() + ": " + ec.message());
    }

    // The file had damaged lines that were skipped on load. Keep a copy of the
    // original before overwriting it, so nothing is lost without a trace.
    if (backupBeforeSave_ && fs::exists(path_, ec)) {
        fs::path backup = path_;
        backup += ".bak";
        fs::copy_file(path_, backup, fs::copy_options::overwrite_existing, ec);
        if (ec) throw StorageError("Cannot create backup " + backup.string() + ": " + ec.message());
        backupBeforeSave_ = false;
    }

    // Write to a temporary file first and then replace the real one, so a
    // crash or full disk never leaves a half-written data file behind.
    fs::path tmp = path_;
    tmp += ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) throw StorageError("Cannot write to " + tmp.string() + " (permission denied?)");
        out << kHeader << '\n';
        for (const Book& b : books) out << serialize(b) << '\n';
        out.flush();
        if (!out) {
            out.close();
            fs::remove(tmp, ec);
            throw StorageError("Error while writing " + tmp.string() + " (disk full?)");
        }
    }
    fs::rename(tmp, path_, ec);
    if (ec) {
        std::error_code ignored;
        fs::remove(tmp, ignored);
        throw StorageError("Cannot replace " + path_.string() + ": " + ec.message());
    }
}
