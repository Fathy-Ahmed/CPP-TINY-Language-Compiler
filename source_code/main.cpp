#include <windows.h>
#include <commdlg.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <vector>
#include <memory>
#include <iostream>

enum class ScannerTokenType {
    IF_KW, THEN_KW, ELSE_KW, END_KW, REPEAT_KW, UNTIL_KW, READ_KW, WRITE_KW,
    ADDOP, SUBOP, MULOP, DIVOP,
    COMPARISIONOP,
    ASSIGNMENTOP,
    SEMICOLON, LPAREN, RPAREN, COMMA,
    NUMBER, ID, STRING_LITERAL,
    ENDOFFILE, UNKNOWN
};

struct Token {
    std::string lexeme;
    ScannerTokenType type;
    int line;
};

static std::map<std::string, ScannerTokenType> reservedWords = {
    {"if", ScannerTokenType::IF_KW},
    {"then", ScannerTokenType::THEN_KW},
    {"else", ScannerTokenType::ELSE_KW},
    {"end", ScannerTokenType::END_KW},
    {"repeat", ScannerTokenType::REPEAT_KW},
    {"until", ScannerTokenType::UNTIL_KW},
    {"read", ScannerTokenType::READ_KW},
    {"write", ScannerTokenType::WRITE_KW}
};

static const char* kExampleSource = "";

std::string tokenName(ScannerTokenType t) {
    switch (t) {
    case ScannerTokenType::IF_KW: return "IF_KW (reserved word)";
    case ScannerTokenType::THEN_KW: return "THEN_KW (reserved word)";
    case ScannerTokenType::ELSE_KW: return "ELSE_KW (reserved word)";
    case ScannerTokenType::END_KW: return "END_KW (reserved word)";
    case ScannerTokenType::REPEAT_KW: return "REPEAT_KW (reserved word)";
    case ScannerTokenType::UNTIL_KW: return "UNTIL_KW (reserved word)";
    case ScannerTokenType::READ_KW: return "READ_KW (reserved word)";
    case ScannerTokenType::WRITE_KW: return "WRITE_KW (reserved word)";
    case ScannerTokenType::ADDOP: return "ADDOP (arithmetic operator)";
    case ScannerTokenType::SUBOP: return "SUBOP (arithmetic operator)";
    case ScannerTokenType::MULOP: return "MULOP (arithmetic operator)";
    case ScannerTokenType::DIVOP: return "DIVOP (arithmetic operator)";
    case ScannerTokenType::COMPARISIONOP: return "COMPARISIONOP (comparison operator)";
    case ScannerTokenType::ASSIGNMENTOP: return "ASSIGNMENTOP (assignment operator)";
    case ScannerTokenType::SEMICOLON: return "SEMICOLON (symbol)";
    case ScannerTokenType::LPAREN: return "LPAREN (punctuation)";
    case ScannerTokenType::RPAREN: return "RPAREN (punctuation)";
    case ScannerTokenType::COMMA: return "COMMA (symbol)";
    case ScannerTokenType::NUMBER: return "NUMBER (number)";
    case ScannerTokenType::ID: return "ID (identifier)";
    case ScannerTokenType::STRING_LITERAL: return "STRING_LITERAL (string)";
    case ScannerTokenType::ENDOFFILE: return "EOF";
    case ScannerTokenType::UNKNOWN: return "UNKNOWN (error)";
    default: return "?";
    }
}

std::vector<Token> scan(const std::string& source, std::vector<std::string>& errors) {
    std::vector<Token> tokens;
    int pos = 0;
    int line = 1;
    const int n = static_cast<int>(source.size());

    auto peek = [&](int offset = 0) -> char {
        const int i = pos + offset;
        return (i < n) ? source[i] : '\0';
        };

    auto advance = [&]() -> char {
        char c = source[pos++];
        if (c == '\n') {
            line++;
        }
        return c;
        };

    while (pos < n) {
        const char c = peek();

        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance();
            continue;
        }

        if (c == '{') {
            advance();
            const int startLine = line;
            bool closed = false;
            while (pos < n) {
                const char ch = advance();
                if (ch == '{') {
                    errors.push_back("Line " + std::to_string(line) +
                        ": Nested comments are not allowed.");
                }
                if (ch == '}') {
                    closed = true;
                    break;
                }
            }
            if (!closed) {
                errors.push_back("Line " + std::to_string(startLine) +
                    ": Unterminated comment.");
            }
            continue;
        }

        if (c == '"') {
            advance();
            std::string lit;
            const int startLine = line;
            bool closed = false;
            while (pos < n) {
                const char ch = advance();
                if (ch == '"') {
                    closed = true;
                    break;
                }
                if (ch == '\n') {
                    break;
                }
                lit += ch;
            }
            if (!closed) {
                errors.push_back("Line " + std::to_string(startLine) +
                    ": Unterminated string literal.");
            }
            else {
                tokens.push_back({ "\"" + lit + "\"", ScannerTokenType::STRING_LITERAL, startLine });
            }
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(c))) {
            std::string num;
            const int startLine = line;

            while (pos < n && std::isdigit(static_cast<unsigned char>(peek()))) {
                num += advance();
            }

            // Detect invalid identifiers starting with digits like 2r or 855x
            if (pos < n && std::isalpha(static_cast<unsigned char>(peek()))) {
                while (pos < n && std::isalnum(static_cast<unsigned char>(peek()))) {
                    num += advance();
                }

                errors.push_back("Line " + std::to_string(startLine) +
                    ": Invalid identifier '" + num +
                    "' (identifiers cannot start with digits).");

                tokens.push_back({ num, ScannerTokenType::UNKNOWN, startLine });
            }
            else {
                tokens.push_back({ num, ScannerTokenType::NUMBER, startLine });
            }

            continue;
        }



        if (std::isalpha(static_cast<unsigned char>(c))) {
            std::string word;
            const int startLine = line;
            while (pos < n && std::isalnum(static_cast<unsigned char>(peek()))) {
                word += advance();
            }

            std::string lower = word;
            std::transform(lower.begin(), lower.end(), lower.begin(),
                [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });

            const auto it = reservedWords.find(lower);
            const ScannerTokenType tt = (it != reservedWords.end()) ? it->second : ScannerTokenType::ID;
            tokens.push_back({ word, tt, startLine });
            continue;
        }

        if (c == ':') {
            const int startLine = line;
            advance();
            if (peek() == '=') {
                advance();
                tokens.push_back({ ":=", ScannerTokenType::ASSIGNMENTOP, startLine });
            }
            else {
                errors.push_back("Line " + std::to_string(startLine) +
                    ": Unexpected character ':' (did you mean ':='?).");
                tokens.push_back({ ":", ScannerTokenType::UNKNOWN, startLine });
            }
            continue;
        }

        const int startLine = line;
        advance();
        switch (c) {
        case '+': tokens.push_back({ "+", ScannerTokenType::ADDOP, startLine }); break;
        case '-': tokens.push_back({ "-", ScannerTokenType::SUBOP, startLine }); break;
        case '*': tokens.push_back({ "*", ScannerTokenType::MULOP, startLine }); break;
        case '/': tokens.push_back({ "/", ScannerTokenType::DIVOP, startLine }); break;
        case '=': tokens.push_back({ "=", ScannerTokenType::COMPARISIONOP, startLine }); break;
        case '<': tokens.push_back({ "<", ScannerTokenType::COMPARISIONOP, startLine }); break;
        case ';': tokens.push_back({ ";", ScannerTokenType::SEMICOLON, startLine }); break;
        case '(': tokens.push_back({ "(", ScannerTokenType::LPAREN, startLine }); break;
        case ')': tokens.push_back({ ")", ScannerTokenType::RPAREN, startLine }); break;
        case ',': tokens.push_back({ ",", ScannerTokenType::COMMA, startLine }); break;
        default:
            errors.push_back("Line " + std::to_string(startLine) +
                ": Unknown character '" + std::string(1, c) + "'.");
            tokens.push_back({ std::string(1, c), ScannerTokenType::UNKNOWN, startLine });
            break;
        }
    }

    tokens.push_back({ "EOF", ScannerTokenType::ENDOFFILE, line });
    return tokens;
}

// ------------------ Parser / AST (recursive-descent) ------------------

struct ASTNode {
    std::string kind;
    Token token; // relevant token (for terminals or location)
    std::vector<std::shared_ptr<ASTNode>> children;
    std::string value;
    ASTNode(const std::string& k) : kind(k), token{ "", ScannerTokenType::UNKNOWN, 0 }, value() {}
};

class Parser {
public:
    Parser(const std::vector<Token>& tokens, std::vector<std::string>& errors)
        : tokens(tokens), errors(errors), pos(0) {
    }

    std::shared_ptr<ASTNode> parseProgram() {
        auto root = std::make_shared<ASTNode>("program");
        auto stmts = parseStatementList();
        if (stmts) root->children.push_back(stmts);
        if (current().type != ScannerTokenType::ENDOFFILE) {
            errors.push_back("Syntax Error (Line " + std::to_string(current().line) + "): Unexpected token '" + current().lexeme + "' at end of program.");
        }
        return root;
    }

private:
    const std::vector<Token>& tokens;
    std::vector<std::string>& errors;
    size_t pos;

    Token current() const {
        if (pos < tokens.size()) return tokens[pos];
        return Token{ "", ScannerTokenType::ENDOFFILE, 0 };
    }

    Token advance() {
        if (pos < tokens.size()) return tokens[pos++];
        return Token{ "", ScannerTokenType::ENDOFFILE, 0 };
    }

    bool match(ScannerTokenType t) {
        if (current().type == t) { advance(); return true; }
        return false;
    }

    bool expect(ScannerTokenType t, const std::string& context) {
        if (current().type == t) { advance(); return true; }
        errors.push_back("Syntax Error (Line " + std::to_string(current().line) + "): Expected " + tokenName(t) + " in " + context + " but found '" + current().lexeme + "'.");
        return false;
    }

    void skipToSync() {
        while (current().type != ScannerTokenType::SEMICOLON &&
            current().type != ScannerTokenType::ENDOFFILE &&
            current().type != ScannerTokenType::END_KW &&
            current().type != ScannerTokenType::UNTIL_KW) {
            advance();
        }
        if (current().type == ScannerTokenType::SEMICOLON) advance();
    }

    std::shared_ptr<ASTNode> parseStatementList() {
        auto node = std::make_shared<ASTNode>("statement_list");
        auto stmt = parseStatement();
        if (!stmt) return node; // empty statement list
        node->children.push_back(stmt);

        while (current().type == ScannerTokenType::SEMICOLON) {
            advance(); // consume ';'
            auto s = parseStatement();
            if (s) node->children.push_back(s);
            else {
                skipToSync();
            }
        }
        return node;
    }

    std::shared_ptr<ASTNode> parseStatement() {
        switch (current().type) {
        case ScannerTokenType::IF_KW:
            return parseIfStatement();
        case ScannerTokenType::REPEAT_KW:
            return parseRepeatStatement();
        case ScannerTokenType::READ_KW:
            return parseReadStatement();
        case ScannerTokenType::WRITE_KW:
            return parseWriteStatement();
        case ScannerTokenType::ID:
            return parseAssignStatement();
        default:
            errors.push_back("Syntax Error (Line " + std::to_string(current().line) + "): Unexpected token '" + current().lexeme + "' in statement.");
            skipToSync();
            return nullptr;
        }
    }

    std::shared_ptr<ASTNode> parseIfStatement() {
        const Token ifTok = advance(); // IF
        auto node = std::make_shared<ASTNode>("if_stmt");
        node->token = ifTok;

        auto cond = parseCondition();
        if (cond) node->children.push_back(cond);

        if (!expect(ScannerTokenType::THEN_KW, "if statement")) {
            skipToSync();
            return node;
        }

        auto thenList = parseStatementList();
        if (thenList) node->children.push_back(thenList);

        if (current().type == ScannerTokenType::ELSE_KW) {
            advance();
            auto elseList = parseStatementList();
            if (elseList) node->children.push_back(elseList);
        }

        if (!expect(ScannerTokenType::END_KW, "if statement end")) {
            skipToSync();
        }
        return node;
    }

    std::shared_ptr<ASTNode> parseRepeatStatement() {
        const Token repTok = advance(); // REPEAT
        auto node = std::make_shared<ASTNode>("repeat_stmt");
        node->token = repTok;

        auto body = parseStatementList();
        if (body) node->children.push_back(body);

        if (!expect(ScannerTokenType::UNTIL_KW, "repeat statement")) {
            skipToSync();
            return node;
        }

        auto cond = parseCondition();
        if (cond) node->children.push_back(cond);
        return node;
    }

    std::shared_ptr<ASTNode> parseReadStatement() {
        const Token readTok = advance();
        auto node = std::make_shared<ASTNode>("read_stmt");
        node->token = readTok;

        if (!expect(ScannerTokenType::ID, "read statement (identifier)")) {
            skipToSync();
            return node;
        }
        node->children.push_back(std::make_shared<ASTNode>("id"));

        while (current().type == ScannerTokenType::COMMA) {
            advance();
            if (!expect(ScannerTokenType::ID, "read statement (identifier after comma)")) {
                skipToSync();
                break;
            }
            node->children.push_back(std::make_shared<ASTNode>("id"));
        }
        return node;
    }

    std::shared_ptr<ASTNode> parseWriteStatement() {
        const Token writeTok = advance();
        auto node = std::make_shared<ASTNode>("write_stmt");
        node->token = writeTok;

        auto e = parseExpression();
        if (e) node->children.push_back(e);

        while (current().type == ScannerTokenType::COMMA) {
            advance();
            auto expr = parseExpression();
            if (expr) node->children.push_back(expr);
            else { skipToSync(); break; }
        }
        return node;
    }

    std::shared_ptr<ASTNode> parseAssignStatement() {
        const Token idTok = advance(); // ID
        auto node = std::make_shared<ASTNode>("assign_stmt");
        node->token = idTok;

        if (!expect(ScannerTokenType::ASSIGNMENTOP, "assignment")) {
            skipToSync();
            return node;
        }

        auto expr = parseExpression();
        if (expr) node->children.push_back(expr);
        return node;
    }

    std::shared_ptr<ASTNode> parseExpression() {
        auto left = parseTerm();
        while (current().type == ScannerTokenType::ADDOP || current().type == ScannerTokenType::SUBOP) {
            Token op = advance();
            auto node = std::make_shared<ASTNode>("binary_expr");
            node->token = op;
            node->children.push_back(left);
            auto right = parseTerm();
            node->children.push_back(right ? right : std::make_shared<ASTNode>("error_expr"));
            left = node;
        }
        return left;
    }

    std::shared_ptr<ASTNode> parseTerm() {
        auto left = parseFactor();
        while (current().type == ScannerTokenType::MULOP || current().type == ScannerTokenType::DIVOP) {
            Token op = advance();
            auto node = std::make_shared<ASTNode>("binary_term");
            node->token = op;
            node->children.push_back(left);
            auto right = parseFactor();
            node->children.push_back(right ? right : std::make_shared<ASTNode>("error_factor"));
            left = node;
        }
        return left;
    }

    std::shared_ptr<ASTNode> parseFactor() {
        const Token tok = current();
        if (tok.type == ScannerTokenType::NUMBER || tok.type == ScannerTokenType::ID || tok.type == ScannerTokenType::STRING_LITERAL) {
            advance();
            auto node = std::make_shared<ASTNode>("factor");
            node->token = tok;
            node->value = tok.lexeme;
            return node;
        }
        if (tok.type == ScannerTokenType::LPAREN) {
            advance();
            auto e = parseExpression();
            if (!expect(ScannerTokenType::RPAREN, "parenthesized expression")) {
                skipToSync();
            }
            return e;
        }
        errors.push_back("Syntax Error (Line " + std::to_string(tok.line) + "): Unexpected factor '" + tok.lexeme + "'.");
        advance();
        return nullptr;
    }

    std::shared_ptr<ASTNode> parseCondition() {
        auto left = parseExpression();
        if (current().type == ScannerTokenType::COMPARISIONOP) {
            Token op = advance();
            auto node = std::make_shared<ASTNode>("condition");
            node->token = op;
            node->children.push_back(left);
            auto right = parseExpression();
            node->children.push_back(right);
            return node;
        }
        errors.push_back("Syntax Error (Line " + std::to_string(current().line) + "): Expected comparison operator in condition.");
        return nullptr;
    }
};

static void printAST(const std::shared_ptr<ASTNode>& node, std::ostringstream& out, const std::string& indent = "") {
    if (!node) return;
    out << indent << node->kind;
    if (!node->value.empty()) out << " (" << node->value << ")";
    if (node->token.line > 0) out << " [line " << node->token.line << "]";
    out << "\r\n";
    for (const auto& c : node->children) printAST(c, out, indent + "  ");
}


std::wstring toWide(const std::string& value) {
    if (value.empty()) {
        return L"";
    }

    const int count = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    std::wstring buffer(count, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, &buffer[0], count);
    buffer.pop_back();
    std::wstring result = buffer;
    return result;
}

std::string toUtf8(const std::wstring& value) {
    if (value.empty()) {
        return "";
    }

    const int count = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    std::string buffer(count, '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, &buffer[0], count, nullptr, nullptr);
    buffer.pop_back();
    std::string result = buffer;
    return result;
}

std::wstring getWindowTextString(HWND hwnd) {
    const int length = GetWindowTextLengthW(hwnd);
    if (length <= 0) {
        return L"";
    }

    std::wstring buffer(length + 1, L'\0');
    GetWindowTextW(hwnd, &buffer[0], length + 1);
    buffer.resize(length);
    return buffer;
}

// forward declaration for helper used by buildReport
static int extractErrorLineNumber(const std::string& s);


std::string buildReport(const std::string& source, int* firstSyntaxErrorLine = nullptr) {
    std::vector<std::string> lexicalErrors;
    const std::vector<Token> tokens = scan(source, lexicalErrors);
    std::vector<std::string> syntaxErrors;
    Parser parser(tokens, syntaxErrors);
    auto ast = parser.parseProgram();

    int kwCount = 0;
    int idCount = 0;
    int numCount = 0;
    int opCount = 0;
    int symCount = 0;
    int errCount = 0;

    std::ostringstream out;
    out << "TINY Language Scanner Report\r\n";
    out << "============================================================\r\n\r\n";
    out << "Source Code\r\n";
    out << "-----------\r\n";
    out << source << "\r\n";
    if (!source.empty() && source.back() != '\n' && source.back() != '\r') {
        out << "\r\n";
    }

    out << "\r\nToken Table\r\n";
    out << "-----------\r\n";
    out << std::left << std::setw(8) << "Line"
        << std::setw(24) << "Lexeme"
        << "Token Type\r\n";
    out << std::string(70, '-') << "\r\n";

    for (const auto& token : tokens) {
        if (token.type == ScannerTokenType::ENDOFFILE) {
            continue;
        }

        out << std::left << std::setw(8) << token.line
            << std::setw(24) << token.lexeme
            << tokenName(token.type) << "\r\n";

        switch (token.type) {
        case ScannerTokenType::IF_KW:
        case ScannerTokenType::THEN_KW:
        case ScannerTokenType::ELSE_KW:
        case ScannerTokenType::END_KW:
        case ScannerTokenType::REPEAT_KW:
        case ScannerTokenType::UNTIL_KW:
        case ScannerTokenType::READ_KW:
        case ScannerTokenType::WRITE_KW:
            kwCount++;
            break;
        case ScannerTokenType::ID:
            idCount++;
            break;
        case ScannerTokenType::NUMBER:
            numCount++;
            break;
        case ScannerTokenType::ADDOP:
        case ScannerTokenType::SUBOP:
        case ScannerTokenType::MULOP:
        case ScannerTokenType::DIVOP:
        case ScannerTokenType::COMPARISIONOP:
        case ScannerTokenType::ASSIGNMENTOP:
            opCount++;
            break;
        case ScannerTokenType::SEMICOLON:
        case ScannerTokenType::LPAREN:
        case ScannerTokenType::RPAREN:
        case ScannerTokenType::COMMA:
        case ScannerTokenType::STRING_LITERAL:
            symCount++;
            break;
        case ScannerTokenType::UNKNOWN:
            errCount++;
            break;
        default:
            break;
        }
    }

    out << std::string(70, '-') << "\r\n\r\n";
    out << "Statistics\r\n";
    out << "----------\r\n";
    out << "Keywords    : " << kwCount << "\r\n";
    out << "Identifiers : " << idCount << "\r\n";
    out << "Numbers     : " << numCount << "\r\n";
    out << "Operators   : " << opCount << "\r\n";
    out << "Symbols     : " << symCount << "\r\n";
    out << "Unknown tokens: " << errCount << "\r\n";
    out << "Lexical Errors: " << static_cast<int>(lexicalErrors.size()) << "\r\n";
    out << "Syntax Errors : " << static_cast<int>(syntaxErrors.size()) << "\r\n";
    out << "Total tokens: " << static_cast<int>(tokens.size()) - 1 << " (excluding EOF)\r\n\r\n";

    out << "Parse Tree\r\n";
    out << "----------\r\n";
    std::ostringstream astOut;
    printAST(ast, astOut);
    out << astOut.str() << "\r\n";

    out << "Syntax Errors\r\n";
    out << "-------------\r\n";
    if (syntaxErrors.empty()) {
        out << "No syntax errors found.\r\n";
        if (firstSyntaxErrorLine) *firstSyntaxErrorLine = 0;
    }
    else {
        for (const auto& err : syntaxErrors) out << "* " << err << "\r\n";
        if (firstSyntaxErrorLine) *firstSyntaxErrorLine = extractErrorLineNumber(syntaxErrors.front());
    }

    out << "\r\nLexical Errors\r\n";
    out << "--------------\r\n";
    if (lexicalErrors.empty()) {
        out << "No lexical errors found.\r\n";
    }
    else {
        for (const auto& error : lexicalErrors) {
            out << "* " << error << "\r\n";
        }
    }

    return out.str();
}

constexpr int IDC_SOURCE = 101;
constexpr int IDC_OUTPUT = 102;
constexpr int IDC_SCAN = 103;
constexpr int IDC_LOAD = 104;
constexpr int IDC_CLEAR = 105;

void resizeControls(HWND hwnd) {
    RECT rect{};
    GetClientRect(hwnd, &rect);

    const int margin = 12;
    const int buttonWidth = 120;
    const int buttonHeight = 32;
    const int gap = 8;
    const int top = margin;

    const int totalButtonWidth = (buttonWidth * 3) + (gap * 2);
    const int rightAlignedButtonsLeft = rect.right - margin - totalButtonWidth;
    HWND source = GetDlgItem(hwnd, IDC_SOURCE);
    HWND output = GetDlgItem(hwnd, IDC_OUTPUT);
    HWND scanBtn = GetDlgItem(hwnd, IDC_SCAN);
    HWND loadBtn = GetDlgItem(hwnd, IDC_LOAD);
    HWND clearBtn = GetDlgItem(hwnd, IDC_CLEAR);

    MoveWindow(source, margin, top + 28, rect.right - (margin * 2), (rect.bottom - 88) / 2, TRUE);
    MoveWindow(scanBtn, rightAlignedButtonsLeft, top, buttonWidth, buttonHeight, TRUE);
    MoveWindow(loadBtn, rightAlignedButtonsLeft + (buttonWidth + gap), top, buttonWidth, buttonHeight, TRUE);
    MoveWindow(clearBtn, rightAlignedButtonsLeft + 2 * (buttonWidth + gap), top, buttonWidth, buttonHeight, TRUE);

    RECT sourceRect{};
    GetWindowRect(source, &sourceRect);
    MapWindowPoints(HWND_DESKTOP, hwnd, reinterpret_cast<LPPOINT>(&sourceRect), 2);
    const int outputTop = sourceRect.bottom + 36;
    MoveWindow(output, margin, outputTop, rect.right - (margin * 2), rect.bottom - outputTop - margin, TRUE);

    InvalidateRect(hwnd, nullptr, TRUE);
}

void setOutputText(HWND hwnd, const std::string& text) {
    SetWindowTextW(GetDlgItem(hwnd, IDC_OUTPUT), toWide(text).c_str());
}

static int extractErrorLineNumber(const std::string& s) {
    const std::string key = "Line ";
    const auto p = s.find(key);
    if (p == std::string::npos) return 0;
    size_t i = p + key.size();
    int val = 0;
    bool found = false;
    while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) {
        found = true;
        val = val * 10 + (s[i] - '0');
        ++i;
    }
    return found ? val : 0;
}

static void highlightErrorLine(HWND hwnd, int line) {
    if (line <= 0) return;
    HWND source = GetDlgItem(hwnd, IDC_SOURCE);
    std::wstring text = getWindowTextString(source);
    if (text.empty()) return;

    int curLine = 1;
    int start = -1;
    int end = -1;
    for (int i = 0; i < (int)text.size(); ++i) {
        if (curLine == line) {
            start = i;
            int j = i;
            while (j < (int)text.size() && text[j] != L'\n' && text[j] != L'\r') ++j;
            end = j;
            break;
        }
        if (text[i] == L'\n') ++curLine;
    }

    if (start == -1) return;
    if (end <= start) end = start + 1;

    SendMessageW(source, EM_SETSEL, (WPARAM)start, (LPARAM)end);
    SendMessageW(source, EM_SCROLLCARET, 0, 0);
    SetFocus(source);
}

void runScanFromEditor(HWND hwnd) {
    const std::wstring sourceWide = getWindowTextString(GetDlgItem(hwnd, IDC_SOURCE));
    const std::string source = toUtf8(sourceWide);
    if (source.empty()) {
        MessageBoxW(hwnd, L"Please enter or load TINY source code first.", L"No Source", MB_OK | MB_ICONINFORMATION);
        return;
    }

    int firstErrorLine = 0;
    std::string report = buildReport(source, &firstErrorLine);
    setOutputText(hwnd, report);
    if (firstErrorLine > 0) {
        highlightErrorLine(hwnd, firstErrorLine);
    }
}

void loadFileIntoEditor(HWND hwnd) {
    wchar_t filePath[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter = L"Text Files\0*.txt;*.tiny;*.tny;*.cpp;*.h\0All Files\0*.*\0";
    ofn.lpstrTitle = L"Open Source File";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

    if (!GetOpenFileNameW(&ofn)) {
        return;
    }

    std::ifstream file(toUtf8(filePath), std::ios::binary);
    if (!file) {
        MessageBoxW(hwnd, L"Could not open the selected file.", L"File Error", MB_OK | MB_ICONERROR);
        return;
    }

    std::ostringstream buffer;
    buffer << file.rdbuf();
    SetWindowTextW(GetDlgItem(hwnd, IDC_SOURCE), toWide(buffer.str()).c_str());
    setOutputText(hwnd, "Source file loaded. Press \"Scan Source\" to analyze it.");
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        const HFONT guiFont = static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));

        CreateWindowW(L"STATIC", L"Scanner Input", WS_CHILD | WS_VISIBLE,
            12, 12, 200, 20, hwnd, nullptr, nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Scan Source", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_SCAN), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Load File", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_LOAD), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Clear", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_CLEAR), nullptr, nullptr);

        HWND source = CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL |
            ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_SOURCE), nullptr, nullptr);

        CreateWindowW(L"STATIC", L"Scanner Output", WS_CHILD | WS_VISIBLE,
            12, 12, 200, 20, hwnd, nullptr, nullptr, nullptr);

        CreateWindowExW(
            WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL |
            ES_LEFT | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | ES_WANTRETURN,
            0, 0, 0, 0, hwnd, reinterpret_cast<HMENU>(IDC_OUTPUT), nullptr, nullptr);

        HFONT largeFont = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        SendMessageW(GetDlgItem(hwnd, IDC_SOURCE), WM_SETFONT, reinterpret_cast<WPARAM>(largeFont), TRUE);
        SendMessageW(GetDlgItem(hwnd, IDC_OUTPUT), WM_SETFONT, reinterpret_cast<WPARAM>(largeFont), TRUE);
        for (int id : {IDC_SCAN, IDC_LOAD, IDC_CLEAR}) {
            SendMessageW(GetDlgItem(hwnd, id), WM_SETFONT, reinterpret_cast<WPARAM>(guiFont), TRUE);
        }

        SetWindowTextW(source, L"");
        setOutputText(hwnd, "Paste TINY source code or load a file, then click \"Scan Source\".");
        resizeControls(hwnd);
        return 0;
    }

    case WM_SIZE:
        resizeControls(hwnd);
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDC_SCAN:
            runScanFromEditor(hwnd);
            return 0;
        case IDC_LOAD:
            loadFileIntoEditor(hwnd);
            return 0;
        case IDC_CLEAR:
            SetWindowTextW(GetDlgItem(hwnd, IDC_SOURCE), L"");
            SetWindowTextW(GetDlgItem(hwnd, IDC_OUTPUT), L"");
            return 0;
        default:
            return 0;
        }

    case WM_PAINT: {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rect{};
        GetClientRect(hwnd, &rect);

        RECT sourceLabelRect{ 12, 12, rect.right - 12, 30 };
        DrawTextW(hdc, L"Scanner Input", -1, &sourceLabelRect, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

        HWND source = GetDlgItem(hwnd, IDC_SOURCE);
        RECT sourceRect{};
        GetWindowRect(source, &sourceRect);
        MapWindowPoints(HWND_DESKTOP, hwnd, reinterpret_cast<LPPOINT>(&sourceRect), 2);

        RECT outputLabelRect{ 12, sourceRect.bottom + 10, rect.right - 12, sourceRect.bottom + 30 };
        DrawTextW(hdc, L"Scanner Output", -1, &outputLabelRect, DT_LEFT | DT_SINGLELINE | DT_VCENTER);

        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// If TEST_CONSOLE is defined, build a console test harness instead of the GUI.
#ifdef TEST_CONSOLE
int main() {
    std::vector<std::string> tests = {
        // valid program
        "read x; if x < 10 then write x end",
        // missing THEN
        "if x < 10 write x end",
        // unterminated string (lexical)
        "write \"hello",
        // identifier starting with digit
        "2abc := 5;"
    };

    for (size_t i = 0; i < tests.size(); ++i) {
        int firstLine = 0;
        std::string report = buildReport(tests[i], &firstLine);
        std::cout << "--- Test " << i + 1 << " ---\n";
        std::cout << tests[i] << "\n\n";
        std::cout << report << "\n\n";
    }
    return 0;
}
#else
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    const wchar_t* className = L"TinyScannerGuiWindow";

    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = className;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0, className, L"TINY Language Lexical Scanner",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 1100, 760,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd) {
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}

#endif
