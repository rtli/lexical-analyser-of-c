#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

// ======================== Token 定义 ========================

enum class TokenType {
    Keyword,
    Identifier,
    Integer,
    Float,
    String,
    Character,
    Operator,
    Delimiter,
    Comment,
    Preprocessor,
    Error,
    EndOfFile
};

struct Token {
    TokenType type;
    std::string value;
    int line;
};

static const char* tokenTypeName(TokenType t) {
    switch (t) {
        case TokenType::Keyword:      return "Keyword";
        case TokenType::Identifier:   return "Identifier";
        case TokenType::Integer:      return "Integer";
        case TokenType::Float:        return "Float";
        case TokenType::String:       return "String";
        case TokenType::Character:    return "Character";
        case TokenType::Operator:     return "Operator";
        case TokenType::Delimiter:    return "Delimiter";
        case TokenType::Comment:      return "Comment";
        case TokenType::Preprocessor: return "Preprocessor";
        case TokenType::Error:        return "Error";
        case TokenType::EndOfFile:    return "EOF";
        default:                      return "Unknown";
    }
}

// ======================== Lexer 类 ========================

class Lexer {
public:
    explicit Lexer(const std::string& source)
        : src_(source), pos_(0), line_(1) {}

    std::vector<Token> tokenize() {
        std::vector<Token> tokens;
        while (pos_ < src_.size()) {
            skipWhitespace();
            if (pos_ >= src_.size()) break;

            char c = peek();

            // 预处理指令
            if (c == '#') {
                tokens.push_back(readPreprocessor());
            }
            // 注释
            else if (c == '/' && pos_ + 1 < src_.size() &&
                     (src_[pos_ + 1] == '/' || src_[pos_ + 1] == '*')) {
                tokens.push_back(readComment());
            }
            // 字符串
            else if (c == '"') {
                tokens.push_back(readString());
            }
            // 字符字面量
            else if (c == '\'') {
                tokens.push_back(readCharLiteral());
            }
            // 数字
            else if (isdigit((unsigned char)c) || (c == '.' && pos_ + 1 < src_.size() && isdigit((unsigned char)src_[pos_ + 1]))) {
                tokens.push_back(readNumber());
            }
            // 标识符 / 关键字
            else if (isalpha((unsigned char)c) || c == '_') {
                tokens.push_back(readIdentifierOrKeyword());
            }
            // 运算符 / 分隔符
            else {
                tokens.push_back(readOperatorOrDelimiter());
            }
        }
        tokens.push_back({TokenType::EndOfFile, "", line_});
        return tokens;
    }

private:
    std::string src_;
    size_t pos_;
    int line_;

    // C 语言关键字集合
    static const std::unordered_set<std::string>& keywords() {
        static const std::unordered_set<std::string> kw = {
            "auto", "break", "case", "char", "const", "continue",
            "default", "do", "double", "else", "enum", "extern",
            "float", "for", "goto", "if", "inline", "int", "long",
            "register", "restrict", "return", "short", "signed",
            "sizeof", "static", "struct", "switch", "typedef",
            "union", "unsigned", "void", "volatile", "while",
            "_Bool", "_Complex", "_Imaginary"
        };
        return kw;
    }

    char peek() const { return src_[pos_]; }

    char advance() {
        char c = src_[pos_++];
        if (c == '\n') line_++;
        return c;
    }

    bool match(char expected) {
        if (pos_ < src_.size() && src_[pos_] == expected) {
            advance();
            return true;
        }
        return false;
    }

    void skipWhitespace() {
        while (pos_ < src_.size()) {
            char c = src_[pos_];
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                advance();
            } else {
                break;
            }
        }
    }

    // ---- 预处理指令 ----
    Token readPreprocessor() {
        int startLine = line_;
        std::string val;
        while (pos_ < src_.size() && src_[pos_] != '\n') {
            // 处理续行符
            if (src_[pos_] == '\\' && pos_ + 1 < src_.size() && src_[pos_ + 1] == '\n') {
                val += advance(); // '\'
                val += advance(); // '\n'
                continue;
            }
            val += advance();
        }
        return {TokenType::Preprocessor, val, startLine};
    }

    // ---- 注释 ----
    Token readComment() {
        int startLine = line_;
        std::string val;
        val += advance(); // 第一个 '/'
        if (peek() == '/') {
            // 单行注释
            val += advance();
            while (pos_ < src_.size() && src_[pos_] != '\n') {
                val += advance();
            }
        } else {
            // 多行注释 /* ... */
            val += advance(); // '*'
            bool closed = false;
            while (pos_ < src_.size()) {
                if (src_[pos_] == '*' && pos_ + 1 < src_.size() && src_[pos_ + 1] == '/') {
                    val += advance(); // '*'
                    val += advance(); // '/'
                    closed = true;
                    break;
                }
                val += advance();
            }
            if (!closed) {
                return {TokenType::Error, "Unterminated comment starting", startLine};
            }
        }
        return {TokenType::Comment, val, startLine};
    }

    // ---- 字符串字面量 ----
    Token readString() {
        int startLine = line_;
        std::string val;
        advance(); // 跳过开头的 '"'
        while (pos_ < src_.size() && src_[pos_] != '"') {
            if (src_[pos_] == '\\' && pos_ + 1 < src_.size()) {
                val += advance(); // '\'
                val += advance(); // 转义字符
            } else if (src_[pos_] == '\n') {
                return {TokenType::Error, "Unterminated string literal", startLine};
            } else {
                val += advance();
            }
        }
        if (pos_ >= src_.size()) {
            return {TokenType::Error, "Unterminated string literal", startLine};
        }
        advance(); // 跳过结尾的 '"'
        return {TokenType::String, val, startLine};
    }

    // ---- 字符字面量 ----
    Token readCharLiteral() {
        int startLine = line_;
        std::string val;
        advance(); // 跳过 '\''
        while (pos_ < src_.size() && src_[pos_] != '\'') {
            if (src_[pos_] == '\\' && pos_ + 1 < src_.size()) {
                val += advance();
                val += advance();
            } else {
                val += advance();
            }
        }
        if (pos_ >= src_.size()) {
            return {TokenType::Error, "Unterminated character literal", startLine};
        }
        advance(); // 跳过结尾的 '\''
        return {TokenType::Character, val, startLine};
    }

    // ---- 数字字面量 ----
    Token readNumber() {
        int startLine = line_;
        std::string val;
        bool isFloat = false;

        // 0x / 0b / 0 开头
        if (peek() == '0' && pos_ + 1 < src_.size()) {
            char next = src_[pos_ + 1];
            if (next == 'x' || next == 'X') {
                val += advance(); val += advance(); // "0x"
                while (pos_ < src_.size() && isxdigit((unsigned char)src_[pos_])) {
                    val += advance();
                }
                readNumberSuffix(val);
                return {TokenType::Integer, val, startLine};
            }
            if (next == 'b' || next == 'B') {
                val += advance(); val += advance(); // "0b"
                while (pos_ < src_.size() && (src_[pos_] == '0' || src_[pos_] == '1')) {
                    val += advance();
                }
                readNumberSuffix(val);
                return {TokenType::Integer, val, startLine};
            }
        }

        // 整数 / 浮点数
        while (pos_ < src_.size() && isdigit((unsigned char)src_[pos_])) {
            val += advance();
        }

        // 小数部分
        if (pos_ < src_.size() && src_[pos_] == '.') {
            isFloat = true;
            val += advance();
            while (pos_ < src_.size() && isdigit((unsigned char)src_[pos_])) {
                val += advance();
            }
        }

        // 指数部分
        if (pos_ < src_.size() && (src_[pos_] == 'e' || src_[pos_] == 'E')) {
            isFloat = true;
            val += advance();
            if (pos_ < src_.size() && (src_[pos_] == '+' || src_[pos_] == '-')) {
                val += advance();
            }
            while (pos_ < src_.size() && isdigit((unsigned char)src_[pos_])) {
                val += advance();
            }
        }

        readNumberSuffix(val);
        return {isFloat ? TokenType::Float : TokenType::Integer, val, startLine};
    }

    void readNumberSuffix(std::string& val) {
        // u/U, l/L, ll/LL, f/F
        while (pos_ < src_.size()) {
            char c = src_[pos_];
            if (c == 'u' || c == 'U' || c == 'l' || c == 'L' || c == 'f' || c == 'F') {
                val += advance();
            } else {
                break;
            }
        }
    }

    // ---- 标识符 / 关键字 ----
    Token readIdentifierOrKeyword() {
        int startLine = line_;
        std::string val;
        while (pos_ < src_.size() && (isalnum((unsigned char)src_[pos_]) || src_[pos_] == '_')) {
            val += advance();
        }
        if (keywords().count(val)) {
            return {TokenType::Keyword, val, startLine};
        }
        return {TokenType::Identifier, val, startLine};
    }

    // ---- 运算符 / 分隔符 ----
    Token readOperatorOrDelimiter() {
        int startLine = line_;
        char c = advance();

        // 分隔符（单字符）
        if (c == '(' || c == ')' || c == '[' || c == ']' ||
            c == '{' || c == '}' || c == ';' || c == ',') {
            return {TokenType::Delimiter, std::string(1, c), startLine};
        }

        // 多字符运算符匹配（贪心）
        std::string op(1, c);
        switch (c) {
            case '+':
                if (match('+')) op += '+';
                else if (match('=')) op += '=';
                break;
            case '-':
                if (match('-')) op += '-';
                else if (match('=')) op += '=';
                else if (match('>')) op += '>';
                break;
            case '*':
                if (match('=')) op += '=';
                break;
            case '/':
                if (match('=')) op += '=';
                break;
            case '%':
                if (match('=')) op += '=';
                break;
            case '=':
                if (match('=')) op += '=';
                break;
            case '!':
                if (match('=')) op += '=';
                break;
            case '<':
                if (match('<')) {
                    op += '<';
                    if (match('=')) op += '=';
                } else if (match('=')) {
                    op += '=';
                }
                break;
            case '>':
                if (match('>')) {
                    op += '>';
                    if (match('=')) op += '=';
                } else if (match('=')) {
                    op += '=';
                }
                break;
            case '&':
                if (match('&')) op += '&';
                else if (match('=')) op += '=';
                break;
            case '|':
                if (match('|')) op += '|';
                else if (match('=')) op += '=';
                break;
            case '^':
                if (match('=')) op += '=';
                break;
            case '~':
            case '?':
            case ':':
            case '.':
                if (c == '.' && pos_ + 1 < src_.size() && src_[pos_] == '.' && src_[pos_ + 1] == '.') {
                    advance(); advance();
                    op = "...";
                }
                break;
            default:
                return {TokenType::Error, std::string("Unexpected character: ") + c, startLine};
        }
        return {TokenType::Operator, op, startLine};
    }
};

// ======================== 输出与统计 ========================

struct Statistics {
    int keywords = 0;
    int identifiers = 0;
    int integers = 0;
    int floats = 0;
    int strings = 0;
    int characters = 0;
    int operators = 0;
    int delimiters = 0;
    int comments = 0;
    int preprocessors = 0;
    int errors = 0;
};

static void outputTokens(const std::vector<Token>& tokens, std::ostream& out) {
    Statistics stats;
    for (const auto& tok : tokens) {
        if (tok.type == TokenType::EndOfFile) break;
        out << "< " << tokenTypeName(tok.type)
            << ", Line=" << tok.line
            << ", Value=\"" << tok.value << "\" >" << std::endl;

        switch (tok.type) {
            case TokenType::Keyword:      stats.keywords++; break;
            case TokenType::Identifier:   stats.identifiers++; break;
            case TokenType::Integer:      stats.integers++; break;
            case TokenType::Float:        stats.floats++; break;
            case TokenType::String:       stats.strings++; break;
            case TokenType::Character:    stats.characters++; break;
            case TokenType::Operator:     stats.operators++; break;
            case TokenType::Delimiter:    stats.delimiters++; break;
            case TokenType::Comment:      stats.comments++; break;
            case TokenType::Preprocessor: stats.preprocessors++; break;
            case TokenType::Error:        stats.errors++; break;
            default: break;
        }
    }

    int totalLines = 1;
    for (const auto& tok : tokens) {
        if (tok.line > totalLines) totalLines = tok.line;
    }

    out << "\n========== Statistics ==========\n";
    out << "Total Lines:       " << totalLines << "\n";
    out << "Keywords:          " << stats.keywords << "\n";
    out << "Identifiers:       " << stats.identifiers << "\n";
    out << "Integers:          " << stats.integers << "\n";
    out << "Floats:            " << stats.floats << "\n";
    out << "Strings:           " << stats.strings << "\n";
    out << "Characters:        " << stats.characters << "\n";
    out << "Operators:         " << stats.operators << "\n";
    out << "Delimiters:        " << stats.delimiters << "\n";
    out << "Comments:          " << stats.comments << "\n";
    out << "Preprocessors:     " << stats.preprocessors << "\n";
    if (stats.errors > 0) {
        out << "Errors:            " << stats.errors << "\n";
    }
}

// ======================== 主函数 ========================

int main(int argc, char* argv[]) {
    std::string inputFile = "program.c";
    std::string outputFile = "tokens.txt";

    if (argc >= 2) inputFile = argv[1];
    if (argc >= 3) outputFile = argv[2];

    // 读取源文件
    std::ifstream fin(inputFile, std::ios::binary);
    if (!fin.is_open()) {
        std::cerr << "Error: Cannot open file \"" << inputFile << "\"" << std::endl;
        return 1;
    }
    std::stringstream ss;
    ss << fin.rdbuf();
    fin.close();
    std::string source = ss.str();

    // 词法分析
    Lexer lexer(source);
    std::vector<Token> tokens = lexer.tokenize();

    // 输出结果
    std::ofstream fout(outputFile, std::ios::out | std::ios::trunc);
    if (!fout.is_open()) {
        std::cerr << "Error: Cannot open output file \"" << outputFile << "\"" << std::endl;
        return 1;
    }
    outputTokens(tokens, fout);
    fout.close();

    // 同时输出到控制台
    outputTokens(tokens, std::cout);

    std::cout << "\nOutput written to: " << outputFile << std::endl;
    return 0;
}
