/*
 * Project: IFJ26 compiler
 * File: scanner.c
 * Description: lexical analyzer (finite-state-machine scanner)
 * Authors: Petra Továrková (xtovarp00)
 */

#ifndef SCANNER_H
#define SCANNER_H

//definitions of token types
typedef enum {
    TOKEN_EOF, // end of file
    TOKEN_EOL, // end of line
    TOKEN_IDENTIFIER, 
    TOKEN_KEYWORD, 
    TOKEN_INT_LITERAL, 
    TOKEN_DOUBLE_LITERAL, 
    TOKEN_STRING_LITERAL,
    TOKEN_PLUS, 
    TOKEN_MINUS, 
    TOKEN_MULTIPLY, 
    TOKEN_DIVIDE,
    TOKEN_ERROR
    TOKEN_LPAREN // left parenthesis
    TOKEN_RPAREN // right parenthesis
    TOKEN_ASSIGN // =
    TOKEN_LT, // <
    TOKEN_GT, // >
    TOKEN_LE, // <=
    TOKEN_GE, // >=
    TOKEN_EQ, // ==
    TOKEN_NE, // !=
    TOKEN_MAIN, 
    TOKEN_FUNCTION, 
    TOKEN_RETURN,
    TOKEN_IF,
    TOKEN_ELSE,
    TOKEN_WHILE,
    TOKEN_DO,
    TOKEN_THEN,
    TOKEN_END,
    TOKEN_NIL, // NIL = null = None
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_NOT,
    TOKEN_BREAK,
    TOKEN_CONTINUE,
    TOKEN_GLOBAL,
    TOKEN_TRUE,
    TOKEN_FALSE,
    TOKEN_LOCAL,
    TOKEN_BOOLEAN,
} TokenType;

// Token structure
typedef struct {
    TokenType type;
    char *value; // for identifiers and literals
} Token;

#endif