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

void func_readInt(){
    printf("LABEL readInt\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("READ LF@value int\n");
    printf("PUSHS LF@value\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void func_readDouble(){
    printf("LABEL readDouble\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("READ LF@value float\n");
    printf("PUSHS LF@value\n");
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

void func_toInt(){
    printf("LABEL toInt\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("POPS LF@value\n");
    printf("FLOAT2INT LF@value LF@value\n");
    printf("PUSHS LF@value\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void func_strLength(){
    printf("LABEL strLength\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@var\n");
    printf("POPS LF@value\n");
    printf("STRLEN LF@var LF@value \n");
    printf("PUSHS LF@var\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void func_subStr(){
    printf("LABEL subStr\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@start\n");
    printf("DEFVAR LF@end\n");
    printf("DEFVAR LF@symb\n");
    printf("DEFVAR LF@x\n");
    printf("DEFVAR LF@y\n");
    printf("POPS LF@end\n");
    printf("POPS LF@start\n");
    printf("POPS LF@value\n");

    printf("STRLEN LF@symb LF@value\n");
    printf("LT LF@var LF@start int@0\n");
    printf("JUMPIFEQ subStr_error LF@var bool@true\n");
    printf("LT LF@var LF@end int@0\n");
    printf("JUMPIFEQ subStr_error LF@var bool@true\n");
    printf("GT LF@var LF@start LF@end\n");
    printf("JUMPIFEQ subStr_error LF@var bool@true\n");
    printf("GT LF@var LF@start LF@symb\n");
    printf("EQ LF@x LF@start LF@symb\n");
    printf("AND LF@y LF@x LF@var\n");
    printf("JUMPIFEQ subStr_error LF@y bool@true\n");
    printf("GT LF@var LF@end LF@symb\n");
    printf("JUMPIFEQ subStr_error LF@var bool@true\n");

    printf("MOVE LF@var string@\n");
    printf("LABEL str_loop\n");
    printf("EQ LF@x LF@start LF@end\n");
    printf("JUMPIFEQ str_end LF@x bool@true\n");
    printf("GETCHAR LF@symb LF@value LF@start\n");
    printf("CONCAT LF@var LF@var LF@symb\n");
    printf("ADD LF@start int@1 LF@start\n");
    printf("JUMP str_loop\n");

    printf("LABEL str_end\n");
    printf("PUSHS LF@var\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
    printf("LABEL subStr_error\n");
    printf("EXIT int@40\n");
}

void func_ord(){

}

void func_chr(){

}