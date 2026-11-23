/*
 * scanner.h
 * Zachary Gmyr
 * CMP SCI 4280 - Program Translation Project (P1)
 * 10/24/2026
 *
 * Declares the public interface for the lexical analyzer, allowing the parser to
 * retrieve tokens from an input file stream. Also declares testScanner() for
 * standalone scanner testing.
 */

#ifndef SCANNER_H
#define SCANNER_H

#include <fstream>
#include "token.h"

Token scanner(std::ifstream&);

void testScanner(std::ifstream&);

#endif