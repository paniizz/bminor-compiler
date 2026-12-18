CXX ?= c++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
CPPFLAGS += -Iinclude

SRC = \
	src/token.cpp \
	src/diagnostics.cpp \
	src/lexer.cpp \
	src/ast.cpp \
	src/parser.cpp \
	src/highlighter.cpp \
	src/main.cpp

OBJ = $(SRC:src/%.cpp=build/%.o)

.PHONY: all clean test

all: bminor

bminor: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ)

build/%.o: src/%.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) -c $< -o $@

test: bminor
	@bash scripts/run_tests.sh

clean:
	rm -rf build bminor
