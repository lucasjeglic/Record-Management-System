#pragma once

#include <iosfwd>
#include <string>

#include "Console.h"
#include "RecordManager.h"

// The menu-driven command line program.
class LibraryApp {
public:
    LibraryApp(RecordManager& records, std::istream& in, std::ostream& out, const Style& style, bool echoInput);

    // Shows the menu until the user exits (or input ends). Returns the exit code.
    int run();

    // One method per menu option.
    void addRecord();
    void displayAllRecords();
    void searchRecordByID();
    void searchByText();
    void updateRecord();
    void deleteRecord();
    void sortRecords();
    void exportToCSV();

private:
    void printMenu();
    Book askBookFields(const Book* current);  // current == nullptr: new book
    int askId(const std::string& prompt);
    const Book* askExistingId(const std::string& prompt);
    void success(const std::string& message);
    void failure(const std::string& message);
    void warning(const std::string& message);

    RecordManager& records_;
    std::ostream& out_;
    Style style_;
    Input input_;
    BookTable table_;
};
