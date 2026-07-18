// Lexer implementation for ToyC

#include "Token.h"
#include <cctype>
#include <unordered_map>

namespace toyc {

namespace {

// Keyword map
const std::unordered_map<std::string, TokenKind> KEYWORDS = {
    // Types
    {"int", TokenKind::KwInt},
    {"float", TokenKind::KwFloat},
    {"bool", TokenKind::KwBool},
    {"char", TokenKind::KwChar},
    {"void", TokenKind::KwVoid},
    {"struct", TokenKind::KwStruct},
    
    // Control flow
    {"if", TokenKind::KwIf},
    {"else", TokenKind::KwElse},
    {"while", TokenKind::KwWhile},
    {"for", TokenKind::KwFor},
    {"return", TokenKind::KwReturn},
    {"break", TokenKind::KwBreak},
    {"continue", TokenKind::KwContinue},
    
    // Other
    {"extern", TokenKind::KwExtern},
    {"sizeof", TokenKind::KwSizeof},
};

} // anonymous namespace

std::optional<TokenKind> keywordKind(const std::string& text) {
    auto it = KEYWORDS.find(text);
    if (it != KEYWORDS.end()) return it->second;
    return std::nullopt;
}

class Lexer {
public:
    explicit Lexer(std::string source, std::string filename = "<input>")
        : source_(std::move(source)), filename_(std::move(filename)) {
        tokens_.reserve(source_.size() / 4);
    }
    
    std::vector<Token> tokenize() {
        while (peek() != '\0') {
            skipWhitespaceAndComments();
            if (peek() == '\0') break;
            
            SourceLocation start = currentLocation();
            char c = advance();
            
            switch (c) {
                // Single-char tokens
                case '(': addToken(TokenKind::LParen); break;
                case ')': addToken(TokenKind::RParen); break;
                case '{': addToken(TokenKind::LBrace); break;
                case '}': addToken(TokenKind::RBrace); break;
                case '[': addToken(TokenKind::LBracket); break;
                case ']': addToken(TokenKind::RBracket); break;
                case ',': addToken(TokenKind::Comma); break;
                case ';': addToken(TokenKind::Semicolon); break;
                case ':': addToken(TokenKind::Colon); break;
                case '.': addToken(TokenKind::Dot); break;
                case '?': addToken(TokenKind::Question); break;
                case '#': addToken(TokenKind::Hash); break;
                case '~': addToken(TokenKind::Tilde); break;
                
                // Multi-char tokens
                case '+': lexPlus(); break;
                case '-': lexMinus(); break;
                case '*': lexStar(); break;
                case '/': lexSlash(); break;
                case '%': lexPercent(); break;
                case '=': lexEqual(); break;
                case '!': lexExclaim(); break;
                case '<': lexLess(); break;
                case '>': lexGreater(); break;
                case '&': lexAmp(); break;
                case '|': lexPipe(); break;
                case '^': addToken(TokenKind::Caret); break;
                
                // String/char literals
                case '"': lexString(); break;
                case '\'': lexChar(); break;
                
                default:
                    if (std::isdigit(c)) {
                        lexNumber(c);
                    } else if (std::isalpha(c) || c == '_') {
                        lexIdentifierOrKeyword(c);
                    } else {
                        // Unknown character
                        addToken(TokenKind::EndOfFile); // placeholder
                        // In real implementation, report error
                    }
                    break;
            }
        }
        
        addToken(TokenKind::EndOfFile);
        return std::move(tokens_);
    }

private:
    std::string source_;
    std::string filename_;
    size_t pos_ = 0;
    int line_ = 1;
    int column_ = 1;
    std::vector<Token> tokens_;
    
    char peek(size_t offset = 0) const {
        if (pos_ + offset >= source_.size()) return '\0';
        return source_[pos_ + offset];
    }
    
    char advance() {
        if (pos_ >= source_.size()) return '\0';
        char c = source_[pos_++];
        if (c == '\n') {
            line_++;
            column_ = 1;
        } else {
            column_++;
        }
        return c;
    }
    
    SourceLocation currentLocation() const {
        return {filename_, line_, column_};
    }
    
    void addToken(TokenKind kind, std::string text = "") {
        if (text.empty()) text = std::string(1, peek(-1));
        tokens_.emplace_back(kind, std::move(text), currentLocation());
    }
    
    void skipWhitespaceAndComments() {
        while (true) {
            char c = peek();
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                advance();
            } else if (c == '/' && peek(1) == '/') {
                // Line comment
                while (peek() != '\n' && peek() != '\0') advance();
            } else if (c == '/' && peek(1) == '*') {
                // Block comment
                advance(); advance(); // consume /*
                while (!(peek() == '*' && peek(1) == '/') && peek() != '\0') {
                    advance();
                }
                if (peek() != '\0') { advance(); advance(); } // consume */
            } else {
                break;
            }
        }
    }
    
    void lexPlus() {
        if (peek() == '+') { advance(); addToken(TokenKind::PlusPlus); }
        else if (peek() == '=') { advance(); addToken(TokenKind::PlusEqual); }
        else { addToken(TokenKind::Plus); }
    }
    
    void lexMinus() {
        if (peek() == '-') { advance(); addToken(TokenKind::MinusMinus); }
        else if (peek() == '=') { advance(); addToken(TokenKind::MinusEqual); }
        else if (peek() == '>') { advance(); addToken(TokenKind::Arrow); }
        else { addToken(TokenKind::Minus); }
    }
    
    void lexStar() {
        if (peek() == '=') { advance(); addToken(TokenKind::StarEqual); }
        else { addToken(TokenKind::Star); }
    }
    
    void lexSlash() {
        if (peek() == '=') { advance(); addToken(TokenKind::SlashEqual); }
        else { addToken(TokenKind::Slash); }
    }
    
    void lexPercent() {
        if (peek() == '=') { advance(); addToken(TokenKind::PercentEqual); }
        else { addToken(TokenKind::Percent); }
    }
    
    void lexEqual() {
        if (peek() == '=') { advance(); addToken(TokenKind::EqualEqual); }
        else { addToken(TokenKind::Equal); }
    }
    
    void lexExclaim() {
        if (peek() == '=') { advance(); addToken(TokenKind::NotEqual); }
        else { addToken(TokenKind::Exclaim); }
    }
    
    void lexLess() {
        if (peek() == '=') { advance(); addToken(TokenKind::LessEqual); }
        else if (peek() == '<') { advance(); 
            if (peek() == '=') { advance(); addToken(TokenKind::LessLess); } // <<=
            else { addToken(TokenKind::LessLess); }
        }
        else { addToken(TokenKind::Less); }
    }
    
    void lexGreater() {
        if (peek() == '=') { advance(); addToken(TokenKind::GreaterEqual); }
        else if (peek() == '>') { advance();
            if (peek() == '=') { advance(); addToken(TokenKind::GreaterGreater); } // >>=
            else { addToken(TokenKind::GreaterGreater); }
        }
        else { addToken(TokenKind::Greater); }
    }
    
    void lexAmp() {
        if (peek() == '&') { advance(); addToken(TokenKind::AmpAmp); }
        else if (peek() == '=') { advance(); addToken(TokenKind::Amp); } // &= not in our set
        else { addToken(TokenKind::Amp); }
    }
    
    void lexPipe() {
        if (peek() == '|') { advance(); addToken(TokenKind::PipePipe); }
        else { addToken(TokenKind::Pipe); }
    }
    
    void lexNumber(char first) {
        std::string text(1, first);
        bool isFloat = false;
        
        while (std::isdigit(peek())) {
            text += advance();
        }
        
        if (peek() == '.' && std::isdigit(peek(1))) {
            isFloat = true;
            text += advance(); // consume '.'
            while (std::isdigit(peek())) {
                text += advance();
            }
        }
        
        // Exponent (optional)
        if (peek() == 'e' || peek() == 'E') {
            isFloat = true;
            text += advance();
            if (peek() == '+' || peek() == '-') text += advance();
            while (std::isdigit(peek())) text += advance();
        }
        
        if (isFloat) {
            double val = std::stod(text);
            Token tok = Token::makeFloat(val, text, currentLocation());
            tokens_.push_back(std::move(tok));
        } else {
            long long val = std::stoll(text);
            Token tok = Token::makeInteger(val, text, currentLocation());
            tokens_.push_back(std::move(tok));
        }
    }
    
    void lexIdentifierOrKeyword(char first) {
        std::string text(1, first);
        while (std::isalnum(peek()) || peek() == '_') {
            text += advance();
        }
        
        if (auto kw = keywordKind(text)) {
            addToken(*kw, text);
        } else {
            Token tok = Token::makeIdentifier(text, currentLocation());
            tokens_.push_back(std::move(tok));
        }
    }
    
    void lexString() {
        std::string value;
        advance(); // consume opening "
        
        while (peek() != '"' && peek() != '\0' && peek() != '\n') {
            if (peek() == '\\') {
                advance();
                char esc = advance();
                switch (esc) {
                    case 'n': value += '\n'; break;
                    case 't': value += '\t'; break;
                    case 'r': value += '\r'; break;
                    case '\\': value += '\\'; break;
                    case '"': value += '"'; break;
                    case '0': value += '\0'; break;
                    default: value += esc; break;
                }
            } else {
                value += advance();
            }
        }
        
        if (peek() == '"') advance(); // consume closing "
        
        std::string text = "\"" + value + "\"";
        Token tok = Token::makeString(value, text, currentLocation());
        tokens_.push_back(std::move(tok));
    }
    
    void lexChar() {
        advance(); // consume opening '
        
        char value = '\0';
        if (peek() == '\\') {
            advance();
            char esc = advance();
            switch (esc) {
                case 'n': value = '\n'; break;
                case 't': value = '\t'; break;
                case 'r': value = '\r'; break;
                case '\\': value = '\\'; break;
                case '\'': value = '\''; break;
                case '0': value = '\0'; break;
                default: value = esc; break;
            }
        } else {
            value = advance();
        }
        
        if (peek() == '\'') advance(); // consume closing '
        
        std::string text = "'" + std::string(1, value) + "'";
        Token tok = Token::makeChar(value, text, currentLocation());
        tokens_.push_back(std::move(tok));
    }
};

std::vector<Token> tokenize(std::string source, std::string filename) {
    Lexer lexer(std::move(source), std::move(filename));
    return lexer.tokenize();
}

} // namespace toyc