#include "generator.h"
#include <stdio.h>

void func_print() {
    printf("LABEL print\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    printf("WRITE LF@value\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void func_readLine(){
    printf("LABEL readLine\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@par\n");
    printf("READ LF@par string\n");
    printf("PUSHS LF@par\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void func_toStr(){
    printf("LABEL toStr\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    printf("FLOAT2STR LF@value LF@value\n");
    printf("PUSHS LF@value\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}