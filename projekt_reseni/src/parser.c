/*
 * Project: IFJ26 compiler
 * File: parser.c
 * Description: Syntax analysis (recursive descent)
 * Authors: Jeremy Šubrt(xsubrtj00)
 */

#include "parser.h"
#include "error.h"
#include "expression.h"
#include "scanner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Token currentT;
static void ret_type(void);
static void statement_list(void);

/**
 * @brief Loads the next token from the scanner into currentT.
 *
 */
static void advance(void) { currentT = get_next_token(); }

/**
 * @brief Controlling if currentT is same as expected token a jump on another
 * token.
 *
 */
static void expect(TokenType expectT) {

  if (expectT == currentT.type) {
    advance();
  } else {
    error_exit(ERR_SYNTAX, currentT.line, "Not expected token.");
  }
}

/**
 * @brief Controlling header of trenslatet file.
 *
 */
static void prolog(void) {
  expect(TOKEN_KW_IMPORT);
  if (currentT.type != TOKEN_IDENTIFIER ||
      strcmp(currentT.string_value, "ifj26") != 0) {
    error_exit(ERR_SYNTAX, currentT.line, "Wrong programming language.");
  }
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_DOT);
  expect(TOKEN_MULTIPLY);
  expect(TOKEN_EOL);
}

/**
 * @brief Controlling return statement.
 *
 */
static void parse_return(void) {
  expect(TOKEN_KW_RETURN);
  if (currentT.type != TOKEN_EOL) {
    expression(&currentT);
  }
  expect(TOKEN_EOL);
}

/**
 * @brief Controlling assign.
 *
 */
static void parse_assign(void) {
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_ASSIGN);
  expression(&currentT);
  expect(TOKEN_EOL);
}

/**
 * @brief Controlling while cycle.
 *
 */
static void parse_while(void) {
  expect(TOKEN_KW_WHILE);
  expression(&currentT);
  expect(TOKEN_KW_DO);
  expect(TOKEN_EOL);
  expect(TOKEN_INDENT);
  statement_list();
  expect(TOKEN_DEDENT);
}

/**
 * @brief Controlling if, else, else if.
 *
 */
static void parse_if(void) {
  expect(TOKEN_KW_IF);
  expression(&currentT);
  expect(TOKEN_KW_THEN);
  expect(TOKEN_EOL);
  expect(TOKEN_INDENT);
  statement_list();
  expect(TOKEN_DEDENT);
  if (currentT.type == TOKEN_KW_ELSE) {
    expect(TOKEN_KW_ELSE);
    if (currentT.type == TOKEN_KW_IF) {
      parse_if();
    } else {
      expect(TOKEN_EOL);
      expect(TOKEN_INDENT);
      statement_list();
      expect(TOKEN_DEDENT);
    }
  }
}

/**
 * @brief Controlling var or val structure.
 *
 */
static void parse_var_def(void) {
  if (currentT.type == TOKEN_KW_VAR) {
    expect(TOKEN_KW_VAR);
  } else {
    expect(TOKEN_KW_VAL);
  }
  expect(TOKEN_IDENTIFIER);
  ret_type();
  expect(TOKEN_ASSIGN);
  expression(&currentT);
  expect(TOKEN_EOL);
}

/**
 * @brief Controlling each statement.
 *
 * Using switch and calls expression.
 */
static void statement(void) {
  switch (currentT.type) {
  case TOKEN_KW_VAL:
  case TOKEN_KW_VAR:
    parse_var_def();
    break;

  case TOKEN_KW_WHILE:
    parse_while();
    break;

  case TOKEN_KW_IF:
    parse_if();
    break;

  case TOKEN_IDENTIFIER:
    if (scanner_peek(0).type == TOKEN_ASSIGN) {
      parse_assign();
    } else {
      expression(&currentT);
      expect(TOKEN_EOL);
    }
    break;

  case TOKEN_KW_RETURN:
    parse_return();
    break;

  default:
    expression(&currentT);
    expect(TOKEN_EOL);
    break;
  }
}

/**
 * @brief Controlling list of statements.
 *
 */
static void statement_list(void) {
  while (currentT.type != TOKEN_DEDENT) {
    statement();
  }
}

/**
 * @brief Controlling body in function.
 *
 */
static void body(void) {
  if (currentT.type == TOKEN_EOL) {
    expect(TOKEN_EOL);
    expect(TOKEN_INDENT);
    statement_list();
    expect(TOKEN_DEDENT);

  } else {
    expression(&currentT);
    expect(TOKEN_EOL);
  }
}

/**
 * @brief Controllimg data type in functions.
 *
 */
static void data_type(void) {
  if (currentT.type == TOKEN_KW_INT || currentT.type == TOKEN_KW_DOUBLE ||
      currentT.type == TOKEN_KW_STRING || currentT.type == TOKEN_KW_UNIT ||
      currentT.type == TOKEN_KW_BOOLEAN) {
    advance();
  } else {
    error_exit(ERR_SYNTAX, currentT.line, "Unknown data type.");
  }
}

/**
 * @brief Controlling return type of function.
 *
 */
static void ret_type(void) {
  if (currentT.type == TOKEN_COLON) {
    expect(TOKEN_COLON);
    data_type();
  }
}

/**
 * @brief Controlling one parametr in function.
 *
 */
static void param_one(void) {
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_COLON);
  data_type();
}

/**
 * @brief Controlling list of parametrs in function.
 *
 */
static void param(void) {
  if (currentT.type == TOKEN_IDENTIFIER) {
    param_one();
    while (currentT.type == TOKEN_COMMA) {
      expect(TOKEN_COMMA);
      param_one();
    }
  }
}

/**
 * @brief Controlling function.
 *
 */
static void function(void) {
  if (currentT.type == TOKEN_ATMAIN) {
    expect(TOKEN_ATMAIN);
    if (currentT.type == TOKEN_EOL) {
      expect(TOKEN_EOL);
    }
  }
  expect(TOKEN_KW_DEF);
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_LPAREN);
  param();
  expect(TOKEN_RPAREN);
  ret_type();
  expect(TOKEN_ASSIGN);
  body();
}

/**
 * @brief Controlling list of function.
 *
 */
static void function_list(void) {
  while (currentT.type == TOKEN_ATMAIN || currentT.type == TOKEN_KW_DEF) {
    function();
  }
}

/**
 * @brief Controlling the program.
 *
 */
static void program(void) {
  prolog();
  function_list();
  expect(TOKEN_EOF);
}

void parse(void) {
  advance();
  program();
}
