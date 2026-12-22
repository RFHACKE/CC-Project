// main.cpp - mini compiler front-end driver.
//
// Usage:
//   minicc [options] <file>     analyze a source file
//   minicc [options] -          analyze source read from standard input
//   minicc [options]            interactive mode: type statements at a prompt
//
// Options:
//   -t, --tree     also print the syntax tree
//   -q, --quiet    do not print the token table
//   -j, --json     output machine-readable JSON report
//   -h, --help     show help
//
// Exit status: 0 = no errors, 1 = lexical or syntax errors, 2 = usage / file error.
#include <algorithm>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "Lexer.h"
#include "Parser.h"

namespace {

struct Options {
    bool showTree;
    bool showTokens;
    bool jsonOutput;
    Options() : showTree(false), showTokens(true), jsonOutput(false) {}
};

const char* const kRule  = "------------------------------------------------------------------------";
const char* const kTitle = "========================================================================";

std::vector<std::string> splitLines(const std::string& text) {
    std::vector<std::string> lines;
    std::string line;
    std::istringstream in(text);
    while (std::getline(in, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        lines.push_back(line);
    }
    return lines;
}

std::string clip(const std::string& s, std::size_t width) {
    if (s.size() <= width) return s;
    return s.substr(0, width - 3) + "...";
}

// Prints the offending source line with a caret under the error column.
void printCaret(const std::vector<std::string>& lines, int line, int column) {
    if (line < 1 || line > static_cast<int>(lines.size())) return;
    const std::string& text = lines[line - 1];
    std::cout << "        " << std::right << std::setw(4) << line << std::left << " | " << printable(text) << "\n";
    std::string pad;
    for (int i = 1; i < column && i <= static_cast<int>(text.size()); ++i) {
        pad += (text[i - 1] == '\t') ? "\\t" : " ";
    }
    std::cout << "             | " << pad << "^\n";
}

void printTree(const ParseNode& n, const std::string& prefix, bool last, bool root) {
    if (root) std::cout << "  " << n.label << "\n";
    else      std::cout << "  " << prefix << (last ? "`-- " : "|-- ") << n.label << "\n";
    std::string childPrefix = root ? "" : prefix + (last ? "    " : "|   ");
    for (std::size_t i = 0; i < n.children.size(); ++i) {
        printTree(*n.children[i], childPrefix, i + 1 == n.children.size(), false);
    }
}

const char* statusText(StatementStatus s) {
    switch (s) {
        case StatementStatus::Valid:        return "Syntax Valid";
        case StatementStatus::SyntaxError:  return "Syntax Error";
        case StatementStatus::LexicalError: return "Lexical Error";
    }
    return "?";
}

std::string jsonEscape(const std::string& s) {
    std::ostringstream out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(s[i]);
        switch (c) {
            case '"':  out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b";  break;
            case '\f': out << "\\f";  break;
            case '\n': out << "\\n";  break;
            case '\r': out << "\\r";  break;
            case '\t': out << "\\t";  break;
            default:
                if (c < 0x20) {
                    out << "\\u"
                        << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<int>(c)
                        << std::dec << std::setfill(' ');
                } else {
                    out << static_cast<char>(c);
                }
                break;
        }
    }
    return out.str();
}

std::string sourceLineAt(const std::vector<std::string>& lines, int line) {
    if (line < 1 || line > static_cast<int>(lines.size())) return "";
    return lines[line - 1];
}

// Runs both phases on one piece of source and prints a JSON report.
// Returns true if no lexical or syntax errors were found.
bool analyzeJson(const std::string& source) {
    std::vector<std::string> lines = splitLines(source);

    Lexer lexer(source);
    std::vector<Token> tokens = lexer.tokenize();
    const std::vector<LexicalError>& lexErrors = lexer.errors();
    std::size_t tokenCount = tokens.size() - 1;          // without EOF

    Parser parser(tokens);
    parser.parse();
    const std::vector<SyntaxError>& synErrors = parser.errors();
    const std::vector<StatementInfo>& stmts = parser.statements();

    int keywords = 0;
    int identifiers = 0;
    int integers = 0;
    int floats = 0;
    int strings = 0;
    int chars = 0;
    int operators = 0;
    int delimiters = 0;
    int errorTokens = 0;
    std::map<std::string, int> perType;

    for (std::size_t i = 0; i < tokenCount; ++i) {
        const Token& t = tokens[i];
        perType[tokenTypeName(t.type)]++;
        switch (t.type) {
            case TokenType::Keyword:    keywords++;    break;
            case TokenType::Identifier: identifiers++; break;
            case TokenType::Integer:    integers++;    break;
            case TokenType::Float:      floats++;      break;
            case TokenType::String:     strings++;     break;
            case TokenType::Char:       chars++;       break;
            case TokenType::Operator:   operators++;   break;
            case TokenType::Delimiter:  delimiters++;  break;
            case TokenType::Error:      errorTokens++; break;
            case TokenType::EndOfFile:                 break;
        }
    }

    bool ok = lexErrors.empty() && synErrors.empty();
    const char* status = ok
        ? "Syntax Valid"
        : (synErrors.empty() ? "Lexical Error" : "Syntax Error");

    std::cout << "{\n";
    std::cout << "  \"status\": \"" << status << "\",\n";
    std::cout << "  \"valid\": " << (ok ? "true" : "false") << ",\n";

    std::cout << "  \"summary\": {\n";
    std::cout << "    \"totalTokens\": " << tokenCount << ",\n";
    std::cout << "    \"keywords\": " << keywords << ",\n";
    std::cout << "    \"identifiers\": " << identifiers << ",\n";
    std::cout << "    \"integers\": " << integers << ",\n";
    std::cout << "    \"floats\": " << floats << ",\n";
    std::cout << "    \"strings\": " << strings << ",\n";
    std::cout << "    \"chars\": " << chars << ",\n";
    std::cout << "    \"operators\": " << operators << ",\n";
    std::cout << "    \"delimiters\": " << delimiters << ",\n";
    std::cout << "    \"errorTokens\": " << errorTokens << ",\n";
    std::cout << "    \"commentsRemoved\": " << lexer.commentCount() << ",\n";
    std::cout << "    \"statements\": " << stmts.size() << ",\n";
    std::cout << "    \"lexicalErrors\": " << lexErrors.size() << ",\n";
    std::cout << "    \"syntaxErrors\": " << synErrors.size() << ",\n";
    std::cout << "    \"byType\": {";
    bool firstType = true;
    for (std::map<std::string, int>::const_iterator it = perType.begin(); it != perType.end(); ++it) {
        std::cout << (firstType ? "" : ", ")
                  << "\"" << jsonEscape(it->first) << "\": " << it->second;
        firstType = false;
    }
    std::cout << "}\n";
    std::cout << "  },\n";

    std::cout << "  \"tokens\": [";
    for (std::size_t i = 0; i < tokenCount; ++i) {
        const Token& t = tokens[i];
        std::cout << (i == 0 ? "\n" : ",\n")
                  << "    {\"no\": " << (i + 1)
                  << ", \"lexeme\": \"" << jsonEscape(printable(t.lexeme)) << "\""
                  << ", \"type\": \"" << jsonEscape(tokenTypeName(t.type)) << "\""
                  << ", \"line\": " << t.line
                  << ", \"column\": " << t.column << "}";
    }
    if (tokenCount > 0) std::cout << "\n  ";
    std::cout << "],\n";

    std::cout << "  \"lexicalErrors\": [";
    for (std::size_t i = 0; i < lexErrors.size(); ++i) {
        const LexicalError& e = lexErrors[i];
        std::ostringstream id;
        id << "L" << (i + 1);
        std::cout << (i == 0 ? "\n" : ",\n")
                  << "    {\"id\": \"" << id.str() << "\""
                  << ", \"line\": " << e.line
                  << ", \"column\": " << e.column
                  << ", \"message\": \"" << jsonEscape(e.message) << "\""
                  << ", \"sourceLine\": \"" << jsonEscape(sourceLineAt(lines, e.line)) << "\"}";
    }
    if (!lexErrors.empty()) std::cout << "\n  ";
    std::cout << "],\n";

    std::cout << "  \"statements\": [";
    for (std::size_t i = 0; i < stmts.size(); ++i) {
        const StatementInfo& s = stmts[i];
        std::cout << (i == 0 ? "\n" : ",\n")
                  << "    {\"line\": " << s.line
                  << ", \"statement\": \"" << jsonEscape(s.kind) << "\""
                  << ", \"depth\": " << s.depth
                  << ", \"result\": \"" << jsonEscape(statusText(s.status)) << "\"}";
    }
    if (!stmts.empty()) std::cout << "\n  ";
    std::cout << "],\n";

    std::cout << "  \"syntaxErrors\": [";
    for (std::size_t i = 0; i < synErrors.size(); ++i) {
        const SyntaxError& e = synErrors[i];
        std::ostringstream id;
        id << "S" << (i + 1);
        std::cout << (i == 0 ? "\n" : ",\n")
                  << "    {\"id\": \"" << id.str() << "\""
                  << ", \"line\": " << e.line
                  << ", \"column\": " << e.column
                  << ", \"message\": \"" << jsonEscape(e.message) << "\""
                  << ", \"sourceLine\": \"" << jsonEscape(sourceLineAt(lines, e.line)) << "\"}";
    }
    if (!synErrors.empty()) std::cout << "\n  ";
    std::cout << "]\n";
    std::cout << "}\n";

    return ok;
}

// Runs both phases on one piece of source and prints the full report.
// Returns true if no lexical or syntax errors were found.
bool analyze(const std::string& source, const std::string& name, const Options& opt) {
    std::vector<std::string> lines = splitLines(source);

    std::cout << kTitle << "\n"
              << "  MINI COMPILER FRONT-END  -  Lexical & Syntax Analyzer\n"
              << "  Source: " << name << "\n"
              << kTitle << "\n\n";

    // ---------------------------------------------------------- phase 1
    Lexer lexer(source);
    std::vector<Token> tokens = lexer.tokenize();
    const std::vector<LexicalError>& lexErrors = lexer.errors();
    std::size_t tokenCount = tokens.size() - 1;          // without EOF

    std::cout << "PHASE 1: LEXICAL ANALYSIS\n" << kRule << "\n";
    if (opt.showTokens) {
        std::size_t width = 12;
        for (std::size_t i = 0; i < tokenCount; ++i) {
            width = std::max(width, std::min<std::size_t>(30, printable(tokens[i].lexeme).size()));
        }
        std::cout << "  " << std::left << std::setw(5) << "No."
                  << std::setw(static_cast<int>(width) + 2) << "Lexeme"
                  << std::setw(13) << "Token Type"
                  << std::setw(6) << "Line" << "Col\n";
        std::cout << "  " << std::string(5 + width + 2 + 13 + 6 + 3, '-') << "\n";
        for (std::size_t i = 0; i < tokenCount; ++i) {
            const Token& t = tokens[i];
            std::cout << "  " << std::left << std::setw(5) << (i + 1)
                      << std::setw(static_cast<int>(width) + 2) << clip(printable(t.lexeme), width)
                      << std::setw(13) << tokenTypeName(t.type)
                      << std::setw(6) << t.line << t.column << "\n";
        }
        if (tokenCount == 0) std::cout << "  (no tokens)\n";
        std::cout << "\n";
    }

    std::map<std::string, int> perType;
    for (std::size_t i = 0; i < tokenCount; ++i) perType[tokenTypeName(tokens[i].type)]++;
    std::cout << "  Total tokens: " << tokenCount
              << "    Comments removed: " << lexer.commentCount() << "\n";
    if (!perType.empty()) {
        std::cout << "  By type: ";
        bool first = true;
        for (std::map<std::string, int>::const_iterator it = perType.begin(); it != perType.end(); ++it) {
            std::cout << (first ? "" : ", ") << it->first << "=" << it->second;
            first = false;
        }
        std::cout << "\n";
    }
    std::cout << "\n";
    if (lexErrors.empty()) {
        std::cout << "  Lexical errors: none\n";
    } else {
        std::cout << "  Lexical errors: " << lexErrors.size() << "\n";
        for (std::size_t i = 0; i < lexErrors.size(); ++i) {
            const LexicalError& e = lexErrors[i];
            std::cout << "    [L" << (i + 1) << "] Line " << e.line << ", Col " << e.column
                      << ": " << e.message << "\n";
            printCaret(lines, e.line, e.column);
        }
    }
    std::cout << "\n";

    // ---------------------------------------------------------- phase 2
    Parser parser(tokens);
    NodePtr tree = parser.parse();
    const std::vector<SyntaxError>& synErrors = parser.errors();
    const std::vector<StatementInfo>& stmts = parser.statements();

    std::cout << "PHASE 2: SYNTAX ANALYSIS\n" << kRule << "\n";
    if (stmts.empty()) {
        std::cout << "  (no statements)\n";
    } else {
        std::cout << "  " << std::left << std::setw(6) << "Line" << std::setw(34) << "Statement" << "Result\n";
        std::cout << "  " << std::string(6 + 34 + 13, '-') << "\n";
        for (std::size_t i = 0; i < stmts.size(); ++i) {
            std::string kind = std::string(static_cast<std::size_t>(stmts[i].depth) * 2, ' ') + stmts[i].kind;
            std::cout << "  " << std::left << std::setw(6) << stmts[i].line
                      << std::setw(34) << clip(kind, 33) << statusText(stmts[i].status) << "\n";
        }
    }
    std::cout << "\n";
    if (synErrors.empty()) {
        std::cout << "  Syntax errors: none\n";
    } else {
        std::cout << "  Syntax errors: " << synErrors.size() << "\n";
        for (std::size_t i = 0; i < synErrors.size(); ++i) {
            const SyntaxError& e = synErrors[i];
            std::cout << "    [S" << (i + 1) << "] Line " << e.line << ", Col " << e.column
                      << ": " << e.message << "\n";
            printCaret(lines, e.line, e.column);
        }
    }
    std::cout << "\n";

    if (opt.showTree) {
        std::cout << "SYNTAX TREE\n" << kRule << "\n";
        printTree(*tree, "", true, true);
        std::cout << "\n";
    }

    // ---------------------------------------------------------- result
    bool ok = lexErrors.empty() && synErrors.empty();
    std::cout << "FINAL RESULT\n" << kRule << "\n"
              << "  Tokens: " << tokenCount
              << "  |  Statements: " << stmts.size()
              << "  |  Lexical errors: " << lexErrors.size()
              << "  |  Syntax errors: " << synErrors.size() << "\n\n";
    if (ok) {
        std::cout << "  >>> Syntax Valid\n";
    } else {
        std::cout << (synErrors.empty()
                          ? "  >>> Lexical Error: the source contains invalid tokens ("
                          : "  >>> Syntax Error: the source does not follow the grammar (")
                  << lexErrors.size() << " lexical, " << synErrors.size() << " syntax error"
                  << (synErrors.size() == 1 ? "" : "s") << ")\n";
    }
    std::cout << kTitle << "\n";
    return ok;
}

void printHelp() {
    std::cout <<
        "Mini compiler front-end: lexical and syntax analyzer\n\n"
        "Usage:\n"
        "  minicc [options] <file>    analyze a source file\n"
        "  minicc [options] -         analyze source read from standard input\n"
        "  minicc [options]           interactive mode (type statements at the prompt)\n\n"
        "Options:\n"
        "  -t, --tree     also print the syntax tree\n"
        "  -q, --quiet    do not print the token table\n"
        "  -j, --json     output machine-readable JSON report\n"
        "  -h, --help     show this help\n\n"
        "Exit status: 0 = valid, 1 = lexical/syntax errors found, 2 = usage or file error\n";
}

// Net count of unclosed '{' and '(' in a line, ignoring strings, chars and comments.
int openBrackets(const std::string& text, bool& inBlockComment) {
    int depth = 0;
    for (std::size_t i = 0; i < text.size(); ++i) {
        char c = text[i];
        if (inBlockComment) {
            if (c == '*' && i + 1 < text.size() && text[i + 1] == '/') { inBlockComment = false; ++i; }
            continue;
        }
        if (c == '/' && i + 1 < text.size() && text[i + 1] == '/') break;
        if (c == '/' && i + 1 < text.size() && text[i + 1] == '*') { inBlockComment = true; ++i; continue; }
        if (c == '"' || c == '\'') {
            char q = c;
            for (++i; i < text.size() && text[i] != q; ++i) if (text[i] == '\\') ++i;
            continue;
        }
        if (c == '{' || c == '(') ++depth;
        else if (c == '}' || c == ')') --depth;
    }
    return depth;
}

int interactive(const Options& opt) {
    std::cout << "Mini compiler front-end - interactive mode\n"
              << "Type a statement, e.g.   int a = 5 + 3;\n"
              << "Blocks may span several lines; input continues until brackets are closed.\n"
              << "Type 'exit' to quit.\n\n";
    int run = 0;
    for (;;) {
        std::cout << "minicc> " << std::flush;
        std::string line;
        if (!std::getline(std::cin, line)) { std::cout << "\n"; break; }
        if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
        if (line == "exit" || line == "quit") break;
        if (line.find_first_not_of(" \t") == std::string::npos) continue;

        std::string source = line + "\n";
        bool inComment = false;
        int depth = openBrackets(line, inComment);
        while ((depth > 0 || inComment) && std::cout << "   ...> " << std::flush && std::getline(std::cin, line)) {
            if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
            source += line + "\n";
            depth += openBrackets(line, inComment);
        }
        std::ostringstream name;
        name << "<interactive input " << ++run << ">";
        std::cout << "\n";
        analyze(source, name.str(), opt);
        std::cout << "\n";
    }
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    Options opt;
    std::string file;
    bool haveFile = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-t" || arg == "--tree")       opt.showTree = true;
        else if (arg == "-q" || arg == "--quiet") opt.showTokens = false;
        else if (arg == "-j" || arg == "--json")  opt.jsonOutput = true;
        else if (arg == "-h" || arg == "--help")  { printHelp(); return 0; }
        else if (arg.size() > 1 && arg[0] == '-') {
            std::cerr << "minicc: unknown option '" << arg << "' (try --help)\n";
            return 2;
        } else if (haveFile) {
            std::cerr << "minicc: only one input file may be given\n";
            return 2;
        } else {
            file = arg;
            haveFile = true;
        }
    }

    if (!haveFile) return interactive(opt);

    std::string source;
    if (file == "-") {
        std::ostringstream buf;
        buf << std::cin.rdbuf();
        source = buf.str();
        file = "<standard input>";
    } else {
        std::ifstream in(file.c_str(), std::ios::in | std::ios::binary);
        if (!in) {
            std::cerr << "minicc: cannot open file '" << file << "'\n";
            return 2;
        }
        std::ostringstream buf;
        buf << in.rdbuf();
        source = buf.str();
    }
    if (opt.jsonOutput) {
        return analyzeJson(source) ? 0 : 1;
    }
    return analyze(source, file, opt) ? 0 : 1;
}
