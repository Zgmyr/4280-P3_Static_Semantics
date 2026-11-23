/*
 * parser.cpp
 * Zachary Gmyr
 * CMP SCI 4280 - Program Translation Project (P2)
 * 11/15/2026
 * 
 * Implements the recursive-descent parser using project two's BNF grammar.
 * Validates token sequences from the scanner, constructs a parse tree,
 * and provides functions for preorder traversal and tree deallocation.
 *
 *  ORIGINAL GRAMMAR:
 *     <program> -> <vars> <block>
 *     <vars>    -> empty | identifier % integer <vars>
 *     <block>   -> go <vars> <stats> og
 *     <stats>   -> <stat> | <stat> ; <stats>
 *     <stat>    -> <in> | <out> | <block> | <cond> | <iter> | <assign>
 *     <in>      -> in identifier
 *     <out>     -> out <exp>
 *     <cond>    -> if (<exp> <rel> <exp>) <stat> fi
 *     <iter>    -> loop <stat> (<exp> <rel> <exp>) pool
 *     <assign>  -> var identifier = <exp>
 *     <rel>     -> .le | .lt | .ge | .gt | == | !=
 *     <exp>     -> <M> * <exp> | <M>
 *     <M>       -> <N> + <M> | <N> - <M> | <N>
 *     <N>       -> - <N> | <R>
 *     <R>       -> (<exp>) | identifier | integer
 * 
 *   LL(1) GRAMMAR MODIFICATIONS:
 *     <stats> -> <stat> <X>
 *     <X>     -> empty | ; <stats>
 *     <exp>   -> <M> <Y>
 *     <Y>     -> empty | * <exp>
 *     <M>     -> <N> <Z>
 *     <Z>     -> empty | + <M> | - <M>
 * 
 * Common prefixes are handled using implicit left factoring
 * rather than implementing the additional nonterminal functions.
 */

#include "parser.h"
#include "scanner.h"
#include <iostream>
#include <string>
#include <cstdlib>
#include <vector>


using namespace std;

// current token from scanner
static Token tk;

static node_t* program(ifstream&);
static node_t* vars(ifstream&);
static node_t* block(ifstream&);
static node_t* stats(ifstream&);
static node_t* stat(ifstream&);
static node_t* in(ifstream&);
static node_t* out(ifstream&);
static node_t* cond(ifstream&);
static node_t* iter(ifstream&);
static node_t* assign(ifstream&);
static node_t* rel(ifstream&);
static node_t* exp(ifstream&);
static node_t* M(ifstream&);
static node_t* N(ifstream&);
static node_t* R(ifstream&);

/* parserError:
 * Reports a syntax error for a received token and one expected TokenID.
 * Displays token details and line number, then terminates execution.
 */
static void parserError(Token tk, TokenID expectedTk) {

    cout << "PARSER ERROR: ";

    cout << tokenName(tk.tokenID) << " received ('" << tk.tokenInstance << "', line "
        << tk.lineNum << "), " << tokenName(expectedTk) << " expected\n";
    
    exit(1);
}

/* parserError:
 * Overload accepting a vector of expected TokenIDs.
 * Displays the received token and all expected tokens, then terminates execution.
 */
static void parserError(Token tk, const vector<TokenID>& expectedTks) {

    cout << "PARSER ERROR: ";

    cout << tokenName(tk.tokenID) << " received ('" << tk.tokenInstance << "', line "
        << tk.lineNum << "), expected one of {";
    
    // print each expected token from the given vector
    for (size_t i = 0; i < expectedTks.size(); i++) {
        cout << tokenName(expectedTks[i]);
        
        if (i + 1 < expectedTks.size())
            cout << ", ";
    }

    cout << "}\n";

    exit(1);
}


/* getNode:
 * Helper function that dynamically allocates a parse-tree node,
 * initializes its label, and returns a pointer to the new node.
 */
static node_t* getNode(const string& nonterminal_label) {
    return new node_t{nonterminal_label, {}, {}};
}

/* parser:
 * Auxiliary parser function. Reads tokens from inputFile, invokes program(),
 * and verifies EOFtk before returning the parse-tree root.
 */
node_t* parser(ifstream& inputFile) {
    // get the first token from scanner
    tk = scanner(inputFile);

    // call the first nonterminal
    node_t* root = program(inputFile);

    // expect EOFtk after parsing
    if (tk.tokenID != EOFtk)
        parserError(tk, EOFtk);

    // done, explicit return
    cout << "parser OK\n";
    
    // return parse tree root
    return root;
}


/* NONTERMINAL FUNCTIONS */
// store identifiers, integers, and semantic operators in parse-tree nodes.
// discard structural tokens & omit nodes for empty productions.


/* program:
 * Implements <program> -> <vars> <block>.
 * FIRST(<program>) = {IDtk, GOtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* program(ifstream& inputFile) {
    node_t* p = getNode("program");
    
    // process <vars>
    p->children.push_back(vars(inputFile));

    // process <block>
    p->children.push_back(block(inputFile));

    // done, explicit return
    return p;
}

/* vars:
 * Implements <vars> -> empty | identifier % integer <vars>.
 * FIRST(empty) = {empty}
 * FIRST(identifier % integer <vars>) = {IDtk}
 * Uses inputFile for scanning; returns the subtree root or nullptr if empty.
 */
static node_t* vars(ifstream& inputFile) {
    // predict <vars> -> empty
    if (tk.tokenID != IDtk) {
        // empty production, returns null
        return nullptr;
    }

    // else, predict <vars> -> identifier % integer <vars>
    node_t* p = getNode("vars");

    // store identifier before consuming token & advancing scanner
    p->tokens.push_back(tk);
    tk = scanner(inputFile);

    // predict next token '%'
    if (tk.tokenID != PERCENTtk)
        parserError(tk, PERCENTtk);

    // consume and get next token from scanner
    tk = scanner(inputFile);
    
    // predict next token 'integer'
    if (tk.tokenID != INTtk)
        parserError(tk, INTtk);
    
    // consume and get next token from scanner
    p->tokens.push_back(tk);
    tk = scanner(inputFile);

    // process <vars>
    p->children.push_back(vars(inputFile));

    // done, explicit return
    return p;
}

/* block:
 * Implements <block> -> go <vars> <stats> og
 * FIRST(<block>) = {GOtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* block(ifstream& inputFile) {
    node_t* p = getNode("block");
    
    // predict next token 'go'
    if (tk.tokenID != GOtk)
        parserError(tk, GOtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);
    
    // process <vars>
    p->children.push_back(vars(inputFile));

    // process <stats>
    p->children.push_back(stats(inputFile));

    // predict next token 'og'
    if (tk.tokenID != OGtk)
        parserError(tk, OGtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // done, explicit return
    return p;
}

/* stats:
 * Implements <stats> -> <stat> | <stat> ; <stats>, using implicit left factoring
 * FIRST(<stats>) = {INtk, OUTtk, GOtk, IFtk, LOOPtk, VARtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* stats(ifstream& inputFile) {
    node_t* p = getNode("stats");

    // process <stat>
    p->children.push_back(stat(inputFile));

    // predict <stats> -> <stat> ; <stats>
    if (tk.tokenID == SEMICOLtk) {
        // consume and get next token from scanner
        tk = scanner(inputFile);

        // process <stats>
        p->children.push_back(stats(inputFile));

        // done, explicit return
        return p;
    }
    
    // done on <stats> -> <stat>, explicit return
    return p;
}

/* stat:
 * Implements <stat> -> <in> | <out> | <block> | <cond> | <iter> | <assign>
 * FIRST(<stat>) = {INtk, OUTtk, GOtk, IFtk, LOOPtk, VARtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* stat(ifstream& inputFile) {
    node_t* p = getNode("stat");

    switch (tk.tokenID) {
        // predict <stat> -> <in>
        case INtk:
            // process <in>
            p->children.push_back(in(inputFile));
            
            // done, explicit return
            return p;

        // predict <stat> -> <out>
        case OUTtk:
            // process <out>
            p->children.push_back(out(inputFile));

            // done, explicit return
            return p;
            
        // predict <stat> -> <block>
        case GOtk:
            // process <block>
            p->children.push_back(block(inputFile));
            
            // done, explicit return
            return p;
            
        // predict <stat> -> <cond>
        case IFtk:
            // process <cond>
            p->children.push_back(cond(inputFile));

            // done, explicit return
            return p;
            
        // predict <stat> -> <iter>
        case LOOPtk:
            // process <iter>
            p->children.push_back(iter(inputFile));
            
            // done, explicit return
            return p;
            
        // predict <stat> -> <assign>
        case VARtk:
            // process <assign>
            p->children.push_back(assign(inputFile));
            
            // done, explicit return
            return p;
            
        
        // syntax error for no match, terminate program
        default:
            parserError(tk, {INtk, OUTtk, GOtk, IFtk, LOOPtk, VARtk});
    }
}

/* in:
 * Implements <in> -> in identifier
 * FIRST(<in>) = {INtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* in(ifstream& inputFile) {
    node_t* p = getNode("in");
    
    // predict next token 'in'
    if (tk.tokenID != INtk)
        parserError(tk, INtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);
    
    // predict next token 'identifier'
    if (tk.tokenID != IDtk)
        parserError(tk, IDtk);
    
    // consume and get next token from scanner
    p->tokens.push_back(tk);
    tk = scanner(inputFile);

    // done, explicit return
    return p;
}

/* out:
 * Implements <out> -> out <exp>
 * FIRST(<out>) = {OUTtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* out(ifstream& inputFile) {
    node_t* p = getNode("out");
    
    // predict next token 'out'
    if (tk.tokenID != OUTtk)
        parserError(tk, OUTtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // process <exp>
    p->children.push_back(exp(inputFile));

    // done, explicit return
    return p;
}

/* cond:
 * Implements <cond> -> if ( <exp> <rel> <exp> ) <stat> fi
 * FIRST(<cond>) = {IFtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* cond(ifstream& inputFile) {
    node_t* p = getNode("cond");
    
    // predict next token 'if'
    if (tk.tokenID != IFtk)
        parserError(tk, IFtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);
    
    // predict next token '('
    if (tk.tokenID != LPARENtk)
        parserError(tk, LPARENtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);
    
    // process <exp>
    p->children.push_back(exp(inputFile));
    
    // process <rel>
    p->children.push_back(rel(inputFile));
    
    // process <exp>
    p->children.push_back(exp(inputFile));
    
    // predict next token ')'
    if (tk.tokenID != RPARENtk)
        parserError(tk, RPARENtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // process <stat>
    p->children.push_back(stat(inputFile));

    // predict next token 'fi'
    if (tk.tokenID != FItk)
        parserError(tk, FItk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);
    
    // done, explicit return
    return p;
}

/* iter:
 * Implements <iter> -> loop <stat> ( <exp> <rel> <exp> ) pool
 * FIRST(<iter>) = {LOOPtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* iter(ifstream& inputFile) {
    node_t* p = getNode("iter");

    // predict next token 'loop'
    if (tk.tokenID != LOOPtk)
        parserError(tk, LOOPtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // process <stat>
    p->children.push_back(stat(inputFile));

    // predict next token '('
    if (tk.tokenID != LPARENtk)
        parserError(tk, LPARENtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // process <exp>
    p->children.push_back(exp(inputFile));

    // process <rel>
    p->children.push_back(rel(inputFile));

    // process <exp>
    p->children.push_back(exp(inputFile));

    // predict next token ')'
    if (tk.tokenID != RPARENtk)
        parserError(tk, RPARENtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // predict next token 'pool'
    if (tk.tokenID != POOLtk)
        parserError(tk, POOLtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // done, explicit return
    return p;
}

/* assign:
 * Implements <assign> -> var identifier = <exp>
 * FIRST(<assign>) = {VARtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* assign(ifstream& inputFile) {
    node_t* p = getNode("assign");
    
    // predict next token 'var'
    if (tk.tokenID != VARtk)
        parserError(tk, VARtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // predict next token 'identifier'
    if (tk.tokenID != IDtk)
        parserError(tk, IDtk);
    
    // consume and get next token from scanner
    p->tokens.push_back(tk);
    tk = scanner(inputFile);

    // predict next token '='
    if (tk.tokenID != EQtk)
        parserError(tk, EQtk);
    
    // consume and get next token from scanner
    tk = scanner(inputFile);

    // process <exp>
    p->children.push_back(exp(inputFile));

    // done, explicit return
    return p;
}

/* rel:
 * Implements <rel> -> .le | .lt | .ge | .gt | == | !=
 * FIRST(<rel>) = {LEtk, LTtk, GEtk, GTtk, EQEQtk, NEQtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* rel(ifstream& inputFile) {
    node_t* p = getNode("rel");
    
    switch (tk.tokenID) {
        // predict <rel> -> .le
        case LEtk:
            
        // predict <rel> -> .lt
        case LTtk:
            
        // predict <rel> -> .ge
        case GEtk:
            
        // predict <rel> -> .gt
        case GTtk:
        
        // predict <rel> -> ==
        case EQEQtk:

        // predict <rel> -> !=
        case NEQtk:
            // consume and get next token from scanner
            p->tokens.push_back(tk);
            tk = scanner(inputFile);

            // done, explicit return
            return p;
        
        // syntax error for no match, terminate program
        default:
            parserError(tk, {LEtk, LTtk, GEtk, GTtk, EQEQtk, NEQtk});
    }
}

/* exp:
 * Implements <exp> -> <M> * <exp> | <M>
 * FIRST(<exp>) = {MINUStk, LPARENtk, IDtk, INTtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* exp(ifstream& inputFile) {
    node_t* p = getNode("exp");

    // process <M>
    p->children.push_back(M(inputFile));

    // predict <exp> -> <M> * <exp>
    if (tk.tokenID == ASTERISKtk) {
        // consume and get next token from scanner
        p->tokens.push_back(tk);
        tk = scanner(inputFile);

        // process <exp>
        p->children.push_back(exp(inputFile));

        // done, explicit return
        return p;
    }

    // done on <exp> -> <M>, explicit return
    return p;
}

/* M:
 * Implements <M> -> <N> + <M> | <N> - <M> | <N>
 * FIRST(<M>) = {MINUStk, LPARENtk, IDtk, INTtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* M(ifstream& inputFile) {
    node_t* p = getNode("M");

    // process <N>
    p->children.push_back(N(inputFile));

    // predict <M> -> <N> + <M>
    if (tk.tokenID == PLUStk) {
        // consume and get next token from scanner
        p->tokens.push_back(tk);
        tk = scanner(inputFile);

        // process <M>
        p->children.push_back(M(inputFile));

        // done, explicit return
        return p;
    }
    // predict <M> -> <N> - <M>
    else if (tk.tokenID == MINUStk) {
        // consume and get next token from scanner
        p->tokens.push_back(tk);
        tk = scanner(inputFile);

        // process <M>
        p->children.push_back(M(inputFile));

        // done, explicit return
        return p;
    }
    
    // done on <M> -> <N>, explicit return
    return p;
}

/* N:
 * Implements <N> -> - <N> | <R>
 * FIRST(<N>) = {MINUStk, LPARENtk, IDtk, INTtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* N(ifstream& inputFile) {
    node_t* p = getNode("N");
    
    // predict <N> -> - <N>
    if (tk.tokenID == MINUStk) {
        // consume and get next token from scanner
        p->tokens.push_back(tk);
        tk = scanner(inputFile);

        // process <N>
        p->children.push_back(N(inputFile));

        // done, explicit return
        return p;
    }
    // predict <N> -> <R>
    else {
        // process <R>
        p->children.push_back(R(inputFile));

        // done, explicit return
        return p;
    }
}

/* R:
 * Implements <R> -> ( <exp> ) | identifier | integer
 * FIRST(<R>) = {LPARENtk, IDtk, INTtk}
 * Uses inputFile for scanning; returns the subtree root.
 */
static node_t* R(ifstream& inputFile) {
    node_t* p = getNode("R");
    
    switch (tk.tokenID) {
        // predict <R> -> ( <exp> )
        case LPARENtk:
            // consume and get next token from scanner
            tk = scanner(inputFile);
    
            // process <exp>
            p->children.push_back(exp(inputFile));
    
            // predict next token ')'
            if (tk.tokenID != RPARENtk)
                parserError(tk, RPARENtk);
            
            // consume and get next token from scanner
            tk = scanner(inputFile);
    
            // done, explicit return
            return p;
            
        // predict <R> -> identifier
        case IDtk:
        
        // predict <R> -> integer
        case INTtk:
            // consume and get next token from scanner
            p->tokens.push_back(tk);
            tk = scanner(inputFile);
    
            // done, explicit return
            return p;
         
        // syntax error for no match, terminate program
        default:
            parserError(tk, {LPARENtk, IDtk, INTtk});
    }
}


/* PARSE TREE INTERFACE (used by main.cpp for displaying parse tree) */


/* testTree:
 * Displays the parse tree in preorder, starting at root.
 * Prints each node's label and tokens, indented by level,
 * then recursively traverses its children from left to right.
 */
void testTree(node_t* root, int level) {
    if (level == 0)
        cout << "Parse Tree (Preorder):\n";
    
    // base case, end of subtree
    if (root == nullptr)
        return;
    
    // print label indented with level*2 white space
    cout << string(level * 2, ' ') << root->label << " ";

    // print corresponding node tokens
    for (const auto& token : root->tokens) {
        cout << token.tokenInstance << " ";
    }

    cout << "\n";

    // recursive cases, traverse subtrees left-right
    for (auto child : root->children) {
        testTree(child, level + 1);
    }

    return;
}

/* destroyTree:
 * Recursively deallocates the parse tree using postorder traversal,
 * deleting each node after its children.
 */
void destroyTree(node_t* root) {
    // base case, end of subtree
    if (root == nullptr)
        return;
    
    // destroy subtrees left-right
    for (auto child : root->children) {
        destroyTree(child);
    }
        
    // delete current node after destroying its children
    delete root;
}