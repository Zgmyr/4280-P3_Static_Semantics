/**
 * main.cpp
 * Zachary Gmyr
 * CMP SCI 4280 - Program Translation Project (P3)
 * start date: 10/16/2026
 * last modified: 11/23/2026
 * 
 * Main driver for P3. Handles three invocation methods:
 *   1. P3                  - Reads input from keyboard (standard input).
 *   2. P3 < input.fs26s2   - Reads redirected standard input.
 *   3. P3 input            - Opens input.fs26s2 using the base filename argument.
 *
 * For standard input, characters are saved to a temporary file (tmp_input.fs26s2)
 * before processing. When a filename argument is provided, the '.fs26s2' extension
 * is appended automatically.
 *
 * Validates input arguments and file access, invokes the recursive-descent parser
 * to construct a parse tree, processes static semantics for variable definitions/usage,
 * and deallocates the tree before exiting.
 */

#include <iostream>
#include <string>
#include <fstream>
#include <cstdlib>
#include "parser.h"
#include "semantics.h"

using namespace std;

int main(int argc, char* argv[]) {

    // input stream used by the scanner and parser
    ifstream inputFile;
    
	// validate argument count
	if (argc > 2) {
        cout << "ERROR: too many arguments were passed to P3; 0 or 1 arguments are expected" << endl;
        exit(1);
    }
	
	// handle one of 3 valid P3 invocations (keyboard / redirection / file argument)
	if (argc == 1) {
        // read from standard input (keyboard or redirection)
		
        // temporary file to store standard input (keyboard or redirection)
        ofstream tempFile("tmp_input.fs26s2");
        if (!tempFile) {
            cout << "ERROR: failed to open 'tmp_input.fs26s2' file for writing" << endl;
            exit(1);
        }
        
        cout << "Input tokens to be read by the lexical analyzer, then signal EOF when finished:\n"
			"(EOF: Ctrl+Z then ENTER on Windows, or Ctrl+D on Linux)\n";
		
        char ch;

        while (cin.get(ch))
            tempFile.put(ch);
        
        cout << "Standard input saved to \'tmp_input.fs26s2\' temporary file\n";

        // close temporary input file and reopen for reading
        tempFile.close();
        inputFile.open("tmp_input.fs26s2");
        if (!inputFile) {
            cout << "ERROR: failed to open tmp_input.fs26s2 for reading" << endl;
            exit(1);
        }
	}
	else {
		// read from file argument (argv[1])
        string baseFilename = string(argv[1]);

        inputFile.open(baseFilename + ".fs26s2");

        if (!inputFile) {
            cout << "ERROR: failed to open " << baseFilename + ".fs26s2" << " for reading" << endl;
            exit(1);
        }
	}

    // parse input and construct parse tree
    node_t* root = parser(inputFile);

    inputFile.close();

    // process static semantics for variable definitions/usage
    processStaticSemantics(root);

    // free dynamically allocated parse tree nodes
    destroyTree(root);
    
    return 0;
}
