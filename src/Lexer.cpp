// Lexer.cpp - implementation of the lexical analyzer.
#include "Lexer.h"

#include <cctype>
#include <cstdio>

namespace {

const char* const kKeywords[] = {
    "int", "float", "double", "char", "bool", "string", "void",
    "if", "else", "while", "for", "return", "break", "continue",
    "true", "false"
};

const char* const kDataTypes[] = { "int", "float", "double", "char", "bool", "string" };

bool isLetter(char c)     { return std::isalpha(static_cast<unsigned char>(c)) || c == '_'; }
bool isDigit(char c)      { return std::isdigit(static_cast<unsigned char>(c)) != 0; }
bool isIdentChar(char c)  { return isLetter(c) || isDigit(c); }

} // namespace

bool isKeyword(const std::string& word) {
    for (const char* k : kKeywords) if (word == k) return true;
    return false;
}

bool isDataType(const std::string& word) {
    for (const char* k : kDataTypes) if (word == k) return true;
    return false;
}

std::string printable(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == '\n') out += "\\n";
        else if (c == '\t') out += "\\t";
        else if (c == '\r') out += "\\r";
        else if (c < 32 || c >= 127) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02X", c);
            out += buf;
        } else out += static_cast<char>(c);
    }
    return out;
}

Lexer::Lexer(const std::string& source)
    : src_(source), pos_(0), line_(1), col_(1), comments_(0) {}

char Lexer::peek(int ahead) const {
    std::size_t i = pos_ + static_cast<std::size_t>(ahead);
    return i < src_.size() ? src_[i] : '\0';
}

char Lexer::advance() {
    char c = src_[pos_++];
    if (c == '\n') { ++line_; col_ = 1; }
    else ++col_;
    return c;
}

Token Lexer::error(const std::string& lexeme, int line, int col, const std::string& message) {
    LexicalError e;
    e.line = line;
    e.column = col;
    e.message = message;
    errors_.push_back(e);
    return Token(TokenType::Error, lexeme, line, col);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    for (;;) {
        skipWhitespaceAndComments();
        if (atEnd()) break;

        char c = peek();
        if (isLetter(c))           tokens.push_back(scanIdentifierOrKeyword());
        else if (isDigit(c))       tokens.push_back(scanNumber());
        else if (c == '"')         tokens.push_back(scanString());
        else if (c == '\'')        tokens.push_back(scanChar());
        else                       tokens.push_back(scanOperatorOrDelimiter());
    }
    tokens.push_back(Token(TokenType::EndOfFile, "<EOF>", line_, col_));
    return tokens;
}

// Whitespace is skipped; "// ..." runs to the end of the line and
// "/* ... */" may span lines. An unterminated block comment is an error.
void Lexer::skipWhitespaceAndComments() {
    for (;;) {
        char c = peek();
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\f' || c == '\v') {
            advance();
        } else if (c == '/' && peek(1) == '/') {
            ++comments_;
            while (!atEnd() && peek() != '\n') advance();
        } else if (c == '/' && peek(1) == '*') {
            int line = line_, col = col_;
            advance(); advance();
            bool closed = false;
            while (!atEnd()) {
                if (peek() == '*' && peek(1) == '/') { advance(); advance(); closed = true; break; }
                advance();
            }
            if (closed) ++comments_;
            else {
                LexicalError e;
                e.line = line;
                e.column = col;
                e.message = "unterminated comment: '/*' has no matching '*/'";
                errors_.push_back(e);
            }
        } else {
            return;
        }
    }
}

// DFA for identifiers:   q0 --letter|_--> q1 ;  q1 --letter|digit|_--> q1 ;  q1 accepts.
// The accepted word is then looked up in the keyword table.
Token Lexer::scanIdentifierOrKeyword() {
    int line = line_, col = col_;
    std::string text;
    while (!atEnd() && isIdentChar(peek())) text += advance();
    return Token(isKeyword(text) ? TokenType::Keyword : TokenType::Identifier, text, line, col);
}

// DFA for numbers (accepting states marked *):
//
//   START   --digit-->  INT*
//   INT*    --digit-->  INT*      --'.'-->  DOT      --e|E-->  EXP
//   DOT     --digit-->  FRAC*
//   FRAC*   --digit-->  FRAC*     --e|E-->  EXP
//   EXP     --+|- -->   EXP_SIGN  --digit-->  EXP_NUM*
//   EXP_SIGN--digit-->  EXP_NUM*
//   EXP_NUM*--digit-->  EXP_NUM*
//
// The machine stops at the first character with no transition. If it stops
// in a non-accepting state, or the next character could continue a word
// (letter, digit, '_' or '.'), the whole run is reported as one error, e.g.
// "12abc", "3.", "1.2.3", "4e+".
Token Lexer::scanNumber() {
    enum State { START, INT, DOT, FRAC, EXP, EXP_SIGN, EXP_NUM };
    int line = line_, col = col_;
    std::string text;
    State state = START;

    for (;;) {
        char c = peek();
        State next = START;
        bool moved = true;
        switch (state) {
            case START:    if (isDigit(c)) next = INT; else moved = false; break;
            case INT:      if (isDigit(c)) next = INT;
                           else if (c == '.') next = DOT;
                           else if (c == 'e' || c == 'E') next = EXP;
                           else moved = false;
                           break;
            case DOT:      if (isDigit(c)) next = FRAC; else moved = false; break;
            case FRAC:     if (isDigit(c)) next = FRAC;
                           else if (c == 'e' || c == 'E') next = EXP;
                           else moved = false;
                           break;
            case EXP:      if (c == '+' || c == '-') next = EXP_SIGN;
                           else if (isDigit(c)) next = EXP_NUM;
                           else moved = false;
                           break;
            case EXP_SIGN: if (isDigit(c)) next = EXP_NUM; else moved = false; break;
            case EXP_NUM:  if (isDigit(c)) next = EXP_NUM; else moved = false; break;
        }
        if (!moved) break;
        text += advance();
        state = next;
    }

    bool accepting = (state == INT || state == FRAC || state == EXP_NUM);
    bool runOn = isIdentChar(peek()) || peek() == '.';

    if (accepting && !runOn) {
        return Token(state == INT ? TokenType::Integer : TokenType::Float, text, line, col);
    }

    // Swallow the rest of the malformed word so it produces a single error.
    while (!atEnd() && (isIdentChar(peek()) || peek() == '.')) text += advance();

    bool hasLetter = false, hasDot = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        if (isLetter(text[i])) hasLetter = true;
        if (text[i] == '.') hasDot = true;
    }
    if (hasLetter && !hasDot && state == INT) {
        return error(text, line, col,
                     "invalid identifier '" + text + "': identifiers cannot start with a digit");
    }
    return error(text, line, col, "malformed number '" + text + "'");
}

// String literal: '"' { any char except '"', newline; or '\' escape } '"'
Token Lexer::scanString() {
    int line = line_, col = col_;
    std::string text;
    text += advance();                       // opening quote
    while (!atEnd() && peek() != '"' && peek() != '\n') {
        if (peek() == '\\' && peek(1) != '\0' && peek(1) != '\n') text += advance();
        text += advance();
    }
    if (peek() != '"') {
        return error(text, line, col, "unterminated string literal (missing closing '\"')");
    }
    text += advance();                       // closing quote
    return Token(TokenType::String, text, line, col);
}

// Character literal: '\'' ( char | '\' escape ) '\''
Token Lexer::scanChar() {
    int line = line_, col = col_;
    std::string text;
    int length = 0;
    text += advance();                       // opening quote
    while (!atEnd() && peek() != '\'' && peek() != '\n') {
        if (peek() == '\\' && peek(1) != '\0' && peek(1) != '\n') text += advance();
        text += advance();
        ++length;
    }
    if (peek() != '\'') {
        return error(text, line, col, "unterminated character literal (missing closing \"'\")");
    }
    text += advance();                       // closing quote
    if (length == 0) return error(text, line, col, "empty character literal ''");
    if (length > 1)  return error(text, line, col, "character literal " + text + " holds more than one character");
    return Token(TokenType::Char, text, line, col);
}

// Operators and delimiters, longest match first.
Token Lexer::scanOperatorOrDelimiter() {
    static const char* const twoChar[] = {
        "==", "!=", "<=", ">=", "&&", "||", "++", "--", "+=", "-=", "*=", "/=", "%="
    };
    int line = line_, col = col_;
    char c = peek(), d = peek(1);

    for (const char* op : twoChar) {
        if (c == op[0] && d == op[1]) {
            advance(); advance();
            return Token(TokenType::Operator, op, line, col);
        }
    }

    advance();
    std::string text(1, c);
    switch (c) {
        case '+': case '-': case '*': case '/': case '%':
        case '=': case '<': case '>': case '!':
            return Token(TokenType::Operator, text, line, col);
        case ';': case ',': case '(': case ')': case '{': case '}':
            return Token(TokenType::Delimiter, text, line, col);
        case '&':
            return error(text, line, col, "invalid operator '&' (did you mean '&&'?)");
        case '|':
            return error(text, line, col, "invalid operator '|' (did you mean '||'?)");
        default:
            // Keep a multi-byte UTF-8 character together as one error.
            if (static_cast<unsigned char>(c) >= 0xC0) {
                while (!atEnd() && (static_cast<unsigned char>(peek()) & 0xC0) == 0x80) text += advance();
            }
            return error(text, line, col, "invalid character '" + printable(text) + "'");
    }
}
