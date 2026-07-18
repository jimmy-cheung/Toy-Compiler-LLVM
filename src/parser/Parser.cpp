// Parser implementation for ToyC

#include "ast/AST.h"
#include "lexer/Lexer.h"
#include <memory>
#include <vector>
#include <string>
#include <optional>
#include <stdexcept>
#include <iostream>

namespace toyc {

class Parser {
public:
    explicit Parser(std::vector<Token> tokens) : tokens_(std::move(tokens)), pos_(0) {}
    
    TranslationUnit parseTranslationUnit() {
        TranslationUnit tu;
        tu.filename = "<input>";
        
        while (!match(TokenKind::EndOfFile)) {
            try {
                if (auto decl = parseDeclaration()) {
                    tu.declarations.push_back(std::move(decl));
                }
            } catch (const ParseError& e) {
                tu.addError(e.what());
                synchronize();
            }
        }
        
        return tu;
    }

private:
    std::vector<Token> tokens_;
    size_t pos_ = 0;
    
    struct ParseError : std::runtime_error {
        explicit ParseError(const std::string& msg) : std::runtime_error(msg) {}
    };
    
    // ============================================================
    // Token stream helpers
    // ============================================================
    
    const Token& current() const { return tokens_[pos_]; }
    const Token& peek(size_t offset = 1) const { 
        if (pos_ + offset >= tokens_.size()) return tokens_.back();
        return tokens_[pos_ + offset]; 
    }
    const Token& previous() const { return tokens_[pos_ - 1]; }
    
    bool check(TokenKind kind) const { return current().is(kind); }
    bool match(TokenKind kind) {
        if (check(kind)) { pos_++; return true; }
        return false;
    }
    
    bool matchAny(std::initializer_list<TokenKind> kinds) {
        for (auto k : kinds) if (match(k)) return true;
        return false;
    }
    
    const Token& consume(TokenKind kind, const std::string& msg) {
        if (check(kind)) return tokens_[pos_++];
        throw error(msg);
    }
    
    ParseError error(const std::string& msg) {
        return ParseError(current().location.toString() + ": " + msg);
    }
    
    void synchronize() {
        while (!check(TokenKind::EndOfFile)) {
            if (previous().is(TokenKind::Semicolon)) return;
            switch (current().kind) {
                case TokenKind::KwInt: case TokenKind::KwFloat: case TokenKind::KwBool:
                case TokenKind::KwChar: case TokenKind::KwVoid: case TokenKind::KwStruct:
                case TokenKind::KwIf: case TokenKind::KwWhile: case TokenKind::KwFor:
                case TokenKind::KwReturn: case TokenKind::KwExtern:
                    return;
                default: break;
            }
            pos_++;
        }
    }
    
    // ============================================================
    // Declarations
    // ============================================================
    
    DeclPtr parseDeclaration() {
        if (match(TokenKind::KwExtern)) {
            return parseExternDeclaration();
        }
        if (match(TokenKind::KwStruct)) {
            return parseStructDeclaration();
        }
        if (matchAny({TokenKind::KwInt, TokenKind::KwFloat, TokenKind::KwBool, TokenKind::KwChar, TokenKind::KwVoid})) {
            // Type specifier found - could be var decl or function decl
            TokenKind typeKind = previous().kind;
            return parseVarOrFunctionDecl(typeKind);
        }
        throw error("Expected declaration");
    }
    
    DeclPtr parseExternDeclaration() {
        if (matchAny({TokenKind::KwInt, TokenKind::KwFloat, TokenKind::KwBool, TokenKind::KwChar, TokenKind::KwVoid})) {
            TokenKind retType = previous().kind;
            std::string name = consume(TokenKind::Identifier, "Expected function name").text;
            consume(TokenKind::LParen, "Expected '(' after function name");
            
            std::vector<std::pair<std::string, TypePtr>> params;
            if (!check(TokenKind::RParen)) {
                do {
                    TypePtr paramType = parseTypeSpecifier();
                    std::string paramName = consume(TokenKind::Identifier, "Expected parameter name").text;
                    params.emplace_back(paramName, paramType);
                } while (match(TokenKind::Comma));
            }
            consume(TokenKind::RParen, "Expected ')' after parameters");
            consume(TokenKind::Semicolon, "Expected ';' after extern declaration");
            
            TypePtr returnType = typeKindToType(retType, previous().location);
            auto func = std::make_unique<FunctionDecl>(name, returnType, std::move(params), nullptr, previous().location);
            func->isExtern = true;
            return func;
        }
        throw error("Expected type after extern");
    }
    
    DeclPtr parseStructDeclaration() {
        std::string name = consume(TokenKind::Identifier, "Expected struct name").text;
        SourceLocation loc = previous().location;
        
        if (match(TokenKind::Semicolon)) {
            // Forward declaration
            auto decl = std::make_unique<StructDecl>(name, std::vector<std::pair<std::string, TypePtr>>{}, loc);
            decl->isForwardDecl = true;
            return decl;
        }
        
        consume(TokenKind::LBrace, "Expected '{' after struct name");
        
        std::vector<std::pair<std::string, TypePtr>> fields;
        while (!check(TokenKind::RBrace) && !check(TokenKind::EndOfFile)) {
            TypePtr fieldType = parseTypeSpecifier();
            std::string fieldName = consume(TokenKind::Identifier, "Expected field name").text;
            consume(TokenKind::Semicolon, "Expected ';' after field");
            fields.emplace_back(fieldName, fieldType);
        }
        consume(TokenKind::RBrace, "Expected '}' after struct fields");
        consume(TokenKind::Semicolon, "Expected ';' after struct declaration");
        
        return std::make_unique<StructDecl>(name, std::move(fields), loc);
    }
    
    DeclPtr parseVarOrFunctionDecl(TokenKind typeKind) {
        TypePtr baseType = typeKindToType(typeKind, previous().location);
        
        // Handle pointers
        while (match(TokenKind::Star)) {
            baseType = Type::makePointer(baseType, previous().location);
        }
        
        std::string name = consume(TokenKind::Identifier, "Expected identifier").text;
        
        if (match(TokenKind::LParen)) {
            // Function declaration
            return parseFunctionDecl(name, baseType);
        } else {
            // Variable declaration
            return parseVarDecl(name, baseType);
        }
    }
    
    TypePtr parseTypeSpecifier() {
        if (!matchAny({TokenKind::KwInt, TokenKind::KwFloat, TokenKind::KwBool, TokenKind::KwChar, TokenKind::KwVoid})) {
            throw error("Expected type specifier");
        }
        TypePtr baseType = typeKindToType(previous().kind, previous().location);
        
        while (match(TokenKind::Star)) {
            baseType = Type::makePointer(baseType, previous().location);
        }
        
        return baseType;
    }
    
    TypePtr typeKindToType(TokenKind kind, SourceLocation loc) {
        switch (kind) {
            case TokenKind::KwInt: return Type::makeInt(loc);
            case TokenKind::KwFloat: return Type::makeFloat(loc);
            case TokenKind::KwBool: return Type::makeBool(loc);
            case TokenKind::KwChar: return Type::makeChar(loc);
            case TokenKind::KwVoid: return Type::makeVoid(loc);
            default: throw error("Invalid type kind");
        }
    }
    
    DeclPtr parseFunctionDecl(const std::string& name, TypePtr returnType) {
        std::vector<std::pair<std::string, TypePtr>> params;
        
        if (!check(TokenKind::RParen)) {
            do {
                TypePtr paramType = parseTypeSpecifier();
                std::string paramName = consume(TokenKind::Identifier, "Expected parameter name").text;
                params.emplace_back(paramName, paramType);
            } while (match(TokenKind::Comma));
        }
        consume(TokenKind::RParen, "Expected ')' after parameters");
        
        StmtPtr body = nullptr;
        if (match(TokenKind::LBrace)) {
            body = parseCompoundStmt();
        } else {
            consume(TokenKind::Semicolon, "Expected ';' or '{' after function declaration");
        }
        
        return std::make_unique<FunctionDecl>(name, returnType, std::move(params), std::move(body), previous().location);
    }
    
    DeclPtr parseVarDecl(const std::string& name, TypePtr type) {
        ExprPtr init = nullptr;
        if (match(TokenKind::Equal)) {
            init = parseExpression();
        }
        consume(TokenKind::Semicolon, "Expected ';' after variable declaration");
        return std::make_unique<VarDecl>(name, type, std::move(init), previous().location);
    }
    
    // ============================================================
    // Statements
    // ============================================================
    
    StmtPtr parseStatement() {
        if (match(TokenKind::LBrace)) {
            return parseCompoundStmt();
        }
        if (match(TokenKind::KwIf)) {
            return parseIfStmt();
        }
        if (match(TokenKind::KwWhile)) {
            return parseWhileStmt();
        }
        if (match(TokenKind::KwFor)) {
            return parseForStmt();
        }
        if (match(TokenKind::KwReturn)) {
            return parseReturnStmt();
        }
        if (match(TokenKind::KwBreak)) {
            consume(TokenKind::Semicolon, "Expected ';' after break");
            return std::make_unique<BreakStmt>(previous().location);
        }
        if (match(TokenKind::KwContinue)) {
            consume(TokenKind::Semicolon, "Expected ';' after continue");
            return std::make_unique<ContinueStmt>(previous().location);
        }
        if (match(TokenKind::Semicolon)) {
            return std::make_unique<NullStmt>(previous().location);
        }
        if (matchAny({TokenKind::KwInt, TokenKind::KwFloat, TokenKind::KwBool, TokenKind::KwChar, TokenKind::KwVoid})) {
            // Variable declaration statement
            TokenKind typeKind = previous().kind;
            TypePtr baseType = typeKindToType(typeKind, previous().location);
            while (match(TokenKind::Star)) baseType = Type::makePointer(baseType, previous().location);
            std::string name = consume(TokenKind::Identifier, "Expected variable name").text;
            ExprPtr init = nullptr;
            if (match(TokenKind::Equal)) init = parseExpression();
            consume(TokenKind::Semicolon, "Expected ';' after declaration");
            return std::make_unique<VarDecl>(name, baseType, std::move(init), previous().location);
        }
        
        // Expression statement
        ExprPtr expr = parseExpression();
        consume(TokenKind::Semicolon, "Expected ';' after expression");
        return std::make_unique<ExprStmt>(std::move(expr), previous().location);
    }
    
    StmtPtr parseCompoundStmt() {
        std::vector<StmtPtr> stmts;
        while (!check(TokenKind::RBrace) && !check(TokenKind::EndOfFile)) {
            stmts.push_back(parseStatement());
        }
        consume(TokenKind::RBrace, "Expected '}' after compound statement");
        return std::make_unique<CompoundStmt>(std::move(stmts), previous().location);
    }
    
    StmtPtr parseIfStmt() {
        consume(TokenKind::LParen, "Expected '(' after if");
        ExprPtr cond = parseExpression();
        consume(TokenKind::RParen, "Expected ')' after condition");
        StmtPtr thenStmt = parseStatement();
        StmtPtr elseStmt = nullptr;
        if (match(TokenKind::KwElse)) {
            elseStmt = parseStatement();
        }
        return std::make_unique<IfStmt>(std::move(cond), std::move(thenStmt), std::move(elseStmt), previous().location);
    }
    
    StmtPtr parseWhileStmt() {
        consume(TokenKind::LParen, "Expected '(' after while");
        ExprPtr cond = parseExpression();
        consume(TokenKind::RParen, "Expected ')' after condition");
        StmtPtr body = parseStatement();
        return std::make_unique<WhileStmt>(std::move(cond), std::move(body), previous().location);
    }
    
    StmtPtr parseForStmt() {
        consume(TokenKind::LParen, "Expected '(' after for");
        
        StmtPtr init = nullptr;
        if (!check(TokenKind::Semicolon)) {
            if (matchAny({TokenKind::KwInt, TokenKind::KwFloat, TokenKind::KwBool, TokenKind::KwChar, TokenKind::KwVoid})) {
                TokenKind typeKind = previous().kind;
                TypePtr baseType = typeKindToType(typeKind, previous().location);
                while (match(TokenKind::Star)) baseType = Type::makePointer(baseType, previous().location);
                std::string name = consume(TokenKind::Identifier, "Expected variable name").text;
                ExprPtr init_expr = nullptr;
                if (match(TokenKind::Equal)) init_expr = parseExpression();
                init = std::make_unique<VarDecl>(name, baseType, std::move(init_expr), previous().location);
            } else {
                ExprPtr expr = parseExpression();
                init = std::make_unique<ExprStmt>(std::move(expr), previous().location);
            }
        }
        consume(TokenKind::Semicolon, "Expected ';' after for init");
        
        ExprPtr cond = nullptr;
        if (!check(TokenKind::Semicolon)) {
            cond = parseExpression();
        }
        consume(TokenKind::Semicolon, "Expected ';' after for condition");
        
        ExprPtr step = nullptr;
        if (!check(TokenKind::RParen)) {
            step = parseExpression();
        }
        consume(TokenKind::RParen, "Expected ')' after for clauses");
        
        StmtPtr body = parseStatement();
        return std::make_unique<ForStmt>(std::move(init), std::move(cond), std::move(step), std::move(body), previous().location);
    }
    
    StmtPtr parseReturnStmt() {
        ExprPtr value = nullptr;
        if (!check(TokenKind::Semicolon)) {
            value = parseExpression();
        }
        consume(TokenKind::Semicolon, "Expected ';' after return");
        return std::make_unique<ReturnStmt>(std::move(value), previous().location);
    }
    
    // ============================================================
    // Expressions - Precedence Climbing
    // ============================================================
    
    ExprPtr parseExpression() {
        return parseAssignment();
    }
    
    ExprPtr parseAssignment() {
        ExprPtr left = parseTernary();
        
        if (matchAny({TokenKind::Equal, TokenKind::PlusEqual, TokenKind::MinusEqual,
                      TokenKind::StarEqual, TokenKind::SlashEqual, TokenKind::PercentEqual})) {
            TokenKind op = previous().kind;
            ExprPtr right = parseAssignment();
            
            BinaryOpExpr::Op binOp;
            switch (op) {
                case TokenKind::Equal: binOp = BinaryOpExpr::Op::Assign; break;
                case TokenKind::PlusEqual: binOp = BinaryOpExpr::Op::AddAssign; break;
                case TokenKind::MinusEqual: binOp = BinaryOpExpr::Op::SubAssign; break;
                case TokenKind::StarEqual: binOp = BinaryOpExpr::Op::MulAssign; break;
                case TokenKind::SlashEqual: binOp = BinaryOpExpr::Op::DivAssign; break;
                case TokenKind::PercentEqual: binOp = BinaryOpExpr::Op::ModAssign; break;
                default: throw error("Invalid assignment operator");
            }
            
            return std::make_unique<BinaryOpExpr>(binOp, std::move(left), std::move(right), previous().location);
        }
        
        return left;
    }
    
    ExprPtr parseTernary() {
        ExprPtr cond = parseLogicalOr();
        
        if (match(TokenKind::Question)) {
            ExprPtr thenExpr = parseExpression();
            consume(TokenKind::Colon, "Expected ':' in ternary operator");
            ExprPtr elseExpr = parseTernary();
            return std::make_unique<TernaryExpr>(std::move(cond), std::move(thenExpr), std::move(elseExpr), previous().location);
        }
        
        return cond;
    }
    
    ExprPtr parseLogicalOr() {
        ExprPtr left = parseLogicalAnd();
        while (match(TokenKind::PipePipe)) {
            left = std::make_unique<BinaryOpExpr>(BinaryOpExpr::Op::Or, std::move(left), parseLogicalAnd(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseLogicalAnd() {
        ExprPtr left = parseEquality();
        while (match(TokenKind::AmpAmp)) {
            left = std::make_unique<BinaryOpExpr>(BinaryOpExpr::Op::And, std::move(left), parseEquality(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseEquality() {
        ExprPtr left = parseComparison();
        while (matchAny({TokenKind::EqualEqual, TokenKind::NotEqual})) {
            TokenKind op = previous().kind;
            BinaryOpExpr::Op binOp = (op == TokenKind::EqualEqual) ? BinaryOpExpr::Op::Eq : BinaryOpExpr::Op::Ne;
            left = std::make_unique<BinaryOpExpr>(binOp, std::move(left), parseComparison(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseComparison() {
        ExprPtr left = parseBitwiseOr();
        while (matchAny({TokenKind::Less, TokenKind::LessEqual, TokenKind::Greater, TokenKind::GreaterEqual})) {
            TokenKind op = previous().kind;
            BinaryOpExpr::Op binOp;
            switch (op) {
                case TokenKind::Less: binOp = BinaryOpExpr::Op::Lt; break;
                case TokenKind::LessEqual: binOp = BinaryOpExpr::Op::Le; break;
                case TokenKind::Greater: binOp = BinaryOpExpr::Op::Gt; break;
                case TokenKind::GreaterEqual: binOp = BinaryOpExpr::Op::Ge; break;
                default: throw error("Invalid comparison operator");
            }
            left = std::make_unique<BinaryOpExpr>(binOp, std::move(left), parseBitwiseOr(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseBitwiseOr() {
        ExprPtr left = parseBitwiseXor();
        while (match(TokenKind::Pipe)) {
            left = std::make_unique<BinaryOpExpr>(BinaryOpExpr::Op::BitOr, std::move(left), parseBitwiseXor(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseBitwiseXor() {
        ExprPtr left = parseBitwiseAnd();
        while (match(TokenKind::Caret)) {
            left = std::make_unique<BinaryOpExpr>(BinaryOpExpr::Op::BitXor, std::move(left), parseBitwiseAnd(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseBitwiseAnd() {
        ExprPtr left = parseShift();
        while (match(TokenKind::Amp)) {
            left = std::make_unique<BinaryOpExpr>(BinaryOpExpr::Op::BitAnd, std::move(left), parseShift(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseShift() {
        ExprPtr left = parseAddSub();
        while (matchAny({TokenKind::LessLess, TokenKind::GreaterGreater})) {
            TokenKind op = previous().kind;
            BinaryOpExpr::Op binOp = (op == TokenKind::LessLess) ? BinaryOpExpr::Op::Shl : BinaryOpExpr::Op::Shr;
            left = std::make_unique<BinaryOpExpr>(binOp, std::move(left), parseAddSub(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseAddSub() {
        ExprPtr left = parseMulDiv();
        while (matchAny({TokenKind::Plus, TokenKind::Minus})) {
            TokenKind op = previous().kind;
            BinaryOpExpr::Op binOp = (op == TokenKind::Plus) ? BinaryOpExpr::Op::Add : BinaryOpExpr::Op::Sub;
            left = std::make_unique<BinaryOpExpr>(binOp, std::move(left), parseMulDiv(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseMulDiv() {
        ExprPtr left = parseUnary();
        while (matchAny({TokenKind::Star, TokenKind::Slash, TokenKind::Percent})) {
            TokenKind op = previous().kind;
            BinaryOpExpr::Op binOp;
            switch (op) {
                case TokenKind::Star: binOp = BinaryOpExpr::Op::Mul; break;
                case TokenKind::Slash: binOp = BinaryOpExpr::Op::Div; break;
                case TokenKind::Percent: binOp = BinaryOpExpr::Op::Mod; break;
                default: throw error("Invalid mul/div operator");
            }
            left = std::make_unique<BinaryOpExpr>(binOp, std::move(left), parseUnary(), previous().location);
        }
        return left;
    }
    
    ExprPtr parseUnary() {
        if (matchAny({TokenKind::Plus, TokenKind::Minus, TokenKind::Exclaim, TokenKind::Tilde,
                      TokenKind::PlusPlus, TokenKind::MinusMinus, TokenKind::Amp, TokenKind::Star})) {
            TokenKind op = previous().kind;
            UnaryOpExpr::Op uOp;
            switch (op) {
                case TokenKind::Plus: uOp = UnaryOpExpr::Op::Plus; break;
                case TokenKind::Minus: uOp = UnaryOpExpr::Op::Minus; break;
                case TokenKind::Exclaim: uOp = UnaryOpExpr::Op::Not; break;
                case TokenKind::Tilde: uOp = UnaryOpExpr::Op::BitNot; break;
                case TokenKind::PlusPlus: uOp = UnaryOpExpr::Op::PreInc; break;
                case TokenKind::MinusMinus: uOp = UnaryOpExpr::Op::PreDec; break;
                case TokenKind::Amp: uOp = UnaryOpExpr::Op::AddrOf; break;
                case TokenKind::Star: uOp = UnaryOpExpr::Op::Deref; break;
                default: throw error("Invalid unary operator");
            }
            ExprPtr operand = parseUnary();
            return std::make_unique<UnaryOpExpr>(uOp, std::move(operand), previous().location);
        }
        return parsePostfix();
    }
    
    ExprPtr parsePostfix() {
        ExprPtr left = parsePrimary();
        
        while (true) {
            if (match(TokenKind::LParen)) {
                // Function call
                std::vector<ExprPtr> args;
                if (!check(TokenKind::RParen)) {
                    do {
                        args.push_back(parseExpression());
                    } while (match(TokenKind::Comma));
                }
                consume(TokenKind::RParen, "Expected ')' after arguments");
                left = std::make_unique<CallExpr>(std::move(left), std::move(args), previous().location);
            } else if (match(TokenKind::LBracket)) {
                // Array access
                ExprPtr index = parseExpression();
                consume(TokenKind::RBracket, "Expected ']' after array index");
                left = std::make_unique<ArrayAccessExpr>(std::move(left), std::move(index), previous().location);
            } else if (match(TokenKind::Dot)) {
                // Member access
                std::string member = consume(TokenKind::Identifier, "Expected member name after '.'").text;
                left = std::make_unique<MemberAccessExpr>(std::move(left), member, false, previous().location);
            } else if (match(TokenKind::Arrow)) {
                // Pointer member access
                std::string member = consume(TokenKind::Identifier, "Expected member name after '->'").text;
                left = std::make_unique<MemberAccessExpr>(std::move(left), member, true, previous().location);
            } else if (match(TokenKind::PlusPlus)) {
                left = std::make_unique<UnaryOpExpr>(UnaryOpExpr::Op::PostInc, std::move(left), previous().location);
            } else if (match(TokenKind::MinusMinus)) {
                left = std::make_unique<UnaryOpExpr>(UnaryOpExpr::Op::PostDec, std::move(left), previous().location);
            } else {
                break;
            }
        }
        return left;
    }
    
    ExprPtr parsePrimary() {
        if (match(TokenKind::IntegerLiteral)) {
            return std::make_unique<IntegerLiteral>(
                std::get<long long>(previous().value), previous().location);
        }
        if (match(TokenKind::FloatLiteral)) {
            return std::make_unique<FloatLiteral>(
                std::get<double>(previous().value), previous().location);
        }
        if (match(TokenKind::StringLiteral)) {
            return std::make_unique<StringLiteral>(
                std::get<std::string>(previous().value), previous().location);
        }
        if (match(TokenKind::CharLiteral)) {
            return std::make_unique<CharLiteral>(
                std::get<char>(previous().value), previous().location);
        }
        if (match(TokenKind::Identifier)) {
            return std::make_unique<IdentifierExpr>(
                previous().text, previous().location);
        }
        if (match(TokenKind::KwSizeof)) {
            if (match(TokenKind::LParen)) {
                if (checkAny({TokenKind::KwInt, TokenKind::KwFloat, TokenKind::KwBool, TokenKind::KwChar, TokenKind::KwVoid})) {
                    // sizeof(type)
                    TokenKind typeKind = previous().kind;
                    TypePtr type = typeKindToType(typeKind, previous().location);
                    consume(TokenKind::RParen, "Expected ')' after type in sizeof");
                    return std::make_unique<SizeofTypeExpr>(std::move(type), previous().location);
                } else {
                    // sizeof(expr)
                    ExprPtr expr = parseExpression();
                    consume(TokenKind::RParen, "Expected ')' after expression in sizeof");
                    return std::make_unique<SizeofExpr>(std::move(expr), previous().location);
                }
            } else {
                // sizeof expr (without parens)
                ExprPtr expr = parseUnary();
                return std::make_unique<SizeofExpr>(std::move(expr), previous().location);
            }
        }
        if (match(TokenKind::LParen)) {
            // Could be cast or parenthesized expression
            size_t savedPos = pos_;
            if (checkAny({TokenKind::KwInt, TokenKind::KwFloat, TokenKind::KwBool, TokenKind::KwChar, TokenKind::KwVoid})) {
                // Try to parse as cast
                TokenKind typeKind = current().kind;
                TypePtr type = typeKindToType(typeKind, current().location);
                pos_++; // consume type
                while (match(TokenKind::Star)) type = Type::makePointer(type, previous().location);
                
                if (match(TokenKind::RParen)) {
                    // It's a cast
                    ExprPtr expr = parseUnary();
                    return std::make_unique<CastExpr>(std::move(type), std::move(expr), previous().location);
                }
            }
            // Not a cast, backtrack and parse as parenthesized expression
            pos_ = savedPos;
            ExprPtr expr = parseExpression();
            consume(TokenKind::RParen, "Expected ')' after expression");
            return expr;
        }
        
        throw error("Expected expression");
    }
    
    bool checkAny(std::initializer_list<TokenKind> kinds) {
        for (auto k : kinds) if (check(k)) return true;
        return false;
    }
};

} // namespace toyc