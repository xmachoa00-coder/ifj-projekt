/*
 * Project: IFJ26 compiler
 * File: test_symtable.c
 * Description: Unit tests of the symbol table module
 * Authors: Adela Machová (xmachoa00)
 *
 * AI-generated (Claude). Prompt: "napis kompletni test .c i .sh pro symtable
 * (declare_var, declare_func, lookup, scopes, cleanup)"
 */

#include "symtable.h"
#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond)                                                            \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
      failures++;                                                              \
    }                                                                          \
  } while (0)

/* variables without any open scope */
static void test_no_scope(void) {
  Symtable *st = symtable_create();
  Symbol *s = NULL;
  CHECK(st != NULL);

  CHECK(symtable_declare_var(st, "x", TYPE_INT, true, &s) != SYM_OK);
  CHECK(s == NULL);
  CHECK(symtable_lookup_var(st, "x") == NULL);
  CHECK(!symtable_pop_scope(st)); /* pop on empty stack */

  symtable_destroy(st);
}

/* declaring and finding variables in one scope */
static void test_single_scope(void) {
  Symtable *st = symtable_create();
  Symbol *s = NULL;
  Symbol *p = NULL;
  CHECK(st != NULL);
  CHECK(symtable_push_scope(st));

  CHECK(symtable_declare_var(st, "x", TYPE_INT, true, &s) == SYM_OK);
  CHECK(s != NULL);
  CHECK(s->kind == SYM_VARIABLE);
  CHECK(s->type == TYPE_INT);
  CHECK(s->is_mutable);
  CHECK(strcmp(s->name, "x") == 0);
  CHECK(s->unique_name != NULL);
  CHECK(symtable_lookup_var(st, "x") == s);
  CHECK(symtable_lookup_var(st, "y") == NULL);

  /* redefinition in the same scope */
  Symbol *dup = (Symbol *)1;
  CHECK(symtable_declare_var(st, "x", TYPE_DOUBLE, false, &dup) ==
        SYM_REDEFINED);
  CHECK(dup == NULL);
  CHECK(symtable_lookup_var(st, "x") == s); /* original untouched */
  CHECK(s->type == TYPE_INT);

  /* val / parameter is immutable */
  CHECK(symtable_declare_var(st, "p", TYPE_STRING, false, &p) == SYM_OK);
  CHECK(!p->is_mutable);
  CHECK(p->type == TYPE_STRING);

  /* different names get different unique names */
  CHECK(strcmp(s->unique_name, p->unique_name) != 0);

  symtable_destroy(st);
}

/* shadowing and popping scopes */
static void test_shadowing(void) {
  Symtable *st = symtable_create();
  Symbol *outer = NULL;
  Symbol *inner = NULL;
  Symbol *only_outer = NULL;
  CHECK(st != NULL);

  CHECK(symtable_push_scope(st));
  CHECK(symtable_declare_var(st, "x", TYPE_INT, true, &outer) == SYM_OK);
  CHECK(symtable_declare_var(st, "y", TYPE_STRING, false, &only_outer) ==
        SYM_OK);

  CHECK(symtable_push_scope(st));
  /* outer symbols are visible from the inner scope */
  CHECK(symtable_lookup_var(st, "y") == only_outer);
  CHECK(symtable_lookup_var(st, "x") == outer);

  /* shadowing is allowed */
  CHECK(symtable_declare_var(st, "x", TYPE_DOUBLE, false, &inner) == SYM_OK);
  CHECK(inner != NULL && inner != outer);
  CHECK(strcmp(inner->unique_name, outer->unique_name) != 0);
  CHECK(symtable_lookup_var(st, "x") == inner);
  CHECK(inner->type == TYPE_DOUBLE);

  /* leaving the inner scope restores the outer symbol */
  CHECK(symtable_pop_scope(st));
  CHECK(symtable_lookup_var(st, "x") == outer);
  CHECK(outer->type == TYPE_INT);

  /* variable declared only in the inner scope disappears */
  CHECK(symtable_push_scope(st));
  Symbol *tmp = NULL;
  CHECK(symtable_declare_var(st, "tmp", TYPE_INT, true, &tmp) == SYM_OK);
  CHECK(symtable_lookup_var(st, "tmp") == tmp);
  CHECK(symtable_pop_scope(st));
  CHECK(symtable_lookup_var(st, "tmp") == NULL);

  /* last pop, then the stack is empty */
  CHECK(symtable_pop_scope(st));
  CHECK(symtable_lookup_var(st, "x") == NULL);
  CHECK(!symtable_pop_scope(st));

  symtable_destroy(st);
}

/* functions: declaration, lookup, redefinition */
static void test_functions(void) {
  Symtable *st = symtable_create();
  Symbol *f = NULL;
  Symbol *g = NULL;
  const DataType params[] = {TYPE_INT, TYPE_DOUBLE};
  CHECK(st != NULL);

  /* works even without an open scope */
  CHECK(symtable_declare_func(st, "add", TYPE_INT, true, false, params, 2,
                              &f) == SYM_OK);
  CHECK(f != NULL);
  CHECK(f->kind == SYM_FUNCTION);
  CHECK(strcmp(f->name, "add") == 0);
  CHECK(f->type == TYPE_INT);
  CHECK(f->explicit_type);
  CHECK(!f->is_main);
  CHECK(f->param_count == 2);
  CHECK(f->param_types != NULL);
  CHECK(f->param_types[0] == TYPE_INT);
  CHECK(f->param_types[1] == TYPE_DOUBLE);
  CHECK(f->param_types != params); /* own copy */

  CHECK(symtable_lookup_func(st, "add") == f);
  CHECK(symtable_lookup_func(st, "nothing") == NULL);

  /* redefinition (no overloading) */
  Symbol *dup = (Symbol *)1;
  CHECK(symtable_declare_func(st, "add", TYPE_UNIT, false, false, NULL, 0,
                              &dup) == SYM_REDEFINED);
  CHECK(dup == NULL);
  CHECK(symtable_lookup_func(st, "add") == f);

  /* no parameters, inferred return type, @main */
  CHECK(symtable_declare_func(st, "run", TYPE_UNKNOWN, false, true, NULL, 0,
                              &g) == SYM_OK);
  CHECK(g->param_count == 0);
  CHECK(g->param_types == NULL);
  CHECK(!g->explicit_type);
  CHECK(g->type == TYPE_UNKNOWN);
  CHECK(g->is_main);

  /* functions and variables live in separate namespaces */
  CHECK(symtable_lookup_var(st, "add") == NULL);
  CHECK(symtable_push_scope(st));
  Symbol *v = NULL;
  CHECK(symtable_declare_var(st, "add", TYPE_INT, true, &v) == SYM_OK);
  CHECK(symtable_lookup_var(st, "add") == v);
  CHECK(symtable_lookup_func(st, "add") == f);

  symtable_destroy(st);
}

/* many symbols (hash table growth and collisions) */
static void test_many_symbols(void) {
  Symtable *st = symtable_create();
  char name[32];
  Symbol *s = NULL;
  Symbol *found[200];
  CHECK(st != NULL);
  CHECK(symtable_push_scope(st));

  for (int i = 0; i < 200; i++) {
    snprintf(name, sizeof(name), "var_%d", i);
    CHECK(symtable_declare_var(st, name, TYPE_INT, true, &s) == SYM_OK);
    found[i] = s;
  }
  for (int i = 0; i < 200; i++) {
    snprintf(name, sizeof(name), "var_%d", i);
    CHECK(symtable_lookup_var(st, name) == found[i]);
  }
  CHECK(symtable_lookup_var(st, "var_200") == NULL);

  symtable_destroy(st);
}

/* destroy with still open scopes must not crash or leak */
static void test_destroy_open_scopes(void) {
  Symtable *st = symtable_create();
  Symbol *s = NULL;
  const DataType params[] = {TYPE_INT};
  CHECK(st != NULL);
  CHECK(symtable_declare_func(st, "f", TYPE_INT, true, false, params, 1, &s) ==
        SYM_OK);
  CHECK(symtable_push_scope(st));
  CHECK(symtable_declare_var(st, "a", TYPE_INT, true, &s) == SYM_OK);
  CHECK(symtable_push_scope(st));
  CHECK(symtable_declare_var(st, "b", TYPE_INT, true, &s) == SYM_OK);
  symtable_destroy(st); /* no pop_scope before */
}

/* cleanup_symtable() frees the active table and is safe to repeat */
static void test_cleanup(void) {
  Symtable *st = symtable_create();
  Symbol *s = NULL;
  CHECK(st != NULL);
  CHECK(symtable_push_scope(st));
  CHECK(symtable_declare_var(st, "x", TYPE_INT, true, &s) == SYM_OK);

  cleanup_symtable(); /* frees st; st must not be used afterwards */
  cleanup_symtable(); /* second call does nothing */

  /* NULL handling */
  symtable_destroy(NULL);
  CHECK(symtable_lookup_var(NULL, "x") == NULL);
  CHECK(symtable_lookup_func(NULL, "x") == NULL);
  CHECK(!symtable_push_scope(NULL));
  CHECK(!symtable_pop_scope(NULL));
}

int main(void) {
  test_no_scope();
  test_single_scope();
  test_shadowing();
  test_functions();
  test_many_symbols();
  test_destroy_open_scopes();
  test_cleanup();

  if (failures == 0) {
    printf("All symtable tests passed\n");
    return 0;
  }
  printf("%d check(s) FAILED\n", failures);
  return 1;
}