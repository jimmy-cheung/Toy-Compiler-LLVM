// Token definitions for ToyC language

#pragma once

#include <string>
#include <variant>
#include <optional>

namespace toyc {

struct SourceLocation {
    std::string filename;
    int line = 1;
    int column = 1;
    
    std::string toString() const {
        return filename + ":" + std::to_string(line) + ":" + std::to_string(column);
    }
};

enum class TokenKind {
    // End of file
    EndOfFile,
    
    // Identifiers & Literals
    Identifier,
    IntegerLiteral,
    FloatLiteral,
    StringLiteral,
    CharLiteral,
    
    // Keywords - Types
    KwInt,
    KwFloat,
    KwBool,
    KwChar,
    KwVoid,
    KwStruct,
    
    // Keywords - Control Flow
    KwIf,
    KwElse,
    KwWhile,
    KwFor,
    KwReturn,
    KwBreak,
    KwContinue,
    
    // Keywords - Other
    KwExtern,
    KwSizeof,
    
    // Operators
    Plus,           // +
    Minus,          // -
    Star,           // *
    Slash,          // /
    Percent,        // %
    
    PlusPlus,       // ++
    MinusMinus,     // --
    
    // Assignment
    Equal,          // =
    PlusEqual,      // +=
    MinusEqual,     // -=
    StarEqual,      // *=
    SlashEqual,     // /=
    PercentEqual,   // %=
    
    // Comparison
    EqualEqual,     // ==
    NotEqual,       // !=
    Less,           // <
    LessEqual,      // <=
    Greater,        // >
    GreaterEqual,   // >=
    
    // Logical
    AmpAmp,         // &&
    PipePipe,       // ||
    Exclaim,        // !
    
    // Bitwise
    Amp,            // &
    Pipe,           // |
    Caret,          // ^
    Tilde,          // ~
    LessLess,       // <<
    GreaterGreater, // >>
    
    // Punctuation
    LParen,         // (
    RParen,         // )
    LBrace,         // {
    RBrace,         // }
    LBracket,       // [
    RBracket,       // ]
    Comma,          // ,
    Semicolon,      // ;
    Colon,          // :
    Dot,            // .
    Arrow,          // ->
    Question,       // ?
    
    // Preprocessor (simplified)
    Hash,           // #
};

struct Token {
    TokenKind kind;
    std::string text;           // Raw text
    SourceLocation location;    // Source location
    
    // Literal values (only valid for certain token kinds)
    std::variant<std::monostate, long long, double, std::string, char> value;
    
    Token() = default;
    Token(TokenKind k, std::string t, SourceLocation loc)
        : kind(k), text(std::move(t)), location(std::move(loc)) {}
    
    // Factory methods
    static Token make(TokenKind k, std::string t, SourceLocation loc) {
        return Token(k, std::move(t), std::move(loc));
    }
    
    static Token makeIdentifier(std::string name, SourceLocation loc) {
        Token tok = make(TokenKind::Identifier, std::move(name), std::move(loc));
        tok.value = tok.text;
        return tok;
    }
    
    static Token makeInteger(long long val, std::string text, SourceLocation loc) {
        Token tok = make(TokenKind::IntegerLiteral, std::move(text), std::move(loc));
        tok.value = val;
        return tok;
    }
    
    static Token makeFloat(double val, std::string text, SourceLocation loc) {
        Token tok = make(TokenKind::FloatLiteral, std::move(text), std::move(loc));
        tok.value = val;
        return tok;
    }
    
    static Token makeString(std::string val, std::string text, SourceLocation loc) {
        Token tok = make(TokenKind::StringLiteral, std::move(text), std::move(loc));
        tok.value = std::move(val);
        return tok;
    }
    
    static Token makeChar(char val, std::string text, SourceLocation loc) {
        Token tok = make(TokenKind::CharLiteral, std::move(text), std::move(loc));
        tok.value = val;
        return tok;
    }
    
    // Helpers
    bool is(TokenKind k) const { return kind == k; }
    bool isOneOf(std::initializer_list<TokenKind> kinds) const {
        return std::find(kinds.begin(), kinds.end(), kind) != kinds.end();
    }
    
    std::string kindName() const;
    std::string toString() const;
};

// Keyword lookup
std::optional<TokenKind> keywordKind(const std::string& text);

} // namespace toyc