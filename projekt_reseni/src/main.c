#include "cleanup.h"
#include "scanner.h"
#include "parser.h"
#include "error.h"
#include <stdio.h>
#include "scanner.h"


int main(void) {

  scanner_init(stdin);
  parse();
  
}

