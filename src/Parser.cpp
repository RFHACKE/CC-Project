// Parser.cpp - recursive-descent syntax analyzer.
//
// Grammar (EBNF; terminals in quotes; {..} = zero or more; [..] = optional)
//
//   Program      -> { Statement } EOF
//   Statement    -> Declaration | FunctionDef | SimpleStmt ';' | IfStmt
//                 | WhileStmt | ForStmt | ReturnStmt | 'break' ';'
//                 | 'continue' ';' | Block | ';'
//   Declaration  -> DataType Declarator { ',' Declarator } ';'
//   Declarator   -> Identifier [ '=' Expression ]
//   FunctionDef  -> ( DataType | 'void' ) Identifier '(' [ ParamList ] ')' Block
//   ParamList    -> DataType Identifier { ',' DataType Identifier }
//   SimpleStmt   -> Identifier AssignOp Expression
//                 | Identifier ( '++' | '--' )
//                 | ( '++' | '--' ) Identifier
//                 | Identifier '(' [ ArgList ] ')'
//   AssignOp     -> '=' | '+=' | '-=' | '*=' | '/=' | '%='
//   IfStmt       -> 'if' '(' Expression ')' Statement [ 'else' Statement ]
//   WhileStmt    -> 'while' '(' Expression ')' Statement
//   ForStmt      -> 'for' '(' [ ForInit ] ';' [ Expression ] ';' [ SimpleStmt ] ')' Statement
//   ForInit      -> DataType Declarator { ',' Declarator } | SimpleStmt
//   ReturnStmt   -> 'return' [ Expression ] ';'
//   Block        -> '{' { Statement } '}'
//   DataType     -> 'int' | 'float' | 'double' | 'char' | 'bool' | 'string'
//
//   Expression   -> LogicOr
//   LogicOr      -> LogicAnd   { '||' LogicAnd }
//   LogicAnd     -> Equality   { '&&' Equality }
//   Equality     -> Relational { ( '==' | '!=' ) Relational }
//   Relational   -> Additive   { ( '<' | '>' | '<=' | '>=' ) Additive }
//   Additive     -> Term       { ( '+' | '-' ) Term }
//   Term         -> Unary      { ( '*' | '/' | '%' ) Unary }
//   Unary        -> ( '!' | '-' | '+' ) Unary | Primary
//   Primary      -> Integer | Float | String | Char | 'true' | 'false'
//                 | Identifier [ '(' [ ArgList ] ')' ] | '(' Expression ')'
//   ArgList      -> Expression { ',' Expression }
//
// The briefing's example rules are a special case of this grammar:
//   Declaration -> DataType Identifier = Expression ;
//   Expression  -> Number + Number
#include "Parser.h"
#include "Lexer.h"

#include <sstream>

namespace {

const std::size_t kNoRecord = static_cast<std::size_t>(-1);

NodePtr node(const std::string& label) { return NodePtr(new ParseNode(label)); }

NodePtr binary(const std::string& op, NodePtr left, NodePtr right) {
    NodePtr n = node("BinaryOp " + op);
    n->add(std::move(left));
    n->add(std::move(right));
    return n;
}

std::string toString(int n) {
    std::ostringstream out;
    out << n;
    return out.str();
}

} // namespace

Parser::Parser(const std::vector<Token>& tokens)
    : tokens_(tokens), pos_(0), lexicalTokensSeen_(0) {
    if (tokens_.empty() || tokens_.back().type != TokenType::EndOfFile) {
        int line = tokens_.empty() ? 1 : tokens_.back().line;
        tokens_.push_back(Token(TokenType::EndOfFile, "<EOF>", line, 1));
    }
}

// ---------------------------------------------------------------- helpers

const Token& Parser::lookahead(int n) const {
    std::size_t i = pos_ + static_cast<std::size_t>(n);
    if (i >= tokens_.size()) i = tokens_.size() - 1;
    return tokens_[i];
}

bool Parser::check(TokenType type, const char* lexeme) const {
    const Token& t = current();
    return t.type == type && (lexeme == 0 || t.lexeme == lexeme);
}

bool Parser::checkDataType() const {
    return current().type == TokenType::Keyword && isDataType(current().lexeme);
}

const Token& Parser::advance() {
    const Token& t = tokens_[pos_];
    if (!atEnd()) {
        if (t.type == TokenType::Error) ++lexicalTokensSeen_;
        ++pos_;
    }
    return t;
}

const Token& Parser::expect(TokenType type, const char* lexeme, const std::string& what) {
    if (check(type, lexeme)) return advance();
    fail("expected " + what);
    return current();   // not reached
}

std::string Parser::describe(const Token& t) const {
    if (t.type == TokenType::EndOfFile) return "end of input";
    return "'" + printable(t.lexeme) + "'";
}

// When the missing token belongs at the end of the previous line (the usual
// "forgot the semicolon" case) the error is placed right after the previous
// token; otherwise it is placed at the unexpected token.
void Parser::report(const Token& at, const std::string& message, bool addContext) {
    SyntaxError e;
    e.line = at.line;
    e.column = at.column;
    e.message = message;
    if (addContext) {
        const Token& prev = previous();
        if (at.type == TokenType::EndOfFile && pos_ > 0) {
            e.line = prev.line;
            e.column = prev.column + static_cast<int>(prev.lexeme.size());
            e.message += ", but reached end of input";
        } else if (pos_ > 0 && at.line > prev.line) {
            e.line = prev.line;
            e.column = prev.column + static_cast<int>(prev.lexeme.size());
            e.message += " after " + describe(prev);
        } else {
            e.message += ", but found " + describe(at);
        }
    }
    errors_.push_back(e);
}

void Parser::fail(const std::string& message) {
    // Errors caused by a bad token are not reported twice: skip the report if
    // the current token is an ERROR token, or if the previous one is an ERROR
    // token that ran to the end of its line (e.g. an unterminated string).
    bool causedByLexer = current().type == TokenType::Error ||
                         (pos_ > 0 && previous().type == TokenType::Error &&
                          current().line > previous().line);
    if (!causedByLexer) report(current(), message, true);
    throw Abort();
}

// Phrase-level recovery for a missing closing bracket: if the next token
// clearly starts the body ('{'), report the error, act as if the bracket
// were there and carry on, instead of discarding the whole statement.
void Parser::expectClosing(const char* bracket) {
    if (check(TokenType::Delimiter, bracket)) { advance(); return; }
    if (check(TokenType::Delimiter, "{")) {
        report(current(), std::string("expected '") + bracket + "'", true);
        return;
    }
    fail(std::string("expected '") + bracket + "'");
}

bool Parser::startsStatement(const Token& t) const {
    if (t.type == TokenType::Delimiter) return t.lexeme == "{";
    if (t.type != TokenType::Keyword) return false;
    const std::string& k = t.lexeme;
    return isDataType(k) || k == "void" || k == "if" || k == "while" || k == "for" ||
           k == "return" || k == "break" || k == "continue";
}

// Panic-mode recovery: skip to just after the next ';', or stop before the
// start of the next statement or before a '}' that closes the enclosing block.
void Parser::synchronize(std::size_t startPos, int depth) {
    // An error inside a for-header: its ';' separators are not statement
    // ends, so skip to the ')' that closes the header instead.
    if (tokens_[startPos].is(TokenType::Keyword, "for")) {
        int open = 0;
        for (std::size_t i = startPos; i < pos_; ++i) {
            if (tokens_[i].is(TokenType::Delimiter, "(")) ++open;
            else if (tokens_[i].is(TokenType::Delimiter, ")")) --open;
        }
        while (open > 0 && !atEnd() && !check(TokenType::Delimiter, "{") && !check(TokenType::Delimiter, "}")) {
            if (check(TokenType::Delimiter, "(")) ++open;
            else if (check(TokenType::Delimiter, ")")) --open;
            advance();
        }
        if (open == 0 && pos_ > startPos) return;
    }

    if (pos_ == startPos && !atEnd()) advance();       // always make progress
    while (!atEnd()) {
        if (check(TokenType::Delimiter, ";")) { advance(); return; }
        if (check(TokenType::Delimiter, "}")) {
            if (depth > 0) return;
            advance();
            continue;
        }
        if (startsStatement(current())) return;
        advance();
    }
}

// ------------------------------------------------------------- statements

NodePtr Parser::parse() {
    NodePtr root = node("Program");
    while (!atEnd()) root->add(statement(0));
    return root;
}

NodePtr Parser::statement(int depth) {
    std::size_t index = statements_.size();
    StatementInfo info;
    info.kind = "Unrecognised statement";
    info.line = current().line;
    info.depth = depth;
    info.status = StatementStatus::Valid;
    statements_.push_back(info);

    std::size_t errorsBefore = errors_.size();
    int lexicalBefore = lexicalTokensSeen_;
    std::size_t start = pos_;

    NodePtr result;
    try {
        result = statementBody(depth, index);
    } catch (const Abort&) {
        synchronize(start, depth);
        result = node("<invalid statement>");
    }

    if (errors_.size() > errorsBefore)          statements_[index].status = StatementStatus::SyntaxError;
    else if (lexicalTokensSeen_ > lexicalBefore) statements_[index].status = StatementStatus::LexicalError;
    return result;
}

NodePtr Parser::statementBody(int depth, std::size_t index) {
    const Token& t = current();

    if (t.type == TokenType::Keyword) {
        const std::string& k = t.lexeme;
        if (isDataType(k) || k == "void") return typedItem(depth, index);
        if (k == "if")    { statements_[index].kind = "If statement";    return ifStatement(depth); }
        if (k == "while") { statements_[index].kind = "While loop";      return whileStatement(depth); }
        if (k == "for")   { statements_[index].kind = "For loop";        return forStatement(depth); }
        if (k == "return"){ statements_[index].kind = "Return statement"; return returnStatement(); }
        if (k == "break" || k == "continue") {
            statements_[index].kind = (k == "break") ? "Break statement" : "Continue statement";
            NodePtr n = node(k == "break" ? "Break" : "Continue");
            advance();
            expect(TokenType::Delimiter, ";", "';'");
            return n;
        }
        if (k == "else") {
            report(t, "'else' without a matching 'if'", false);
            throw Abort();
        }
    }

    if (t.type == TokenType::Identifier || check(TokenType::Operator, "++") || check(TokenType::Operator, "--")) {
        NodePtr n = simpleStatement(index, true);
        expect(TokenType::Delimiter, ";", "';'");
        return n;
    }
    if (check(TokenType::Delimiter, "{")) {
        statements_[index].kind = "Block";
        return block(depth, "Block");
    }
    if (check(TokenType::Delimiter, ";")) {
        statements_[index].kind = "Empty statement";
        advance();
        return node("EmptyStatement");
    }
    if (t.type == TokenType::Error) throw Abort();     // reported by the lexer
    if (check(TokenType::Delimiter, "}")) {
        report(t, "unexpected '}' with no matching '{'", false);
        throw Abort();
    }
    report(t, "a statement cannot begin with " + std::string(tokenTypeName(t.type)) + " " + describe(t), false);
    throw Abort();
}

// DataType/void Identifier, then either '(' (function) or a declaration.
NodePtr Parser::typedItem(int depth, std::size_t index) {
    std::string type = current().lexeme;
    statements_[index].kind = "Declaration";

    if (lookahead(1).type == TokenType::Identifier && lookahead(2).is(TokenType::Delimiter, "(")) {
        advance();                                   // type
        std::string name = advance().lexeme;         // function name
        statements_[index].kind = "Function definition";
        return functionRest(type, name, depth);
    }
    advance();                                       // type
    if (type == "void") {
        if (check(TokenType::Identifier)) {
            advance();
            fail("expected '(' ('void' can only be a function return type)");
        }
        fail("expected a function name ('void' can only be a function return type)");
    }
    NodePtr decl = declaratorList(type);
    expect(TokenType::Delimiter, ";", "';'");
    return decl;
}

NodePtr Parser::declaratorList(const std::string& type) {
    NodePtr decl = node("Declaration");
    decl->add(node("DataType " + type));
    for (;;) {
        if (current().type == TokenType::Keyword) {
            report(current(), "'" + current().lexeme + "' is a reserved keyword and cannot be used as a variable name", false);
            advance();                               // so recovery does not restart at the keyword
            throw Abort();
        }
        const Token& id = expect(TokenType::Identifier, 0, "a variable name");
        NodePtr var = node("Identifier " + id.lexeme);
        if (check(TokenType::Operator, "=")) {
            advance();
            NodePtr init = node("Assign =");
            init->add(expression());
            var->add(std::move(init));
        } else if (!check(TokenType::Delimiter, ",") && !check(TokenType::Delimiter, ";")) {
            fail("expected '=', ',' or ';'");
        }
        decl->add(std::move(var));
        if (!check(TokenType::Delimiter, ",")) break;
        advance();
    }
    return decl;
}

NodePtr Parser::functionRest(const std::string& type, const std::string& name, int depth) {
    if (depth > 0) {
        report(previous(), "function '" + name + "' cannot be defined inside another block", false);
    }
    NodePtr fn = node("FunctionDefinition " + type + " " + name);
    expect(TokenType::Delimiter, "(", "'('");
    NodePtr params = node("Parameters");
    if (!check(TokenType::Delimiter, ")")) {
        for (;;) {
            if (!checkDataType()) fail("expected a parameter type");
            std::string ptype = advance().lexeme;
            const Token& pname = expect(TokenType::Identifier, 0, "a parameter name");
            params->add(node("Parameter " + ptype + " " + pname.lexeme));
            if (!check(TokenType::Delimiter, ",")) break;
            advance();
        }
    }
    expectClosing(")");
    fn->add(std::move(params));
    if (!check(TokenType::Delimiter, "{")) fail("expected '{' to begin the body of function '" + name + "'");
    fn->add(block(depth, "Body"));
    return fn;
}

NodePtr Parser::simpleStatement(std::size_t index, bool record) {
    if (check(TokenType::Operator, "++") || check(TokenType::Operator, "--")) {
        std::string op = advance().lexeme;
        const Token& id = expect(TokenType::Identifier, 0, "a variable name after '" + op + "'");
        if (record) statements_[index].kind = "Increment/Decrement";
        return node("Prefix " + op + " " + id.lexeme);
    }

    const Token& id = expect(TokenType::Identifier, 0, "a variable name");
    if (check(TokenType::Delimiter, "(")) {
        if (record) statements_[index].kind = "Function call";
        return callArguments(id.lexeme);
    }
    if (check(TokenType::Operator, "++") || check(TokenType::Operator, "--")) {
        if (record) statements_[index].kind = "Increment/Decrement";
        return node("Postfix " + id.lexeme + " " + advance().lexeme);
    }
    static const char* const assignOps[] = { "=", "+=", "-=", "*=", "/=", "%=" };
    for (const char* op : assignOps) {
        if (check(TokenType::Operator, op)) {
            if (record) statements_[index].kind = "Assignment";
            advance();
            NodePtr n = node(std::string("Assignment ") + op);
            n->add(node("Identifier " + id.lexeme));
            n->add(expression());
            return n;
        }
    }
    if (record) statements_[index].kind = "Assignment";
    fail("expected an assignment operator, '++', '--' or '(' after identifier '" + id.lexeme + "'");
    return NodePtr();   // not reached
}

NodePtr Parser::ifStatement(int depth) {
    advance();                                                // 'if'
    expect(TokenType::Delimiter, "(", "'(' after 'if'");
    NodePtr n = node("IfStatement");
    NodePtr cond = node("Condition");
    cond->add(expression());
    expectClosing(")");
    n->add(std::move(cond));

    NodePtr thenPart = node("Then");
    thenPart->add(statement(depth + 1));
    n->add(std::move(thenPart));

    if (check(TokenType::Keyword, "else")) {
        advance();
        NodePtr elsePart = node("Else");
        elsePart->add(statement(depth + 1));
        n->add(std::move(elsePart));
    }
    return n;
}

NodePtr Parser::whileStatement(int depth) {
    advance();                                                // 'while'
    expect(TokenType::Delimiter, "(", "'(' after 'while'");
    NodePtr n = node("WhileLoop");
    NodePtr cond = node("Condition");
    cond->add(expression());
    expectClosing(")");
    n->add(std::move(cond));
    NodePtr body = node("Body");
    body->add(statement(depth + 1));
    n->add(std::move(body));
    return n;
}

NodePtr Parser::forStatement(int depth) {
    advance();                                                // 'for'
    expect(TokenType::Delimiter, "(", "'(' after 'for'");
    NodePtr n = node("ForLoop");

    NodePtr init = node("Init");
    if (!check(TokenType::Delimiter, ";")) {
        if (checkDataType()) {
            std::string type = advance().lexeme;
            init->add(declaratorList(type));
        } else {
            init->add(simpleStatement(kNoRecord, false));
        }
    }
    expect(TokenType::Delimiter, ";", "';' after the loop initialisation");

    NodePtr cond = node("Condition");
    if (!check(TokenType::Delimiter, ";")) cond->add(expression());
    expect(TokenType::Delimiter, ";", "';' after the loop condition");

    NodePtr update = node("Update");
    if (!check(TokenType::Delimiter, ")")) update->add(simpleStatement(kNoRecord, false));
    expectClosing(")");

    n->add(std::move(init));
    n->add(std::move(cond));
    n->add(std::move(update));
    NodePtr body = node("Body");
    body->add(statement(depth + 1));
    n->add(std::move(body));
    return n;
}

NodePtr Parser::returnStatement() {
    advance();                                                // 'return'
    NodePtr n = node("Return");
    if (!check(TokenType::Delimiter, ";")) n->add(expression());
    expect(TokenType::Delimiter, ";", "';'");
    return n;
}

NodePtr Parser::block(int depth, const std::string& label) {
    int openLine = current().line;
    expect(TokenType::Delimiter, "{", "'{'");
    NodePtr n = node(label);
    while (!check(TokenType::Delimiter, "}") && !atEnd()) n->add(statement(depth + 1));
    expect(TokenType::Delimiter, "}", "'}' to close the block opened on line " + toString(openLine));
    return n;
}

NodePtr Parser::callArguments(const std::string& name) {
    expect(TokenType::Delimiter, "(", "'('");
    NodePtr n = node("FunctionCall " + name);
    if (!check(TokenType::Delimiter, ")")) {
        for (;;) {
            n->add(expression());
            if (!check(TokenType::Delimiter, ",")) break;
            advance();
        }
    }
    expect(TokenType::Delimiter, ")", "')'");
    return n;
}

// ------------------------------------------------------------ expressions

NodePtr Parser::expression() { return logicOr(); }

NodePtr Parser::logicOr() {
    NodePtr left = logicAnd();
    while (check(TokenType::Operator, "||")) {
        std::string op = advance().lexeme;
        NodePtr right = logicAnd();
        left = binary(op, std::move(left), std::move(right));
    }
    return left;
}

NodePtr Parser::logicAnd() {
    NodePtr left = equality();
    while (check(TokenType::Operator, "&&")) {
        std::string op = advance().lexeme;
        NodePtr right = equality();
        left = binary(op, std::move(left), std::move(right));
    }
    return left;
}

NodePtr Parser::equality() {
    NodePtr left = relational();
    while (check(TokenType::Operator, "==") || check(TokenType::Operator, "!=")) {
        std::string op = advance().lexeme;
        NodePtr right = relational();
        left = binary(op, std::move(left), std::move(right));
    }
    return left;
}

NodePtr Parser::relational() {
    NodePtr left = additive();
    while (check(TokenType::Operator, "<") || check(TokenType::Operator, ">") ||
           check(TokenType::Operator, "<=") || check(TokenType::Operator, ">=")) {
        std::string op = advance().lexeme;
        NodePtr right = additive();
        left = binary(op, std::move(left), std::move(right));
    }
    return left;
}

NodePtr Parser::additive() {
    NodePtr left = term();
    while (check(TokenType::Operator, "+") || check(TokenType::Operator, "-")) {
        std::string op = advance().lexeme;
        NodePtr right = term();
        left = binary(op, std::move(left), std::move(right));
    }
    return left;
}

NodePtr Parser::term() {
    NodePtr left = unary();
    while (check(TokenType::Operator, "*") || check(TokenType::Operator, "/") ||
           check(TokenType::Operator, "%")) {
        std::string op = advance().lexeme;
        NodePtr right = unary();
        left = binary(op, std::move(left), std::move(right));
    }
    return left;
}

NodePtr Parser::unary() {
    if (check(TokenType::Operator, "!") || check(TokenType::Operator, "-") || check(TokenType::Operator, "+")) {
        std::string op = advance().lexeme;
        NodePtr n = node("UnaryOp " + op);
        n->add(unary());
        return n;
    }
    return primary();
}

NodePtr Parser::primary() {
    const Token& t = current();
    switch (t.type) {
        case TokenType::Integer: advance(); return node("Integer " + t.lexeme);
        case TokenType::Float:   advance(); return node("Float " + t.lexeme);
        case TokenType::String:  advance(); return node("String " + t.lexeme);
        case TokenType::Char:    advance(); return node("Char " + t.lexeme);
        case TokenType::Error:
            // Already reported by the lexer; accept it as an operand so the
            // rest of the statement is still checked.
            advance();
            return node("<lexical error " + printable(t.lexeme) + ">");
        case TokenType::Identifier:
            if (lookahead(1).is(TokenType::Delimiter, "(")) {
                std::string name = advance().lexeme;
                return callArguments(name);
            }
            advance();
            return node("Identifier " + t.lexeme);
        case TokenType::Keyword:
            if (t.lexeme == "true" || t.lexeme == "false") {
                advance();
                return node("Boolean " + t.lexeme);
            }
            break;
        case TokenType::Delimiter:
            if (t.lexeme == "(") {
                advance();
                NodePtr inner = expression();
                expect(TokenType::Delimiter, ")", "')'");
                return inner;
            }
            break;
        default:
            break;
    }
    fail("expected an expression");
    return NodePtr();   // not reached
}
