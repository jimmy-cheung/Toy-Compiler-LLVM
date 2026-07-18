cmake_minimum_required(VERSION 3.20)
project(ToyCompilerLLVM VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Build options
option(BUILD_TESTS "Build unit and integration tests" ON)
option(BUILD_EXAMPLES "Build example programs" ON)
option(ENABLE_SANITIZERS "Enable Address/UndefinedBehavior sanitizers" OFF)

# Find LLVM
find_package(LLVM 15 REQUIRED CONFIG)
message(STATUS "Found LLVM ${LLVM_PACKAGE_VERSION}")
message(STATUS "LLVM Config: ${LLVM_CONFIG_EXECUTABLE}")

# Get LLVM compile flags
llvm_map_components_to_libnames(LLVM_LIBS
    Core
    IRReader
    BitReader
    Support
    TransformUtils
    ScalarOpts
    InstCombine
    Analysis
    Target
    TargetParser
    MC
    MCParser
    ExecutionEngine
    OrcJIT
    RuntimeDyld
)

# Include directories
include_directories(${LLVM_INCLUDE_DIRS})
add_definitions(${LLVM_DEFINITIONS})

# Compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall -Wextra -Wpedantic
        -Wno-unused-parameter
        -Wno-missing-field-initializers
    )
    if(ENABLE_SANITIZERS)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
elseif(CMAKE_CXX_COMPILER_ID MATCHES "MSVC")
    add_compile_options(/W4 /permissive-)
endif()

# Source files
set(TOYC_SOURCES
    src/driver/main.cpp
    src/lexer/Token.cpp
    src/lexer/Lexer.cpp
    src/parser/Parser.cpp
    src/ast/AST.cpp
    src/ast/Visitor.cpp
    src/sema/SymbolTable.cpp
    src/sema/TypeChecker.cpp
    src/codegen/CodeGen.cpp
    src/codegen/TypeMapper.cpp
    src/ir/PassManager.cpp
    src/runtime/Runtime.cpp
)

# Main executable
add_executable(toyc ${TOYC_SOURCES})
target_link_libraries(toyc ${LLVM_LIBS})
target_include_directories(toyc PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Install
install(TARGETS toyc DESTINATION bin)

# Tests
if(BUILD_TESTS)
    enable_testing()
    
    # GoogleTest
    find_package(GTest REQUIRED)
    
    add_executable(toyc-test
        test/unit/LexerTest.cpp
        test/unit/ParserTest.cpp
        test/unit/ASTTest.cpp
        test/unit/SemaTest.cpp
        test/unit/CodeGenTest.cpp
    )
    target_link_libraries(toyc-test GTest::GTest GTest::Main ${LLVM_LIBS})
    target_include_directories(toyc-test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    
    add_test(NAME toyc-unit-tests COMMAND toyc-test)
    
    # Integration tests (custom)
    add_custom_target(integration-tests
        COMMAND ${CMAKE_COMMAND} -E echo "Run integration tests via test/integration/run_tests.sh"
        COMMENT "Integration tests"
    )
endif()

# Examples
if(BUILD_EXAMPLES)
    add_custom_target(examples
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/examples_out
        COMMENT "Building examples"
    )
    
    # Auto-generate example build rules
    file(GLOB EXAMPLE_SOURCES examples/*.toy)
    foreach(example ${EXAMPLE_SOURCES})
        get_filename_component(exe_name ${example} NAME_WE)
        add_custom_command(
            OUTPUT ${CMAKE_BINARY_DIR}/examples_out/${exe_name}
            COMMAND toyc compile ${example} -o ${CMAKE_BINARY_DIR}/examples_out/${exe_name}
            DEPENDS toyc ${example}
            COMMENT "Compiling example ${exe_name}"
        )
        add_custom_target(build_${exe_name} ALL DEPENDS ${CMAKE_BINARY_DIR}/examples_out/${exe_name})
        add_dependencies(examples build_${exe_name})
    endforeach()
endif()

# Package
set(CPACK_PROJECT_NAME ${PROJECT_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})
include(CPack)