/*
 * Project: IFJ26 compiler
 * File: symtable.h
 * Description: symbol table implementation
 * Authors: Adela Machová (xmachoa00)
 */
#ifndef SYMTABLE_H
#define SYMTABLE_H
#include "ast.h"
#include <stdbool.h>

typedef enum { SYM_VARIABLE, SYM_FUNCTION } SymKind;
typedef enum { SYM_OK, SYM_REDEFINED, SYM_NOMEM } SymState;

/**
 * @brief Represents a symbol in the symbol table.
 *
 * This structure holds information about a variable or function.
 */
typedef struct Symbol {
  SymKind kind;
  char *name;
  DataType type;

  // for variables and function parameters
  bool is_mutable;
  char *unique_name; // Unique name for the symbol, used for code generation

  // for functions
  DataType *param_types; // Array of parameter types for functions
  int param_count;
  bool explicit_type; // Indicates if the return type was explicitly declared
  bool in_progress;
  bool is_main;     // Indicates if the function is the @main function
  bool is_builtin;  // Indicates if the function is a built-in function
  bool accepts_any; // Indicates if the function accepts any type of argument
  bool is_analyzed; // Indicates if the function has been analyzed for semantic
                    // correctness
} Symbol;

typedef struct Symtable Symtable; // symbol table structure
typedef struct Scope Scope;       // scope structure

/**
 * @brief Cleans up the symbol table and frees all associated memory.
 *
 * This function should be called before the compiler exits to ensure that
 * all memory allocated for the symbol table is properly freed.
 */
void cleanup_symtable(void);

/**
 * @brief Creates a new symbol table.
 *
 * This function allocates memory for a new symbol table and initializes it.
 * It also adds built-in functions to the symbol table.
 *
 * @return A pointer to the newly created symbol table, or NULL if memory
 * allocation fails.
 */
Symtable *symtable_create(void);
/**
 * @brief Destroys the symbol table and frees all associated memory.
 *
 * This function should be called when the symbol table is no longer needed.
 * It frees all symbols and scopes in the symbol table.
 *
 * @param st A pointer to the symbol table to destroy.
 */
void symtable_destroy(Symtable *st);
/**
 * @brief Pushes a new scope onto the symbol table.
 *
 * This function creates a new scope and adds it to the top of the symbol table.
 * It is used to manage variable and function declarations in different scopes.
 *
 * @param st A pointer to the symbol table.
 * @return true if the scope was successfully pushed, false if memory allocation
 * fails.
 */
bool symtable_push_scope(Symtable *st);
/**
 * @brief Pops the current scope from the symbol table.
 *
 * This function removes the top scope from the symbol table and frees all
 * symbols in that scope. It is used to exit a scope when it is no longer
 * needed.
 *
 * @param st A pointer to the symbol table.
 * @return true if the scope was successfully popped, false if there is no scope
 * to pop.
 */
bool symtable_pop_scope(Symtable *st);

/**
 * @brief Detaches the current scopes from the symbol table
 *
 * @param st The symbol table from which the scopes will be detached
 * @return The detached scopes, or NULL if there are no scopes to detach
 */
Scope *symtable_detach_scopes(Symtable *st);
/**
 * @brief Attaches previously detached scopes back to the symbol table
 *
 * @param st The symbol table to which the scopes will be attached
 * @param scopes The scopes to be attached
 * @return true if the scopes were successfully attached, false otherwise
 */
void symtable_attach_scopes(Symtable *st, Scope *scopes);

/**
 * @brief Declares a new variable in the current scope of the symbol table.
 *
 * This function adds a new variable symbol to the current scope of the symbol
 * table. It checks for redefinition and allocates memory for the symbol.
 *
 * @param st A pointer to the symbol table.
 * @param name The name of the variable.
 * @param type The data type of the variable.
 * @param is_mutable Indicates if the variable is mutable.
 * @param out A pointer to a Symbol pointer that will point to the newly created
 * symbol.
 * @return SYM_OK if successful, SYM_REDEFINED if the variable is already
 * defined, or SYM_NOMEM if memory allocation fails.
 */
SymState symtable_declare_var(Symtable *st, const char *name, DataType type,
                              bool is_mutable, Symbol **out);
/**
 * @brief Declares a new function in the symbol table.
 *
 * This function adds a new function symbol to the symbol table. It checks for
 * redefinition and allocates memory for the symbol. It also stores information
 * about the function's parameters and return type.
 *
 * @param st A pointer to the symbol table.
 * @param name The name of the function.
 * @param return_type The return type of the function.
 * @param explicit_type Indicates if the return type was explicitly declared.
 * @param is_main Indicates if the function is the @main function.
 * @param param_types An array of parameter types for the function.
 * @param param_count The number of parameters for the function.
 * @param out A pointer to a Symbol pointer that will point to the newly created
 * symbol.
 * @return SYM_OK if successful, SYM_REDEFINED if the function is already
 * defined, or SYM_NOMEM if memory allocation fails.
 */
SymState symtable_declare_func(Symtable *st, const char *name,
                               DataType return_type, bool explicit_type,
                               bool is_main, const DataType *param_types,
                               int param_count, Symbol **out);
/**
 * @brief Looks up a variable in the symbol table.
 *
 * This function searches for a variable symbol in the current scope and its
 * parent scopes.
 *
 * @param st A pointer to the symbol table.
 * @param name The name of the variable to look up.
 * @return A pointer to the Symbol if found, or NULL if not found.
 */
Symbol *symtable_lookup_var(const Symtable *st, const char *name);

/**
 * @brief Looks up a function in the symbol table.
 *
 * This function searches for a function symbol in the current scope and its
 * parent scopes.
 *
 * @param st A pointer to the symbol table.
 * @param name The name of the function to look up.
 * @return A pointer to the Symbol if found, or NULL if not found.
 */
Symbol *symtable_lookup_func(const Symtable *st, const char *name);
#endif
