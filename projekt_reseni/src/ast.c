/*
 * Project: IFJ26 compiler
 * File: ast.c
 * Description: Abstract syntax tree (AST)
 * Authors: Jeremy Šubrt(xsubrtj00)
 */

 #include <stdio.h>
 #include <stdlib.h>
 #include "error.h"
 #include "ast.h"

 AstNode *ast_new_node(NodeKind kind, int line){
    AstNode *node= calloc(1,sizeof(AstNode));
    if (node==NULL)
    {
        error_exit(ERR_INTERNAL,line,"Not enough memory.");
    }
    node->kind=kind;
    node->line_num=line;
    node->data_type=TYPE_UNKNOWN;
    return node;
 }

 void ast_free(AstNode *node){
    if (node==NULL)
    {
        return;
    }
    switch (node->kind)
    {
    case NODE_WHILE:
        ast_free(node->data.while_stmt.condition);
        ast_free(node->data.while_stmt.body);
        break;

    case NODE_IF:
        ast_free(node->data.if_stmt.condition);
        ast_free(node->data.if_stmt.else_body);
        ast_free(node->data.if_stmt.then_body);
        break;

    case NODE_IDENT:
        free(node->data.ident.name);
        break;
    
    case NODE_VAR_DEF:
        free(node->data.var_def.name);
        ast_free(node->data.var_def.value);
        break;

    case NODE_ASSIGN:
        free(node->data.assign.name);
        ast_free(node->data.assign.value);
        break;

    case NODE_RETURN:
        ast_free(node->data.return_stmt.value);
        break;

    case NODE_BINARY_OP:
        ast_free(node->data.binary_op.valL);
        ast_free(node->data.binary_op.valR);
        break;

    case NODE_STRING_LIT:
        free(node->data.string_lit.val);
        break;

    case NODE_UNARY_OP:
        ast_free(node->data.unary_op.val);
        break;

    case NODE_EXPR_STMT:
        ast_free(node->data.expr_stmt.expr);
        break;

    case NODE_BLOCK:
        ast_free(node->data.block.first);
        break;

    case NODE_CALL:
        free(node->data.call.name);
        ast_free(node->data.call.first_arg);
        break;

    case NODE_PARAM:
        free(node->data.param.name);
        break;

    case NODE_FUNC_DEF:
        free(node->data.func_def.name);
        ast_free(node->data.func_def.body);
        ast_free(node->data.func_def.first_param);
        break;

    case NODE_PROGRAM:
        ast_free(node->data.program.first_func);
        break;

    default:
        break;
    }
    ast_free(node->next);
    free(node);
 }
