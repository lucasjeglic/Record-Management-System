#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Book.h"
#include "RecordStore.h"

enum class SortField { Id, Title, Author, Year };

// Keeps the records in memory and saves every change through a RecordStore.
//
// Every change is saved immediately. If saving fails, the change is undone in
// memory as well, so what the program shows always matches what is on disk.
class RecordManager {
public:
    explicit RecordManager(std::unique_ptr<RecordStore> store);

    // Reads the records again from storage (picks up changes made outside the program).
    void reload();

    const std::vector<Book>& all() const { return books_; }
    std::size_t size() const { return books_.size(); }
    const std::vector<std::string>& warnings() const { return warnings_; }
    const RecordStore& store() const { return *store_; }

    // Adds a book with a new ID and returns the ID. Throws ValidationError / StorageError.
    int add(Book book);
    // nullptr if there is no book with that ID.
    const Book* findById(int id) const;
    // Books whose title, author or genre contains `query` (case-insensitive).
    std::vector<Book> search(const std::string& query) const;
    // Replaces the book with the same ID. Returns false if the ID does not exist.
    bool update(const Book& book);
    // Returns false if the ID does not exist.
    bool remove(int id);
    // A sorted copy; the stored order is not changed.
    std::vector<Book> sorted(SortField field, bool descending = false) const;
    // Another book with the same title, author and year already exists.
    bool isDuplicate(const Book& book) const;

    int nextId() const;

private:
    void commit(std::vector<Book> updated);  // save, then replace books_

    std::unique_ptr<RecordStore> store_;
    std::vector<Book> books_;
    std::vector<std::string> warnings_;
};
