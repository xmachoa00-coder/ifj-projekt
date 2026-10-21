/*
 * Project: IFJ26 compiler
 * File: error.c
 * Description: error handling
 * Authors: Petra Továrková (xtovarp00) 
 */

#include "error.h"
#include <stdio.h>
#include <stdlib.h>

_Noreturn void error_exit(ErrorCode error_code, int line, const char *message) {
  if (line > 0) {
    fprintf(stderr, "Error (code %d) on line %d: %s\n", (int)error_code, line, message);
  } else {
    fprintf(stderr, "Error (code %d): %s\n", (int)error_code, message);
  }
  exit(error_code);
} 


#endif