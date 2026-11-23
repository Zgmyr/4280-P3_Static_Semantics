/*
 * scanner.cpp
 * Zachary Gmyr
 * CMP SCI 4280 - Program Translation Project (P1)
 * 10/24/2026
 *
 * Implements the DFSA-based lexical analyzer using a transition table.
 * Recognizes tokens, filters comments, tracks line numbers, and reports
 * lexical errors. Includes testScanner() for displaying recognized tokens.
 */

#include "scanner.h"
#include <iostream>
#include <string>
#include <utility>
#include <cstdio>
#include <cstdlib>


using namespace std;

// DFSA table dimensions
static const int NUM_STATES = 28;
static const int NUM_COLUMNS = 25;
static const int INITIAL_STATE = 0;

// lexical error states
static const int ERROR_CHAR = -1;
static const int ERROR_ID = -2;
static const int ERROR_KEYWORD = -3;
static const int ERROR_INT = -4;
static const int ERROR_OPERATOR = -5;
static const int ERROR_UNDEFINED_KEYWORD = -6;

// final recognition states
static const int FINAL_ID = 1000;
static const int FINAL_KW_LOOKUP = 1001;
static const int FINAL_INT = 1002;
static const int FINAL_EOF = 1003;

static const int FINAL_LPAREN = 1004;
static const int FINAL_RPAREN = 1005;
static const int FINAL_LBRACE = 1006;
static const int FINAL_RBRACE = 1007;
static const int FINAL_LBRACKET = 1008;
static const int FINAL_RBRACKET = 1009;

static const int FINAL_LE = 1010;
static const int FINAL_LT = 1011;
static const int FINAL_GE = 1012;
static const int FINAL_GT = 1013;

static const int FINAL_EQ = 1014;
static const int FINAL_EQEQ = 1015;
static const int FINAL_NEQ = 1016;

static const int FINAL_COL = 1017;
static const int FINAL_SEMICOL = 1018;

static const int FINAL_CARET = 1019;
static const int FINAL_PERCENT = 1020;
static const int FINAL_ASTERISK = 1021;
static const int FINAL_MINUS = 1022;
static const int FINAL_PLUS = 1023;

// reserved keyword strings and corresponding TokenIDs
static const pair<string, TokenID> KEYWORD_TOKENS[] = {
    {"go", GOtk},
    {"og", OGtk},
    {"if", IFtk},
    {"fi", FItk},
    {"loop", LOOPtk},
    {"pool", POOLtk},
    {"var", VARtk},
    {"in", INtk},
    {"out", OUTtk},
    {"func", FUNCtk},
    {"ret", RETtk}
};

// maps DFSA final recognition states to their corresponding TokenIDs
static const pair<int, TokenID> FINAL_STATE_TOKENS[] = {
    {FINAL_ID, IDtk},
    {FINAL_INT, INTtk},
    {FINAL_EOF, EOFtk},
    {FINAL_LPAREN, LPARENtk},
    {FINAL_RPAREN, RPARENtk},
    {FINAL_LBRACE, LBRACEtk},
    {FINAL_RBRACE, RBRACEtk},
    {FINAL_LBRACKET, LBRACKETtk},
    {FINAL_RBRACKET, RBRACKETtk},
    {FINAL_LE, LEtk},
    {FINAL_LT, LTtk},
    {FINAL_GE, GEtk},
    {FINAL_GT, GTtk},
    {FINAL_EQ, EQtk},
    {FINAL_EQEQ, EQEQtk},
    {FINAL_NEQ, NEQtk},
    {FINAL_COL, COLtk},
    {FINAL_SEMICOL, SEMICOLtk},
    {FINAL_CARET, CARETtk},
    {FINAL_PERCENT, PERCENTtk},
    {FINAL_ASTERISK, ASTERISKtk},
    {FINAL_MINUS, MINUStk},
    {FINAL_PLUS, PLUStk}
};


// DFSA transition table used by scanner to look up the next state transition
static const int TRANSITION_TABLE[NUM_STATES][NUM_COLUMNS] = {
    /*  { L , D , x , l , e , t , g , EOF , WS , ( , ) , { , } , [ , ] , ; , : , + , - , * , % , ^ , . , = , ! }   */
    /* q0: initial state */
    {8, 9, 7, 8, 8, 8, 8, FINAL_EOF, 0, 1, 2, 3, 4, 5, 6, 22, 21, 27, 26, 25, 24, 23, 10, 17, 19},
    /* q1: '(' */
    {FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN,
        FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN, FINAL_LPAREN},
    /* q2: ')' */
    {FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN,
        FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN, FINAL_RPAREN},
    /* q3: '{' */
    {FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE,
        FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE, FINAL_LBRACE},
    /* q4: '}' */
    {FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE,
        FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE, FINAL_RBRACE},
    /* q5: '[' */
    {FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET,
        FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET, FINAL_LBRACKET},
    /* q6: ']' */
    {FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET,
        FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET, FINAL_RBRACKET},
    /* q7: 'x' */
    {ERROR_ID, 7, ERROR_ID, ERROR_ID, ERROR_ID, ERROR_ID, ERROR_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID,
        FINAL_ID, FINAL_ID, FINAL_ID, FINAL_ID},
    /* q8: L, 'l', 'e', 't', 'g' */
    {8, ERROR_KEYWORD, 8, 8, 8, 8, 8, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP,
        FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP, FINAL_KW_LOOKUP},
    /* q9: D */
    {ERROR_INT, 9, ERROR_INT, ERROR_INT, ERROR_INT, ERROR_INT, ERROR_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT,
        FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT, FINAL_INT},
    /* q10: '.' */
    {ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, 11, ERROR_OPERATOR, ERROR_OPERATOR, 14, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR,
        ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR},
    /* q11: '.l' */
    {ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, 12, 13, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR,
        ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR},
    /* q12: '.le' */
    {FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE,
        FINAL_LE, FINAL_LE, FINAL_LE, FINAL_LE},
    /* q13: '.lt' */
    {FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT,
        FINAL_LT, FINAL_LT, FINAL_LT, FINAL_LT},
    /* q14: '.g' */
    {ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, 15, 16, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR,
        ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR},
    /* q15: '.ge' */
    {FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE,
        FINAL_GE, FINAL_GE, FINAL_GE, FINAL_GE},
    /* q16: '.gt' */
    {FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT,
        FINAL_GT, FINAL_GT, FINAL_GT, FINAL_GT},
    /* q17: '=' */
    {FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ, FINAL_EQ,
        FINAL_EQ, FINAL_EQ, 18, FINAL_EQ},
    /* q18: '==' */
    {FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ,
        FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ, FINAL_EQEQ},
    /* q19: '!' */
    {ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR,
        ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, ERROR_OPERATOR, 20, ERROR_OPERATOR},
    /* q20: '!=' */
    {FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ,
        FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ, FINAL_NEQ},
    /* q21: ':' */
    {FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL,
        FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL, FINAL_COL},
    /* q22: ';' */
    {FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL,
        FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL, FINAL_SEMICOL},
    /* q23: '^' */
    {FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET,
        FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET, FINAL_CARET},
    /* q24: '%' */
    {FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT,
        FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT, FINAL_PERCENT},
    /* q25: '*' */
    {FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK,
        FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK, FINAL_ASTERISK},
    /* q26: '-' */
    {FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS,
        FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS, FINAL_MINUS},
    /* q27: '+' */
    {FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS,
        FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS, FINAL_PLUS}
};


/* peekNextChar:
 * Helper function used by scanner to examine the next character from a given
 * input file without consuming it. Skips comments while preserving newlines.
 * Returns the next character as an integer, or EOF when input is exhausted.
 */
static int peekNextChar(ifstream& inputFile) {

    int nextChar = inputFile.peek();

    // consume comment characters until '\n' or EOF, leaving the terminator unread
    if (nextChar == '@') {
        do {
            inputFile.get();
            nextChar = inputFile.peek();
        } while (nextChar != '\n' && nextChar != EOF);
    }

    return nextChar;
}


/* charMap:
 * Helper function used by scanner to determine the category of a character.
 * Returns an integer corresponding to the column number used in the DFSA
 * transition table, or ERROR_CHAR if the character is not in the alphabet.
 */
static int charMap(int ch) {
    // map input character to its corresponding DFSA column

    // EOF
    if (ch == EOF)
        return 7;
    
    // characters "x,l,e,t,g", whitespace, operators, and delimiters
    switch (ch) {

        // characters with dedicated DFSA columns
        case 'x':
            return 2;
        case 'l':
            return 3;
        case 'e':
            return 4;
        case 't':
            return 5;
        case 'g':
            return 6;
        
        // whitespace (space, tab, or newline)
        case ' ':
        case '\t':
        case '\n':
            return 8;

        // delimiters
        case '(':
            return 9;
        case ')':
            return 10;
        case '{':
            return 11;
        case '}':
            return 12;
        case '[':
            return 13;
        case ']':
            return 14;
        case ';':
            return 15;
        case ':':
            return 16;
        
        // operators
        case '+':
            return 17;
        case '-':
            return 18;
        case '*':
            return 19;
        case '%':
            return 20;
        case '^':
            return 21;
        case '.':
            return 22;
        case '=':
            return 23;
        case '!':
            return 24;
    }

    // digits
    if (ch >= '0' && ch <= '9')
        return 1;
    
    // remaining (general) letters
    if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))
        return 0;

    // character not defined by alphabet
    return -1;
}


/* processError:
 * Helper function used by scanner to handle lexical errors encountered during
 * token recognition. Reports the error category, offending token or character,
 * and line number, then terminates program execution.
 */
static void processError(int errorState, string currentInstance, int lookaheadChar, int lineNum) {

    cout << "LEXICAL ERROR: ";

    // determine error category returned by next DFSA state
    switch (errorState) {
        // character not defined by the alphabet (e.g. '$', '?', '@')
        case ERROR_CHAR:
            cout << "character '" << static_cast<char>(lookaheadChar)
                << "' is not defined by the alphabet (line " << lineNum << ")" << endl;
            exit(1);
        
        // invalid identifier: letter encountered after 'x' or its digits
        case ERROR_ID:
            cout << "invalid identifier token '" <<  currentInstance + static_cast<char>(lookaheadChar)
                << "' contains a letter (line " << lineNum << ")" << endl;
            exit(1);
        
        // invalid keyword candidate: digit encountered after letters
        case ERROR_KEYWORD:
            cout << "invalid keyword token '" << currentInstance + static_cast<char>(lookaheadChar)
                << "', contains a digit (line " << lineNum << ")" << endl;
            exit(1);
        
        // invalid integer: letter encountered after digits
        case ERROR_INT:
            cout << "invalid integer token '" << currentInstance + static_cast<char>(lookaheadChar)
                << "', contains a letter (line " << lineNum << ")" << endl;
            exit(1);
        
        // invalid or incomplete operator
        case ERROR_OPERATOR:
            cout << "invalid operator token '" << currentInstance + static_cast<char>(lookaheadChar)
                << "', undefined operation (line " << lineNum << ")" << endl;
            exit(1);
        
        // alphabetic word not found in the reserved keyword table
        case ERROR_UNDEFINED_KEYWORD:
            cout << "invalid word '" << currentInstance
                << "', no such keyword exists (line " << lineNum << ")" << endl;
            exit(1);
    }
    exit(1);
}

/* scanner:
 * Driver for the DFSA transition table. Examines characters from file input
 * using peekNextChar() and determines transitions using charMap().
 * Consumes characters as needed and returns a Token containing its class,
 * instance, and line number upon reaching a final state.
 * Reports lexical errors and terminates execution for invalid input.
 */
Token scanner(ifstream& inputFile) {
    
    // track current line number from input file
    static int currentLine = 1;

    // initialize DFSA state and token instance
    int currentState = INITIAL_STATE;
    string currentInstance;

    // transition to next state in DFSA table until FINAL state is encountered
    while (true) {

        // lookahead one character and determine DFSA table column
        int lookaheadChar = peekNextChar(inputFile);
        int column = charMap(lookaheadChar);
    
        // report lexical error and exit for undefined characters
        if (column == ERROR_CHAR)
            processError(column, currentInstance, lookaheadChar, currentLine);
        
        // update current DFSA state using the lookahead column
        currentState = TRANSITION_TABLE[currentState][column];
        
        // report lexical error and exit for invalid tokens
        if (currentState <= ERROR_ID)
        processError(currentState, currentInstance, lookaheadChar, currentLine);
        
        // check whether final state was encountered by DFSA
        bool isFinalState = (currentState >= FINAL_ID && currentState <= FINAL_PLUS);

        if (isFinalState) {
            
            // final keyword lookup state encountered
            if (currentState == FINAL_KW_LOOKUP) {
                
                // lookup instance in defined keywords and return valid Token
                for (auto [stringKeyword, keywordTokenID] : KEYWORD_TOKENS) {
                    if (currentInstance == stringKeyword) {
                        return {keywordTokenID, stringKeyword, currentLine};
                    }
                }
                
                // report lexical error for undefined keyword instance
                processError(ERROR_UNDEFINED_KEYWORD, currentInstance, lookaheadChar, currentLine);
            }
            
            // otherwise lookup final token ID encountered and return corresponding Token
            for (auto [finalState, tokenID] : FINAL_STATE_TOKENS) {
                if (currentState == finalState)
                    return {tokenID, currentInstance, currentLine};
            }

            // report internal error if a final state has no TokenID mapping
            cout << "ERROR: unmapped final state '" << currentState
                << "', does not exist in DFSA transition table or not mapped to final state/keyword tokens" << endl;
            exit(1);

        }
            
        // handle q0 whitespace self-loop (newline, space, tab)
        if (currentState == INITIAL_STATE) {

            // advance line count when the WS is a newline '\n'
            if (lookaheadChar == '\n')
                currentLine++;
           
            // consume WS and continue without appending to current token instance
            inputFile.get();
            continue;
            
        }

        // consume character and append to token instance, continue with next transition
        currentInstance += inputFile.get();

    }


}


/* testScanner:
 * Wrapper function called by main to repeatedly retrieve tokens from scanner().
 * Displays each token's class, instance, and line number, including EOFtk,
 * then terminates after EOFtk is reached.
 */
void testScanner(ifstream& inputFile) {

    // repeatedly call scanner and display tokens produced
    do {
        // call scanner to get the next token
        Token token = scanner(inputFile);

        // display token information
        cout << tokenName(token.tokenID) << " ('" << token.tokenInstance << "', line " << token.lineNum << ")" << endl;

        // stop when reaching EOF
        if (token.tokenID == EOFtk)
            break;


    } while (true);

}