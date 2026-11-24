/*
 * semantics.cpp
 * Zachary Gmyr
 * CMP SCI 4280 - Program Translation Project (P3)
 * 11/23/2026
 *
 * Implements static semantic analysis for variable definitions and
 * usage according to the P2 BNF grammar. Uses a SymbolTable to track
 * variable declarations and references while traversing the parse tree.
 * 
 * Static Semantic Definitions:
 *  (1) any identifier listed in any nonterminal <vars> is the definition
 *      of the variable, named as the identifier instance.
 *  (2) any identifier showing up in any statement (not under <vars>) is
 *      considered variable use.
 */

#include "semantics.h"
#include "token.h"
#include <iostream>
#include <cstdlib>
#include <vector>
#include <utility>
#include <string>

using namespace std;

// responsible for managing variable definitions & usage info
class SymbolTable {
    private:
        // container for variable definitions & usage
        std::vector<std::pair<Token, bool>> ST;

    public:
        // inserts a new variable definition, returning false if already defined
        bool insert(const Token&);
        
        // checks if a variable is defined & marks as used, returning success/failure
        bool verify(const Token&);
        
        // checks for any variables defined but never used & issues warnings
        void checkVars();
};


/* DEFINITIONS FOR SymbolTable FUNCTIONS */


/* SymbolTable::insert:
 * Adds a variable definition to the symbol table, initially marked
 * unused. Returns true if inserted or false if already defined.
 */
bool SymbolTable::insert(const Token& newVar) {
    // check current ST for existing variable definition
    for (const auto& definedVar : ST) {

        // variable is already defined, indicate failure
        if (definedVar.first.tokenInstance == newVar.tokenInstance)
            return false;
    }

    // insert variable definition in symbol table & indicate success
    ST.push_back({newVar, false});
    
    return true;
}

/* SymbolTable::verify:
 * Checks whether a variable has been defined and marks it as used.
 * Returns true if found, false otherwise.
 */
bool SymbolTable::verify(const Token& usedVar) {
    // check current ST for existing variable definition
    for (auto& definedVar : ST) {
        
        // mark this variable as used (if not already updated) & indicate success
        if (definedVar.first.tokenInstance == usedVar.tokenInstance) {
            definedVar.second = true;
            return true;
        }
    }

    // variable not found in symbol table, indicate failure
    return false;
}

/* SymbolTable::checkVars:
 * Checks all variable definitions in the symbol table and reports
 * a warning for each variable that was never used.
 */
void SymbolTable::checkVars() {
    // inspect each variable definition in ST
    for (const auto& definedVar : ST) {

        // issue warnings for unused variables
        if (!definedVar.second) {
            cout << "WARNING in P3: variable '" << definedVar.first.tokenInstance
                << "' was defined (line " << definedVar.first.lineNum << ") but never used\n";
        }
    }
}


/* STATIC SEMANTIC PROCESSING */


/* traverseTree:
 * Recursively traverses the parse tree in preorder, inserting variable
 * definitions and verifying variable uses through the SymbolTable API.
 * Reports an error and exits for duplicate definitions or undefined uses.
 */
static void traverseTree(node_t* root, SymbolTable& stv) {
    
    // base case, end of subtree
    if (root == nullptr)
        return;

    // check whether the current node contains an identifier token
    if (!root->tokens.empty() && root->tokens[0].tokenID == IDtk) {

        // process variable definitions on <vars> nodes
        if (root->label == "vars") {
            // insert variable to ST & report error + exit if already defined
            if (!stv.insert(root->tokens[0])) {
                cout << "ERROR in P3: variable '" << root->tokens[0].tokenInstance
                    << "' (line " << root->tokens[0].lineNum << ") was defined previously\n";
                
                exit(1);
            }
        }
        // process variable usage in other cases
        else {
            // verify prior definition & report error + exit if undefined
            if (!stv.verify(root->tokens[0])) {
                cout << "ERROR in P3: use of undefined variable '" << root->tokens[0].tokenInstance
                    << "' (line " << root->tokens[0].lineNum << ")\n";
                
                exit(1);
            }
        }
    }

    // recursive cases, traverse subtrees left-right
    for (auto child : root->children) {
        traverseTree(child, stv);
    }
}

/* processStaticSemantics:
 * Initializes the variable symbol table, traverses the parse tree to
 * enforce static semantic rules, and checks for unused variables.
 */
void processStaticSemantics(node_t* root) {
    // instantiate symbol table for variables (STV)
    SymbolTable STV;

    // traverse parse tree to process variable definitions & usage
    traverseTree(root, STV);

    // check symbol table for unused variables and report warnings
    STV.checkVars();
}

