// Lexer.h - lexical analyzer (scanner).
//
// Reads the source character by character and groups characters into tokens.
// Identifiers and numbers are recognised by small deterministic finite
// automata (see Lexer.cpp); operators use the longest-match rule.
// Whitespace and comments are skipped. Lexical errors are recorded and the
// offending text is emitted as an ERROR token so scanning can continue.
#ifndef MINICC_LEXER_H
#define MINICC_LEXER_H

#include <string>
#include <vector>
#include "Token.h"

struct LexicalError {
    int line;
    int column;
    std::string message;
};

bool isKeyword(const std::string& word);
bool isDataType(const std::string& word);

class Lexer {
public:
    explicit Lexer(const std::string& source);

    // Scans the whole source. The returned list always ends with an EOF token.
    std::vector<Token> tokenize();

    const std::vector<LexicalError>& errors() const { return errors_; }
    int commentCount() const { return comments_; }

private:
    char peek(int ahead = 0) const;
    char advance();
    bool atEnd() const { return pos_ >= src_.size(); }

    void skipWhitespaceAndComments();
    Token scanIdentifierOrKeyword();
    Token scanNumber();
    Token scanString();
    Token scanChar();
    Token scanOperatorOrDelimiter();

    Token error(const std::string& lexeme, int line, int col, const std::string& message);

    std::string src_;
    std::size_t pos_;
    int line_;
    int col_;
    int comments_;
    std::vector<LexicalError> errors_;
};

// Makes a lexeme printable: control characters become escape sequences.
std::string printable(const std::string& text);

#endif
