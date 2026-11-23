/*
 * parser.h
 * Zachary Gmyr
 * CMP SCI 4280 - Program Translation Project (P2)
 * 11/15/2026
 *
 * Declares the public interface for the recursive-descent parser,
 * including the parse-tree node structure and functions for parsing,
 * displaying, and deallocating the generated tree.
 */

#ifndef PARSER_H
#define PARSER_H

#include <fstream>
#include <string>
#include <vector>
#include "token.h"

// parse-tree node representation (label, tokens, children)
struct node_t {
    std::string label;
    std::vector<Token> tokens;
    std::vector<node_t*> children;
};

// recursive-descent parser, returns root of parse tree
node_t* parser(std::ifstream&);

// display parse tree using preorder traversal, indented by depth
void testTree(node_t*, int level = 0);

// recursively deallocates parse tree nodes
void destroyTree(node_t*);

#endif