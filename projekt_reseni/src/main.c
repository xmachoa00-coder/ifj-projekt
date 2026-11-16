#include "cleanup.h"
#include "scanner.h"
#include "parser.h"
#include "error.h"
#include "semantic.h"
#include <stdio.h>

int main(void) {

  scanner_init(stdin);
  AstNode *tree=parse();
  semantic_analysis(tree);
  cleanup_all();
  return 0;
}

