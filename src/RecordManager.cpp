#include "RecordManager.h"

#include <algorithm>
#include <utility>

#include "TextUtil.h"

RecordManager::RecordManager(std::unique_ptr<RecordStore> store) : store_(std::move(store)) {
    reload();
}

void RecordManager::reload() {
    LoadResult loaded = store_->load();
    books_ = std::move(loaded.books);
    warnings_ = std::move(loaded.warnings);
}

void RecordManager::commit(std::vector<Book> updated) {
    store_->save(updated);  // throws on failure; books_ is untouched in that case
    books_ = std::move(updated);
}

int RecordManager::nextId() const {
    int maxId = 0;
    for (const Book& b : books_) maxId = std::max(maxId, b.id);
    return maxId + 1;
}

int RecordManager::add(Book book) {
    book.id = nextId();
    BookValidator::require(book);
    std::vector<Book> updated = books_;
    updated.push_back(book);
    commit(std::move(updated));
    return book.id;
}

const Book* RecordManager::findById(int id) const {
    const auto it = std::find_if(books_.begin(), books_.end(), [id](const Book& b) { return b.id == id; });
    return it == books_.end() ? nullptr : &*it;
}

std::vector<Book> RecordManager::search(const std::string& query) const {
    const std::string q = text::trim(query);
    std::vector<Book> found;
    for (const Book& b : books_) {
        if (text::containsIgnoreCase(b.title, q) || text::containsIgnoreCase(b.author, q) ||
            text::containsIgnoreCase(b.genre, q)) {
            found.push_back(b);
        }
    }
    return found;
}

bool RecordManager::update(const Book& book) {
    BookValidator::require(book);
    std::vector<Book> updated = books_;
    const auto it = std::find_if(updated.begin(), updated.end(), [&](const Book& b) { return b.id == book.id; });
    if (it == updated.end()) return false;
    *it = book;  // same position in the file: the record is edited in place
    commit(std::move(updated));
    return true;
}

bool RecordManager::remove(int id) {
    std::vector<Book> updated = books_;
    const auto it = std::find_if(updated.begin(), updated.end(), [id](const Book& b) { return b.id == id; });
    if (it == updated.end()) return false;
    updated.erase(it);
    commit(std::move(updated));
    return true;
}

std::vector<Book> RecordManager::sorted(SortField field, bool descending) const {
    std::vector<Book> out = books_;
    auto less = [field](const Book& a, const Book& b) {
        int c = 0;
        switch (field) {
            case SortField::Id: c = (a.id > b.id) - (a.id < b.id); break;
            case SortField::Title: c = text::compareIgnoreCase(a.title, b.title); break;
            case SortField::Author: c = text::compareIgnoreCase(a.author, b.author); break;
            case SortField::Year: c = (a.year > b.year) - (a.year < b.year); break;
        }
        return c != 0 ? c < 0 : a.id < b.id;  // ties: by ID, so the order is always the same
    };
    if (descending) {
        std::sort(out.begin(), out.end(), [&](const Book& a, const Book& b) { return less(b, a); });
    } else {
        std::sort(out.begin(), out.end(), less);
    }
    return out;
}

bool RecordManager::isDuplicate(const Book& book) const {
    return std::any_of(books_.begin(), books_.end(), [&](const Book& b) {
        return b.id != book.id && text::compareIgnoreCase(b.title, book.title) == 0 &&
               text::compareIgnoreCase(b.author, book.author) == 0 && b.year == book.year;
    });
}
