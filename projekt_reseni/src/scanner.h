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
    EOF, // end of file
    EOL, // end of line
    IDENTIFIER,
    KEYWORD,
    INT_LITERAL,
    DOUBLE_LITERAL,
    STRING_LITERAL,
    PLUS,
    MINUS,
    MULTIPLY,
    DIVIDE,
    ERROR,
    LPAREN, // left parenthesis
    RPAREN, // right parenthesis
    ASSIGN, // =
    LT, // <
    GT, // >
    LE, // <=
    GE, // >=
    EQ, // ==
    NE, // !=
    MAIN,
    FUNCTION,
    RETURN,
    IF,
    ELSE,
    WHILE,
    DO,
    THEN,
    END,
    NIL, // NIL = null = None
    AND,
    OR,
    NOT,
    BREAK,
    CONTINUE,
    GLOBAL,
    TRUE,
    FALSE,
    LOCAL,
    BOOLEAN,
} TokenType;

// Token structure
typedef struct {
    TokenType type;
    char *value; // for identifiers and literals
} Token;

#endif