<div align="center">
  <h1>Adequate-C</h1>
  <p><em>Explicit. Safe. Fast.</em></p>
</div>

A statically-typed, general-purpose language inspired by C++, designed to be smaller, safer, and more readable. Adequate-C's core design goal is explicitness: every keyword, type, and construct should be immediately understandable without knowing the language's history. Adequate-C targets systems-familiar developers who want a fast, ergonomic, and compact language, as well as programmers coming from higher-level languages who want a gentler introduction to systems programming. The language is currently in early development.

```cpp
func fibonacci(int n) -> int {
    if (n <= 1) {
        return n;
    }
    return fibonacci(n - 1) + fibonacci(n - 2);
}
```

## Documentation
- [Syntax](docs/syntax.md)
- [Examples](docs/examples.md)
- [Grammar](grammar/README.md): the formal grammar and its First, Follow and Selection sets

## Building

#### Build
```bash
make build
```

#### Build and Run
```bash
make run FILE=path/to/file.adq                  # Compile a file
make run FILE=path/to/file.adq ARGS=--dump-ast  # Compile and print the AST
```

#### Manual Build (without Makefile)
```bash
mkdir build && cd build
cmake ..
make
./adq path/to/file.adq
```

## Usage
```bash
adq [--dump-ast] <file>
```
- `<file>`: the Adequate-C source file to compile.
- `--dump-ast`: print the parsed abstract syntax tree.

Errors are printed with their file, line and column, and `adq` exits with status 1.

## Testing
```bash
make test-all   # Build and run all tests
make sanitize   # Build with ASan + UBSan and run all tests
make coverage   # Run tests and generate a coverage report (build-coverage/coverage/index.html)
```

## Other Commands
```bash
make clean   # Remove build directories
make format  # Format source code with clang-format
make lint    # Run clang-tidy
make help    # Show all commands
```

## Requirements
- C++23 compatible compiler (GCC 14+ / Clang 17+)
- CMake 3.13+
- clang-format (for `make format`)
- clang-tidy (for `make lint`)
- gcovr (for `make coverage`)
