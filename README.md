# Mini Compiler Front-End: Lexical and Syntax Analyzer (CLO-3)

A small compiler front-end written in C++11. It reads source code in a C-like
language, runs it through two phases, and reports the results:

1. **Lexical analysis (scanner):** reads the source one character at a time
   and groups the characters into tokens: keywords, identifiers, numbers,
   operators, delimiters and literals. It skips whitespace and comments,
   prints a token table, and reports lexical errors.
2. **Syntax analysis (parser):** a recursive-descent parser that checks the
   tokens against a context-free grammar. It prints `Syntax Valid` or each
   syntax error with its line and column, plus a result for every statement.

The design (token regular expressions, DFAs, the CFG, error recovery, test plan)
is described in [docs/DESIGN.md](docs/DESIGN.md).

## Project layout

```
src/Token.h        token categories and the Token record
src/Lexer.h/.cpp   lexical analyzer (DFA-based scanner)
src/Parser.h/.cpp  syntax analyzer (recursive descent, LL(1)) with error recovery
src/main.cpp       command-line driver: token table, statement table, final result
tests/test_main.cpp      131 unit checks for the lexer and parser
tests/run_examples.sh    checks the verdict for every example program
examples/*.src           sample inputs: valid code, lexical errors, syntax errors
docs/DESIGN.md           design and test document
```

## Building

**g++ (Linux, macOS, MinGW):**

```bash
make            # builds ./minicc
make test       # builds and runs the unit tests and the example checks
```

Without `make`: `g++ -std=c++11 -O2 -o minicc src/Lexer.cpp src/Parser.cpp src/main.cpp`

**Windows with MinGW / Dev-C++'s compiler:** run `build.bat` (g++ must be on `PATH`).

**Dev-C++:** File > New > Project > Console Application (C++). Remove the
generated `main.cpp`, then Project > Add to Project and add `src/Lexer.cpp`,
`src/Parser.cpp` and `src/main.cpp`. In Project > Project Options > Parameters,
add `-std=c++11` to the C++ compiler box. Press F11 to compile and run.

**Visual Studio:** create an Empty Project (C++), add the files in `src/` as
existing items, and build. To run with a file, set Project > Properties >
Debugging > Command Arguments, e.g. `..\examples\02_valid_program.src`.

## Running

```
minicc <file>        analyze a source file
minicc -             analyze source from standard input
minicc               interactive mode: type statements at the prompt, 'exit' to quit
Options:  -t / --tree   also print the syntax tree
          -q / --quiet  hide the token table
```

The exit status is 0 when the source is valid, 1 when there are lexical or
syntax errors, and 2 for a usage or file error.

Example run with the briefing's statement:

```
$ ./minicc -t examples/01_declaration.src
PHASE 1: LEXICAL ANALYSIS
  No.  Lexeme        Token Type   Line  Col
  1    int           KEYWORD      1     1
  2    a             IDENTIFIER   1     5
  3    =             OPERATOR     1     7
  4    5             INTEGER      1     9
  5    +             OPERATOR     1     11
  6    3             INTEGER      1     13
  7    ;             DELIMITER    1     14
  Lexical errors: none

PHASE 2: SYNTAX ANALYSIS
  Line  Statement                         Result
  1     Declaration                       Syntax Valid
  Syntax errors: none

SYNTAX TREE
  Program
  `-- Declaration
      |-- DataType int
      `-- Identifier a
          `-- Assign =
              `-- BinaryOp +
                  |-- Integer 5
                  `-- Integer 3

FINAL RESULT
  >>> Syntax Valid
```

An input with an error (`int b = 5 +;`) gives:

```
  Syntax errors: 1
    [S1] Line 1, Col 12: expected an expression, but found ';'
           1 | int b = 5 +;
             |            ^
  >>> Syntax Error: the source does not follow the grammar (0 lexical, 1 syntax error)
```

## Features against the briefing

| Suggested feature | Where |
|---|---|
| Identify keywords, identifiers, numbers and operators | `Lexer.cpp`: identifier DFA plus keyword table, number DFA, longest-match operators |
| Remove or ignore whitespace and comments | `Lexer::skipWhitespaceAndComments` handles `//` and `/* */`, and counts the comments it removes |
| Generate a token table | Phase 1 output: lexeme, token type, line, column, and counts by type |
| Check syntax using predefined grammar rules | `Parser.cpp`: one function per grammar rule (grammar in `docs/DESIGN.md`) |
| Detect and report lexical errors | invalid characters, malformed numbers, identifiers starting with a digit, single `&` or `\|`, unterminated strings, chars and comments |
| Detect and report syntax errors | line and column, expected vs. found, the source line with a caret, and recovery so several errors are reported in one run |
| Display the final analysis results | per-statement results table, optional syntax tree, final summary and verdict |
