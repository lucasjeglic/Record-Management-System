# Record Management System

A menu-driven command line program in **C++17** for managing library books, stored in a
text file. Books can be added, listed, searched, edited, deleted, sorted and exported to CSV.

Written with object-oriented design and only the C++ standard library. There are no
dependencies, so it builds on macOS, Linux and Windows.

![Listing all books](docs/screenshots/1-show-all.png)

## Features

| Task | How it is done |
|---|---|
| Record type, struct and menu | `struct Book { id, title, author, year, genre, copies }` and a numbered menu (`LibraryApp`) |
| `addRecord()` writes to a file | Each book gets the next free ID and is saved to the data file immediately |
| `displayAllRecords()` reads the file | Reads the file again (so changes made outside the program are picked up) and prints an aligned table |
| `searchRecordByID()`, not-found case | Shows the book's details, or *"No book with ID 42."* Also searches by title, author or genre (case-insensitive). |
| Modular code | Separate classes for the record, validation, storage, record logic, CSV export, input and the menu. Storage is behind an interface. |
| `deleteRecord()` | Shows the book and asks for confirmation before deleting |
| `updateRecord()`, edited in place | The user picks an ID and each field is shown with its current value. Enter keeps it. The record keeps its ID and its position in the file. |
| Sorting | By ID, title, author or year, ascending or descending. Text sorts ignore upper/lower case. |
| Export to CSV | Standard CSV (RFC 4180). Commas and quotes are escaped, and the file opens correctly in Excel, including accents. |
| Error handling, input validation | Every input is checked and asked again if invalid. File errors are reported without losing data. Damaged lines in the data file are skipped and backed up (details below). |
| Tests | 32 automated tests (128 checks). They also run cleanly under AddressSanitizer and UndefinedBehaviorSanitizer. |

## Building

Only a C++17 compiler is needed (GCC 8+, Clang 7+, or Visual Studio 2019+).

**macOS / Linux**

```bash
git clone https://github.com/lucasjeglic/Record-Management-System.git
cd Record-Management-System
make            # builds build/rms
make test       # runs the tests
make demo       # starts the program with 12 sample books
```

**Windows (Visual Studio)**: open the folder in Visual Studio (*File → Open → Folder*), which reads `CMakeLists.txt`, and run `rms.exe`. From a command prompt:

```bat
cmake -S . -B build
cmake --build build --config Release
build\Release\rms.exe
```

**Without make or CMake**:

```bash
g++ -std=c++17 -Iinclude src/*.cpp -o rms
```

## Usage

```bash
./build/rms                           # uses records.txt in the current folder (created on first save)
./build/rms --file library/books.txt  # use another data file
./build/rms --help
```

| Option | Meaning |
|---|---|
| `--file PATH` | Data file to use (default `records.txt`) |
| `--color` / `--no-color` | Force colours on or off. By default colours are on in a terminal and off when output is redirected. `NO_COLOR` is respected. |

```
=== Record Management System - Library ===

Data file: records.txt (12 book(s))
  1. Add a book
  2. Show all books
  3. Search by ID
  4. Search by title, author or genre
  5. Edit a book
  6. Delete a book
  7. Sort books
  8. Export to CSV
  0. Exit
Choose an option:
```

### Screenshots

| | |
|---|---|
| **Adding a book.** Invalid answers are rejected and asked again. ![Add](docs/screenshots/2-add-with-validation.png) | **Search by ID**, including the not-found case ![Search by ID](docs/screenshots/3-search-by-id.png) |
| **Editing in place.** Enter keeps a value. ![Edit](docs/screenshots/5-edit.png) | **Sorting** by year, newest first ![Sort](docs/screenshots/6-sort.png) |
| **Search** by title, author or genre ![Search](docs/screenshots/4-search-text.png) | **Delete** with confirmation, then **export to CSV** ![Delete and export](docs/screenshots/7-delete-and-export.png) |

## The data file

Plain text, one book per line, so it can be opened and checked in any editor:

```
# Record Management System data file v1
1|Dune|Frank Herbert|1965|Science fiction|3
6|The Pragmatic Programmer|Andrew Hunt, David Thomas|1999|Software|5
```

Fields: `ID|Title|Author|Year|Genre|Copies`. If a value contains `|`, `\` or a line break, it is written as `\|`, `\\` or `\n`, so any title can be stored. Lines starting with `#` are comments.

`data/sample_records.txt` contains 12 sample books (`make demo` uses a copy of it).

## Input validation and error handling

| Situation | Behaviour |
|---|---|
| Empty title or author | *"Title is required"*, asked again |
| Text too long / control characters / leading or trailing spaces | Rejected with a message (title ≤ 120, author ≤ 80, genre ≤ 40 characters) |
| Year not a number, or outside 1 to the current year | *"Please enter a whole number"* / *"…between 1 and 2026"*, asked again |
| Copies negative or above 9999 | Rejected, asked again |
| Menu choice not 0–8 | Rejected, menu asked again |
| Same title, author and year as an existing book | Warning, and the user decides whether to add it anyway |
| ID that does not exist (search, edit, delete) | *"No book with ID 42."* |
| Data file missing | Normal on first run: starts empty and creates the file on the first save |
| Data file unreadable, or a folder | Clear error message, program stops without changing anything |
| Damaged lines in the data file | Skipped with a warning naming the line number and the problem. Before the file is next saved, the original is copied to `records.txt.bak`, so nothing is lost silently. |
| Duplicate IDs in the data file | Second one skipped with a warning |
| Saving fails (permission denied, disk full) | Error shown, and the change is undone in memory too, so the screen always matches the file |
| Crash or power cut while saving | The file is written to `records.txt.tmp` first and then renamed, so the old file stays intact |
| CSV export to a missing folder / no permission | Error message, nothing else affected |
| Input ends (Ctrl+D / Ctrl+Z, or end of a piped file) | Program exits cleanly |
| Data file edited on Windows (CRLF) or saved with a UTF-8 BOM | Handled transparently |

## Testing

```bash
make test
```

```
  ok    text_trim_and_case
  ok    file_store_skips_damaged_lines_and_backs_up
  ok    manager_failed_save_changes_nothing
  ok    app_full_session
  ...
32/32 tests passed (128 checks)
```

The tests use their own small test runner (`tests/test_main.cpp`), so no framework needs to be installed. They cover:

- **Text helpers:** trimming, case-insensitive search, accented characters in table columns, number parsing
- **Validation:** every rule above
- **Data file:** save and load, special characters (`|`, `\`, accents), missing file, damaged lines and the `.bak` backup, duplicate IDs, a folder instead of a file, an unwritable folder
- **Record logic:**
  - IDs, add, find (found and not found), search, edit in place, delete, sort by every field in both directions, duplicate detection
  - data still there after reopening
  - a **simulated failing disk**: a failed add, edit or delete changes nothing
- **CSV:** escaping, exact output, export errors
- **Input:** invalid numbers asked again, Enter keeps the current value, yes/no answers, end of input
- **Whole program:** complete sessions run with scripted input, including add, list, search, edit, sort, export, delete, invalid choices, rejected input and the duplicate warning

Also checked:

- Clean build with `-Wall -Wextra -Wpedantic` (no warnings), with both `make` and CMake
- Tests pass under AddressSanitizer and UndefinedBehaviorSanitizer (no memory errors or undefined behaviour)
- Manual runs of every menu option. The screenshots above are real sessions.

## Project structure

```
include/                     headers
  Book.h                     struct Book, BookValidator, ValidationError
  RecordStore.h              RecordStore (interface), FileRecordStore, StorageError
  RecordManager.h            RecordManager, SortField
  CsvExporter.h              CsvExporter
  Console.h                  Input, Style (colours), BookTable, InputClosed
  LibraryApp.h               LibraryApp (the menu)
  TextUtil.h                 string helpers
src/                         implementations + main.cpp
tests/test_main.cpp          tests and test runner
data/sample_records.txt      12 sample books
Makefile, CMakeLists.txt     build files
```

### Design

```
main.cpp ──> LibraryApp ──> RecordManager ──> RecordStore (interface)
              │    │             │                 └── FileRecordStore ──> records.txt
              │    │             └── BookValidator
              │    └── Input, BookTable, Style
              └── CsvExporter ──> books.csv
```

- **`LibraryApp`** is the menu. It has one method per task: `addRecord()`, `displayAllRecords()`, `searchRecordByID()`, `updateRecord()`, `deleteRecord()`, `sortRecords()`, `exportToCSV()`. It only handles the conversation with the user and contains no file or business logic.
- **`RecordManager`** owns the records: IDs, find, search, edit, delete, sort and duplicate checks. Every change is saved through a `RecordStore` straight away. The new list is saved first and only then replaces the one in memory, so a failed save leaves everything unchanged.
- **`RecordStore`** is an interface, and **`FileRecordStore`** implements it with the text file. A different storage (for example MySQL or SQLite) could be added as another class implementing `load()` and `save()`, without changing the menu or the record logic. The tests use this to plug in an in-memory store that can fail on purpose.
- **`BookValidator`** holds every rule in one place. The menu uses it to give instant feedback, and the manager and file loader use it to never accept an invalid record.
- **`Input`** handles all reading from the keyboard: it re-asks until an answer is valid, handles Enter = keep the current value, and handles end of input. It reads from any `std::istream`, so the whole program can be tested with scripted input.
