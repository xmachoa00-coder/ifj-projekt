/*
 * Project: IFJ26 compiler
 * File: error.c
 * Description: Error handling functions
 * Authors: Adéla Machová (xmachoa00)
 */
#include "error.h"
#include "cleanup.h"
#include <stdio.h>
#include <stdlib.h>

/**
 * @brief Returns a default error message for the given error code.
 * @param code The error code.
 * @return The default error message for the given error code.
 */
static const char *default_error_message(ErrorCode code) {
  switch (code) {
  case ERR_OK:
    return "no error";
  case ERR_LEXICAL:
    return "lexical error";
  case ERR_SYNTAX:
    return "syntax error";
  case ERR_UNDEFINED:
    return "undefined function, variable or type";
  case ERR_REDEFINITION:
    return "redefinition";
  case ERR_ARGUMENTS:
    return "wrong number or type of arguments";
  case ERR_TYPE:
    return "type error";
  case ERR_IMMUTABLE:
    return "assignment to an immutable variable";
  case ERR_OTHER_SEMANTIC:
    return "semantic error";
  case ERR_INTERNAL:
    return "internal compiler error";
  default:
    return "unknown error";
  }
}

/**
 * @brief Reports an error, cleans up resources, and exits the program.
 * @param error_code The error code to report.
 * @param line_number The line number where the error occurred.
 * @param message The error message to display. If NULL, a default message is
 * used.
 */

void error_exit(ErrorCode error_code, int line_number, const char *message) {
  if (error_code == ERR_OK) {
    error_code = ERR_INTERNAL;      /* calling error_exit with ERR_OK is a bug */
    message = "error_exit called with ERR_OK";
  }
  error_report(error_code, line_number, message);
  cleanup_all();
  exit(error_code);
}

/**
 * @brief Reports an error on stderr.
 * @param error_code The error code to report.
 * @param line_number The line number where the error occurred.
 * @param message The error message to display. If NULL, a default message is
 * used.
 */
void error_report(ErrorCode error_code, int line_number, const char *message) {
  if (message == NULL) {
    message = default_error_message(error_code);
  }
  if (line_number > 0) {
    fprintf(stderr, "Error (code %d) at line %d: %s\n", error_code, line_number,
            message);
  } else {
    fprintf(stderr, "Error (code %d): %s\n", error_code, message);
  }
  return;
}