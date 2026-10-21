/*
 * Project: IFJ26 compiler
 * File: error.h
 * Description: error handling
 * Authors: Petra Továrková (xtovarp00)
 */

#ifndef ERROR_H
#define ERROR_H

typedef enum {
    ERR_NONE = 0,
    ERR_LEX = 1,
    ERR_SYNTAX = 2,
    ERR_UNDEFINED = 3,      // also missing @main
    ERR_REDEFINITION = 4,   // also more than one @main
    ERR_ARGUMENTS = 5,
    ERR_TYPE = 6,           // type compatibility or inference error
    ERR_ASSIGN = 7,         // assignment to val or to a function parameter
    ERR_OTHER = 10,         // other semantic errors
    ERR_INTERNAL = 99       // internal compiler error,  malloc failure
} ErrorCode;


/* prints the message to stderr and terminates with the given exit code */
_Noreturn void error_exit(ErrorCode error_code, int line, const char *message);

#endif