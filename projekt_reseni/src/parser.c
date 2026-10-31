/*
 * Project: IFJ26 compiler
 * File: parser.c
 * Description: Syntax analysis (recursive descent)
 * Authors: Jeremy Šubrt(xsubrtj00)
 */

#include "parser.h"
#include "scanner.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "expression.h"

static Token currentT;
/**
 * @brief Loads the next token from the scanner into currentT.
 * 
 */
static void advance(void){
    currentT=get_next_token();
}

/**
 * @brief Controlling if currentT is same as expected token a jump on another token.
 *
 */ 
static void expect(TokenType expectT){

    if (expectT==currentT.type)
    {
        advance();
    }
    else{
        error_exit(ERR_SYNTAX, currentT.line, "Not expected token.");
    }
    
}

/**
 * @brief Controlling header of trenslatet file.
 *
 */ 
static void prolog(void){
    expect(TOKEN_KW_IMPORT);
    if (currentT.type!=TOKEN_IDENTIFIER || strcmp(currentT.string_value,"ifj26")!=0)
    {
        error_exit(ERR_SYNTAX, currentT.line, "Wrong programming language.");
    }
    expect(TOKEN_IDENTIFIER);
    expect(TOKEN_DOT);
    expect(TOKEN_MULTIPLY);
    expect(TOKEN_EOL);
}

//TODO: parses statement in block
static void statement_list(void){
    while (currentT.type!=TOKEN_DEDENT)
    {
        /* code */
    }
    

}

/**
 * @brief Controlling body in function.
 *
 */ 
static void body(void){
    if (currentT.type==TOKEN_EOL)
    {
        expect(TOKEN_EOL);
        expect(TOKEN_INDENT); 
        statement_list();
        expect(TOKEN_DEDENT);
        
    }else{
        //TODO: expression();
        expect(TOKEN_EOL);
    }
}

/**
 * @brief Controllimg data type in functions. 
 * 
 */ 
static void data_type(void){
    if (currentT.type==TOKEN_KW_INT || currentT.type==TOKEN_KW_DOUBLE || currentT.type==TOKEN_KW_STRING || currentT.type==TOKEN_KW_UNIT || currentT.type==TOKEN_KW_BOOLEAN)
    {
        advance();
    }else
    {
        error_exit(ERR_SYNTAX,currentT.line,"Unknown data type.");
    } 
}

/**
 * @brief Controlling return type of function.
 *
 */ 
static void ret_type(void){
    if (currentT.type==TOKEN_COLON)
    {
        expect(TOKEN_COLON);
        data_type();
    }
    
}

/**
 * @brief Controlling one parametr in function.
 *
 */ 
static void param_one(void){
        expect(TOKEN_IDENTIFIER);
        expect(TOKEN_COLON);
        data_type();
}

/**
 * @brief Controlling list of parametrs in function.
 *
 */ 
static void param(void){
    if (currentT.type==TOKEN_IDENTIFIER)
    {
        param_one();
        while(currentT.type==TOKEN_COMMA)
        {
            expect(TOKEN_COMMA);
            param_one();
        }
    }

}

/**
 * @brief Controlling function.
 *
 */ 
static void function(void){
    if (currentT.type==TOKEN_ATMAIN)
    {
        expect(TOKEN_ATMAIN);
        if (currentT.type==TOKEN_EOL)
        {
            expect(TOKEN_EOL);
        }
        
    }
    expect(TOKEN_KW_DEF);
    expect(TOKEN_IDENTIFIER);
    expect(TOKEN_LPAREN);
    param();
    expect(TOKEN_RPAREN);
    ret_type();
    expect(TOKEN_ASSIGN);
    body();
    
    
}
 
/**
 * @brief Controlling list of function.
 *
 */ 
static void function_list(void){
    while (currentT.type==TOKEN_ATMAIN||currentT.type==TOKEN_KW_DEF)
    {
        function();
    }
}

/**
 * @brief Controlling the program.
 *
 */ 
static void program(void){
    prolog();
    function_list();
    expect(TOKEN_EOF);

}

void parse(void){
    advance();
    program();
}



