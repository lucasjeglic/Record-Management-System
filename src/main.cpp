// Record Management System - entry point.
//
//   rms [--file PATH] [--color | --no-color]

#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>

#ifdef _WIN32
#include <io.h>
#define IS_TERMINAL(stream) _isatty(_fileno(stream))
#else
#include <unistd.h>
#define IS_TERMINAL(stream) isatty(fileno(stream))
#endif

#include "LibraryApp.h"
#include "RecordManager.h"
#include "RecordStore.h"

namespace {

void printUsage() {
    std::cout << "Usage: rms [--file PATH] [--color | --no-color]\n\n"
                 "  --file PATH   data file to use (default: records.txt in the current folder)\n"
                 "  --color       always use colours\n"
                 "  --no-color    never use colours\n"
                 "  --help        show this help\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    std::string file = "records.txt";
    const bool stdoutIsTerminal = IS_TERMINAL(stdout) != 0;
#ifdef _WIN32
    bool color = false;  // older Windows consoles show the codes as text
#else
    bool color = stdoutIsTerminal && std::getenv("NO_COLOR") == nullptr;
#endif

    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (std::strcmp(arg, "--file") == 0 && i + 1 < argc) {
            file = argv[++i];
        } else if (std::strcmp(arg, "--color") == 0) {
            color = true;
        } else if (std::strcmp(arg, "--no-color") == 0) {
            color = false;
        } else if (std::strcmp(arg, "--help") == 0 || std::strcmp(arg, "-h") == 0) {
            printUsage();
            return 0;
        } else {
            std::cerr << "Unknown option: " << arg << "\n\n";
            printUsage();
            return 2;
        }
    }

    try {
        RecordManager records(std::make_unique<FileRecordStore>(file));
        const Style style(color);
        // When input comes from a file or pipe, print the answers so the output reads like a session.
        const bool echo = IS_TERMINAL(stdin) == 0;
        LibraryApp app(records, std::cin, std::cout, style, echo);
        return app.run();
    } catch (const StorageError& e) {
        std::cerr << "Cannot open the data file: " << e.what() << '\n';
        return 1;
    }
}
