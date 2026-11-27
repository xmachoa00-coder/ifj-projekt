/*
 * Project: IFJ26 compiler
 * File: cleanup.c
 * Description: Central cleanup of all modules before the compiler exits
 * Authors: Adéla Machová (xmachoa00)
 */

#include "cleanup.h"
#include "symtable.h"
#include <stdio.h>
#include "ast.h"
#include "scanner.h"

void cleanup_all(void) {
  /* Each module adds its own cleanup call here when it is ready.
   * Order: free things that point into other structures first.
   *
   * TODO: generator_cleanup();
   * TODO: semantic_cleanup();
   * TODO: symtable_cleanup();
   */
  ast_free_all();
  cleanup_symtable();
  scanner_cleanup();
}
