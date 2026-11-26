/*
 * Project: IFJ26 compiler
 * File: scanner.h
 * Description: lexical analyzer interface and token definitions
 * Authors: Petra Továrková (xtovarp00)
 */

#ifndef SCANNER_H
#define SCANNER_H

#include <stdbool.h>
#include <stdio.h>

/**
 * @brief Lexical token types 
 */
typedef enum {
  TOKEN_EOF, // end of file
  TOKEN_EOL, // end of line, there is no semicolon
  TOKEN_INDENT,
  TOKEN_DEDENT,

  TOKEN_IDENTIFIER, // variable or function name
  TOKEN_INT_LITERAL,
  TOKEN_DOUBLE_LITERAL,
  TOKEN_STRING_LITERAL,
  TOKEN_UNDERSCORE,

  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_MULTIPLY,
  TOKEN_DIVIDE,
  TOKEN_ASSIGN, // =
  TOKEN_LT,     // <
  TOKEN_GT,     // >
  TOKEN_LE,     // <=
  TOKEN_GE,     // >=
  TOKEN_EQ,     // ==
  TOKEN_NE,     // !=

  TOKEN_ATMAIN, // @main
  TOKEN_DOT,
  TOKEN_COMMA,
  TOKEN_COLON,
  TOKEN_SEMICOLON,
  TOKEN_LPAREN, // (
  TOKEN_RPAREN, // )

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

  // LAMBDAS
  TOKEN_ARROW, // =>

  // LISTS
  TOKEN_KW_LIST,
  TOKEN_LBRACKET, // [
  TOKEN_RBRACKET, // ]
  TOKEN_CONCAT,   // ++

  // CONTROL
  TOKEN_KW_FOR,
  TOKEN_LARROW, // <-

  // BOOLTHEN
  TOKEN_AND, //&&  // only & is mistake
  TOKEN_OR,  //||  // only | is mistake
  TOKEN_NOT, //!   // != is different token
  TOKEN_KW_TRUE,
  TOKEN_KW_FALSE,
  TOKEN_KW_BOOLEAN,

  /* reserved for extensions */
  TOKEN_KW_CASE,
  TOKEN_KW_CLASS,
  TOKEN_KW_EXTENSION,
  TOKEN_KW_MATCH,
  TOKEN_KW_TYPE,
} TokenType;

/**
 * @brief Token returned by scanner.
 */
typedef struct {
  TokenType type;
  int line;       // line number for error messages
  bool nl_before; // newlines before token, because of commas
  long long integer_value;
  double double_value;
  char *string_value;
} Token;

/**
 * @brief Sets the input stream and resets the internal scanner state.
 */
void scanner_init(FILE *input);

/**
 * @brief Consumes and returns the next token; exits with ERR_LEXICAL on error.
 */
Token get_next_token(void);

/**
 * @brief Looks ahead at the upcoming token without consuming it (0 = next).
 */
Token scanner_peek(int n);

/**
 * @brief Frees dynamically allocated string memory owned by token.
 */
void token_free(Token *token);

/**
 * @brief Frees any remaining buffered tokens in the lookahead queue.
 */
void scanner_cleanup(void);

#endif
