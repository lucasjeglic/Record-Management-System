#include "CsvExporter.h"

#include <fstream>
#include <system_error>

#include "RecordStore.h"

std::string CsvExporter::escape(const std::string& value) {
    if (value.find_first_of(",\"\r\n") == std::string::npos) return value;
    std::string out = "\"";
    for (char c : value) {
        if (c == '"') out += '"';  // a quote inside a value is written twice
        out += c;
    }
    return out + "\"";
}

void CsvExporter::write(const std::vector<Book>& books, std::ostream& out) {
    out << "\xEF\xBB\xBF";  // UTF-8 BOM
    out << "ID,Title,Author,Year,Genre,Copies\r\n";
    for (const Book& b : books) {
        out << b.id << ',' << escape(b.title) << ',' << escape(b.author) << ',' << b.year << ','
            << escape(b.genre) << ',' << b.copies << "\r\n";
    }
}

void CsvExporter::exportToFile(const std::vector<Book>& books, const std::filesystem::path& path) {
    std::error_code ec;
    if (std::filesystem::is_directory(path, ec)) throw StorageError(path.string() + " is a folder");
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) throw StorageError("Cannot write " + path.string() + " (folder missing or permission denied?)");
    write(books, out);
    out.flush();
    if (!out) throw StorageError("Error while writing " + path.string() + " (disk full?)");
}
