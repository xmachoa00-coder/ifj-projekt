/*
 * Project: IFJ26 compiler
 * File: cleanup.c
 * Description: Central cleanup of all modules before the compiler exits
 * Authors: Adéla Machová (xmachoa00)
 */

#include "cleanup.h"
#include "symtable.h"
#include <stdio.h>

void cleanup_all(void) {
  fprintf(stderr, "[CLEANUP OK]\n"); // temporary message to indicate that
                                     // cleanup_all() was called
  /* Each module adds its own cleanup call here when it is ready.
   * Order: free things that point into other structures first.
   *
   * TODO: generator_cleanup();
   * TODO: semantic_cleanup();
   * TODO: parser_cleanup();      (AST)
   * TODO: symtable_cleanup();
   * TODO: lexer_cleanup();
   */
  cleanup_symtable();
}