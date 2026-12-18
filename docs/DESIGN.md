# Design: Lexical and Syntax Analyzers (CLO-3)

## 1. Overview

The front-end runs in two phases:

```
 source text ──► LEXER ──► token list ──► PARSER ──► syntax tree + statement results
                   │                         │
                   └─► lexical errors        └─► syntax errors
                                   ▼
                       report: token table, errors, final verdict
```

The lexer turns the character stream into tokens. Each token stores its type,
lexeme, line and column. The parser checks the tokens against a context-free
grammar by recursive descent and builds a syntax tree. Both phases record
errors and keep going, so one run reports every problem it can find.

## 2. Lexical specification

### 2.1 Token classes (regular expressions)

| Token type | Regular expression / members | Examples |
|---|---|---|
| KEYWORD | `int float double char bool string void if else while for return break continue true false` | `int`, `while` |
| IDENTIFIER | `[A-Za-z_][A-Za-z0-9_]*` that is not a keyword | `total`, `_tmp1` |
| INTEGER | `[0-9]+` | `0`, `42` |
| FLOAT | `[0-9]+ ( \.[0-9]+ )? ( [eE][+-]?[0-9]+ )?`, with a fraction or an exponent | `3.14`, `2.5e-3`, `1E10` |
| STRING | `" ( [^"\\\n] \| \\. )* "` | `"hello"` |
| CHAR | `' ( [^'\\\n] \| \\. ) '` | `'a'`, `'\n'` |
| OPERATOR | `== != <= >= && \|\| ++ -- += -= *= /= %= + - * / % = < > !` | `<=`, `+` |
| DELIMITER | `; , ( ) { }` | `;` |
| (skipped) whitespace | `[ \t\r\n\f\v]+` | |
| (skipped) comment | `//[^\n]*` and `/\* ... \*/` | |

Rules for ambiguous input:

* **Longest match.** The scanner always takes the longest possible token:
  `<=` is one operator, not `<` followed by `=`, and `x+++y` scans as `x ++ + y`.
* **Keywords before identifiers.** A word is scanned by the identifier DFA and
  then looked up in the keyword table. So `int` is a KEYWORD, while `integer`
  and `Int` are IDENTIFIERs.

### 2.2 DFA for identifiers and keywords

```
            letter | _              letter | digit | _
   ( q0 ) ─────────────────► (( q1 )) ◄───────────────┐
                                  └───────────────────┘
```

`q1` is the accepting state. The DFA stops at the first character that has no
transition. The accepted lexeme is then looked up in the keyword table.

### 2.3 DFA for numbers

Transition table. States in **bold** are accepting.

| State | digit | `.` | `e`/`E` | `+`/`-` | other |
|---|---|---|---|---|---|
| START | **INT** | – | – | – | – |
| **INT** | **INT** | DOT | EXP | stop | stop |
| DOT | **FRAC** | stop | stop | stop | stop |
| **FRAC** | **FRAC** | stop | EXP | stop | stop |
| EXP | **EXP_NUM** | stop | stop | EXP_SIGN | stop |
| EXP_SIGN | **EXP_NUM** | stop | stop | stop | stop |
| **EXP_NUM** | **EXP_NUM** | stop | stop | stop | stop |

When the machine stops, the token is valid only if two things hold: it stopped
in an accepting state, and the next character cannot continue a word (it is not
a letter, digit, `_` or `.`). Otherwise the scanner reads the rest of the word
and reports it as a single error. Some cases:

| Input | Final state | Result |
|---|---|---|
| `42` | INT | INTEGER |
| `3.14` | FRAC | FLOAT |
| `6.02e+23` | EXP_NUM | FLOAT |
| `3.` | DOT (not accepting) | error: malformed number |
| `1.2.3` | FRAC, followed by `.` | error: malformed number |
| `4e+` | EXP_SIGN (not accepting) | error: malformed number |
| `12abc` | INT, followed by a letter | error: identifiers cannot start with a digit |

### 2.4 Lexical errors detected

| Error | Example | Message |
|---|---|---|
| Invalid character | `a @ b`, `#` | `invalid character '@'` |
| Single `&` or `\|` | `a & b` | `invalid operator '&' (did you mean '&&'?)` |
| Identifier starting with a digit | `int 2value;` | `invalid identifier '2value': identifiers cannot start with a digit` |
| Malformed number | `3.14.15`, `3.`, `4e+` | `malformed number '3.14.15'` |
| Unterminated string | `"hello` | `unterminated string literal (missing closing '"')` |
| Bad character literal | `''`, `'ab'`, `'a` | empty, more than one character, or unterminated |
| Unterminated comment | `/* ...` | `unterminated comment: '/*' has no matching '*/'` |

Each bad lexeme becomes an `ERROR` token in the token table, and scanning
carries on after it. The parser knows these tokens were already reported. When
it meets one, it does not report a second, syntax, error for it. When it meets
one inside an expression, it accepts the token as an operand and checks the
rest of the statement.

## 3. Syntax specification

### 3.1 Context-free grammar (EBNF)

Terminals are in quotes. `{ X }` means zero or more X, and `[ X ]` means an
optional X.

```
Program      → { Statement } EOF
Statement    → Declaration | FunctionDef | SimpleStmt ';' | IfStmt | WhileStmt
             | ForStmt | ReturnStmt | 'break' ';' | 'continue' ';' | Block | ';'
Declaration  → DataType Declarator { ',' Declarator } ';'
Declarator   → Identifier [ '=' Expression ]
FunctionDef  → ( DataType | 'void' ) Identifier '(' [ ParamList ] ')' Block
ParamList    → DataType Identifier { ',' DataType Identifier }
SimpleStmt   → Identifier AssignOp Expression
             | Identifier ( '++' | '--' ) | ( '++' | '--' ) Identifier
             | Identifier '(' [ ArgList ] ')'
AssignOp     → '=' | '+=' | '-=' | '*=' | '/=' | '%='
IfStmt       → 'if' '(' Expression ')' Statement [ 'else' Statement ]
WhileStmt    → 'while' '(' Expression ')' Statement
ForStmt      → 'for' '(' [ ForInit ] ';' [ Expression ] ';' [ SimpleStmt ] ')' Statement
ForInit      → DataType Declarator { ',' Declarator } | SimpleStmt
ReturnStmt   → 'return' [ Expression ] ';'
Block        → '{' { Statement } '}'
DataType     → 'int' | 'float' | 'double' | 'char' | 'bool' | 'string'

Expression   → LogicOr
LogicOr      → LogicAnd   { '||' LogicAnd }
LogicAnd     → Equality   { '&&' Equality }
Equality     → Relational { ( '==' | '!=' ) Relational }
Relational   → Additive   { ( '<' | '>' | '<=' | '>=' ) Additive }
Additive     → Term       { ( '+' | '-' ) Term }
Term         → Unary      { ( '*' | '/' | '%' ) Unary }
Unary        → ( '!' | '-' | '+' ) Unary | Primary
Primary      → Integer | Float | String | Char | 'true' | 'false'
             | Identifier [ '(' [ ArgList ] ')' ] | '(' Expression ')'
ArgList      → Expression { ',' Expression }
```

The briefing's rules are a special case of this grammar. The statement
`int a = 5 + 3;` is derived as follows:

```
Statement ⇒ Declaration
          ⇒ DataType Declarator ';'
          ⇒ int Identifier '=' Expression ';'
          ⇒ int a = Additive ;
          ⇒ int a = Term '+' Term ;
          ⇒ int a = 5 + 3 ;
```

Operator precedence and left associativity come from the layering of the
expression rules. Each level calls the next-tighter level, and the `{ ... }`
loops build the tree from the left. So `a - b - c` parses as `(a - b) - c`.

### 3.2 Parsing method

The parser is a **recursive-descent, predictive (LL(1))** parser. There is one
C++ function for each nonterminal. The grammar has no left recursion, because
the repetition is written as loops. A single token of lookahead picks the
alternative for each rule:

| Nonterminal | FIRST set → alternative chosen |
|---|---|
| Statement | DataType / `void` → declaration or function · `if` → IfStmt · `while` → WhileStmt · `for` → ForStmt · `return` → ReturnStmt · Identifier, `++`, `--` → SimpleStmt · `{` → Block · `;` → empty statement |
| SimpleStmt (after the Identifier) | `(` → call · `++`/`--` → postfix · AssignOp → assignment |
| Primary | literal · `true`/`false` · Identifier · `(` |

One place needs a second token of lookahead: telling a declaration
(`int x = 1;`) from a function definition (`int f() {...}`). Both begin with
`DataType Identifier`, so the parser looks at the token after the identifier:
`(` means a function. Left-factoring the rule (`DataType Identifier Rest`)
gives the same result.

### 3.3 Syntax error reporting and recovery

* Each message gives the line and column and says what was expected and what
  was found, for example `expected ')', but found ';'`. The report then prints
  the source line with a caret (`^`) under the column.
* A missing token at the end of a line, typically a forgotten `;`, is reported
  right after the last token of that line (`expected ';' after '10'`). Without
  this, it would be reported at the start of the next line.
* **Panic-mode recovery.** After an error, the parser abandons the current
  statement and skips tokens until one of these: just past the next `;`, the
  start of the next statement (a type keyword, `if`, `while`, `for`, `return`,
  `break`, `continue`, `{`), or a `}` that closes the enclosing block. For an
  error inside a `for (...)` header it skips to the header's closing `)`. As a
  result, one mistake does not hide the statements after it.
* **Phrase-level recovery.** If a closing `)` is missing and the next token is
  `{` (as in `if (a > b {`), the parser reports the error, assumes the `)` was
  there, and parses the body normally. This keeps a following `else` matched to
  its `if`.
* **Statement results.** Every statement, nested ones included, gets a row in
  the results table: `Syntax Valid`, `Syntax Error` or `Lexical Error`. An
  error inside a nested statement also marks every statement that encloses it.

## 4. Implementation

| File | Responsibility |
|---|---|
| `Token.h` | `TokenType` enum, the `Token` record (type, lexeme, line, column) |
| `Lexer.cpp` | character reader with line and column tracking; whitespace and comment skipping; identifier and number DFAs; string and char literals; longest-match operators; lexical errors |
| `Parser.cpp` | one function per grammar rule; `expect`/`fail` error reporting; `synchronize` (panic mode); `expectClosing` (phrase level); syntax tree construction |
| `main.cpp` | command line, file and stdin input, interactive mode, report printing (token table, statement table, carets, tree, verdict) |

The code is standard C++11 with no external libraries. It builds with g++,
MinGW (Dev-C++) and Visual Studio.

## 5. Testing

### 5.1 Automated tests

`make test` runs two suites:

* `tests/test_main.cpp`: **131 checks**, all passing.
  * Lexer: every token class, keyword versus identifier, longest match, comment
    removal, line and column tracking, and every lexical error type.
  * Parser: 29 valid programs covering every grammar rule; 25 invalid inputs,
    each checked for the exact error count and message; and recovery cases (an
    error on one line does not hide the valid statements after it, and lexical
    errors do not produce duplicate syntax errors).
* `tests/run_examples.sh`: runs the five example programs and checks each
  exit status and final verdict.

The analyzer was also built with AddressSanitizer and UndefinedBehaviorSanitizer
and fed 3,000 random and mutated inputs. There were no crashes, hangs or memory
errors.

### 5.2 Example programs

| File | Content | Result |
|---|---|---|
| `01_declaration.src` | the briefing's statement `int a = 5 + 3;` | Syntax Valid |
| `02_valid_program.src` | declarations of every type, functions, for, while, if/else, calls, comments | Syntax Valid (118 tokens, 21 statements) |
| `03_lexical_errors.src` | `2value`, `3.14.15`, `@`, single `&`, unterminated string, `'xy'` | 6 lexical errors, 0 syntax errors |
| `04_syntax_errors.src` | missing operand, missing `;`, missing `)`, `= =`, keyword used as a name, statement starting with a number | 7 syntax errors, each reported once |
| `05_mixed_errors.src` | `12abc`, missing `;`, unclosed function body | 1 lexical and 2 syntax errors |

Output excerpt for `04_syntax_errors.src`:

```
  Syntax errors: 7
    [S1] Line 1, Col 13: expected an expression, but found ';'
    [S2] Line 2, Col 11: expected ';' after '10'
    [S3] Line 3, Col 21: expected ')', but found ';'
    [S4] Line 4, Col 5: expected an expression, but found '='
    [S5] Line 5, Col 11: expected ')', but found '{'
    [S6] Line 9, Col 5: 'while' is a reserved keyword and cannot be used as a variable name
    [S7] Line 10, Col 1: a statement cannot begin with INTEGER '5'
```

## 6. Limits

The front-end checks lexical and syntactic structure only. As in any compiler,
the following belong to the later semantic-analysis phase and are not checked:
whether a variable was declared before use, whether types match, whether a
function was called with the right number of arguments, and whether `break` or
`return` appears in a valid place. Arrays, pointers, `do`/`while`, `switch`
and the preprocessor (`#include`) are not part of the language.
