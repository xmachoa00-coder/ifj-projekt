/*
 * Project: IFJ26 compiler
 * File: ast.c
 * Description: Abstract syntax tree (AST)
 * Authors: Jeremy Šubrt(xsubrtj00)
 */

#include "ast.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>

static AstNode *all_nodes = NULL;
#include "ast.h"
#include "error.h"
#include <stdio.h>
#include <stdlib.h>

static AstNode *all_nodes = NULL;

/**
 * @brief Allocating new memory for node.
 * @param kind kind of node
 * @param line current line
 */
AstNode *ast_new_node(NodeKind kind, int line) {
  AstNode *node = calloc(1, sizeof(AstNode));
  if (node == NULL) {
    error_exit(ERR_INTERNAL, line, "Not enough memory.");
  }
  node->kind = kind;
  node->line_num = line;
  node->data_type = TYPE_UNKNOWN;
  node->alloc_next = all_nodes;
  all_nodes = node;
  return node;
}

/**
 * @brief Free all allocatede memmory.
 *
 */
void ast_free_all(void) {
  AstNode *next = NULL;
  AstNode *node = all_nodes;
  while (node != NULL) {
    next = node->alloc_next;
    switch (node->kind) {
    case NODE_IDENT:
      free(node->data.ident.name);
      break;

    case NODE_VAR_DEF:
      free(node->data.var_def.name);
      break;

    case NODE_ASSIGN:
      free(node->data.assign.name);
      break;

    case NODE_STRING_LIT:
      free(node->data.string_lit.val);
      break;

    case NODE_CALL:
      free(node->data.call.name);
      break;

    case NODE_PARAM:
      free(node->data.param.name);
      break;

    case NODE_FUNC_DEF:
      free(node->data.func_def.name);
      break;

    case NODE_FOR:
      free(node->data.for_stmt.var_name);
      break;
    case NODE_MEMBER:
      free(node->data.member.name);
      break;

    default:
      break;
    }
    free(node);
    node = next;
  }
  all_nodes = NULL;
}
