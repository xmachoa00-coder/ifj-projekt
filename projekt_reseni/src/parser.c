#include "parser.h"
#include "scanner.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Token currentT;

/* Loads the next token from the scanner into currentT. */
static void advance(void){
    currentT=next_token();
}

/* Controling if currentT is same as expected token a jump on another token. */
static void expect(TokenType expectT){

    if (expectT==currentT.type)
    {
        advance();
    }
    else{
        //TODO: error from error.h
        exit(2);
    }
    
}

/* Controling header of trenslatet file. */
static void prolog(void){
    expect(TOKEN_IMPORT);
    if (currentT.type!=TOKEN_IDENTIFIER || strcmp(currentT.value,"ifj26")!=0)
    {
        exit(2);//TODO: error from error.h
    }
    expect(TOKEN_IDENTIFIER);
    expect(TOKEN_DOT);
    expect(TOKEN_MULTIPLY);
    expect(TOKEN_EOL);
}




