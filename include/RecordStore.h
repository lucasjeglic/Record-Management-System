#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>
#include <vector>

#include "Book.h"

class StorageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

struct LoadResult {
    std::vector<Book> books;
    std::vector<std::string> warnings;  // e.g. damaged lines that were skipped
};

// Where records are kept. RecordManager only talks to this interface, so the
// file format (or a database) can be swapped without touching the rest.
class RecordStore {
public:
    virtual ~RecordStore() = default;
    virtual LoadResult load() = 0;                       // throws StorageError
    virtual void save(const std::vector<Book>& books) = 0;  // throws StorageError
    virtual std::string describe() const = 0;            // for messages, e.g. the file path
};

// Stores records in a plain text file, one book per line:
//
//   # Record Management System data file v1
//   1|Dune|Frank Herbert|1965|Science fiction|3
//
// '|' separates fields. A '|', '\' or line break inside a value is written as
// "\|", "\\" or "\n", so any title can be stored safely.
class FileRecordStore : public RecordStore {
public:
    static constexpr const char* kHeader = "# Record Management System data file v1";

    explicit FileRecordStore(std::filesystem::path path);

    LoadResult load() override;
    void save(const std::vector<Book>& books) override;
    std::string describe() const override { return path_.string(); }
    const std::filesystem::path& path() const { return path_; }

    static std::string serialize(const Book& book);
    // Returns false and sets `error` if the line is not a valid record.
    static bool parse(const std::string& line, Book& out, std::string& error);

    static std::string escape(const std::string& value);
    static std::vector<std::string> splitEscaped(const std::string& line);

private:
    std::filesystem::path path_;
    bool backupBeforeSave_ = false;  // set when the file had damaged lines
};
