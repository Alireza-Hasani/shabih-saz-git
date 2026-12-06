CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -pedantic
ifdef SANITIZE
CXXFLAGS += -g -fsanitize=address,undefined
endif

SOURCES  = Node.cpp File.cpp Directory.cpp Path.cpp PathResolver.cpp FileSystem.cpp Commands.cpp Shell.cpp
TESTS    = tests/TestMain.cpp tests/PathTests.cpp tests/FileSystemTests.cpp \
	       tests/ErrorTests.cpp tests/ShellTests.cpp

all: gitsim

gitsim: $(SOURCES) main.cpp
	$(CXX) $(CXXFLAGS) -I. $^ -o $@

run_tests: $(SOURCES) $(TESTS)
	$(CXX) $(CXXFLAGS) -I. -Itests $^ -o $@

test: run_tests
	./run_tests

clean:
	rm -f gitsim run_tests

.PHONY: all test clean
