/*
 * Project: IFJ26 compiler
 * File: expression.c
 * Description: Expression analysis
 * Authors: Jeremy Šubrt(xsubrtj00)
 */

#include "expression.h"
#include "scanner.h"
#include "error.h"
#include "ast.h"
#include <stdbool.h>

#define STACK_SIZE 100

/**
 * @brief Enum for symbols.
 *
 * Groups of terminals used as indexes into the precedence table.
 */
typedef enum{
    P_U,
    P_MD,
    P_AS,
    P_REL,
    P_EQ,
    P_AND,
    P_OR,
    P_LPAREN,   // (
    P_RPAREN,   // )
    P_OPERAND,  // i
    P_DOLLAR,   // $
    P_COUNT,     // 11
    P_E         // for reduced sybols
}PrecSymbol;

/**
 * @brief Enum for actions.
 */
typedef enum{
    A_SHIFT,
    A_REDUCE,
    A_EQUAL,
    A_ERROR,
    A_OK
}Action;

/**
 * @brief Table for control actions on stack.
 * Index as [top terminal][input symbol].
 */
static const Action PrecedenceTable[P_COUNT][P_COUNT]={
            /*  U        MD      AS          REL     EQ         AND     OR          (          )       i       $   */
    /*U*/   {A_SHIFT, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT, A_REDUCE, A_SHIFT, A_REDUCE},
    /*MD*/  {A_SHIFT, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT, A_REDUCE, A_SHIFT, A_REDUCE},
    /*AS*/  {A_SHIFT, A_SHIFT, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT, A_REDUCE, A_SHIFT, A_REDUCE},
    /*REL*/ {A_SHIFT, A_SHIFT, A_SHIFT, A_ERROR, A_REDUCE, A_REDUCE, A_REDUCE, A_SHIFT, A_REDUCE, A_SHIFT, A_REDUCE},
    /*EQ*/  {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_ERROR, A_REDUCE, A_REDUCE, A_SHIFT, A_REDUCE, A_SHIFT, A_REDUCE},
    /*AND*/ {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_REDUCE, A_REDUCE, A_SHIFT, A_REDUCE, A_SHIFT, A_REDUCE},
    /*OR*/  {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_REDUCE, A_SHIFT, A_REDUCE, A_SHIFT, A_REDUCE},
    /*(*/   {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_EQUAL, A_SHIFT, A_ERROR},
    /*)*/   {A_ERROR, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_ERROR, A_REDUCE, A_ERROR, A_REDUCE},
    /*i*/   {A_ERROR, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_REDUCE, A_ERROR, A_REDUCE, A_ERROR, A_REDUCE},
    /*$*/   {A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_SHIFT, A_ERROR, A_SHIFT, A_OK}
};

/**
 * @brief Converting token.type to PrecSymbol.
 * @param token current token 
 * @param prev previous symbol (to tell unary from binary +/-)
 * @return symbol used as table index
 */
static PrecSymbol token_to_symbol(Token token, PrecSymbol prev){

    switch (token.type)
    {
    case TOKEN_NOT:
        return P_U;

    case TOKEN_CONCAT:
        return P_AS;

    case TOKEN_MINUS:
    case TOKEN_PLUS:
        if (prev==P_OPERAND||prev==P_RPAREN)
        {
            return P_AS;
        }else{
            return P_U;
        }

    case TOKEN_MULTIPLY:
    case TOKEN_DIVIDE:
        return P_MD;
    
    case TOKEN_LT:
    case TOKEN_LE:
    case TOKEN_GE:
    case TOKEN_GT:
        return P_REL;

    case TOKEN_EQ:
    case TOKEN_NE:
        return P_EQ;

    case TOKEN_AND:
        return P_AND;

    case TOKEN_OR:
        return P_OR;
    
    case TOKEN_LPAREN:
        return P_LPAREN;

    case TOKEN_RPAREN:
        return P_RPAREN;

    case TOKEN_INT_LITERAL:
    case TOKEN_DOUBLE_LITERAL:
    case TOKEN_STRING_LITERAL:
    case TOKEN_KW_TRUE:
    case TOKEN_KW_FALSE:
    case TOKEN_IDENTIFIER:
        return P_OPERAND;

    default:
        return P_DOLLAR;
    }

}

/**
 * @brief Structure for items in stack.
 *
 */
typedef struct 
{
    PrecSymbol symbol;
    bool is_E;
    AstNode *node;
    Token token;
    
}StackItem;

/**
 * @brief Structure for Stack with number of added items(count).
 *
 */
typedef struct  
{
    StackItem items[STACK_SIZE];
    int count;
}Stack;

/**
 * @brief Adding Item on top of stack.
 * @param s current stack
 * @param item add on top of stack
 */
static void push(Stack *s, StackItem item){

    if (s->count>=STACK_SIZE)
    {
        error_exit(ERR_INTERNAL,0,"Stack overflow.");
    }
    
    s->items[s->count]=item;
    s->count++;

}

/**
 * @brief Removing item from top of stack.
 * @param s current stack
 * @return item removed from stack
 */
static StackItem pop (Stack *s){
    if (s->count==0)
    {
        error_exit(ERR_INTERNAL,0,"Pop from empty stack.");
    }
    s->count--;
    return s->items[s->count];
    
}

/**
 * @brief Returns first terminal from top of stack.
 * @param s current stack
 * @return terminal symbol for table
 */
static PrecSymbol top_terminal(const Stack *s){
    for (int i = s->count-1; i >= 0; i--)
    {
        if (s->items[i].is_E != true)
        {
            return s->items[i].symbol;
        }
        
    }
    error_exit(ERR_INTERNAL,0,"Terminal on stack not found.");
    return P_DOLLAR;
}

static bool is_binary(PrecSymbol symbol){
    return symbol==P_AND||symbol==P_AS||symbol==P_EQ||symbol==P_MD||symbol==P_OR||symbol==P_REL;
}


static void reduce(Stack *s, int line){
    StackItem top=s->items[s->count-1];
    StackItem below=s->items[s->count-2];
    StackItem e;
    e.is_E=true;
    e.symbol=P_E;

    if (top.is_E==false && top.symbol==P_OPERAND)
    {
        pop(s);
        push(s,e);
        return;
    }else if (below.symbol==P_U && top.is_E==true)
    {
        pop(s);
        pop(s);
        push(s,e);
        return;
    }
    else if (s->count>=4)
    {
        StackItem third=s->items[s->count-3];
        if (top.symbol==P_RPAREN && below.is_E==true && third.symbol==P_LPAREN)
        {
            pop(s);
            pop(s);
            pop(s);
            push(s,e);
            return;
        }else if (top.is_E==true && is_binary(below.symbol) && third.is_E==true)
        {
            pop(s);
            pop(s);
            pop(s);
            push(s,e);
            return;
        }
    }
    
    
    error_exit(ERR_SYNTAX,line,"Wrong expression(reduce).");
    
    
    

}

static void expect_token(Token *current, TokenType token){
    if (current->type!=token)
    {
        error_exit(ERR_SYNTAX,current->line,"Not expected token.");
    }
    *current=get_next_token();
}

static void parse_call(Token *current){
    expect_token(current,TOKEN_IDENTIFIER);
    expect_token(current,TOKEN_LPAREN);
    if (current->type!=TOKEN_RPAREN)
    {
        expression(current);
        while (current->type==TOKEN_COMMA)
        {
            expect_token(current,TOKEN_COMMA);
            expression(current);
        }
    }
    expect_token(current,TOKEN_RPAREN);
}

//TODO:
AstNode *expression(Token *current){
    Stack s;
    s.count=0;
    StackItem prev;
    prev.is_E=false;
    prev.symbol=P_DOLLAR;
    push(&s,prev);
    Action action;
    PrecSymbol top;
    StackItem input;

    while (true)
    {
        top=top_terminal(&s);
        input.symbol=token_to_symbol(*current,prev.symbol);
        if (input.symbol==P_RPAREN && top==P_DOLLAR)
        {
            input.symbol=P_DOLLAR;
        }   
        input.is_E=false;        
        action=PrecedenceTable[top][input.symbol];
        
        switch (action)
        {
        case A_SHIFT:
        case A_EQUAL:
            if (current->type==TOKEN_IDENTIFIER && scanner_peek(0).type==TOKEN_LPAREN)
            {
                parse_call(current);
                StackItem e;
                e.is_E=true;
                e.symbol=P_E;
                push(&s,e);
                prev.symbol=P_OPERAND;
            }else{
                prev=input;
                push(&s, prev);
                *current=get_next_token();
            }
            break;
        
        case A_REDUCE:
            reduce(&s,current->line);
            break;
            
        case A_ERROR:
            error_exit(ERR_SYNTAX,current->line,"Wrong expression.");
            break;

        case A_OK:
            if (s.count==2 && s.items[s.count-1].is_E)
            {
                return;
            }
            else{
                error_exit(ERR_SYNTAX,current->line,"Wrong expression.");
                break;
            }
            
        default:
            break;
        }
    }
    

}
  