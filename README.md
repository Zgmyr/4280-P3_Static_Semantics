## P3
Zachary Gmyr  
CS4280 - Program Translation Project

### Overview

WIP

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

WIP