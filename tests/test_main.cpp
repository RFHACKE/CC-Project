// test_main.cpp - unit tests for the lexer and parser (no external framework).
// Build and run:  make test     (or see README.md for Visual Studio / Dev-C++)
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/Lexer.h"
#include "../src/Parser.h"

namespace {

int g_run = 0, g_failed = 0;

void checkThat(bool ok, const std::string& what) {
    ++g_run;
    if (!ok) {
        ++g_failed;
        std::cout << "  FAIL: " << what << "\n";
    }
}

std::vector<Token> lex(const std::string& src) {
    Lexer lexer(src);
    std::vector<Token> t = lexer.tokenize();
    t.pop_back();                      // drop EOF
    return t;
}

std::size_t lexErrors(const std::string& src) {
    Lexer lexer(src);
    lexer.tokenize();
    return lexer.errors().size();
}

std::string firstLexError(const std::string& src) {
    Lexer lexer(src);
    lexer.tokenize();
    return lexer.errors().empty() ? "" : lexer.errors()[0].message;
}

// Expects src to scan to exactly one token of the given type and lexeme.
void expectSingle(const std::string& src, TokenType type, const std::string& lexeme) {
    std::vector<Token> t = lex(src);
    checkThat(t.size() == 1 && t[0].type == type && t[0].lexeme == lexeme,
              "'" + src + "' should be one " + tokenTypeName(type) + " token '" + lexeme + "'");
}

struct ParseResult {
    std::size_t lexical;
    std::vector<SyntaxError> syntax;
    std::vector<StatementInfo> statements;
};

ParseResult analyze(const std::string& src) {
    Lexer lexer(src);
    std::vector<Token> tokens = lexer.tokenize();
    Parser parser(tokens);
    parser.parse();
    ParseResult r;
    r.lexical = lexer.errors().size();
    r.syntax = parser.errors();
    r.statements = parser.statements();
    return r;
}

void expectValid(const std::string& src) {
    ParseResult r = analyze(src);
    std::string detail = r.syntax.empty() ? "" : " (got: " + r.syntax[0].message + ")";
    checkThat(r.lexical == 0 && r.syntax.empty(), "should be Syntax Valid: " + src + detail);
}

// Expects exactly `count` syntax errors; the first message must contain `text`.
void expectSyntaxErrors(const std::string& src, std::size_t count, const std::string& text) {
    ParseResult r = analyze(src);
    bool ok = r.syntax.size() == count &&
              (text.empty() || r.syntax[0].message.find(text) != std::string::npos);
    std::string got = r.syntax.empty() ? "no errors" : r.syntax[0].message;
    std::ostringstream msg;
    msg << "'" << src << "' should give " << count << " syntax error(s) containing \"" << text
        << "\" (got " << r.syntax.size() << ": " << got << ")";
    checkThat(ok, msg.str());
}

// ------------------------------------------------------------------ lexer

void testLexerTokens() {
    std::cout << "Lexer: token classes\n";
    expectSingle("int", TokenType::Keyword, "int");
    expectSingle("while", TokenType::Keyword, "while");
    expectSingle("true", TokenType::Keyword, "true");
    expectSingle("integer", TokenType::Identifier, "integer");   // keyword prefix
    expectSingle("_tmp1", TokenType::Identifier, "_tmp1");
    expectSingle("Int", TokenType::Identifier, "Int");           // case sensitive
    expectSingle("42", TokenType::Integer, "42");
    expectSingle("0", TokenType::Integer, "0");
    expectSingle("3.14", TokenType::Float, "3.14");
    expectSingle("2.5e-3", TokenType::Float, "2.5e-3");
    expectSingle("1E10", TokenType::Float, "1E10");
    expectSingle("\"hi there\"", TokenType::String, "\"hi there\"");
    expectSingle("\"a\\\"b\"", TokenType::String, "\"a\\\"b\"");
    expectSingle("'x'", TokenType::Char, "'x'");
    expectSingle("'\\n'", TokenType::Char, "'\\n'");

    const char* ops[] = { "+", "-", "*", "/", "%", "=", "==", "!=", "<", ">", "<=", ">=",
                          "&&", "||", "!", "++", "--", "+=", "-=", "*=", "/=", "%=" };
    for (const char* op : ops) expectSingle(op, TokenType::Operator, op);
    const char* delims[] = { ";", ",", "(", ")", "{", "}" };
    for (const char* d : delims) expectSingle(d, TokenType::Delimiter, d);
}

void testLexerSequences() {
    std::cout << "Lexer: sequences, whitespace, comments, positions\n";
    std::vector<Token> t = lex("int a = 5 + 3;");
    const char* want[] = { "int", "a", "=", "5", "+", "3", ";" };
    bool same = t.size() == 7;
    for (std::size_t i = 0; same && i < 7; ++i) same = t[i].lexeme == want[i];
    checkThat(same, "'int a = 5 + 3;' should give 7 tokens");

    t = lex("a<=b");          // longest match: '<=' not '<' '='
    checkThat(t.size() == 3 && t[1].lexeme == "<=", "'a<=b' should give a, <=, b");
    t = lex("x+++y");         // '++' then '+'
    checkThat(t.size() == 4 && t[1].lexeme == "++" && t[2].lexeme == "+", "'x+++y' should give x ++ + y");
    t = lex("a/b");
    checkThat(t.size() == 3 && t[1].lexeme == "/", "a single '/' is division, not a comment");

    t = lex("int x; // comment ; int y;\n/* block\n comment */ x = 1;");
    checkThat(t.size() == 7, "comments should be removed (expected 7 tokens)");
    Lexer counter("// one\n/* two */ x /* three */");
    counter.tokenize();
    checkThat(counter.commentCount() == 3, "three comments should be counted");

    t = lex("  \t\n\n   \r\n");
    checkThat(t.empty(), "whitespace only should give no tokens");

    t = lex("int a;\n  float b;");
    checkThat(t.size() == 6 && t[3].lexeme == "float" && t[3].line == 2 && t[3].column == 3,
              "'float' should be at line 2, column 3");
}

void testLexerErrors() {
    std::cout << "Lexer: error detection\n";
    checkThat(lexErrors("int x = 5;") == 0, "valid code has no lexical errors");
    checkThat(firstLexError("12abc").find("cannot start with a digit") != std::string::npos,
              "'12abc' is an invalid identifier");
    checkThat(firstLexError("3.").find("malformed number") != std::string::npos, "'3.' is malformed");
    checkThat(firstLexError("1.2.3").find("malformed number") != std::string::npos, "'1.2.3' is malformed");
    checkThat(firstLexError("4e+").find("malformed number") != std::string::npos, "'4e+' is malformed");
    checkThat(lex("1.2.3").size() == 1, "a malformed number is a single ERROR token");
    checkThat(firstLexError("a @ b").find("invalid character '@'") != std::string::npos, "'@' is invalid");
    checkThat(firstLexError("#").find("invalid character") != std::string::npos, "'#' is invalid");
    checkThat(firstLexError("a & b").find("did you mean '&&'") != std::string::npos, "single '&'");
    checkThat(firstLexError("a | b").find("did you mean '||'") != std::string::npos, "single '|'");
    checkThat(firstLexError("\"abc").find("unterminated string") != std::string::npos, "unterminated string");
    checkThat(firstLexError("\"abc\ndef\"").find("unterminated string") != std::string::npos,
              "a string cannot span lines");
    checkThat(firstLexError("''").find("empty character") != std::string::npos, "empty char literal");
    checkThat(firstLexError("'ab'").find("more than one character") != std::string::npos, "multi-char literal");
    checkThat(firstLexError("/* never closed").find("unterminated comment") != std::string::npos,
              "unterminated block comment");
    checkThat(lexErrors("int 9x = 1; float y = 2..5; z = a $ b;") == 3, "three separate lexical errors");

    Lexer l("x = 1;\n  y = @;");
    l.tokenize();
    checkThat(l.errors().size() == 1 && l.errors()[0].line == 2 && l.errors()[0].column == 7,
              "lexical error position should be line 2, column 7");
}

// ----------------------------------------------------------------- parser

void testParserValid() {
    std::cout << "Parser: valid programs\n";
    expectValid("int a = 5 + 3;");                       // briefing example
    expectValid("float f = 2.5 + 1.5;");
    expectValid("int a;");
    expectValid("int a, b = 2, c;");
    expectValid("double d = (1 + 2) * 3 / 4 - 5 % 6;");
    expectValid("bool b = !(x > 1) && y <= 2 || z != 3;");
    expectValid("int n = -x + +y - -1;");
    expectValid("char c = 'a'; string s = \"text\";");
    expectValid("bool t = true == false;");
    expectValid("x = 5;");
    expectValid("x += 1; x -= 1; x *= 2; x /= 2; x %= 3;");
    expectValid("i++; i--; ++i; --i;");
    expectValid("print(x, y + 1); reset();");
    expectValid("int y = max(a, b) * 2;");
    expectValid("if (a > b) a = b;");
    expectValid("if (a > b) { a = b; } else { b = a; }");
    expectValid("if (a) x = 1; else if (b) x = 2; else x = 3;");
    expectValid("while (i < 10) { i++; }");
    expectValid("for (int i = 0; i < 10; i++) { sum += i; }");
    expectValid("for (i = 0; i < 10; ++i) x = x + i;");
    expectValid("for (;;) { break; }");
    expectValid("while (true) { if (x) continue; break; }");
    expectValid("{ int a = 1; { int b = 2; } }");
    expectValid(";");
    expectValid("int main() { return 0; }");
    expectValid("void f() { return; }");
    expectValid("float area(float w, float h) { return w * h; }");
    expectValid("// only a comment\n/* and another */");
    expectValid("");
}

void testParserErrors() {
    std::cout << "Parser: syntax errors\n";
    expectSyntaxErrors("int a = 5 + ;", 1, "expected an expression");
    expectSyntaxErrors("int a = 5 + 3", 1, "expected ';'");
    expectSyntaxErrors("int = 5;", 1, "expected a variable name");
    expectSyntaxErrors("int a 5;", 1, "expected '=', ',' or ';'");
    expectSyntaxErrors("int int = 1;", 1, "reserved keyword");
    expectSyntaxErrors("a = (1 + 2;", 1, "expected ')'");
    expectSyntaxErrors("a = 1 + 2);", 1, "expected ';'");
    expectSyntaxErrors("a = = 1;", 1, "expected an expression");
    expectSyntaxErrors("a;", 1, "expected an assignment operator");
    expectSyntaxErrors("5 + 3;", 1, "cannot begin with INTEGER");
    expectSyntaxErrors("if a > b) x = 1;", 1, "expected '(' after 'if'");
    expectSyntaxErrors("if (a > b x = 1;", 1, "expected ')'");
    expectSyntaxErrors("else x = 1;", 1, "'else' without a matching 'if'");
    expectSyntaxErrors("while (x < 1 { x++; }", 1, "expected ')'");
    expectSyntaxErrors("for (i = 0, i < 3; i++) {}", 1, "");
    expectSyntaxErrors("for (i = 0; i < 3) {}", 1, "expected ';' after the loop condition");
    expectSyntaxErrors("{ int a = 1;", 1, "expected '}' to close the block opened on line 1");
    expectSyntaxErrors("}", 1, "unexpected '}'");
    expectSyntaxErrors("void x = 1;", 1, "'void' can only be a function return type");
    expectSyntaxErrors("int f(int a, ) { }", 1, "expected a parameter type");
    expectSyntaxErrors("int f(a) { }", 1, "expected a parameter type");
    expectSyntaxErrors("int main() { int g() { } }", 1, "cannot be defined inside another block");
    expectSyntaxErrors("return 1", 1, "expected ';'");
    expectSyntaxErrors("break", 1, "expected ';'");
    expectSyntaxErrors("x = f(1, 2;", 1, "expected ')'");
}

void testParserRecovery() {
    std::cout << "Parser: error recovery and statement results\n";
    // Independent errors on separate lines are each reported once.
    expectSyntaxErrors("int a = ;\nint b = 2;\nc = = 3;\nint d = 4;", 2, "expected an expression");

    ParseResult r = analyze("int a = ;\nint b = 2;\nc = = 3;\nint d = 4;");
    checkThat(r.statements.size() == 4, "four statements are recorded");
    checkThat(r.statements.size() == 4 &&
              r.statements[0].status == StatementStatus::SyntaxError &&
              r.statements[1].status == StatementStatus::Valid &&
              r.statements[2].status == StatementStatus::SyntaxError &&
              r.statements[3].status == StatementStatus::Valid,
              "statement results should be error, valid, error, valid");

    // Missing ';' at the end of a line is reported at that line.
    r = analyze("int a = 1\nint b = 2;");
    checkThat(r.syntax.size() == 1 && r.syntax[0].line == 1 && r.syntax[0].column == 10,
              "missing ';' reported at line 1, column 10");

    // Missing ')' before '{' keeps the if-statement, so the 'else' still matches.
    expectSyntaxErrors("if (a > b { a = b; } else { b = a; }", 1, "expected ')'");

    // Lexical errors are not reported again as syntax errors.
    r = analyze("int x = 12abc;\nint y = 3 @ 4;\nstring s = \"oops;\nint z = 1;");
    checkThat(r.lexical == 3 && r.syntax.empty(), "lexical errors cause no extra syntax errors");
    checkThat(r.statements.size() == 4 && r.statements[0].status == StatementStatus::LexicalError &&
              r.statements[3].status == StatementStatus::Valid,
              "statements with bad tokens are marked as lexical errors");

    // Errors inside nested blocks do not hide later statements.
    r = analyze("int main() {\n  if (x) {\n    y = ;\n  }\n  z = 1;\n}");
    checkThat(r.syntax.size() == 1, "one error inside nested blocks");
    bool sawZ = false;
    for (std::size_t i = 0; i < r.statements.size(); ++i) {
        if (r.statements[i].line == 5 && r.statements[i].status == StatementStatus::Valid) sawZ = true;
    }
    checkThat(sawZ, "statement after the nested error is still checked and valid");
}

} // namespace

int main() {
    testLexerTokens();
    testLexerSequences();
    testLexerErrors();
    testParserValid();
    testParserErrors();
    testParserRecovery();
    std::cout << "\n" << (g_run - g_failed) << "/" << g_run << " checks passed\n";
    return g_failed == 0 ? 0 : 1;
}
