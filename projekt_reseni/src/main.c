#include "cleanup.h"
#include "scanner.h"
#include "parser.h"
#include "error.h"
#include <stdio.h>

int main(void) {

  scanner_init(stdin);
  parse();
  
  cleanup_all();
  return 0;
}

