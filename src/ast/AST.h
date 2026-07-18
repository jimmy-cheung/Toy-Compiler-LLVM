// Parser for ToyC using recursive descent with precedence climbing

#pragma once

#include "lexer/Token.h"
#include <memory>
#include <vector>
#include <string>
#include <optional>
#include <variant>

namespace toyc {

// Forward declarations
struct Expr;
struct Stmt;
struct Decl;
struct Type;

using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using DeclPtr = std::unique_ptr<Decl>;
using TypePtr = std::unique_ptr<Type>;

// ============================================================
// Types
// ============================================================

struct Type {
    enum class Kind { Void, Int, Float, Bool, Char, Array, Struct, Pointer, Function } kind;
    SourceLocation location;
    
    // For arrays
    TypePtr elementType;
    int arraySize = -1;  // -1 = unknown/incomplete
    
    // For structs
    std::string structName;
    struct StructDef* structDef = nullptr;
    
    // For pointers
    TypePtr pointeeType;
    
    // For functions
    std::vector<TypePtr> paramTypes;
    TypePtr returnType;
    
    Type(Kind k, SourceLocation loc) : kind(k), location(std::move(loc)) {}
    virtual ~Type() = default;
    
    bool isVoid() const { return kind == Kind::Void; }
    bool isInteger() const { return kind == Kind::Int || kind == Kind::Char || kind == Kind::Bool; }
    bool isFloating() const { return kind == Kind::Float; }
    bool isArithmetic() const { return isInteger() || isFloating(); }
    bool isScalar() const { return isArithmetic() || kind == Kind::Pointer; }
    bool isArray() const { return kind == Kind::Array; }
    bool isStruct() const { return kind == Kind::Struct; }
    bool isPointer() const { return kind == Kind::Pointer; }
    bool isFunction() const { return kind == Kind::Function; }
    
    static TypePtr makeVoid(SourceLocation loc) { return std::make_unique<Type>(Kind::Void, std::move(loc)); }
    static TypePtr makeInt(SourceLocation loc) { return std::make_unique<Type>(Kind::Int, std::move(loc)); }
    static TypePtr makeFloat(SourceLocation loc) { return std::make_unique<Type>(Kind::Float, std::move(loc)); }
    static TypePtr makeBool(SourceLocation loc) { return std::make_unique<Type>(Kind::Bool, std::move(loc)); }
    static TypePtr makeChar(SourceLocation loc) { return std::make_unique<Type>(Kind::Char, std::move(loc)); }
    static TypePtr makeArray(TypePtr elem, int size, SourceLocation loc);
    static TypePtr makeStruct(std::string name, SourceLocation loc);
    static TypePtr makePointer(TypePtr pointee, SourceLocation loc);
    static TypePtr makeFunction(std::vector<TypePtr> params, TypePtr ret, SourceLocation loc);
    
    std::string toString() const;
    bool equals(const Type* other) const;
};

struct StructDef {
    std::string name;
    SourceLocation location;
    std::vector<std::pair<std::string, TypePtr>> fields;  // name, type
    bool isComplete = false;
};

// ============================================================
// Expressions
// ============================================================

struct Expr {
    enum class Kind {
        IntegerLiteral, FloatLiteral, StringLiteral, CharLiteral, BoolLiteral,
        Identifier,
        UnaryOp, BinaryOp, TernaryOp,
        Call, ArrayAccess, MemberAccess, PtrMemberAccess,
        Cast, SizeofExpr, SizeofType,
        Assign, CompoundAssign,
        PostInc, PostDec, PreInc, PreDec,
    } kind;
    SourceLocation location;
    TypePtr type;  // Set during semantic analysis
    
    Expr(Kind k, SourceLocation loc) : kind(k), location(std::move(loc)) {}
    virtual ~Expr() = default;
    
    virtual std::string toString() const = 0;
};

// Literals
struct IntegerLiteral : Expr {
    long long value;
    IntegerLiteral(long long v, SourceLocation loc) : Expr(Kind::IntegerLiteral, std::move(loc)), value(v) {}
    std::string toString() const override { return std::to_string(value); }
};

struct FloatLiteral : Expr {
    double value;
    FloatLiteral(double v, SourceLocation loc) : Expr(Kind::FloatLiteral, std::move(loc)), value(v) {}
    std::string toString() const override { return std::to_string(value); }
};

struct StringLiteral : Expr {
    std::string value;
    StringLiteral(std::string v, SourceLocation loc) : Expr(Kind::StringLiteral, std::move(loc)), value(std::move(v)) {}
    std::string toString() const override { return "\"" + value + "\""; }
};

struct CharLiteral : Expr {
    char value;
    CharLiteral(char v, SourceLocation loc) : Expr(Kind::CharLiteral, std::move(loc)), value(v) {}
    std::string toString() const override { return "'" + std::string(1, value) + "'"; }
};

struct BoolLiteral : Expr {
    bool value;
    BoolLiteral(bool v, SourceLocation loc) : Expr(Kind::BoolLiteral, std::move(loc)), value(v) {}
    std::string toString() const override { return value ? "true" : "false"; }
};

// Identifier
struct IdentifierExpr : Expr {
    std::string name;
    IdentifierExpr(std::string n, SourceLocation loc) : Expr(Kind::Identifier, std::move(loc)), name(std::move(n)) {}
    std::string toString() const override { return name; }
};

// Unary operators
struct UnaryOpExpr : Expr {
    enum class Op { Plus, Minus, Not, BitNot, PreInc, PreDec, Deref, AddrOf } op;
    ExprPtr operand;
    
    UnaryOpExpr(Op o, ExprPtr&& expr, SourceLocation loc) 
        : Expr(Kind::UnaryOp, std::move(loc)), op(o), operand(std::move(expr)) {}
    std::string toString() const override;
};

// Binary operators
struct BinaryOpExpr : Expr {
    enum class Op {
        Add, Sub, Mul, Div, Mod,
        Eq, Ne, Lt, Le, Gt, Ge,
        And, Or,
        BitAnd, BitOr, BitXor, Shl, Shr,
        Assign, AddAssign, SubAssign, MulAssign, DivAssign, ModAssign,
        Comma,
    } op;
    ExprPtr left, right;
    
    BinaryOpExpr(Op o, ExprPtr&& l, ExprPtr&& r, SourceLocation loc)
        : Expr(Kind::BinaryOp, std::move(loc)), op(o), left(std::move(l)), right(std::move(r)) {}
    std::string toString() const override;
};

// Ternary operator
struct TernaryExpr : Expr {
    ExprPtr cond, thenExpr, elseExpr;
    TernaryExpr(ExprPtr&& c, ExprPtr&& t, ExprPtr&& e, SourceLocation loc)
        : Expr(Kind::TernaryOp, std::move(loc)), cond(std::move(c)), thenExpr(std::move(t)), elseExpr(std::move(e)) {}
    std::string toString() const override;
};

// Function call
struct CallExpr : Expr {
    ExprPtr callee;
    std::vector<ExprPtr> args;
    CallExpr(ExprPtr&& c, std::vector<ExprPtr>&& a, SourceLocation loc)
        : Expr(Kind::Call, std::move(loc)), callee(std::move(c)), args(std::move(a)) {}
    std::string toString() const override;
};

// Array access
struct ArrayAccessExpr : Expr {
    ExprPtr base, index;
    ArrayAccessExpr(ExprPtr&& b, ExprPtr&& i, SourceLocation loc)
        : Expr(Kind::ArrayAccess, std::move(loc)), base(std::move(b)), index(std::move(i)) {}
    std::string toString() const override;
};

// Struct member access (. and ->)
struct MemberAccessExpr : Expr {
    ExprPtr base;
    std::string member;
    bool isPointer;  // true for ->, false for .
    MemberAccessExpr(ExprPtr&& b, std::string m, bool ptr, SourceLocation loc)
        : Expr(Kind::MemberAccess, std::move(loc)), base(std::move(b)), member(std::move(m)), isPointer(ptr) {}
    std::string toString() const override;
};

// Cast expression
struct CastExpr : Expr {
    TypePtr targetType;
    ExprPtr operand;
    CastExpr(TypePtr&& t, ExprPtr&& e, SourceLocation loc)
        : Expr(Kind::Cast, std::move(loc)), targetType(std::move(t)), operand(std::move(e)) {}
    std::string toString() const override;
};

// Sizeof
struct SizeofExpr : Expr {
    ExprPtr expr;
    SizeofExpr(ExprPtr&& e, SourceLocation loc) : Expr(Kind::SizeofExpr, std::move(loc)), expr(std::move(e)) {}
    std::string toString() const override;
};

struct SizeofTypeExpr : Expr {
    TypePtr type;
    SizeofTypeExpr(TypePtr&& t, SourceLocation loc) : Expr(Kind::SizeofType, std::move(loc)), type(std::move(t)) {}
    std::string toString() const override;
};

// ============================================================
// Statements
// ============================================================

struct Stmt {
    enum class Kind {
        Compound, Expression, If, While, For, Return,
        Break, Continue, Decl, Null,
    } kind;
    SourceLocation location;
    
    Stmt(Kind k, SourceLocation loc) : kind(k), location(std::move(loc)) {}
    virtual ~Stmt() = default;
    virtual std::string toString() const = 0;
};

struct CompoundStmt : Stmt {
    std::vector<StmtPtr> stmts;
    CompoundStmt(std::vector<StmtPtr>&& s, SourceLocation loc)
        : Stmt(Kind::Compound, std::move(loc)), stmts(std::move(s)) {}
    std::string toString() const override;
};

struct ExprStmt : Stmt {
    ExprPtr expr;
    ExprStmt(ExprPtr&& e, SourceLocation loc) : Stmt(Kind::Expression, std::move(loc)), expr(std::move(e)) {}
    std::string toString() const override;
};

struct IfStmt : Stmt {
    ExprPtr cond;
    StmtPtr thenStmt, elseStmt;
    IfStmt(ExprPtr&& c, StmtPtr&& t, StmtPtr&& e, SourceLocation loc)
        : Stmt(Kind::If, std::move(loc)), cond(std::move(c)), thenStmt(std::move(t)), elseStmt(std::move(e)) {}
    std::string toString() const override;
};

struct WhileStmt : Stmt {
    ExprPtr cond;
    StmtPtr body;
    WhileStmt(ExprPtr&& c, StmtPtr&& b, SourceLocation loc)
        : Stmt(Kind::While, std::move(loc)), cond(std::move(c)), body(std::move(b)) {}
    std::string toString() const override;
};

struct ForStmt : Stmt {
    StmtPtr init;      // Can be decl or expr stmt
    ExprPtr cond;
    ExprPtr step;
    StmtPtr body;
    ForStmt(StmtPtr&& i, ExprPtr&& c, ExprPtr&& s, StmtPtr&& b, SourceLocation loc)
        : Stmt(Kind::For, std::move(loc)), init(std::move(i)), cond(std::move(c)), step(std::move(s)), body(std::move(b)) {}
    std::string toString() const override;
};

struct ReturnStmt : Stmt {
    ExprPtr value;
    ReturnStmt(ExprPtr&& v, SourceLocation loc) : Stmt(Kind::Return, std::move(loc)), value(std::move(v)) {}
    std::string toString() const override;
};

struct BreakStmt : Stmt {
    BreakStmt(SourceLocation loc) : Stmt(Kind::Break, std::move(loc)) {}
    std::string toString() const override { return "break;"; }
};

struct ContinueStmt : Stmt {
    ContinueStmt(SourceLocation loc) : Stmt(Kind::Continue, std::move(loc)) {}
    std::string toString() const override { return "continue;"; }
};

struct NullStmt : Stmt {
    NullStmt(SourceLocation loc) : Stmt(Kind::Null, std::move(loc)) {}
    std::string toString() const override { return ";"; }
};

// ============================================================
// Declarations
// ============================================================

struct Decl {
    enum class Kind { Variable, Function, Struct, Typedef, Extern } kind;
    SourceLocation location;
    
    Decl(Kind k, SourceLocation loc) : kind(k), location(std::move(loc)) {}
    virtual ~Decl() = default;
    virtual std::string toString() const = 0;
};

struct VarDecl : Decl {
    std::string name;
    TypePtr type;
    ExprPtr initializer;
    bool isConst = false;
    bool isStatic = false;
    bool isExtern = false;
    
    VarDecl(std::string n, TypePtr&& t, ExprPtr&& init, SourceLocation loc)
        : Decl(Kind::Variable, std::move(loc)), name(std::move(n)), type(std::move(t)), initializer(std::move(init)) {}
    std::string toString() const override;
};

struct FunctionDecl : Decl {
    std::string name;
    TypePtr returnType;
    std::vector<std::pair<std::string, TypePtr>> params;  // name, type
    StmtPtr body;  // nullptr = declaration only
    bool isExtern = false;
    bool isVariadic = false;
    
    FunctionDecl(std::string n, TypePtr&& ret, std::vector<std::pair<std::string, TypePtr>>&& p, 
                 StmtPtr&& b, SourceLocation loc)
        : Decl(Kind::Function, std::move(loc)), name(std::move(n)), returnType(std::move(ret)), 
          params(std::move(p)), body(std::move(b)) {}
    std::string toString() const override;
};

struct StructDecl : Decl {
    std::string name;
    std::vector<std::pair<std::string, TypePtr>> fields;  // name, type
    bool isForwardDecl = false;
    
    StructDecl(std::string n, std::vector<std::pair<std::string, TypePtr>>&& f, SourceLocation loc)
        : Decl(Kind::Struct, std::move(loc)), name(std::move(n)), fields(std::move(f)) {}
    std::string toString() const override;
};

// ============================================================
// Translation Unit
// ============================================================

struct TranslationUnit {
    std::string filename;
    std::vector<DeclPtr> declarations;
    std::vector<std::string> errors;
    
    void addError(const std::string& msg) { errors.push_back(msg); }
    bool hasErrors() const { return !errors.empty(); }
};

} // namespace toyc