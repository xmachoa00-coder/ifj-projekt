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
#include "parser.h"
#include <stdbool.h>
#include <string.h>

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
        return P_OPERAND;

    case TOKEN_IDENTIFIER:
    
    
        if (strcmp(token.string_value,"to")==0||strcmp(token.string_value,"until")==0||strcmp(token.string_value,"by")==0)
        {
            if (prev==P_OPERAND||prev==P_RPAREN)
            {
                return P_DOLLAR;
            }
            return P_OPERAND;
            
        }else{
            return P_OPERAND;
        }
        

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

static OpKind token_to_op(Token token){
    switch (token.type)
    {
    case TOKEN_PLUS:
        return OP_ADD;

    case TOKEN_MINUS:
        return OP_SUB;

    case TOKEN_MULTIPLY:
        return OP_MUL;

    case TOKEN_DIVIDE:
        return OP_DIV;

    case TOKEN_EQ:
        return OP_EQ;

    case TOKEN_NE:
        return OP_NE;

    case TOKEN_GE:
        return OP_GE;

    case TOKEN_GT:
        return OP_GT;

    case TOKEN_LE:
        return OP_LE;
    
    case TOKEN_LT:
        return OP_LT;
    
    case TOKEN_AND:
        return OP_AND;

    case TOKEN_OR:
        return OP_OR;
    
    case TOKEN_CONCAT:
        return OP_CONC;

    default:
        error_exit(ERR_INTERNAL,0,"Unknown binary oprator.");
        return OP_ADD;
    }
}

static void reduce(Stack *s, int line){
    StackItem top=s->items[s->count-1];
    StackItem below=s->items[s->count-2];
    StackItem e;
    e.is_E=true;
    e.symbol=P_E;

    if (top.is_E==false && top.symbol==P_OPERAND)
    {
        AstNode *n;
        switch (top.token.type)
        {
        case TOKEN_INT_LITERAL:
            n=ast_new_node(NODE_INT_LIT,top.token.line);
            n->data.int_lit.val=top.token.integer_value;
            break;
        
        case TOKEN_DOUBLE_LITERAL:
            n=ast_new_node(NODE_DOUBLE_LIT,top.token.line);
            n->data.double_lit.val=top.token.double_value;
            break;
        
        case TOKEN_STRING_LITERAL:
            n=ast_new_node(NODE_STRING_LIT,top.token.line);
            n->data.string_lit.val=top.token.string_value;
            break;

        case TOKEN_IDENTIFIER:
            n=ast_new_node(NODE_IDENT,top.token.line);
            n->data.ident.name=top.token.string_value;
            break;
        
        case TOKEN_KW_TRUE:
            n=ast_new_node(NODE_BOOL_LIT,top.token.line);
            n->data.bool_lit.val=true;
            break;
        
        case TOKEN_KW_FALSE:
            n=ast_new_node(NODE_BOOL_LIT,top.token.line);
            n->data.bool_lit.val=false;
            break;

        default:
            n=NULL;
            break;
        }
        
        e.node=n;
        pop(s);
        push(s,e);
        return;
    }else if (below.symbol==P_U && top.is_E==true)
    {
        if (below.token.type==TOKEN_PLUS)
        {
            e.node=top.node;
        }else{
             AstNode *u_op;
            u_op=ast_new_node(NODE_UNARY_OP,below.token.line);
            u_op->data.unary_op.val=top.node;
            if (below.token.type==TOKEN_MINUS)
            {
                u_op->data.unary_op.op=OP_NEG;
            }else{
                u_op->data.unary_op.op=OP_NOT;
            }

            e.node=u_op;
        }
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
            e.node=below.node;
            pop(s);
            pop(s);
            pop(s);
            push(s,e);
            return;
        }else if (top.is_E==true && is_binary(below.symbol) && third.is_E==true)
        {
            AstNode *op;
            op=ast_new_node(NODE_BINARY_OP,below.token.line);
            op->data.binary_op.valR=top.node;
            op->data.binary_op.valL=third.node;
            op->data.binary_op.op=token_to_op(below.token);
            e.node=op;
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

static AstNode *parse_call(Token *current){
    AstNode *list=NULL;
    AstNode *last;
    int cline=current->line;
    char *name=current->string_value;
    expect_token(current,TOKEN_IDENTIFIER);
    expect_token(current,TOKEN_LPAREN);
    if (current->type!=TOKEN_RPAREN)
    {
        list=expression(current);
        last=list;
        while (current->type==TOKEN_COMMA)
        {
            expect_token(current,TOKEN_COMMA);
            if (current->type==TOKEN_RPAREN)
            {
                if (current->nl_before==true)
                {
                    break;
                }
                
                error_exit(ERR_SYNTAX,current->line,"Wrong expression.");
            }
            AstNode *help=expression(current);
            last->next=help;
            last=help;
        }
    }
    expect_token(current,TOKEN_RPAREN);
    AstNode * func=ast_new_node(NODE_CALL,cline);
    func->data.call.first_arg=list;
    func->data.call.name=name;
    return func;
}

AstNode *expression(Token *current){
    if (current->type==TOKEN_KW_IF)
    {
        return parse_if();
    }
    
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
                StackItem e;
                e.node=parse_call(current);
                e.is_E=true;
                e.symbol=P_E;
                push(&s,e);
                prev.symbol=P_OPERAND;
            }else if (current->type==TOKEN_LPAREN && scanner_peek(0).type==TOKEN_RPAREN)
            {
                AstNode *node=ast_new_node(NODE_UNIT_LIT,current->line);
                *current=get_next_token();
                *current=get_next_token();
                StackItem e;
                e.is_E=true;
                e.symbol=P_E;
                e.node=node;
                push(&s,e);
                prev.symbol=P_OPERAND;
            }else{
                input.token = *current; 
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
                return s.items[s.count-1].node;
            }
            else{
                error_exit(ERR_SYNTAX,current->line,"Wrong expression.");
                break;
            }
            
        default:
            break;
        }
    }
    return NULL; 
    

}
  