/*
 * Project: IFJ26 compiler
 * File: scanner.c
 * Description: lexical analyzer (finite-state-machine scanner)
 * Authors: Petra Továrková (xtovarp00)
 */

#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include "hashtable.h"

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
typedef struct Symbol_table
{
    int unic_count;
    HashTable *function;
    Scope *top;   
};

void free_symbol(void *p){
    Symbol *sym = p;
    free(sym->name);
    free(sym->unique_name);
    free(sym);
}

void symtable_push_scope(Symtable *st)
{
    Scope *scope = malloc(sizeof(Scope)); // alokace paměti pro nový scope
    if (!scope) {
        fprintf(stderr, "Error: Failed to allocate memory for new scope\n");
        exit(1);
    }
    scope->symbols = ht_create(SCOPE_CAPACITY); // vytvoření nové hash tabulky pro symboly
    if (!scope->symbols) {
        fprintf(stderr, "Error: Failed to create symbol table for new scope\n");
        free(scope);
        exit(1);
    }
    scope->parent = st->top; // nastavení rodičovského scope
    st->top = scope; // aktualizace aktuálního scope
}

void symtable_pop_scope(Symtable *st)
{
    if (st->top == NULL|| st == NULL) {
        fprintf(stderr, "Error: No scope to pop\n");
        exit(1);
    }
    Scope *old = st->top; // uložení aktuálního scope
    st->top = old->parent; // nastavení aktuálního scope na rodič
    ht_destroy(old->symbols, free_symbol); // zničení hash tabulky symbol
    free(old); // uvolnění paměti pro starý scope
}

Symtable *symtable_create(void)
{
    Symtable *st = calloc(1, sizeof(Symtable));
    if (st == NULL) {
        return NULL;
    }

    st->functions = ht_create(FUNC_CAPACITY);
    if (st->functions == NULL) {
        free(st);
        return NULL;
    }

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
    ht_destroy(st->function, free_symbol);
    free(st);
}
