// Parser.h - syntax analyzer (recursive-descent, LL(1)).
//
// The grammar is listed in docs/Grammar.md and at the top of Parser.cpp.
// Every nonterminal has one parsing function. On a syntax error the parser
// reports it, then recovers in "panic mode": it skips tokens up to the next
// ';' or the start of the next statement, so one run can report several
// independent errors.
#ifndef MINICC_PARSER_H
#define MINICC_PARSER_H

#include <memory>
#include <string>
#include <vector>
#include "Token.h"

struct SyntaxError {
    int line;
    int column;
    std::string message;
};

// A node of the syntax tree built while parsing (shown with --tree).
struct ParseNode {
    std::string label;
    std::vector<std::unique_ptr<ParseNode> > children;

    explicit ParseNode(const std::string& l) : label(l) {}
    void add(std::unique_ptr<ParseNode> child) { if (child) children.push_back(std::move(child)); }
};
typedef std::unique_ptr<ParseNode> NodePtr;

enum class StatementStatus { Valid, SyntaxError, LexicalError };

// One row of the per-statement result table.
struct StatementInfo {
    std::string kind;     // "Declaration", "If statement", ...
    int line;
    int depth;            // nesting level, 0 = top level
    StatementStatus status;
};

class Parser {
public:
    // tokens must end with an EOF token (as produced by Lexer::tokenize).
    explicit Parser(const std::vector<Token>& tokens);

    NodePtr parse();

    const std::vector<SyntaxError>& errors() const { return errors_; }
    const std::vector<StatementInfo>& statements() const { return statements_; }

private:
    struct Abort {};      // thrown to unwind to the enclosing statement

    // token helpers
    const Token& current() const { return tokens_[pos_]; }
    const Token& previous() const { return tokens_[pos_ > 0 ? pos_ - 1 : 0]; }
    const Token& lookahead(int n) const;
    bool atEnd() const { return current().type == TokenType::EndOfFile; }
    bool check(TokenType type, const char* lexeme = 0) const;
    bool checkDataType() const;
    const Token& advance();
    const Token& expect(TokenType type, const char* lexeme, const std::string& what);
    void fail(const std::string& message);               // reports, then throws Abort
    void expectClosing(const char* bracket);
    void report(const Token& at, const std::string& message, bool afterPrevious);
    void synchronize(std::size_t startPos, int depth);
    bool startsStatement(const Token& t) const;

    // grammar rules
    NodePtr statement(int depth);
    NodePtr statementBody(int depth, std::size_t index);
    NodePtr typedItem(int depth, std::size_t index);
    NodePtr declaratorList(const std::string& type);
    NodePtr functionRest(const std::string& type, const std::string& name, int depth);
    NodePtr simpleStatement(std::size_t index, bool record);
    NodePtr ifStatement(int depth);
    NodePtr whileStatement(int depth);
    NodePtr forStatement(int depth);
    NodePtr returnStatement();
    NodePtr block(int depth, const std::string& label);
    NodePtr callArguments(const std::string& name);

    NodePtr expression();
    NodePtr logicOr();
    NodePtr logicAnd();
    NodePtr equality();
    NodePtr relational();
    NodePtr additive();
    NodePtr term();
    NodePtr unary();
    NodePtr primary();

    std::string describe(const Token& t) const;

    std::vector<Token> tokens_;
    std::size_t pos_;
    int lexicalTokensSeen_;
    std::vector<SyntaxError> errors_;
    std::vector<StatementInfo> statements_;
};

#endif
