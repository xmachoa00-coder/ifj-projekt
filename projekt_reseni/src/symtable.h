/*
 * Project: IFJ26 compiler
 * File: scanner.c
 * Description: lexical analyzer (finite-state-machine scanner)
 * Authors: Petra Továrková (xtovarp00)
 */
#ifndef SYMTABLE_H
#define SYMTABLE_H
#include <stdbool.h>
#include "ast.h"

typedef enum {
    SYM_VARIABLE,
    SYM_FUNCTION,
    SYM_TYPE
} SymKind;

typedef struct Symbol {
    SymKind kind;
    char *name;
    DataType type;
    // for variables and function parameters
    bool is_mutable;
    char *unique_name; // Unique name for the symbol, used for code generation
    //for functions
    DataType *param_types;
    int param_count;
    bool explicit_type;
    bool in_progress;
    bool is_main;
    bool is_builtin;
    bool accepts_any;
} Symbol;

#endif
