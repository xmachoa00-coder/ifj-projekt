#include "cleanup.h"
#include "error.h"
#include "scanner.h"
#include <stdio.h>

int main(void) {
  // Prozatímní testovací výpis
  printf("Hello, World!\n");
  cleanup_all(); // Call cleanup before exiting
  return 0;
}