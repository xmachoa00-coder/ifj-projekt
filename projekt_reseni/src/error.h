/*
 * Project: IFJ26 compiler
 * File: error.h
 * Description: Error handling functions
 * Authors: Adéla Machová (xmachoa00)
 *
 * USAGE INSTRUCTIONS FOR TEAM MEMBERS:
 * -----------------------------------
 * - When an error is encountered in any module (scanner, parser, semantics),
 *   call `error_exit(code, line, message)`.
 * - Do NOT call `exit()` directly elsewhere in the codebase.
 * - `error_exit` will automatically invoke `cleanup_all()` from `cleanup.h`
 *   to free all allocated memory before terminating the process.
 */

#ifndef ERROR_H
#define ERROR_H
/**
 * @brief Error codes returned by the compiler.
 *
 * The numeric values are fixed by the IFJ26 specification (section 6)
 * and are used as the process exit code. When one error fits several
 * categories, the more specific code is used.
 */
typedef enum {
  ERR_OK = 0,        /* No error. */
  ERR_LEXICAL = 1,   /* Lexical error (invalid lexeme, bad indentation). */
  ERR_SYNTAX = 2,    /* Syntax error. */
  ERR_UNDEFINED = 3, /*  Undefined function, variable or type; missing @main. */
  ERR_REDEFINITION = 4, /* Unallowed redefinition of function, variable or type;
                           multiple @main. */
  ERR_ARGUMENTS =
      5, /* Incorrect number or type of arguments; @main with parameters. */
  ERR_TYPE = 6,      /* Type compatibility or type inference error. */
  ERR_IMMUTABLE = 7, /* Assignment to a val or a function parameter. */
  ERR_OTHER_SEMANTIC =
      10, /* Other semantic error: illegal return, zero range step... */
  ERR_INTERNAL = 99 /* Internal error (allocation failure). */
} ErrorCode;
/**
 * @brief Report an error to stderr.
 *
 * @param error_code The error code to report.
 * @param line_number The line number where the error occurred (0 if unknown).
 * @param message An optional custom message to provide additional context.
 */
void error_report(ErrorCode error_code, int line_number, const char *message);
/**
 * @brief Report an error to stderr and exit the program.
 *
 * @param error_code The error code to report.
 * @param line_number The line number where the error occurred (0 if unknown).
 * @param message An optional custom message to provide additional context.
 */
void error_exit(ErrorCode error_code, int line_number, const char *message);
#endif // ERROR_H