cmake_minimum_required(VERSION 3.16)
project(RecordManagementSystem LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(rms_core
    src/Book.cpp
    src/Console.cpp
    src/CsvExporter.cpp
    src/FileRecordStore.cpp
    src/LibraryApp.cpp
    src/RecordManager.cpp
    src/TextUtil.cpp
)
target_include_directories(rms_core PUBLIC include)

if(MSVC)
    target_compile_options(rms_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(rms_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(rms src/main.cpp)
target_link_libraries(rms PRIVATE rms_core)

add_executable(rms_tests tests/test_main.cpp)
target_link_libraries(rms_tests PRIVATE rms_core)

enable_testing()
add_test(NAME rms_tests COMMAND rms_tests)
