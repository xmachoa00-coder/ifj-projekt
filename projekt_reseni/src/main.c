#include "cleanup.h"
#include "error.h"
#include "generator.h"
#include "parser.h"
#include "scanner.h"
#include "semantic.h"
#include <stdio.h>

int main(void) {

  scanner_init(stdin);
  AstNode *tree = parse();
  semantic_analysis(tree);
  ifj_code(tree);
  cleanup_all();
  return 0;
}
