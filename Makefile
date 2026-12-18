# Mini compiler front-end - build with:  make        run tests with:  make test
CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -pedantic -O2

SRC   = src/Lexer.cpp src/Parser.cpp
HDR   = src/Token.h src/Lexer.h src/Parser.h

all: minicc

minicc: $(SRC) src/main.cpp $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC) src/main.cpp

tests/run_tests: tests/test_main.cpp $(SRC) $(HDR)
	$(CXX) $(CXXFLAGS) -o $@ tests/test_main.cpp $(SRC)

test: minicc tests/run_tests
	./tests/run_tests
	./tests/run_examples.sh

clean:
	rm -f minicc minicc.exe tests/run_tests tests/run_tests.exe

.PHONY: all test clean
