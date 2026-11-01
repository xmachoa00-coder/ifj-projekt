/*
 * Project: IFJ26 compiler
 * File: symtable.h
 * Description: symbol table implementation
 * Authors: Adela Machová (xmacho00)
 */
#ifndef SYMTABLE_H
#define SYMTABLE_H
#include "ast.h"
#include <stdbool.h>

typedef enum { SYM_VARIABLE, SYM_FUNCTION, SYM_TYPE } SymKind;
typedef enum { SYM_OK, SYM_REDEFINED, SYM_NOMEM } SymState;

typedef struct Symbol {
  SymKind kind;
  char *name;
  DataType type;
  // for variables and function parameters
  bool is_mutable;
  char *unique_name; // Unique name for the symbol, used for code generation
  // for functions
  DataType *param_types;
  int param_count;
  bool explicit_type;
  bool in_progress;
  bool is_main;
  bool is_builtin;
  bool accepts_any;
} Symbol;

typedef struct Symtable Symtable;

void cleanup_symtable(void);

Symtable *symtable_create(void);

void symtable_destroy(Symtable *st);

bool symtable_push_scope(Symtable *st);

bool symtable_pop_scope(Symtable *st);

SymState symtable_declare_var(Symtable *st, const char *name, DataType type, bool is_mutable, Symbol **out);

SymState symtable_declare_func(Symtable *st, const char *name, DataType return_type, bool explicit_type, bool is_main, const DataType *param_types, int param_count, Symbol **out);

Symbol *symtable_lookup_var(const Symtable *st, const char *name);

Symbol *symtable_lookup_func(const Symtable *st, const char *name);
#endif
