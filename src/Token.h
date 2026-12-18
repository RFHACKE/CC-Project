// Token.h - token categories and the Token record produced by the lexer.
#ifndef MINICC_TOKEN_H
#define MINICC_TOKEN_H

#include <string>

enum class TokenType {
    Keyword,        // int, float, if, while, return, ...
    Identifier,     // [A-Za-z_][A-Za-z0-9_]*
    Integer,        // [0-9]+
    Float,          // [0-9]+\.[0-9]+([eE][+-]?[0-9]+)?  (or integer with exponent)
    String,         // "..."
    Char,           // 'x'
    Operator,       // + - * / % = == != < > <= >= && || ! ++ -- += -= *= /= %=
    Delimiter,      // ; , ( ) { }
    Error,          // a lexical error (invalid character, malformed number, ...)
    EndOfFile
};

struct Token {
    TokenType   type;
    std::string lexeme;
    int         line;
    int         column;

    Token() : type(TokenType::EndOfFile), line(0), column(0) {}
    Token(TokenType t, const std::string& lx, int ln, int col)
        : type(t), lexeme(lx), line(ln), column(col) {}

    bool is(TokenType t, const char* text) const { return type == t && lexeme == text; }
};

inline const char* tokenTypeName(TokenType t) {
    switch (t) {
        case TokenType::Keyword:    return "KEYWORD";
        case TokenType::Identifier: return "IDENTIFIER";
        case TokenType::Integer:    return "INTEGER";
        case TokenType::Float:      return "FLOAT";
        case TokenType::String:     return "STRING";
        case TokenType::Char:       return "CHAR";
        case TokenType::Operator:   return "OPERATOR";
        case TokenType::Delimiter:  return "DELIMITER";
        case TokenType::Error:      return "ERROR";
        case TokenType::EndOfFile:  return "EOF";
    }
    return "?";
}

#endif
