/*
 * Project: IFJ26 compiler
 * File: cleanup.c
 * Description: Central cleanup of all modules before the compiler exits
 * Authors: Adéla Machová (xmachoa00)
 */

#include "cleanup.h"
#include "ast.h"
#include "scanner.h"
#include "symtable.h"
#include <stdio.h>

void cleanup_all(void) {

  ast_free_all();
  cleanup_symtable();
  scanner_cleanup();
}
