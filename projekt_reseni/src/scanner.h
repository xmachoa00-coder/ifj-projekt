/*
 * Project: IFJ26 compiler
 * File: scanner.h
 * Description: lexical analyzer 
 * Authors: Petra Továrková (xtovarp00)
 */

#ifndef SCANNER_H
#define SCANNER_H

#include <stdio.h>
#include <stdbool.h>

/* Token types */
typedef enum { 
    TOKEN_EOF, // end of file
    TOKEN_EOL, // end of line, there is no semicolon
    TOKEN_INDENT,
    TOKEN_DEDENT, 
    
    TOKEN_IDENTIFIER,  // variable or function name
    TOKEN_INT_LITERAL, 
    TOKEN_DOUBLE_LITERAL,
    TOKEN_STRING_LITERAL,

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
    
    TOKEN_ATMAIN,  // @main
    TOKEN_DOT,
    TOKEN_COMMA,
    TOKEN_COLON,
    TOKEN_SEMICOLON,
    TOKEN_LPARENTH, // (
    TOKEN_RPARENTH, // )
    TOKEN_LBRACE, // {
    TOKEN_RBRACE, // }

    TOKEN_KW_DEF,
    TOKEN_KW_VAL,
    TOKEN_KW_VAR,
    TOKEN_KW_IMPORT,
    TOKEN_KW_RETURN,
    TOKEN_KW_IF,
    TOKEN_KW_ELSE,
    TOKEN_KW_WHILE,
    TOKEN_KW_DO,
    TOKEN_KW_THEN,
    TOKEN_KW_INT,
    TOKEN_KW_DOUBLE,
    TOKEN_KW_STRING,
    TOKEN_KW_UNIT,

    //VALMEM

    //FUNEXP 

    //LAMBDAS
    TOKEN_ARROW, // =>

    //LISTS
    TOKEN_KW_LIST,
    TOKEN_LBRACKET,  // [
    TOKEN_RBRACKET,  // ]
    TOKEN_CONCAT, // ++

    //CONTROL
    TOKEN_KW_FOR,
    TOKEN_LARROW, // <-

    //BOOLTHEN
    TOKEN_AND,  //&&  // only & is mistake
    TOKEN_OR,   //||  // only | is mistake
    TOKEN_NOT,  //!   // != is different token
    TOKEN_KW_TRUE,
    TOKEN_KW_FALSE,
    TOKEN_KW_BOOLEAN,

    /* reserved for extensions */
    TOKEN_KW_CASE,
    TOKEN_KW_CLASS,
    TOKEN_KW_EXTENSION,
    TOKEN_KW_MATCH,
    TOKEN_KW_TYPE,

    TOKEN_UNKNOWN, // lexical error
} TokenType;

/* token returned by scanner */
typedef struct {
    TokenType type; 
    int line; 
    bool nl_before; // newlines before token, because of commas
    long long integer_value;
    double double_value;
    char *string_value; 
} Token;

/* set the input stream and resets the scanner state */
void  scanner_init(FILE *input); 

/* returns the next token */
/* lexical error exits with code 1 */
Token get_next_token(void); //nemusi to byt ukazatel asi
  
/* look ahead at a token, 0 means the next token */
Token scanner_peek(int n);
    
/* free memory owned by token */
void token_free(Token *token);
  
#endif