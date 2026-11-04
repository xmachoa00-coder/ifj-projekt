/*
 * Project: IFJ26 compiler
 * File: expression.c
 * Description: Expression analysis
 * Authors: Jeremy Šubrt(xsubrtj00)
 */

#include "expression.h"
#include "scanner.h"
#include "error.h"

/**
 * @brief Enum for symbols.
 *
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
    P_COUNT     // 11
}PrecSymbol;

/**
 * @brief Enum for actions.
 *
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
 *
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
 *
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

//TODO:
void expression(void){

}
