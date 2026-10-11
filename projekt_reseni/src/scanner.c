/*
 * Project: IFJ26 compiler
 * File: scanner.c
 * Description: lexical analyzer (finite-state-machine scanner)
 * Authors: Petra Továrková (xtovarp00)
 */

#include "scanner.h"
// Dočasná definice, dokud modul neimplementujeme
#include <stdio.h> // for printf
#include <stdlib.h> //for malloc, free
#include <string.h> // for strlen, strcpy, strcmp
#include <ctype.h> // for isalpha, isdigit

typedef enum {
    STATE_START, // new token
    STATE_IDENTIFIER, // middle of identifier
    STATE_NUMBER, // nebo STATE_INT, STATE_DOUBLE
    STATE_STRING,
    STATE_OPERATOR,
    STATE_COMMENT,
    STATE_ERROR
} State;

void error_init5(void) { 
    printf("Init scanner module\n"); 
}