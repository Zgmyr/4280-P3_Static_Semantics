/*
 * token.h
 * Zachary Gmyr
 * CMP SCI 4280 - Program Translation Project (P1)
 * 10/24/2026
 *
 * Defines the TokenID enumeration for recognized token classes, the Token structure
 * for storing token information, and the function interface for retrieving readable
 * token names.
 */

#ifndef TOKEN_H
#define TOKEN_H

#include <string>

// token identifiers
enum TokenID {
    // end-of-file and identifiers
    EOFtk,
    IDtk,
    
    // keywords
    GOtk,
    OGtk,
    IFtk,
    FItk,
    LOOPtk,
    POOLtk,
    VARtk,
    INtk,
    OUTtk,
    FUNCtk,
    RETtk,

    // integers
    INTtk,

    // operators
    LEtk,
    LTtk,
    GEtk,
    GTtk,

    EQtk,
    EQEQtk,
    NEQtk,

    CARETtk,
    PERCENTtk,
    ASTERISKtk,
    MINUStk,
    PLUStk,
    
    // delimiters
    COLtk,
    SEMICOLtk,
    
    LPARENtk,
    RPARENtk,
    LBRACEtk,
    RBRACEtk,
    LBRACKETtk,
    RBRACKETtk,

};

// token representation (identification, instance, line #)
struct Token {
    TokenID tokenID;
    std::string tokenInstance;
    int lineNum;
};

// lookup corresponding string name for a TokenID
std::string tokenName(TokenID);

#endif