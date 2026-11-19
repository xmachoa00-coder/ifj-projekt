#include "cleanup.h"
#include "scanner.h"
#include "parser.h"
#include "error.h"
#include <stdio.h>
#include "semantic.h"
#include "generator.h"

int main(void) {

  scanner_init(stdin);
  AstNode *tree=parse();
  semantic_analysis(tree);
  ifj_code(tree);
  cleanup_all();
  return 0;
}

