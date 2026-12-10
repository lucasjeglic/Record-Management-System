#include "LibraryApp.h"

#include <climits>
#include <ostream>

#include "CsvExporter.h"
#include "TextUtil.h"

LibraryApp::LibraryApp(RecordManager& records, std::istream& in, std::ostream& out, const Style& style,
                       bool echoInput)
    : records_(records), out_(out), style_(style), input_(in, out, style_, echoInput), table_(style_) {}

void LibraryApp::success(const std::string& m) { out_ << style_.ok("OK  " + m) << '\n'; }
void LibraryApp::failure(const std::string& m) { out_ << style_.error("ERROR  " + m) << '\n'; }
void LibraryApp::warning(const std::string& m) { out_ << style_.warn("WARNING  " + m) << '\n'; }

int LibraryApp::run() {
    out_ << style_.bold("=== Record Management System - Library ===") << '\n';
    for (const auto& w : records_.warnings()) warning(w);
    if (!records_.warnings().empty())
        warning("Damaged lines were skipped. A backup (.bak) is made before the file is next saved.");

    try {
        while (true) {
            printMenu();
            const int choice = input_.askInt("Choose an option", 0, 8);
            out_ << '\n';
            switch (choice) {
                case 1: addRecord(); break;
                case 2: displayAllRecords(); break;
                case 3: searchRecordByID(); break;
                case 4: searchByText(); break;
                case 5: updateRecord(); break;
                case 6: deleteRecord(); break;
                case 7: sortRecords(); break;
                case 8: exportToCSV(); break;
                case 0: out_ << "Goodbye.\n"; return 0;
            }
        }
    } catch (const InputClosed&) {
        out_ << "Input ended, exiting.\n";
        return 0;
    }
}

void LibraryApp::printMenu() {
    out_ << '\n'
         << style_.dim("Data file: " + records_.store().describe() + " (" + std::to_string(records_.size()) +
                       " book(s))")
         << '\n'
         << "  1. Add a book\n"
         << "  2. Show all books\n"
         << "  3. Search by ID\n"
         << "  4. Search by title, author or genre\n"
         << "  5. Edit a book\n"
         << "  6. Delete a book\n"
         << "  7. Sort books\n"
         << "  8. Export to CSV\n"
         << "  0. Exit\n";
}

// ---- helpers ----------------------------------------------------------------

Book LibraryApp::askBookFields(const Book* current) {
    Book b = current ? *current : Book{};
    if (current) out_ << style_.dim("Press Enter to keep the current value.") << '\n';
    b.title = input_.askText("Title", BookValidator::checkTitle, current ? &current->title : nullptr);
    b.author = input_.askText("Author", BookValidator::checkAuthor, current ? &current->author : nullptr);
    b.year = input_.askInt("Year", BookValidator::kMinYear, BookValidator::currentYear(),
                           current ? &current->year : nullptr);
    b.genre = input_.askText(current ? "Genre ('-' = none)" : "Genre (optional)", BookValidator::checkGenre,
                             current ? &current->genre : nullptr);
    if (b.genre == "-") b.genre.clear();
    const int defaultCopies = current ? current->copies : 1;
    b.copies = input_.askInt("Copies", 0, BookValidator::kMaxCopies, &defaultCopies);
    return b;
}

int LibraryApp::askId(const std::string& prompt) { return input_.askInt(prompt, 1, INT_MAX); }

const Book* LibraryApp::askExistingId(const std::string& prompt) {
    if (records_.size() == 0) {
        out_ << "There are no books yet. Add one with option 1.\n";
        return nullptr;
    }
    const int id = askId(prompt);
    const Book* book = records_.findById(id);
    if (!book) failure("No book with ID " + std::to_string(id) + ".");
    return book;
}

// ---- menu actions -----------------------------------------------------------

void LibraryApp::addRecord() {
    out_ << style_.bold("Add a book") << '\n';
    Book book = askBookFields(nullptr);
    if (records_.isDuplicate(book) &&
        !input_.confirm("A book with this title, author and year already exists. Add it anyway?")) {
        out_ << "Not added.\n";
        return;
    }
    try {
        const int id = records_.add(book);
        success("Added \"" + book.title + "\" with ID " + std::to_string(id) + ".");
    } catch (const ValidationError& e) {
        failure(e.what());
    } catch (const StorageError& e) {
        failure(std::string("Not saved: ") + e.what());
    }
}

void LibraryApp::displayAllRecords() {
    try {
        records_.reload();  // read the file again, in case it was changed outside the program
    } catch (const StorageError& e) {
        failure(e.what());
        return;
    }
    for (const auto& w : records_.warnings()) warning(w);
    if (records_.size() == 0) {
        out_ << "There are no books yet. Add one with option 1.\n";
        return;
    }
    table_.print(out_, records_.all());
    out_ << style_.dim(std::to_string(records_.size()) + " book(s)") << '\n';
}

void LibraryApp::searchRecordByID() {
    if (const Book* book = askExistingId("Book ID")) table_.printDetails(out_, *book);
}

void LibraryApp::searchByText() {
    const std::string query = input_.askText("Search for", [](const std::string& s) {
        return s.empty() ? std::string("Please type something to search for") : std::string();
    });
    const auto found = records_.search(query);
    if (found.empty()) {
        out_ << "No books match \"" << query << "\".\n";
        return;
    }
    out_ << '\n';
    table_.print(out_, found);
    out_ << style_.dim(std::to_string(found.size()) + " match(es)") << '\n';
}

void LibraryApp::updateRecord() {
    const Book* existing = askExistingId("ID of the book to edit");
    if (!existing) return;
    table_.printDetails(out_, *existing);
    const Book original = *existing;  // copy: `existing` points into the list that is about to change
    Book edited = askBookFields(&original);
    edited.id = original.id;
    if (edited == original) {
        out_ << "Nothing changed.\n";
        return;
    }
    if (records_.isDuplicate(edited) &&
        !input_.confirm("Another book with this title, author and year exists. Save anyway?")) {
        out_ << "Not saved.\n";
        return;
    }
    try {
        records_.update(edited);
        success("Book " + std::to_string(edited.id) + " updated.");
    } catch (const ValidationError& e) {
        failure(e.what());
    } catch (const StorageError& e) {
        failure(std::string("Not saved, the book is unchanged: ") + e.what());
    }
}

void LibraryApp::deleteRecord() {
    const Book* existing = askExistingId("ID of the book to delete");
    if (!existing) return;
    table_.printDetails(out_, *existing);
    const Book book = *existing;
    if (!input_.confirm("Delete this book?")) {
        out_ << "Not deleted.\n";
        return;
    }
    try {
        records_.remove(book.id);
        success("Deleted \"" + book.title + "\".");
    } catch (const StorageError& e) {
        failure(std::string("Not deleted: ") + e.what());
    }
}

void LibraryApp::sortRecords() {
    if (records_.size() == 0) {
        out_ << "There are no books yet. Add one with option 1.\n";
        return;
    }
    out_ << "Sort by:  1. ID   2. Title   3. Author   4. Year\n";
    const int field = input_.askInt("Choose", 1, 4);
    const bool descending = input_.confirm("Descending order (Z-A, newest first)?");
    static const SortField fields[] = {SortField::Id, SortField::Title, SortField::Author, SortField::Year};
    out_ << '\n';
    table_.print(out_, records_.sorted(fields[field - 1], descending));
}

void LibraryApp::exportToCSV() {
    if (records_.size() == 0) {
        out_ << "There are no books to export.\n";
        return;
    }
    const std::string defaultName = "books.csv";
    const std::string path = input_.askText(
        "File name", [](const std::string&) { return std::string(); }, &defaultName);
    try {
        CsvExporter::exportToFile(records_.all(), path);
        success("Exported " + std::to_string(records_.size()) + " book(s) to " + path + ".");
    } catch (const StorageError& e) {
        failure(e.what());
    }
}
