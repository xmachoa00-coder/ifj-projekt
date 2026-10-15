#include "error.h"
#include <stdio.h>
#include <stdlib.h>

_Noreturn void error_exit(ErrorCode error_code, int line, const char *message) {
  fprintf(stderr, "Error on line %d: %s\n", line, message);
  exit(error_code);
}