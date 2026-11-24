## P3
Zachary Gmyr  
CS4280 - Program Translation Project

### Overview

This program implements static semantic analysis for variable definitions and usage, building upon the lexical analyzer (P1) and recursive-descent parser (P2). It traverses the generated parse tree and uses a symbol table to enforce variable declaration and usage rules under a single global scope.

The program detects duplicate variable definitions and undefined variable uses, reporting errors with the offending identifier and line number. Variables that are defined but never used generate warnings. Semantic errors terminate execution, while warnings allow processing to continue.

### Compilation & Usage

Use `make` in CLI to compile P3 using the provided Makefile.

Use `make clean` to remove compiled objects, the temporary input file (`tmp_input.fs26s2`), and the executable.

P3 supports three invocation methods:

1. **Standard input:** Run `./P3` to enter input manually. Signal EOF using `Ctrl+Z` then `Enter` on Windows, or `Ctrl+D` on Linux.

2. **Input redirection:** Redirect an existing file into standard input.

   `./P3 < input.fs26s2`

3. **File argument:** Supply the base filename without the `.fs26s2` extension, which is appended automatically.

   `./P3 input`

### Side Notes

- Static semantic analysis uses preorder traversal of the parse tree to process variable definitions and uses.
- A `SymbolTable` class encapsulates variable records and tracks whether each declared variable has been used.
- Variables must be defined before use and cannot be defined more than once, regardless of block nesting.