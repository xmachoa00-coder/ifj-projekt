/*
 * Project: IFJ26 compiler
 * File: scanner.c
 * Description: lexical analyzer (finite-state-machine scanner)
 * Authors: Petra Továrková (xtovarp00)
 */

#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>
#include <stdbool.h>

//definitions of token types
typedef enum { 
    TOKEN_EOF, // end of file
    TOKEN_EOL, // end of line, there is no semicolon
    TOKEN_INDENT,
    TOKEN_DEDENT, 
    
    TOKEN_IDENTIFIER,  // variable or function name
    TOKEN_INT_LITERAL, 
    TOKEN_DOUBLE_LITERAL,
    TOKEN_STRING_LITERAL,

    /// TOKEN_KEYWORD, ///

    TOKEN_PLUS, 
    TOKEN_MINUS,
    TOKEN_MULTIPLY,
    TOKEN_DIVIDE,
    TOKEN_ASSIGN, // =
    TOKEN_LT, // <
    TOKEN_GT, // >
    TOKEN_LE, // <=
    TOKEN_GE, // >=
    TOKEN_EQ, // ==
    TOKEN_NE, // !=

    TOKEN_COMMA,
    TOKEN_COLON,
    TOKEN_SEMICOLON,
    TOKEN_LPAREN, // left parenthesis
    TOKEN_RPAREN, // right parenthesis

    TOKEN_ATMAIN,
    TOKEN_DEF,
    TOKEN_VAL,
    TOKEN_VAR,
    TOKEN_IMPORT,
    TOKEN_RETURN,
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_DO,
    TOKEN_THEN

    //VALMEM
    TOKEN_DOT

    //FUNEXP 

    //LAMBDAS
    TOKEN_IMPLICATION, // =>

    //LISTS
    TOKEN_LIST,
    TOKEN_LBRACKET,  // [
    TOKEN_RBRACKET,  // ]
    TOKEN_INCREMENT, // ++
    TOKEN_DECREMENT, // --

    //CONTROL
    TOKEN_FOR,
    TOKEN_LARROW, // <-,

    //BOOLTHEN
    TOKEN_AND,  //&&  // only & is mistake
    TOKEN_OR,   //||  // only | is mistake
    TOKEN_NOT,  //!   // != is different token
    TOKEN_TRUE,
    TOKEN_FALSE,
    TOKEN_BOOLEAN,
    //TOKEN_RETURN, // asi tam nema byt jako token
    
    TOKEN_INT,
    TOKEN_DOUBLE,
    TOKEN_STRING,
    TOKEN_UNIT,

    //OTHER BUT WHY NOT??

} TokenType;

// Token structure
typedef struct {
    TokenType type; 
    int line; 
    bool nl_before; // newlines before token, because of commas
    long long integer;
    double double;
    char *string; 
} Token;

void  scanner_init(FILE *input); 

Token get_next_token(void); //nemusi to byt ukazatel
    

    




#endif