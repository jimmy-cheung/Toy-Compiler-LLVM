# Toy Compiler with LLVM Backend

[![CI](https://github.com/JimmyCheung/Toy-Compiler-LLVM/actions/workflows/ci.yml/badge.svg)](https://github.com/JimmyCheung/Toy-Compiler-LLVM/actions)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-blue.svg)](https://isocpp.org/)

> **A pedagogical compiler for a C-like language targeting LLVM IR** — built from scratch to understand the full compilation pipeline: lexing, parsing, AST, semantic analysis, IR generation, and optimization.

## 🎯 Project Goals

| Component | Status | Description |
|-----------|--------|-------------|
| **Lexer** | ✅ Complete | Tokenizer with source location tracking |
| **Parser** | ✅ Complete | Recursive descent + precedence climbing |
| **AST** | ✅ Complete | Typed nodes with visitor pattern |
| **Semantic Analysis** | ✅ Complete | Symbol tables, type checking, scope resolution |
| **LLVM IR Generation** | ✅ Complete | Modular codegen with SSA construction |
| **Optimization Passes** | 🔄 In Progress | Mem2Reg, DCE, GVN, Inlining |
| **CLI Driver** | ✅ Complete | `toyc compile|run|emit-llvm|emit-asm` |
| **Test Suite** | ✅ Complete | Unit + integration + benchmark tests |

## 📦 Language Features (ToyC)

```c
// Types
int, float, bool, char, void
int[10], float[5]           // Fixed-size arrays
struct Point { int x, y; }  // Structs

// Control Flow
if (cond) { } else { }
while (cond) { }
for (init; cond; step) { }
return expr;

// Expressions (full precedence)
+, -, *, /, %           // Arithmetic
<, <=, >, >=, ==, !=    // Comparison
&&, ||, !               // Logical
=, +=, -=, *=, /=       // Assignment
a[i]                    // Array access
p->field                // Struct access
func(args)              // Function call

// Variables
int x = 42;
int arr[10] = {1, 2, 3};
struct Point p = {10, 20};

// Functions
int add(int a, int b) { return a + b; }
extern void print_int(int x);  // External declaration
```

## 🏗️ Architecture

```
┌─────────────┐    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐
│  Source     │───▶│  Lexer      │───▶│  Parser     │───▶│  AST        │───▶│  Semantic   │
│  (.toy)     │    │  (Tokens)   │    │  (AST)      │    │  (Typed)    │    │  Analysis   │
└─────────────┘    └─────────────┘    └─────────────┘    └─────────────┘    └──────┬──────┘
                                                                                   │
┌─────────────┐    ┌─────────────┐    ┌─────────────┐    ┌─────────────┐            │
│  Executable │◀───│  LLVM       │◀───│  Optimizer  │◀───│  LLVM IR    │◀───────────┘
│  (native)   │    │  Backend    │    │  (Passes)   │    │  Generation │
└─────────────┘    └─────────────┘    └─────────────┘    └─────────────┘
```

## 🚀 Quick Start

### Prerequisites
- **LLVM 15+** (`brew install llvm` / `apt install llvm-15`)
- **CMake 3.20+**
- **C++20 compiler** (Clang 14+, GCC 11+, MSVC 19.3+)

### Build
```bash
git clone https://github.com/JimmyCheung/Toy-Compiler-LLVM
cd Toy-Compiler-LLVM
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release -DLLVM_DIR=/usr/lib/llvm-15/cmake ..
make -j$(nproc)
```

### Usage
```bash
# Compile to executable
./bin/toyc compile examples/factorial.toy -o factorial

# Run directly (JIT)
./bin/toyc run examples/hello.toy

# Emit LLVM IR
./bin/toyc emit-llvm examples/factorial.toy -o factorial.ll

# Emit assembly
./bin/toyc emit-asm examples/factorial.toy -o factorial.s

# Debug: dump AST
./bin/toyc dump-ast examples/factorial.toy
```

## 📁 Project Structure

```
Toy-Compiler-LLVM/
├── src/
│   ├── driver/          # CLI entry point
│   ├── lexer/           # Tokenizer (Token, Lexer, Keywords)
│   ├── parser/          # Recursive descent + precedence climbing
│   ├── ast/             # AST nodes (Expr, Stmt, Decl, Type) + Visitor
│   ├── sema/            # Semantic analysis (SymbolTable, TypeChecker)
│   ├── codegen/         # LLVM IR generation (CodeGen, TypeMapper)
│   ├── ir/              # Optimization pass pipeline
│   └── runtime/         # Minimal runtime (print, malloc, etc.)
├── test/
│   ├── unit/            # Component tests (gtest)
│   ├── integration/     # End-to-end tests (FileCheck)
│   └── benchmarks/      # Performance regression tests
├── examples/
│   ├── hello.toy
│   ├── factorial.toy
│   ├── fibonacci.toy
│   ├── bubble_sort.toy
│   └── struct_demo.toy
├── docs/
│   ├── language-ref.md
│   ├── architecture.md
│   └── contributing.md
└── CMakeLists.txt
```

## 🧪 Testing

```bash
# Unit tests
ctest -R "Lexer|Parser|AST|Sema|CodeGen" --output-on-failure

# Integration tests (compile + run + verify output)
./test/integration/run_tests.sh

# Benchmark
./bin/toyc-benchmark
```

## 📚 Examples

### Hello World (`examples/hello.toy`)
```c
extern void print_int(int x);
extern void print_str(char* s);

int main() {
    print_str("Hello, ToyC!\n");
    return 0;
}
```

### Factorial (`examples/factorial.toy`)
```c
extern void print_int(int x);

int factorial(int n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);
}

int main() {
    int i = 0;
    while (i <= 10) {
        print_int(factorial(i));
        i = i + 1;
    }
    return 0;
}
```

### Struct Demo (`examples/struct_demo.toy`)
```c
extern void print_int(int x);

struct Point {
    int x;
    int y;
};

int distance_squared(struct Point p1, struct Point p2) {
    int dx = p1.x - p2.x;
    int dy = p1.y - p2.y;
    return dx * dx + dy * dy;
}

int main() {
    struct Point a = {3, 4};
    struct Point b = {0, 0};
    print_int(distance_squared(a, b));  // 25
    return 0;
}
```

## 🔧 Development

### Running Specific Tests
```bash
# Lexer tests
./bin/toyc-test --gtest_filter=LexerTest.*

# Parser tests
./bin/toyc-test --gtest_filter=ParserTest.*

# CodeGen tests
./bin/toyc-test --gtest_filter=CodeGenTest.*
```

### Adding a Language Feature
1. **Lexer**: Add token type in `Token.h`, keyword in `Lexer.cpp`
2. **Parser**: Add parsing logic in `Parser.cpp` (precedence climbing for exprs)
3. **AST**: Add node class in `ast/`, update `Visitor.h`
4. **Sema**: Add type checking in `TypeChecker.cpp`, symbol handling in `SymbolTable.cpp`
5. **CodeGen**: Add IR emission in `CodeGen.cpp`
6. **Tests**: Add unit + integration test cases

## 📖 Documentation

- [Language Reference](docs/language-ref.md) — Complete syntax & semantics
- [Architecture Overview](docs/architecture.md) — Compiler internals
- [LLVM Integration Guide](docs/llvm-integration.md) — Tips for LLVM API
- [Contributing](docs/contributing.md) — Development workflow

## 🤝 Contributing

1. Fork the repository
2. Create feature branch (`git checkout -b feature/amazing-feature`)
3. Add tests for new functionality
4. Ensure all tests pass (`ctest --output-on-failure`)
5. Submit PR

## 📄 License

MIT License — see [LICENSE](LICENSE) for details.

## 🙏 Acknowledgments

- **LLVM Project** — Incredible compiler infrastructure
- **"Engineering a Compiler" (Cooper & Torczon)** — Textbook reference
- **"Crafting Interpreters" (Bob Nystrom)** — Parser design inspiration
- **Stanford CS143 / MIT 6.035** — Course materials

---

**Built by [Jimmy Cheung](https://github.com/Jimmy-Cheung) — Ruian High School → Stanford CS '29 (target)**
