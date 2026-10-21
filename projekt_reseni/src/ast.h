/*
 * Project: IFJ26 compiler
 * File: ast.h
 * Description: Abstract syntax tree (AST) node definition
 * Authors: Jeremy Šubrt(xsubrtj00)
 */
#ifndef AST_H
#define AST_H
#include <stdbool.h>

 typedef enum
 {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_BOOLEAN,
    TYPE_UNIT,
    TYPE_UNKNOWN

 }DataType;

 typedef enum
 {
    OP_ADD,
    OP_LT,      // <
    OP_EQ,
    OP_SUB,
    OP_LE,      // <=
    OP_NE,      // !=
    OP_NEG,     // -
    OP_NOT,     // !
    OP_MUL,
    OP_GT,      // >
    OP_DIV,
    OP_GE       // >=

 }OpKind;

 typedef enum
 {  
    NODE_PROGRAM,
    NODE_FUNC_DEF,
    NODE_PARAM,
    NODE_BLOCK,
    NODE_INT_LIT,
    NODE_IDENT,
    NODE_WHILE,
    NODE_VAR_DEF,
    NODE_BINARY_OP,
    NODE_ASSIGN,
    NODE_CALL,
    NODE_IF,
    NODE_RETURN,
    NODE_UNARY_OP,
    NODE_DOUBLE_LIT,
    NODE_STRING_LIT,
    NODE_UNIT_LIT,
    NODE_EXPR_STMT

 }NodeKind;

 typedef struct AstNode
 {
    NodeKind kind;
    int line_num;
    DataType data_type;
    struct AstNode *next;

    union 
    {
        struct 
        {
            struct AstNode *condition;
            struct AstNode *body;
        }while_stmt;

        struct 
        {
            struct AstNode *condition;
            struct AstNode *then_body;
            struct AstNode *else_body;
        }if_stmt;

        struct 
        {   
            bool is_mutable;
            char *name;
            DataType declared_type;
            struct AstNode *value;
            
        }var_def;
        
        struct 
        {
            char *name;
            struct AstNode *value;
            
        }assign;

        struct 
        {
           struct AstNode * value;
        
        }return_stmt;

        struct 
        {
            OpKind op;  
            struct AstNode *valL;
            struct AstNode *valR;

        }binary_op;


        struct 
        {
            int val;
        }int_lit;
        
        struct 
        {
            double val;
        }double_lit;
        
        struct 
        {
            char *val;
        }string_lit;

        struct 
        {
            char *name;
        }ident;

        struct 
        {
            OpKind op;
            struct AstNode *val;
        }unary_op;

        struct 
        {
            struct AstNode *expr;
        }expr_stmt;

        struct 
        {
            struct AstNode *firs;
        }block;
        
        struct 
        {
            char *name;
            struct AstNode *furst_arg;
        }call;
        
        struct 
        {
            char *name;
            DataType type;
        }param;

        struct 
        {
            bool is_main;
            char *name;
            struct AstNode *first_param;
            DataType return_type;
            struct AstNode *body;

        }func_def;

        struct 
        {
            struct AstNode *first_func;
        }program;
        
        //TODO: extended functions
        
    }data;
    
    
 }AstNode;


 
#endif
