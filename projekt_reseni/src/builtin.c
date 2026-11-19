#include "generator.h"
#include <stdio.h>
/* Generates the built-in function print(value: Any): Unit
* Prints a value to the standard output.
* If the value is nil (Unit), it prints "()".
*/
void func_print() {
    printf("LABEL print\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@type\n"); // Helper variable to check type
    printf("MOVE LF@value LF@$1\n"); // Get argument from the stack
    printf("TYPE LF@type LF@value\n"); // Check if the type is nil
    printf("JUMPIFEQ print_nil LF@type string@nil\n");
    printf("JUMP print_end\n"); // If not nil, skip to print

    printf("LABEL print_nil\n");
    printf("MOVE LF@value string@()\n"); // Change nil to string "()"

    // Print the value and end function
    printf("LABEL print_end\n");
    printf("WRITE LF@value\n");
    printf("PUSHS nil@nil\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/*
* Generates the built-in function readLine(): String
* Reads a line from input. If EOF or error, returns an empty string "".
*/
void func_readLine(){
    printf("LABEL readLine\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@type\n");
    printf("DEFVAR LF@value\n");
    printf("READ LF@value string\n"); // Read string from input
    printf("TYPE LF@type LF@value\n"); // Check for error or EOF (returns nil)
    printf("JUMPIFEQ readLine_err LF@type string@nil\n");
    printf("PUSHS LF@value\n"); // Success - put string on stack
    printf("POPFRAME\n");
    printf("RETURN\n");

    // Error - put empty string on stack
    printf("LABEL readLine_err\n");
    printf("PUSHS string@\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/*
* Generates the built-in function readInt(): Int
* Reads an integer. If EOF or error, returns 0.
*/
void func_readInt(){
    printf("LABEL readInt\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@type\n");
    printf("READ LF@value int\n"); // Read integer
    printf("TYPE LF@type LF@value\n"); // Check for error or EOF
    printf("JUMPIFEQ readInt_err LF@type string@nil\n");
    printf("PUSHS LF@value\n"); // Success - return integer
    printf("POPFRAME\n");
    printf("RETURN\n");

    printf("LABEL readInt_err\n"); // Error - return 0
    printf("PUSHS int@0\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/*
* Generates the built-in function readDouble(): Double
* Reads a double (float). If EOF or error, returns 0.0.
*/
void func_readDouble(){
    printf("LABEL readDouble\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@type\n");
    printf("READ LF@value float\n"); // Read float
    printf("TYPE LF@type LF@value\n"); // Check for error or EOF
    printf("JUMPIFEQ readDouble_err LF@type string@nil\n");
    printf("PUSHS LF@value\n"); // Success - return float
    printf("POPFRAME\n");
    printf("RETURN\n");

    // Error - return 0.0
    printf("LABEL readDouble_err\n");
    printf("PUSHS float@0x0p+0\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void func_readBoolean(){
    printf("LABEL readBoolean\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@type\n");
    printf("READ LF@value bool\n"); // Read bool
    printf("TYPE LF@type LF@value\n"); // Check for error or EOF
    printf("JUMPIFEQ readBoolean_err LF@type string@nil\n");
    printf("PUSHS LF@value\n"); // Success - return true
    printf("POPFRAME\n");
    printf("RETURN\n");

    printf("LABEL readBoolean_err\n"); // Error - return false
    printf("PUSHS bool@false\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/*
* Generates the built-in function toStr(value: Any): String
* Converts a value to a string.
*/
void func_toStr(){
    printf("LABEL toStr\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@var\n");
    printf("MOVE LF@value LF@$1\n");
    
    // Find the type and jump to the correct conversion
    printf("TYPE LF@var LF@value\n");
    printf("JUMPIFEQ toStr_int LF@var string@int\n");
    printf("JUMPIFEQ toStr_float LF@var string@float\n");
    printf("JUMPIFEQ toStr_bool LF@var string@bool\n");
    printf("JUMPIFEQ toStr_nil LF@var string@nil\n");
    printf("JUMP toStr_end\n"); // If it is already a string

    // Int to string
    printf("LABEL toStr_int\n");
    printf("INT2STR LF@value LF@value\n");
    printf("JUMP toStr_end\n");

    // Float to string
    printf("LABEL toStr_float\n");
    printf("FLOAT2STR LF@value LF@value\n");
    printf("JUMP toStr_end\n");

    // Bool to string ("true" or "false")
    printf("LABEL toStr_bool\n");
    printf("JUMPIFEQ bool_true LF@value bool@true\n");
    printf("MOVE LF@value string@false\n");
    printf("JUMP toStr_end\n");
    printf("LABEL bool_true\n");
    printf("MOVE LF@value string@true\n");
    printf("JUMP toStr_end\n");

    // Nil to "()"
    printf("LABEL toStr_nil\n");
    printf("MOVE LF@value string@()\n");
    printf("JUMP toStr_end\n");

    // End function
    printf("LABEL toStr_end\n");
    printf("PUSHS LF@value\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/*
* Generates the built-in function toInt(value: Double): Int
* Converts a float to an integer (removes decimal part).
*/
void func_toInt(){
    printf("LABEL toInt\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("MOVE LF@value LF@$1\n");
    printf("FLOAT2INT LF@value LF@value\n"); // Convert float to int
    printf("PUSHS LF@value\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/*
* Generates the built-in function strLength(value: String): Int
* Returns the length of the string.
*/
void func_strLength(){
    printf("LABEL strLength\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@var\n");
    printf("MOVE LF@value LF@$1\n");
    printf("STRLEN LF@var LF@value \n"); // Get string length
    printf("PUSHS LF@var\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/*
* Generates the built-in function subStr(value: String, start: Int, end: Int): String
* Returns a substring. Exits with error 40 if indexes are wrong.
*/
void func_subStr(){
    printf("LABEL subStr\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@var\n"); // Result substring
    printf("DEFVAR LF@value\n"); // Original string
    printf("DEFVAR LF@start\n"); // Start index
    printf("DEFVAR LF@end\n"); // End index
    printf("DEFVAR LF@symb\n"); // Current character / string length
    printf("DEFVAR LF@x\n"); // Helper variable
    printf("DEFVAR LF@y\n"); // Helper variable
    
    // Get arguments from stack (end, start, value)
    printf("MOVE LF@end LF@$3\n");
    printf("MOVE LF@start LF@$2\n");
    printf("MOVE LF@value LF@$1\n");

    // Check if indexes are valid
    printf("STRLEN LF@symb LF@value\n"); // Get total length
    printf("LT LF@var LF@start int@0\n");
    printf("JUMPIFEQ subStr_error LF@var bool@true\n"); // start < 0
    printf("LT LF@var LF@end int@0\n");
    printf("JUMPIFEQ subStr_error LF@var bool@true\n"); // end < 0
    printf("GT LF@var LF@start LF@end\n");
    printf("JUMPIFEQ subStr_error LF@var bool@true\n"); // start > end

    // Check if start > string length
    printf("GT LF@var LF@start LF@symb\n");
    printf("EQ LF@x LF@start LF@symb\n");
    printf("OR LF@y LF@x LF@var\n");
    printf("JUMPIFEQ subStr_error LF@y bool@true\n");

    printf("GT LF@var LF@end LF@symb\n");
    printf("JUMPIFEQ subStr_error LF@var bool@true\n"); // end > string length

    printf("MOVE LF@var string@\n"); // Start with an empty string

    // Loop to build the substring
    printf("LABEL subStr_loop\n");
    printf("EQ LF@x LF@start LF@end\n");
    printf("JUMPIFEQ subStr_end LF@x bool@true\n"); // End loop if start == end

    // Get character and add it to the result
    printf("GETCHAR LF@symb LF@value LF@start\n");
    printf("CONCAT LF@var LF@var LF@symb\n");

    // Move to next index and repeat
    printf("ADD LF@start int@1 LF@start\n");
    printf("JUMP subStr_loop\n");

    // Success - return substring
    printf("LABEL subStr_end\n");
    printf("PUSHS LF@var\n");
    printf("POPFRAME\n");
    printf("RETURN\n");

    // Error - exit with code 40
    printf("LABEL subStr_error\n");
    printf("EXIT int@40\n");
}

/*
* Generates the built-in function ord(value: String, index: Int): Int
* Returns ASCII code of character at given index. Returns -1 if index is invalid.
*/
void func_ord(){
    printf("LABEL ord\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@value\n");
    printf("DEFVAR LF@index\n");
    printf("DEFVAR LF@length\n");
    printf("DEFVAR LF@var\n");

    // Get arguments from stack
    printf("MOVE LF@index LF@$2\n");
    printf("MOVE LF@value LF@$1\n");
    printf("STRLEN LF@length LF@value\n"); // Get string length

    // Check if string is empty or index is invalid
    printf("EQ LF@var LF@length int@0\n");
    printf("JUMPIFEQ ord_end LF@var bool@true\n"); // Empty string -> return -1

    printf("LT LF@var LF@index LF@length\n");
    printf("JUMPIFEQ ord_end LF@var bool@false\n"); // Index >= length -> return -1

    printf("LT LF@var LF@index int@0\n");
    printf("JUMPIFEQ ord_end LF@var bool@true\n"); // Index < 0 -> return -1

    // Get ASCII value
    printf("STRI2INT LF@var LF@value LF@index\n");

    // Success - return ASCII value
    printf("PUSHS LF@var\n");
    printf("POPFRAME\n");
    printf("RETURN\n");

    // Error - return -1
    printf("LABEL ord_end\n");
    printf("PUSHS int@-1\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

/*
* Generates the built-in function chr(code: Int): String
* Converts ASCII code to a 1-character string.
*/
void func_chr(){
    printf("LABEL chr\n");
    printf("PUSHFRAME\n");
    printf("DEFVAR LF@code\n");
    printf("DEFVAR LF@var\n");

    // Get argument from stack
    printf("MOVE LF@code LF@$1\n");

    // Convert integer to character (interpreter will crash with error 58 if invalid)
    printf("INT2CHAR LF@var LF@code\n");
    printf("PUSHS LF@var\n");
    printf("POPFRAME\n");
    printf("RETURN\n");
}

void built_func(void){
    func_print();
    func_readLine();
    func_readInt();
    func_readDouble();
    func_readBoolean();
    func_toStr();
    func_toInt();
    func_strLength();
    func_subStr();
    func_ord();
    func_chr();
}