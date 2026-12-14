CXX      ?= clang++
CXXFLAGS ?= -std=c++17 -Wall -Wextra
SRC       = main.cpp
HEADERS   = lexer.hpp parser.hpp typechecker.hpp llvmgen.hpp
BIN       = cease
LLVM_CPP  = $(shell llvm-config --cppflags)
LLVM_LD   = $(shell llvm-config --ldflags --libs core --system-libs)

.PHONY: all debug asan test clean

all: $(BIN)

$(BIN): $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(LLVM_CPP) -O2 $(SRC) -o $(BIN) $(LLVM_LD)

debug: $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(LLVM_CPP) -g -O0 $(SRC) -o $(BIN) $(LLVM_LD)

asan: $(SRC) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(LLVM_CPP) -g -O0 -fsanitize=address,undefined $(SRC) -o $(BIN) $(LLVM_LD)

test: $(BIN)
	bash ./runtests.sh

test-llvm: $(BIN)
	BIN=./cease-llvm bash ./runtests.sh

clean:
	rm -f $(BIN)
