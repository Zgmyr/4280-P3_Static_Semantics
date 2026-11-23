/*
 * token.cpp
 * Zachary Gmyr
 * CMP SCI 4280 - Program Translation Project (P2)
 * 11/15/2026
 *
 * Implements the tokenName() function for converting TokenID
 * enumeration values into readable string names.
 */

#include "token.h"

using namespace std;

/* tokenName:
 * Converts the given TokenID to its corresponding string name.
 * Returns "UNKNOWNtk" if the TokenID is not recognized.
 */
string tokenName(TokenID id) {

    // lookup TokenID, return string token name
    switch (id) {
        case EOFtk:
            return "EOFtk";
        case IDtk:
            return "IDtk";
        case GOtk:
            return "GOtk";
        case OGtk:
            return "OGtk";
        case IFtk:
            return "IFtk";
        case FItk:
            return "FItk";
        case LOOPtk:
            return "LOOPtk";
        case POOLtk:
            return "POOLtk";
        case VARtk:
            return "VARtk";
        case INtk:
            return "INtk";
        case OUTtk:
            return "OUTtk";
        case FUNCtk:
            return "FUNCtk";
        case RETtk:
            return "RETtk";
        case INTtk:
            return "INTtk";
        case LEtk:
            return "LEtk";
        case LTtk:
            return "LTtk";
        case GEtk:
            return "GEtk";
        case GTtk:
            return "GTtk";
        case EQtk:
            return "EQtk";
        case EQEQtk:
            return "EQEQtk";
        case NEQtk:
            return "NEQtk";
        case CARETtk:
            return "CARETtk";
        case PERCENTtk:
            return "PERCENTtk";
        case ASTERISKtk:
            return "ASTERISKtk";
        case MINUStk:
            return "MINUStk";
        case PLUStk:
            return "PLUStk";
        case COLtk:
            return "COLtk";
        case SEMICOLtk:
            return "SEMICOLtk";
        case LPARENtk:
            return "LPARENtk";
        case RPARENtk:
            return "RPARENtk";
        case LBRACEtk:
            return "LBRACEtk";
        case RBRACEtk:
            return "RBRACEtk";
        case LBRACKETtk:
            return "LBRACKETtk";
        case RBRACKETtk:
            return "RBRACKETtk";
        default:
            // fallback for an unrecognized TokenID
            return "UNKNOWNtk";
    }
}