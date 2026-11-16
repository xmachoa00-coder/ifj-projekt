/*
 * Project: IFJ26 compiler
 * File: symtable.c
 * Description: symbol table implementation
 * Authors: Adela Machová (xmachoa00)
 */

#include "symtable.h"
#include "hashtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCOPE_CAPACITY 64
#define FUNC_CAPACITY 64
/**
 * @brief Represents a scope in the symbol table.
 */
typedef struct Scope {
  struct Scope *parent;
  HashTable *symbols;
} Scope;
/**
 * @brief Node of a stack of detached scope stacks (needed, because of memory
 * leak in semantic analysis)
 */
typedef struct Detached {
  Scope *scopes;         /*top of the detached stack of scopes */
  struct Detached *next; /*previously detached stack (LIFO order)*/
} Detached;
/**
 * @brief Represents the symbol table
 */
typedef struct Symtable {
  int unic_count;
  HashTable *function;
  Scope *top;
  Detached *detached;
} Symtable;

// Global variable to keep track of the active symbol table
static Symtable *active_table = NULL;

// Forward declaration of the function
static bool add_builtins(Symtable *st);

/* Frees the memory allocated for a symbol */
static void free_symbol(void *p) {
  if (p == NULL) {
    return;
  }
  Symbol *sym = p;
  free(sym->name);
  free(sym->unique_name);
  free(sym->param_types);
  free(sym);
}

/* Pushes a new scope onto the symbol table */
bool symtable_push_scope(Symtable *st) {
  if (st == NULL) {
    return false;
  }
  Scope *scope = malloc(sizeof(Scope)); // allocate mem for new scope
  if (!scope) {
    return false;
  }
  scope->symbols = ht_create(SCOPE_CAPACITY);
  if (!scope->symbols) {
    free(scope);
    return false;
  }
  scope->parent = st->top; // set parent scope
  st->top = scope;
  return true;
}

/* Pops the current scope from the symbol table */
bool symtable_pop_scope(Symtable *st) {
  if (st == NULL || st->top == NULL) {
    return false;
  }
  Scope *old = st->top;
  st->top = old->parent;
  ht_destroy(&old->symbols, free_symbol);
  free(old);
  return true;
}

/* Creates a new symbol table */
Symtable *symtable_create(void) {
  Symtable *st = calloc(1, sizeof(Symtable));
  if (st == NULL) {
    return NULL;
  }

  st->function = ht_create(FUNC_CAPACITY);
  if (st->function == NULL) {
    free(st);
    return NULL;
  }

  if (!add_builtins(st)) {
    ht_destroy(&st->function, free_symbol);
    free(st);
    return NULL;
  }
  active_table = st;
  return st;
}

/* Destroys the symbol table and frees all associated memory */
void symtable_destroy(Symtable *st) {
  if (st == NULL) {
    return;
  }
  while (st->top != NULL) {
    symtable_pop_scope(st);
  }
  // free all allocated mem for all symtables
  while (st->detached != NULL) {
    Detached *d = st->detached;
    st->detached = d->next;
    while (d->scopes != NULL) {
      Scope *old = d->scopes;
      d->scopes = old->parent;
      ht_destroy(&old->symbols, free_symbol);
      free(old);
    }
    free(d);
  }
  ht_destroy(&st->function, free_symbol);
  if (active_table == st) {
    active_table = NULL;
  }
  free(st);
}

/* Detache actual scope */
Scope *symtable_detach_scopes(Symtable *st) {
  if (st == NULL) {
    return NULL;
  }
  Scope *top = st->top;
  if (top != NULL) {
    Detached *d = malloc(sizeof(Detached));
    if (d != NULL) {
      d->scopes = top;
      d->next = st->detached;
      st->detached = d;
    }
  }
  st->top = NULL;
  return top;
}
/* Attach old scope */
void symtable_attach_scopes(Symtable *st, Scope *scopes) {
  if (st == NULL) {
    return;
  }
  if ((scopes != NULL) && (st->detached != NULL) &&
      (st->detached->scopes == scopes)) {
    Detached *d = st->detached;
    st->detached = d->next;
    free(d);
  }
  st->top = scopes;
}

/* Cleans up the symbol table */
void cleanup_symtable(void) { symtable_destroy(active_table); }

/* Copies a string */
static char *copy_string(const char *src) {
  if (src == NULL) {
    return NULL;
  }
  size_t length = strlen(src);
  char *dest = malloc(length + 1);
  if (dest == NULL) {
    return NULL;
  }
  memcpy(dest, src, length + 1);
  return dest;
}
/* Generates a unique name for a variable*/
static char *create_unique_name(const char *name, int count) {
  size_t name_len = strlen(name);
  size_t unique_len = name_len + 20; // dostatečná délka pro číslo
  char *unique_name = malloc(unique_len);
  if (unique_name == NULL) {
    return NULL;
  }
  snprintf(unique_name, unique_len, "%s$%d", name, count);
  return unique_name;
}
/*Declares a new variable in the symbol table*/
SymState symtable_declare_var(Symtable *st, const char *name, DataType type,
                              bool is_mutable, Symbol **out) {
  *out = NULL;
  if (st == NULL || st->top == NULL) {
    return SYM_NOMEM;
  }
  if (name == NULL) {
    return SYM_NOMEM;
  }
  if (ht_find(st->top->symbols, name) != NULL) {
    return SYM_REDEFINED;
  }

  Symbol *sym = calloc(1, sizeof(Symbol));

  if (sym == NULL) {
    return SYM_NOMEM;
  }
  sym->name = copy_string(name);
  if (sym->name == NULL) {
    free(sym);
    return SYM_NOMEM;
  }
  sym->kind = SYM_VARIABLE;
  sym->type = type;
  sym->is_mutable = is_mutable;
  sym->unique_name = create_unique_name(name, st->unic_count);
  if (sym->unique_name == NULL) {
    free_symbol(sym);
    return SYM_NOMEM;
  }

  if (!ht_insert(st->top->symbols, name, sym)) {
    free_symbol(sym);
    return SYM_NOMEM;
  }
  st->unic_count++;
  *out = sym;
  return SYM_OK;
}

/*Declares a new function in the symbol table*/
SymState symtable_declare_func(Symtable *st, const char *name,
                               DataType return_type, bool explicit_type,
                               bool is_main, const DataType *param_types,
                               int param_count, Symbol **out) {
  *out = NULL;
  if (st == NULL) {
    return SYM_NOMEM;
  }
  if (name == NULL) {
    return SYM_NOMEM;
  }
  if (ht_find(st->function, name) != NULL) {
    return SYM_REDEFINED;
  }

  Symbol *sym = calloc(1, sizeof(Symbol));
  if (sym == NULL) {
    return SYM_NOMEM;
  }
  sym->name = copy_string(name);
  if (sym->name == NULL) {
    free(sym);
    return SYM_NOMEM;
  }
  sym->kind = SYM_FUNCTION;
  sym->type = return_type;
  sym->explicit_type = explicit_type;
  sym->is_main = is_main;

  if (param_count != 0) {
    sym->param_types = malloc(param_count * sizeof(DataType));

    if (sym->param_types == NULL) {
      free_symbol(sym);
      return SYM_NOMEM;
    }
    sym->param_count = param_count;
    for (int i = 0; i < param_count; i++) {
      sym->param_types[i] = param_types[i];
    }
  }
  sym->param_count = param_count;

  if (!(ht_insert(st->function, name, sym))) {
    free_symbol(sym);
    return SYM_NOMEM;
  }

  *out = sym;
  return SYM_OK;
}
/**
 * @brief Adds a built-in function to the symbol table.
 *
 * @param st The symbol table to which the function will be added.
 * @param name The name of the function.
 * @param return_type The return type of the function.
 * @param param_types An array of parameter types for the function.
 * @param param_count The number of parameters for the function.
 * @param any Indicates if the function accepts any type of parameter.
 * @return true if the function was added successfully, false otherwise.
 */
static bool add_builtin_function(Symtable *st, const char *name,
                                 DataType return_type,
                                 const DataType *param_types, int param_count,
                                 bool any) {
  Symbol *sym = NULL;
  SymState tmp = symtable_declare_func(st, name, return_type, true, false,
                                       param_types, param_count, &sym);
  if (tmp != SYM_OK) {
    return false;
  }
  sym->is_builtin = true;
  sym->accepts_any = any;
  return true;
}
/**
 * @brief Adds built-in functions to the symbol table.
 *
 * @param st The symbol table to which the built-in functions will be added.
 * @return true if all built-in functions were added successfully, false
 * otherwise.
 */
static bool add_builtins(Symtable *st) {
  const DataType any_param[] = {TYPE_UNKNOWN};
  const DataType int_param[] = {TYPE_INT};
  const DataType double_param[] = {TYPE_DOUBLE};
  const DataType string_param[] = {TYPE_STRING};
  const DataType substr_params[] = {TYPE_STRING, TYPE_INT, TYPE_INT};
  const DataType ord_params[] = {TYPE_STRING, TYPE_INT};

  if (!add_builtin_function(st, "print", TYPE_UNIT, any_param, 1, true)) {
    return false;
  }
  if (!add_builtin_function(st, "readLine", TYPE_STRING, NULL, 0, false)) {
    return false;
  }
  if (!add_builtin_function(st, "readInt", TYPE_INT, NULL, 0, false)) {
    return false;
  }
  if (!add_builtin_function(st, "readDouble", TYPE_DOUBLE, NULL, 0, false)) {
    return false;
  }
  if (!add_builtin_function(st, "subStr", TYPE_STRING, substr_params, 3,
                            false)) {
    return false;
  }
  if (!add_builtin_function(st, "ord", TYPE_INT, ord_params, 2, false)) {
    return false;
  }
  if (!add_builtin_function(st, "chr", TYPE_STRING, int_param, 1, false)) {
    return false;
  }
  if (!add_builtin_function(st, "toStr", TYPE_STRING, any_param, 1, true)) {
    return false;
  }
  if (!add_builtin_function(st, "toInt", TYPE_INT, double_param, 1, false)) {
    return false;
  }
  if (!add_builtin_function(st, "strLength", TYPE_INT, string_param, 1,
                            false)) {
    return false;
  }
  if (!add_builtin_function(st, "readBoolean", TYPE_BOOLEAN, NULL, 0, false)) {
    return false;
  }
  return true;
}
/* looks up a variable in the symbol table, searching through scopes */
Symbol *symtable_lookup_var(const Symtable *st, const char *name) {
  if (st == NULL || st->top == NULL || name == NULL) {
    return NULL;
  }
  Scope *current_scope = st->top;
  while (current_scope != NULL) {
    Symbol *sym = ht_find(current_scope->symbols, name);
    if (sym != NULL) {
      return sym;
    }
    current_scope = current_scope->parent;
  }
  return NULL;
}
/* looks up a function in the symbol table */
Symbol *symtable_lookup_func(const Symtable *st, const char *name) {
  if (st == NULL || st->function == NULL || name == NULL) {
    return NULL;
  }
  return ht_find(st->function, name);
}
