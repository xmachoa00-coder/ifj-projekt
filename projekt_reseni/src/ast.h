/*
 * Project: IFJ26 compiler
 * File: ast.h
 * Description: Abstract syntax tree (AST) node definition
 * Authors: Jeremy Šubrt(xsubrtj00)
 */
#ifndef AST_H
#define AST_H
#include <stdbool.h>


/**
 * @brief Data types of IFJ26 values.
 *
 * TYPE_UNKNOWN is used by the parser when the type is not known yet;
 * semantic analysis replaces it with the real type.
 */
typedef enum {
  TYPE_INT,
  TYPE_DOUBLE,
  TYPE_STRING,
  TYPE_BOOLEAN,
  TYPE_UNIT,
  TYPE_UNKNOWN,
  TYPE_LIST_INT,
  TYPE_LIST_DOUBLE,
  TYPE_LIST_STRING,
  TYPE_LIST_BOOLEAN

} DataType;

/**
 * @brief Operators of IFJ26.
 *
 * also using for unary operators
 */
typedef enum {
  OP_ADD,
  OP_LT, // <
  OP_EQ,
  OP_SUB,
  OP_LE,  // <=
  OP_NE,  // !=
  OP_NEG, // -
  OP_NOT, // !
  OP_MUL,
  OP_GT, // >
  OP_DIV,
  OP_GE, // >=
  OP_AND, // &&
  OP_OR, // ||
  OP_CONC // ++
  
} OpKind;

/**
 * @brief Representing kind of node.
 *
 */
typedef enum {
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
  NODE_EXPR_STMT,
  NODE_FOR,
  NODE_BOOL_LIT,
  NODE_LIST_LIT,
  NODE_LIST_RANGE,
  NODE_MEMBER,
  NODE_RANGE

} NodeKind;

/**
 * @brief Struct for node.
 *
 * Choosing different type of union.
 */
typedef struct AstNode {
  NodeKind kind; // choosing kind of node
  int line_num;
  DataType data_type;
  struct AstNode *next; // connecting nodes
  struct AstNode *alloc_next;

  union {
    struct {
      struct AstNode *condition;
      struct AstNode *body;
    } while_stmt;

    struct {
      bool val;
    } bool_lit;

    struct {
      struct AstNode *condition;
      struct AstNode *then_body;
      struct AstNode *else_body; // can be NULL (with bool) or another if
    } if_stmt;

    struct {
      bool is_mutable;
      char *name;
      DataType declared_type; // can be TYPE_UNKNOWN
      struct AstNode *value;

    } var_def;

    struct {
      char *name;
      struct AstNode *value;

    } assign;

    struct {
      struct AstNode *value; // can be NULL

    } return_stmt;

    struct {
      OpKind op;
      struct AstNode *valL;
      struct AstNode *valR;

    } binary_op;

    struct {
      int val;
    } int_lit;

    struct {
      double val;
    } double_lit;

    struct {
      char *val;
    } string_lit;

    struct {
      char *name;
    } ident;

    struct {
      OpKind op;
      struct AstNode *val;
    } unary_op;

    struct {
      struct AstNode *expr;
    } expr_stmt;

    struct {
      struct AstNode *first;
    } block;

    struct {
      char *name;
      struct AstNode *first_arg;
    } call; // may also be list indexing lst(1), sematic decides

    struct {
      char *name;
      DataType type;
    } param;

    struct {
      bool is_main;
      char *name;
      struct AstNode *first_param;
      DataType return_type; // can be TYPE_UNKNOWN
      struct AstNode *body; // always BLOCK

    } func_def;

    struct {
      struct AstNode *first_func;
    } program;

    struct {
      struct AstNode *body;
      char *var_name;
      struct AstNode *value_from;
      struct AstNode *value_to;
      bool until_to;               // true = until,false = to
      struct AstNode *jump;        // step,NULL if no "by"
      struct AstNode *first_guard; // first guard, other via next
      struct AstNode *list_src;    // LISTS: source list, NULL =range from/to is used
    } for_stmt;

    struct 
    {
      struct AstNode *first_item;
    }list_lit;

    struct 
    {
      struct AstNode *object;
      char *name;
      struct AstNode * first_arg;
      bool is_call; //true = list.drop(1), false = lst.head
    }member;

    struct{
      struct AstNode *start;
      struct AstNode *end;
      struct AstNode *step;
    }list_range;

    struct 
    {
      struct AstNode *from;
      struct AstNode *to;
      bool until;
    }range;
    
    
    // TODO: extended functions

  } data;

} AstNode;

AstNode *ast_new_node(NodeKind kind, int line);
void ast_free_all(void);

#endif
