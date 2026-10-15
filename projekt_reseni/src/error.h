#ifndef ERROR_H
#define ERROR_H

typedef enum {
    ERR_LEX = 1,
    ERR_SYNTAX = 2,
    ERR_SEMANTIC = 3,
    ERR_INTERNAL = 99
} ErrorCode;

_Noreturn void error_exit(ErrorCode error_code, int line, const char *message);

#endif