// Unit tests. Build and run with:  make test
// A tiny test runner is included so no test framework has to be installed.

#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "Book.h"
#include "Console.h"
#include "CsvExporter.h"
#include "LibraryApp.h"
#include "RecordManager.h"
#include "RecordStore.h"
#include "TextUtil.h"

namespace fs = std::filesystem;

// ---- mini test framework ------------------------------------------------------

namespace {
struct TestCase {
    const char* name;
    std::function<void()> fn;
};
std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}
struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};
struct Failure {
    std::string message;
};
int g_checks = 0;
}  // namespace

#define TEST(name)                                   \
    static void name();                              \
    static Registrar registrar_##name(#name, name);  \
    static void name()

#define CHECK(cond)                                                                                    \
    do {                                                                                               \
        ++g_checks;                                                                                    \
        if (!(cond)) throw Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) + ": " #cond}; \
    } while (0)

#define CHECK_EQ(a, b)                                                                                  \
    do {                                                                                                \
        ++g_checks;                                                                                     \
        const auto va = (a);                                                                            \
        const auto vb = (b);                                                                            \
        if (!(va == vb)) {                                                                              \
            std::ostringstream os;                                                                      \
            os << __FILE__ << ":" << __LINE__ << ": " #a " == " #b "\n      got: " << va                \
               << "\n expected: " << vb;                                                                \
            throw Failure{os.str()};                                                                    \
        }                                                                                               \
    } while (0)

#define CHECK_THROWS(expr, type)            \
    do {                                    \
        ++g_checks;                         \
        bool thrown = false;                \
        try {                               \
            expr;                           \
        } catch (const type&) {             \
            thrown = true;                  \
        }                                   \
        if (!thrown) throw Failure{std::string(__FILE__) + ":" + std::to_string(__LINE__) + ": expected " #type}; \
    } while (0)

// ---- helpers ------------------------------------------------------------------

namespace {

// A temporary folder that is deleted at the end of the test.
struct TempDir {
    fs::path path;
    TempDir() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path = fs::temp_directory_path() / ("rms_test_" + std::to_string(stamp));
        fs::create_directories(path);
    }
    ~TempDir() {
        std::error_code ec;
        fs::permissions(path, fs::perms::owner_all, fs::perm_options::add, ec);
        fs::remove_all(path, ec);
    }
    fs::path operator/(const std::string& name) const { return path / name; }
};

Book makeBook(const std::string& title, const std::string& author, int year, const std::string& genre = "",
              int copies = 1) {
    Book b;
    b.title = title;
    b.author = author;
    b.year = year;
    b.genre = genre;
    b.copies = copies;
    return b;
}

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

void writeFile(const fs::path& p, const std::string& content) {
    std::ofstream out(p, std::ios::binary);
    out << content;
}

// Store kept in memory that can be told to fail, to test error handling.
class MemoryStore : public RecordStore {
public:
    std::vector<Book> saved;
    bool failNextSave = false;
    int saves = 0;
    LoadResult load() override { return {saved, {}}; }
    void save(const std::vector<Book>& books) override {
        if (failNextSave) {
            failNextSave = false;
            throw StorageError("disk full (simulated)");
        }
        saved = books;
        ++saves;
    }
    std::string describe() const override { return "memory"; }
};

std::unique_ptr<RecordManager> managerWithBooks(MemoryStore*& storeOut) {
    auto store = std::make_unique<MemoryStore>();
    storeOut = store.get();
    auto m = std::make_unique<RecordManager>(std::move(store));
    m->add(makeBook("Dune", "Frank Herbert", 1965, "Science fiction", 3));
    m->add(makeBook("The Hobbit", "J.R.R. Tolkien", 1937, "Fantasy", 2));
    m->add(makeBook("1984", "George Orwell", 1949, "Dystopia", 4));
    m->add(makeBook("brave New World", "Aldous Huxley", 1932, "Dystopia", 1));
    return m;
}

}  // namespace

// ---- text helpers --------------------------------------------------------------

TEST(text_trim_and_case) {
    CHECK_EQ(text::trim("  hi there \t\n"), std::string("hi there"));
    CHECK_EQ(text::trim("   "), std::string(""));
    CHECK(text::containsIgnoreCase("The Lord of the Rings", "LORD"));
    CHECK(!text::containsIgnoreCase("Dune", "hobbit"));
    CHECK(text::compareIgnoreCase("apple", "Banana") < 0);
}

TEST(text_utf8_width_and_padding) {
    CHECK_EQ(text::displayWidth("Cien años"), static_cast<std::size_t>(9));
    CHECK_EQ(text::padRight("años", 6), std::string("años  "));
    CHECK_EQ(text::truncate("Cien años de soledad", 10), std::string("Cien añ..."));
    CHECK_EQ(text::displayWidth(text::truncate("Cien años de soledad", 10)), static_cast<std::size_t>(10));
}

TEST(text_parse_int) {
    int v = 0;
    CHECK(text::parseInt(" 42 ", v));
    CHECK_EQ(v, 42);
    CHECK(text::parseInt("-7", v));
    CHECK(!text::parseInt("12abc", v));
    CHECK(!text::parseInt("", v));
    CHECK(!text::parseInt("99999999999999", v));
}

// ---- validation ----------------------------------------------------------------

TEST(validation_rules) {
    CHECK(BookValidator::validate(makeBook("Dune", "Frank Herbert", 1965)).empty());
    CHECK(!BookValidator::checkTitle("").empty());
    CHECK(!BookValidator::checkTitle("  padded ").empty());
    CHECK(!BookValidator::checkTitle(std::string(121, 'x')).empty());
    CHECK(!BookValidator::checkAuthor("Tab\tinside").empty());
    CHECK(BookValidator::checkGenre("").empty());
    CHECK(!BookValidator::checkYear(0).empty());
    CHECK(!BookValidator::checkYear(BookValidator::currentYear() + 1).empty());
    CHECK(BookValidator::checkYear(BookValidator::currentYear()).empty());
    CHECK(!BookValidator::checkCopies(-1).empty());
    CHECK_EQ(BookValidator::validate(makeBook("", "", 0)).size(), static_cast<std::size_t>(3));
}

// ---- file storage --------------------------------------------------------------

TEST(file_format_round_trip_with_special_characters) {
    Book b = makeBook("Pipes | and \\ backslashes", "Ann|Lee", 2001, "Sci-fi \\|", 5);
    b.id = 7;
    const std::string line = FileRecordStore::serialize(b);
    CHECK_EQ(line, std::string("7|Pipes \\| and \\\\ backslashes|Ann\\|Lee|2001|Sci-fi \\\\\\||5"));
    Book parsed;
    std::string error;
    CHECK(FileRecordStore::parse(line, parsed, error));
    CHECK(parsed == b);

    // Line breaks are escaped too, so one record always stays on one line.
    const std::string escaped = FileRecordStore::escape("two\nlines");
    CHECK_EQ(escaped, std::string("two\\nlines"));
    CHECK_EQ(FileRecordStore::splitEscaped(escaped)[0], std::string("two\nlines"));
}

TEST(file_parse_rejects_bad_lines) {
    Book b;
    std::string error;
    CHECK(!FileRecordStore::parse("1|Dune|Frank Herbert|1965|SF", b, error));
    CHECK(error.find("expected 6 fields") != std::string::npos);
    CHECK(!FileRecordStore::parse("x|Dune|Frank Herbert|1965|SF|1", b, error));
    CHECK(!FileRecordStore::parse("1||Frank Herbert|1965|SF|1", b, error));
    CHECK(error.find("Title is required") != std::string::npos);
    CHECK(!FileRecordStore::parse("1|Dune|Frank Herbert|1965|SF|-3", b, error));
}

TEST(file_store_save_and_load) {
    TempDir dir;
    FileRecordStore store(dir / "records.txt");
    Book a = makeBook("Cien años de soledad", "Gabriel García Márquez", 1967, "Novel", 2);
    a.id = 1;
    Book b = makeBook("A | B", "Some \\ Author", 2020, "", 0);
    b.id = 5;
    store.save({a, b});
    const std::string content = readFile(dir / "records.txt");
    CHECK(content.rfind(FileRecordStore::kHeader, 0) == 0);

    LoadResult loaded = FileRecordStore(dir / "records.txt").load();
    CHECK(loaded.warnings.empty());
    CHECK_EQ(loaded.books.size(), static_cast<std::size_t>(2));
    CHECK(loaded.books[0] == a);
    CHECK(loaded.books[1] == b);
    CHECK(!fs::exists(dir / "records.txt.tmp"));
}

TEST(file_store_missing_file_is_empty) {
    TempDir dir;
    LoadResult loaded = FileRecordStore(dir / "nothing.txt").load();
    CHECK(loaded.books.empty());
    CHECK(loaded.warnings.empty());
}

TEST(file_store_skips_damaged_lines_and_backs_up) {
    TempDir dir;
    writeFile(dir / "records.txt",
              "# header\r\n"
              "1|Dune|Frank Herbert|1965|SF|3\r\n"
              "this line is broken\n"
              "2|No year|Someone|abc||1\n"
              "1|Duplicate ID|X|2000||1\n"
              "\n"
              "3|The Hobbit|J.R.R. Tolkien|1937|Fantasy|2\n");
    FileRecordStore store(dir / "records.txt");
    LoadResult loaded = store.load();
    CHECK_EQ(loaded.books.size(), static_cast<std::size_t>(2));
    CHECK_EQ(loaded.warnings.size(), static_cast<std::size_t>(3));
    CHECK(loaded.warnings[0].find("Line 3") == 0);
    CHECK(loaded.warnings[2].find("duplicate ID 1") != std::string::npos);

    store.save(loaded.books);
    CHECK(fs::exists(dir / "records.txt.bak"));
    CHECK(readFile(dir / "records.txt.bak").find("this line is broken") != std::string::npos);
}

TEST(file_store_folder_instead_of_file) {
    TempDir dir;
    fs::create_directories(dir / "records.txt");
    CHECK_THROWS(FileRecordStore(dir / "records.txt").load(), StorageError);
}

TEST(file_store_unwritable_folder) {
    TempDir dir;
    fs::create_directories(dir / "locked");
    fs::permissions(dir / "locked", fs::perms::owner_read | fs::perms::owner_exec);
    std::ofstream probe(dir / "locked" / "probe");
    const bool canStillWrite = static_cast<bool>(probe);  // e.g. running as root
    probe.close();
    if (canStillWrite) return;
    FileRecordStore store(dir / "locked" / "records.txt");
    Book b = makeBook("Dune", "Frank Herbert", 1965);
    b.id = 1;
    CHECK_THROWS(store.save({b}), StorageError);
}

// ---- record manager ------------------------------------------------------------

TEST(manager_add_assigns_increasing_ids) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    CHECK_EQ(m->size(), static_cast<std::size_t>(4));
    CHECK_EQ(m->all()[0].id, 1);
    CHECK_EQ(m->all()[3].id, 4);
    CHECK_EQ(store->saves, 4);
    m->remove(4);
    CHECK_EQ(m->add(makeBook("Emma", "Jane Austen", 1815)), 4);  // max ID + 1
}

TEST(manager_add_rejects_invalid) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    CHECK_THROWS(m->add(makeBook("", "Nobody", 1990)), ValidationError);
    CHECK_EQ(m->size(), static_cast<std::size_t>(4));
}

TEST(manager_find_by_id) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    CHECK(m->findById(2) != nullptr);
    CHECK_EQ(m->findById(2)->title, std::string("The Hobbit"));
    CHECK(m->findById(99) == nullptr);
}

TEST(manager_search_text) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    CHECK_EQ(m->search("dystopia").size(), static_cast<std::size_t>(2));
    CHECK_EQ(m->search("TOLKIEN").size(), static_cast<std::size_t>(1));
    CHECK(m->search("nothing like this").empty());
}

TEST(manager_update_in_place) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    Book b = *m->findById(2);
    b.copies = 10;
    CHECK(m->update(b));
    CHECK_EQ(m->all()[1].copies, 10);  // same position
    CHECK_EQ(store->saved[1].copies, 10);
    Book ghost = b;
    ghost.id = 99;
    CHECK(!m->update(ghost));
}

TEST(manager_remove) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    CHECK(m->remove(1));
    CHECK(!m->remove(1));
    CHECK(m->findById(1) == nullptr);
    CHECK_EQ(store->saved.size(), static_cast<std::size_t>(3));
}

TEST(manager_failed_save_changes_nothing) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    const auto before = m->all();

    store->failNextSave = true;
    CHECK_THROWS(m->add(makeBook("Emma", "Jane Austen", 1815)), StorageError);
    store->failNextSave = true;
    Book edited = *m->findById(1);
    edited.title = "Changed";
    CHECK_THROWS(m->update(edited), StorageError);
    store->failNextSave = true;
    CHECK_THROWS(m->remove(2), StorageError);

    CHECK(m->all() == before);
    CHECK(store->saved == before);
}

TEST(manager_sorting) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    auto titles = [](const std::vector<Book>& v) {
        std::string s;
        for (const auto& b : v) s += b.title + ";";
        return s;
    };
    CHECK_EQ(titles(m->sorted(SortField::Title)), std::string("1984;brave New World;Dune;The Hobbit;"));
    CHECK_EQ(titles(m->sorted(SortField::Year)), std::string("brave New World;The Hobbit;1984;Dune;"));
    CHECK_EQ(titles(m->sorted(SortField::Year, true)), std::string("Dune;1984;The Hobbit;brave New World;"));
    CHECK_EQ(titles(m->sorted(SortField::Author)), std::string("brave New World;Dune;1984;The Hobbit;"));
    CHECK_EQ(m->all()[0].title, std::string("Dune"));  // stored order unchanged
}

TEST(manager_duplicates) {
    MemoryStore* store = nullptr;
    auto m = managerWithBooks(store);
    CHECK(m->isDuplicate(makeBook("dune", "FRANK HERBERT", 1965)));
    CHECK(!m->isDuplicate(makeBook("Dune", "Frank Herbert", 1984)));
    CHECK(!m->isDuplicate(*m->findById(1)));  // a book is not a duplicate of itself
}

TEST(manager_persists_to_file) {
    TempDir dir;
    {
        RecordManager m(std::make_unique<FileRecordStore>(dir / "records.txt"));
        m.add(makeBook("Dune", "Frank Herbert", 1965));
        m.add(makeBook("Emma", "Jane Austen", 1815));
    }
    RecordManager reopened(std::make_unique<FileRecordStore>(dir / "records.txt"));
    CHECK_EQ(reopened.size(), static_cast<std::size_t>(2));
    CHECK_EQ(reopened.findById(2)->author, std::string("Jane Austen"));
}

// ---- CSV ------------------------------------------------------------------------

TEST(csv_escaping) {
    CHECK_EQ(CsvExporter::escape("plain"), std::string("plain"));
    CHECK_EQ(CsvExporter::escape("a,b"), std::string("\"a,b\""));
    CHECK_EQ(CsvExporter::escape("say \"hi\""), std::string("\"say \"\"hi\"\"\""));
    CHECK_EQ(CsvExporter::escape("two\nlines"), std::string("\"two\nlines\""));
}

TEST(csv_output) {
    Book b = makeBook("Love, Actually", "Some \"Author\"", 2003, "", 2);
    b.id = 3;
    std::ostringstream out;
    CsvExporter::write({b}, out);
    CHECK_EQ(out.str(), std::string("\xEF\xBB\xBF"
                                    "ID,Title,Author,Year,Genre,Copies\r\n"
                                    "3,\"Love, Actually\",\"Some \"\"Author\"\"\",2003,,2\r\n"));
}

TEST(csv_export_errors) {
    TempDir dir;
    CHECK_THROWS(CsvExporter::exportToFile({}, dir / "no" / "such" / "folder" / "x.csv"), StorageError);
    CHECK_THROWS(CsvExporter::exportToFile({}, dir.path), StorageError);
}

// ---- input ---------------------------------------------------------------------

TEST(input_int_retries_until_valid) {
    std::istringstream in("abc\n500\n\n42\n");
    std::ostringstream out;
    Style style;
    Input input(in, out, style);
    CHECK_EQ(input.askInt("Number", 1, 100), 42);
    CHECK(out.str().find("Please enter a whole number") != std::string::npos);
    CHECK(out.str().find("between 1 and 100") != std::string::npos);
}

TEST(input_keeps_current_value_on_enter) {
    std::istringstream in("\n\n");
    std::ostringstream out;
    Style style;
    Input input(in, out, style);
    const std::string current = "Dune";
    const int year = 1965;
    CHECK_EQ(input.askText("Title", BookValidator::checkTitle, &current), std::string("Dune"));
    CHECK_EQ(input.askInt("Year", 1, 3000, &year), 1965);
}

TEST(input_end_of_input_throws) {
    std::istringstream in("");
    std::ostringstream out;
    Style style;
    Input input(in, out, style);
    CHECK_THROWS(input.readLine("> "), InputClosed);
}

TEST(input_confirm) {
    std::istringstream in("maybe\nY\n\n");
    std::ostringstream out;
    Style style;
    Input input(in, out, style);
    CHECK(input.confirm("Sure?"));
    CHECK(!input.confirm("Sure?"));
    CHECK(out.str().find("Please answer y or n") != std::string::npos);
}

// ---- the whole program -----------------------------------------------------------

TEST(app_full_session) {
    TempDir dir;
    RecordManager records(std::make_unique<FileRecordStore>(dir / "records.txt"));
    const std::string csv = (dir / "out.csv").string();
    std::istringstream in(
        "1\nDune\nFrank Herbert\n1965\nScience fiction\n3\n"   // add
        "1\nEmma\nJane Austen\n1815\n\n\n"                      // add with default copies
        "2\n"                                                   // list
        "3\n99\n"                                               // search: not found
        "3\n2\n"                                                // search: found
        "5\n2\n\n\n\nNovel\n5\n"                                // edit genre and copies
        "7\n4\nn\n"                                             // sort by year
        "8\n" + csv + "\n"                                      // export
        "6\n1\ny\n"                                             // delete
        "9\n"                                                   // invalid option
        "0\n");
    std::ostringstream out;
    Style style;
    LibraryApp app(records, in, out, style, false);
    CHECK_EQ(app.run(), 0);

    const std::string s = out.str();
    CHECK(s.find("Added \"Dune\" with ID 1") != std::string::npos);
    CHECK(s.find("Added \"Emma\" with ID 2") != std::string::npos);
    CHECK(s.find("No book with ID 99") != std::string::npos);
    CHECK(s.find("Book 2 updated") != std::string::npos);
    CHECK(s.find("Exported 2 book(s)") != std::string::npos);
    CHECK(s.find("Deleted \"Dune\"") != std::string::npos);
    CHECK(s.find("between 0 and 8") != std::string::npos);
    CHECK(s.find("Goodbye.") != std::string::npos);

    RecordManager reopened(std::make_unique<FileRecordStore>(dir / "records.txt"));
    CHECK_EQ(reopened.size(), static_cast<std::size_t>(1));
    CHECK_EQ(reopened.all()[0].genre, std::string("Novel"));
    CHECK_EQ(reopened.all()[0].copies, 5);
    CHECK(readFile(csv).find("2,Emma,Jane Austen,1815,Novel,5\r\n") != std::string::npos);
}

TEST(app_rejects_bad_input_then_accepts) {
    TempDir dir;
    RecordManager records(std::make_unique<FileRecordStore>(dir / "records.txt"));
    std::istringstream in("1\n\nDune\nFrank Herbert\n3000\nabc\n1965\n\n-5\n2\n0\n");
    std::ostringstream out;
    Style style;
    LibraryApp app(records, in, out, style, false);
    app.run();
    const std::string s = out.str();
    CHECK(s.find("Title is required") != std::string::npos);
    CHECK(s.find("Please enter a number between 1 and") != std::string::npos);
    CHECK(s.find("Please enter a whole number") != std::string::npos);
    CHECK(s.find("between 0 and 9999") != std::string::npos);
    CHECK_EQ(records.size(), static_cast<std::size_t>(1));
}

TEST(app_duplicate_warning) {
    TempDir dir;
    RecordManager records(std::make_unique<FileRecordStore>(dir / "records.txt"));
    records.add(makeBook("Dune", "Frank Herbert", 1965));
    std::istringstream in("1\nDune\nFrank Herbert\n1965\n\n\nn\n0\n");
    std::ostringstream out;
    Style style;
    LibraryApp app(records, in, out, style, false);
    app.run();
    CHECK(out.str().find("already exists") != std::string::npos);
    CHECK_EQ(records.size(), static_cast<std::size_t>(1));
}

TEST(app_handles_end_of_input) {
    TempDir dir;
    RecordManager records(std::make_unique<FileRecordStore>(dir / "records.txt"));
    std::istringstream in("1\nHalf a book\n");
    std::ostringstream out;
    Style style;
    LibraryApp app(records, in, out, style, false);
    CHECK_EQ(app.run(), 0);
    CHECK(out.str().find("Input ended") != std::string::npos);
    CHECK_EQ(records.size(), static_cast<std::size_t>(0));
}

// ---- runner ----------------------------------------------------------------------

int main() {
    int failed = 0;
    for (const auto& t : registry()) {
        try {
            t.fn();
            std::cout << "  ok    " << t.name << '\n';
        } catch (const Failure& f) {
            ++failed;
            std::cout << "  FAIL  " << t.name << "\n        " << f.message << '\n';
        } catch (const std::exception& e) {
            ++failed;
            std::cout << "  FAIL  " << t.name << "\n        unexpected exception: " << e.what() << '\n';
        }
    }
    std::cout << '\n'
              << registry().size() - failed << "/" << registry().size() << " tests passed (" << g_checks
              << " checks)\n";
    return failed == 0 ? 0 : 1;
}
