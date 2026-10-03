#include "error.h"
#include <stdio.h>
#include <stdlib.h>

// Dočasná definice, dokud modul neimplementujeme
void error_exit(int error_code) {
  // Zde můžete implementovat vlastní chování při chybě
  // Například můžete vypsat chybovou zprávu a ukončit program
  fprintf(stderr, "Chyba: %d\n", error_code);
  exit(error_code);
}