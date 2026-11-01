/*
 * Project: IFJ26 compiler
 * File: symtable.c
 * Description: symbol table implementation
 * Authors: Adela Machová (xmacho00)
 */

#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include "hashtable.h"
#include <string.h>



#define SCOPE_CAPACITY 64
#define FUNC_CAPACITY 64
/**
 * 
*/
typedef struct Scope {
    struct Scope *parent;
    HashTable *symbols;
} Scope;
/**
 * 
*/
typedef struct Symtable
{
    int unic_count;
    HashTable *function;
    Scope *top;   
} Symtable;

static Symtable *active_table = NULL;

static void free_symbol(void *p){
    if (p == NULL) {
        return;
    }
    Symbol *sym = p;
    free(sym->name);
    free(sym->unique_name);
    free(sym->param_types);
    free(sym);
}


bool symtable_push_scope(Symtable *st)
{
    if (st == NULL) {
        return false;
    }
    Scope *scope = malloc(sizeof(Scope)); // alokace paměti pro nový scope
    if (!scope) {
        return false;
    }
    scope->symbols = ht_create(SCOPE_CAPACITY); // vytvoření nové hash tabulky pro symboly
    if (!scope->symbols) {
        free(scope);
        return false;
    }
    scope->parent = st->top; // nastavení rodičovského scope
    st->top = scope; // aktualizace aktuálního scope
    return true;
}

bool symtable_pop_scope(Symtable *st)
{
    if (st == NULL || st->top == NULL) {
        return false;
    }
    Scope *old = st->top; // uložení aktuálního scope
    st->top = old->parent; // nastavení aktuálního scope na rodič
    ht_destroy(&old->symbols, free_symbol); // zničení hash tabulky symbol
    free(old); // uvolnění paměti pro starý scope
    return true;
}

Symtable *symtable_create(void)
{
    Symtable *st = calloc(1, sizeof(Symtable));
    if (st == NULL) {
        return NULL;
    }

    st->function = ht_create(FUNC_CAPACITY);
    if (st->function == NULL) {
        free(st);
        return NULL;
    }
    active_table = st;
    return st;
}
void symtable_destroy(Symtable *st)
{
    if (st == NULL) {
        return;
    }
    while (st->top != NULL) {
        symtable_pop_scope(st);
    }
    ht_destroy(&st->function, free_symbol);
    if (active_table == st) {
        active_table = NULL;
    }
    free(st);
}

void cleanup_symtable(void)
{
   symtable_destroy(active_table);
}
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

SymState symtable_declare_var (Symtable *st, const char *name, DataType type, bool is_mutable, Symbol **out) {
    *out = NULL;
    if (st == NULL|| st->top == NULL) {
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
SymState symtable_declare_func(Symtable *st, const char *name, DataType return_type, bool explicit_type, bool is_main, const DataType *param_types, int param_count, Symbol **out)
{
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

    if (param_count != 0){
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

Symbol *symtable_lookup_var(const Symtable *st, const char *name){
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


Symbol *symtable_lookup_func(const Symtable *st, const char *name){
    if (st == NULL || st->function == NULL || name == NULL) {
        return NULL;
    }
    return ht_find(st->function, name);
}