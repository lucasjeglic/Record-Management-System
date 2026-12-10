# Build with:   make          -> build/rms
# Run tests:    make test
# Try it:       make demo     (uses a copy of data/sample_records.txt)

CXX      ?= c++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude

LIB_SRC  := $(filter-out src/main.cpp,$(wildcard src/*.cpp))
LIB_OBJ  := $(LIB_SRC:src/%.cpp=build/obj/%.o)

.PHONY: all test demo clean

all: build/rms

build/obj/%.o: src/%.cpp $(wildcard include/*.h) | build/obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/rms: $(LIB_OBJ) build/obj/main.o
	$(CXX) $(CXXFLAGS) $^ -o $@

build/tests: $(LIB_OBJ) tests/test_main.cpp $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(LIB_OBJ) tests/test_main.cpp -o $@

build/obj:
	mkdir -p build/obj

test: build/tests
	./build/tests

demo: build/rms
	cp data/sample_records.txt build/demo_records.txt
	./build/rms --file build/demo_records.txt

clean:
	rm -rf build
