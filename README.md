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
is described in [docs/DESIGN.md](docs/DESIGN.md). The same material, with sample
outputs and test results, is in the Word report
[docs/Project_Report.docx](docs/Project_Report.docx); fill in your name, roll
number, instructor and date on its title page before submitting.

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
docs/Project_Report.docx project report in Word format, ready to submit
```

## Getting started: step by step

### Step 1: Get the code

The repository is private, so you need access to it on GitHub. Then either:

* **With git:**

  ```bash
  git clone https://github.com/RFHACKE/CC-Project.git
  cd CC-Project
  ```

* **Without git:** on the repository page, click **Code > Download ZIP**,
  extract the ZIP, and open a terminal (or Command Prompt) in the extracted folder.

You need a C++ compiler that supports C++11: g++ 4.8 or newer, MinGW (it comes
with Dev-C++), or Visual Studio 2015 or newer. Nothing else is required.

### Step 2: Build the program

Pick the one that matches your computer.

**Linux or macOS (g++ or clang):**

```bash
make
```

This creates the program `minicc` in the project folder. If you don't have
`make`, run this instead:

```bash
g++ -std=c++11 -O2 -o minicc src/Lexer.cpp src/Parser.cpp src/main.cpp
```

**Windows, Command Prompt with MinGW g++:**

1. Make sure `g++` works: type `g++ --version`. If it says it is not
   recognized, add the compiler to `PATH`. For Dev-C++'s compiler:
   `set PATH=C:\Program Files (x86)\Dev-Cpp\MinGW64\bin;%PATH%`
2. In the project folder, run `build.bat`.

This creates `minicc.exe` and also runs the unit tests.

**Dev-C++ (no command line needed):**

1. **File > New > Project > Console Application**, choose **C++ Project**, and
   save the project file anywhere.
2. Dev-C++ adds its own `main.cpp`. Remove it from the project
   (right-click > Remove File).
3. **Project > Add to Project**, and select `src/Lexer.cpp`, `src/Parser.cpp`
   and `src/main.cpp` from this repository.
4. **Project > Project Options > Parameters**: in the **C++ compiler** box,
   type `-std=c++11`, then click OK.
5. **Execute > Compile & Run** (F11).

**Visual Studio:**

1. **File > New > Project > Empty Project (C++)**.
2. In Solution Explorer, right-click **Source Files > Add > Existing Item**,
   and add all six files from `src/` (`Token.h`, `Lexer.h`, `Lexer.cpp`,
   `Parser.h`, `Parser.cpp`, `main.cpp`).
3. **Build > Build Solution** (Ctrl+Shift+B).
4. Press **Ctrl+F5** to run it in interactive mode.

### Step 3: Analyze an example program

The `examples/` folder has ready-made inputs. Run one:

| Platform | Command |
|---|---|
| Linux / macOS | `./minicc examples/01_declaration.src` |
| Windows Command Prompt | `minicc.exe examples\01_declaration.src` |
| Dev-C++ | **Execute > Parameters**, type the full path of the `.src` file, then F11 |
| Visual Studio | **Project > Properties > Debugging > Command Arguments**: the full path of the `.src` file, then Ctrl+F5 |

Try each example to see the different kinds of result:

| Example | What it shows |
|---|---|
| `01_declaration.src` | the briefing's statement `int a = 5 + 3;`: **Syntax Valid** |
| `02_valid_program.src` | a full program with functions, loops, `if`/`else` and comments: **Syntax Valid** |
| `03_lexical_errors.src` | six different lexical errors |
| `04_syntax_errors.src` | seven different syntax errors |
| `05_mixed_errors.src` | lexical and syntax errors together |

### Step 4: Analyze your own code

1. Create a text file, for example `test.src`, using a plain text editor
   (Notepad, VS Code, the Dev-C++ editor). The extension doesn't matter.
2. Write statements in the language described in
   [What you can write](#what-you-can-write) below. For example:

   ```c
   // my first test
   int x = 10;
   float y = x * 2.5;
   if (x > 5) {
       x = x - 1;
   }
   ```

3. Run `./minicc test.src` (Windows: `minicc.exe test.src`).
4. Read the report (see [Reading the output](#reading-the-output)). If there are
   errors, each one gives its line and column; fix it and run again.

Add `-t` to also see the syntax tree, or `-q` to hide the token table when
the file is long:

```bash
./minicc -t test.src
./minicc -q test.src
```

### Step 5: Use interactive mode

Run the program without a file name (or just double-click `minicc.exe` on
Windows). Type a statement and press Enter; it is analyzed straight away. A
statement with an open `{` or `(` continues on the next line (`...>`) until the
brackets are closed. Type `exit` to quit.

```
$ ./minicc -q
Mini compiler front-end - interactive mode
Type a statement, e.g.   int a = 5 + 3;
Blocks may span several lines; input continues until brackets are closed.
Type 'exit' to quit.

minicc> int a = 5 + 3;
  ...
  1     Declaration                       Syntax Valid
  ...
  >>> Syntax Valid

minicc> while (a > 0) {
   ...>   a--;
   ...> }
  ...
  1     While loop                        Syntax Valid
  1       Block                           Syntax Valid
  2         Increment/Decrement           Syntax Valid
  ...
  >>> Syntax Valid

minicc> exit
```

You can also pipe source in with `-`:

```bash
echo "int b = 5 +;" | ./minicc -
```

### Step 6: Run the tests

```bash
make test
```

This builds and runs the 131 unit checks for the lexer and parser, then checks
the verdict for every example program. On Windows, `build.bat` runs the unit
tests. Expected result: `131/131 checks passed` and `ok:` for all five examples.

## Command-line reference

```
minicc [options] <file>    analyze a source file
minicc [options] -         analyze source read from standard input
minicc [options]           interactive mode (type statements at the prompt)

Options:
  -t, --tree     also print the syntax tree
  -q, --quiet    do not print the token table
  -h, --help     show help
```

| Exit status | Meaning |
|---|---|
| 0 | the source is valid |
| 1 | lexical or syntax errors were found |
| 2 | usage error, or the file could not be opened |

## What you can write

The analyzer accepts a small C-like language:

| Category | Supported |
|---|---|
| Data types | `int` `float` `double` `char` `bool` `string`, and `void` for function return types |
| Declarations | `int a;` `int a = 5 + 3;` `int a, b = 2, c;` |
| Assignments | `x = expr;` and `+=` `-=` `*=` `/=` `%=`; `x++;` `x--;` `++x;` `--x;` |
| Control flow | `if (...) ... else ...`, `while (...) ...`, `for (init; condition; update) ...`, `break;` `continue;` `return expr;` |
| Blocks | `{ ... }`, nested to any depth |
| Functions | `int add(int a, int b) { return a + b; }` and calls like `add(1, 2)` |
| Expressions | `+ - * / %`, `== != < > <= >=`, `&& || !`, unary `-` and `+`, parentheses |
| Literals | `42`, `3.14`, `2.5e-3`, `"text"`, `'c'`, `true`, `false` |
| Comments | `// to end of line` and `/* across lines */` |

Not supported: arrays, pointers, `do`/`while`, `switch`, and preprocessor
lines such as `#include` (these are reported as errors). The analyzer checks
structure only, so it does not check that variables are declared or that
types match.

## Reading the output

Each run prints four parts:

1. **PHASE 1: LEXICAL ANALYSIS.** The token table (number, lexeme, token type,
   line, column), the token count by type, the number of comments removed, and
   any lexical errors.
2. **PHASE 2: SYNTAX ANALYSIS.** One row per statement with its line and
   result (`Syntax Valid`, `Syntax Error` or `Lexical Error`); nested
   statements are indented. Then any syntax errors.
3. **SYNTAX TREE** (only with `-t`).
4. **FINAL RESULT.** The totals and the verdict: `>>> Syntax Valid`,
   `>>> Syntax Error: ...` or `>>> Lexical Error: ...`.

Every error shows its line and column, what was expected and what was found,
and the source line with a `^` under the problem:

```
  Syntax errors: 1
    [S1] Line 1, Col 12: expected an expression, but found ';'
           1 | int b = 5 +;
             |            ^
  >>> Syntax Error: the source does not follow the grammar (0 lexical, 1 syntax error)
```

Full example output for the briefing's statement, with the syntax tree:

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

## Troubleshooting

| Problem | Fix |
|---|---|
| Errors such as `'TokenType' is not a class or namespace` or `scoped enums only available with -std=c++11` | the compiler is in C++98 mode: add `-std=c++11` (Dev-C++: **Project > Project Options > Parameters > C++ compiler**) |
| `'g++' is not recognized` (Windows) | add the MinGW `bin` folder to `PATH` (Step 2), or build inside Dev-C++ |
| `minicc: cannot open file '...'` | the path is wrong or relative to a different folder; use the full path to the file |
| The window closes immediately | run it from a terminal, or start it without a file to use interactive mode |
| `#include <iostream>` gives an error | preprocessor lines are not part of the language; remove them |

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
