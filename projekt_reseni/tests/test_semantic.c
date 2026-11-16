/*
 * Project: IFJ26 compiler
 * File: test_semantic.c
 * Description: test of semantic analysis (hand-built AST)
 * Authors: Adela Machová (xmacho00)
 * some part of this test was generated with AI tools
 * 
 */

#include "ast.h"
#include "semantic.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/*create new node*/
static AstNode *new_node(NodeKind kind, int line) {
  AstNode *n = calloc(1, sizeof(AstNode));
  if (n == NULL) {
    exit(99);
  }
  n->kind = kind;
  n->line_num = line;
  n->data_type = TYPE_UNKNOWN;
  return n;
}
/*duplicate string*/
static char *dup_str(const char *s) {
  char *c = malloc(strlen(s) + 1);
  if (c == NULL) {
    exit(99);
  }
  strcpy(c, s);
  return c;
}
/*create all kind of nodes, and fil theme*/
static AstNode *int_lit(int v) {
  AstNode *n = new_node(NODE_INT_LIT, 1);
  n->data.int_lit.val = v;
  return n;
}
static AstNode *double_lit(double v) {
  AstNode *n = new_node(NODE_DOUBLE_LIT, 1);
  n->data.double_lit.val = v;
  return n;
}
static AstNode *str_lit(const char *s) {
  AstNode *n = new_node(NODE_STRING_LIT, 1);
  n->data.string_lit.val = dup_str(s);
  return n;
}
static AstNode *unit_lit(void) { return new_node(NODE_UNIT_LIT, 1); }
static AstNode *ident(const char *name) {
  AstNode *n = new_node(NODE_IDENT, 1);
  n->data.ident.name = dup_str(name);
  return n;
}
static AstNode *binop(OpKind op, AstNode *l, AstNode *r) {
  AstNode *n = new_node(NODE_BINARY_OP, 1);
  n->data.binary_op.op = op;
  n->data.binary_op.valL = l;
  n->data.binary_op.valR = r;
  return n;
}
static AstNode *call(const char *name, AstNode *first_arg) {
  AstNode *n = new_node(NODE_CALL, 1);
  n->data.call.name = dup_str(name);
  n->data.call.first_arg = first_arg;
  return n;
}
static AstNode *var_def(const char *name, DataType declared, bool mut,
                        AstNode *value) {
  AstNode *n = new_node(NODE_VAR_DEF, 1);
  n->data.var_def.name = dup_str(name);
  n->data.var_def.declared_type = declared;
  n->data.var_def.is_mutable = mut;
  n->data.var_def.value = value;
  return n;
}
static AstNode *assign(const char *name, AstNode *value) {
  AstNode *n = new_node(NODE_ASSIGN, 1);
  n->data.assign.name = dup_str(name);
  n->data.assign.value = value;
  return n;
}
static AstNode *ret(AstNode *value) {
  AstNode *n = new_node(NODE_RETURN, 1);
  n->data.return_stmt.value = value;
  return n;
}
static AstNode *if_stmt(AstNode *cond, AstNode *then_b, AstNode *else_b) {
  AstNode *n = new_node(NODE_IF, 1);
  n->data.if_stmt.condition = cond;
  n->data.if_stmt.then_body = then_b;
  n->data.if_stmt.else_body = else_b;
  return n;
}
static AstNode *block(AstNode *first) {
  AstNode *n = new_node(NODE_BLOCK, 1);
  n->data.block.first = first;
  return n;
}
static AstNode *param(const char *name, DataType t) {
  AstNode *n = new_node(NODE_PARAM, 1);
  n->data.param.name = dup_str(name);
  n->data.param.type = t;
  return n;
}
static AstNode *func(const char *name, DataType ret_t, bool is_main,
                     AstNode *params, AstNode *body) {
  AstNode *n = new_node(NODE_FUNC_DEF, 1);
  n->data.func_def.name = dup_str(name);
  n->data.func_def.return_type = ret_t;
  n->data.func_def.is_main = is_main;
  n->data.func_def.first_param = params;
  n->data.func_def.body = body;
  return n;
}
/* links a -> b -> c ... and returns a */
static AstNode *chain(AstNode *a, AstNode *b) {
  a->next = b;
  return a;
}
static AstNode *program(AstNode *first_func) {
  AstNode *n = new_node(NODE_PROGRAM, 1);
  n->data.program.first_func = first_func;
  return n;
}
/* the usual @main def run(): Unit with a given body */
static AstNode *main_with(AstNode *stmts) {
  return func("run", TYPE_UNIT, true, NULL, block(stmts));
}
static AstNode *null_lit(void) { 
    return new_node(NODE_UNIT_LIT, 1); 
}

static AstNode *while_stmt(AstNode *cond, AstNode *body) {
    AstNode *n = new_node(NODE_WHILE, 1);
    n->data.while_stmt.condition = cond;
    n->data.while_stmt.body = body;
    return n;
}


/*main with switch*/
int main(int argc, char *argv[]) {
  if (argc < 2) {
    fprintf(stderr, "usage: %s <case>\n", argv[0]);
    return 99;
  }
  AstNode *root = NULL;

  switch (atoi(argv[1])) {
  case 1: /* OK: @main { () } */
    root = program(main_with(unit_lit()));
    break;
  case 2: /* 3: no @main */
    root = program(func("run", TYPE_UNIT, false, NULL, block(unit_lit())));
    break;
  case 3: /* OK: val x = 5; print(x) */
    root = program(main_with(chain(var_def("x", TYPE_UNKNOWN, false, int_lit(5)),
                                   call("print", ident("x")))));
    break;
  case 4: /* 3: undefined variable */
    root = program(main_with(call("print", ident("y"))));
    break;
  case 5: /* 7: assignment to val */
    root = program(main_with(chain(var_def("x", TYPE_UNKNOWN, false, int_lit(5)),
                                   assign("x", int_lit(6)))));
    break;
  case 6: /* OK: assignment to var */
    root = program(main_with(chain(var_def("x", TYPE_UNKNOWN, true, int_lit(5)),
                                   assign("x", int_lit(6)))));
    break;
  case 7: /* OK: Int -> Double */
    root = program(main_with(var_def("d", TYPE_DOUBLE, false, int_lit(5))));
    break;
  case 8: /* 6: Double -> Int */
    root = program(main_with(var_def("d", TYPE_INT, false, double_lit(2.5))));
    break;
  case 9: /* 4: val x twice in one block */
    root = program(main_with(chain(var_def("x", TYPE_UNKNOWN, false, int_lit(1)),
                                   var_def("x", TYPE_UNKNOWN, false, int_lit(2)))));
    break;
  case 10: /* 4: two functions with the same name */
    root = program(chain(main_with(unit_lit()),
                         func("run", TYPE_UNIT, false, NULL, block(unit_lit()))));
    break;
  case 11: /* 5: wrong argument count */
    root = program(main_with(call("readInt", int_lit(5))));
    break;
  case 12: /* 5: wrong argument type */
    root = program(main_with(call("toInt", str_lit("a"))));
    break;
  case 13: /* 5: @main with parameter */
    root = program(func("run", TYPE_UNIT, true, param("a", TYPE_INT),
                         block(unit_lit())));
    break;
  case 14: /* 6: "a" + 1 */
    root = program(main_with(var_def("s", TYPE_UNKNOWN, false,
                                     binop(OP_ADD, str_lit("a"), int_lit(1)))));
    break;
  case 15: /* 6: condition is not Boolean */
    root = program(main_with(if_stmt(int_lit(5), block(unit_lit()),
                                     block(unit_lit()))));
    break;
  case 16: /* OK: shadowing in a nested block */
    root = program(main_with(chain(
        var_def("x", TYPE_UNKNOWN, false, int_lit(1)),
        if_stmt(binop(OP_LT, int_lit(1), int_lit(2)),
                block(var_def("x", TYPE_UNKNOWN, false, double_lit(2.5))),
                block(unit_lit())))));
    break;
  case 17: /* OK: function called before its definition */
    root = program(chain(main_with(call("f", NULL)),
                         func("f", TYPE_UNIT, false, NULL, block(unit_lit()))));
    break;
  case 18: /* OK: inferred return type, def f() = 5 */
    root = program(chain(main_with(var_def("a", TYPE_UNKNOWN, false, call("f", NULL))),
                         func("f", TYPE_UNKNOWN, false, NULL, block(int_lit(5)))));
    break;
  case 19: /* 7: assignment to parameter */
    root = program(chain(
        main_with(call("g", int_lit(1))),
        func("g", TYPE_UNIT, false, param("p", TYPE_INT),
             block(assign("p", int_lit(2))))));
    break;
  case 20: /* 10: return without value in a function returning Int */
    root = program(chain(main_with(unit_lit()),
                         func("h", TYPE_INT, false, NULL, block(ret(NULL)))));
    break;
  case 21: /* 6: recursion without explicit type */
    root = program(chain(main_with(unit_lit()),
                         func("r", TYPE_UNKNOWN, false, NULL,
                              block(call("r", NULL)))));
    break;
  case 22: /* 3: call of undefined function */
    root = program(main_with(call("nope", NULL)));
    break;
  case 23: /* 6: while condition is not Boolean (Int 1) */
    root = program(main_with(while_stmt(int_lit(1), block(unit_lit()))));
    break;

case 24: /* 3: variable declared inside while is invisible outside */
    root = program(main_with(chain(
        while_stmt(
            binop(OP_LT, int_lit(1), int_lit(2)), /* Platná Bool podmínka (1 < 2) */
            block(var_def("inside", TYPE_UNKNOWN, false, int_lit(10)))
        ),
        call("print", ident("inside")) /* Zde už bezpečně nastane error 3: undefined */
    )));
    break;

  case 25: /* 6: assigned null to non-nullable Int */
    root = program(main_with(var_def("x", TYPE_INT, false, null_lit())));
    break;
  case 26: /* 4: multiple @main definitions */
    root = program(chain(
        main_with(unit_lit()),
        func("run", TYPE_UNIT, true, NULL, block(unit_lit()))
    ));
    break;
  case 27: /* 3: error inside nested analysis of a function without type */
  root = program(chain(
      main_with(var_def("a", TYPE_UNKNOWN, false, call("f", NULL))),
      func("f", TYPE_UNKNOWN, false, NULL, block(ident("undefined_var")))));
    break;
  default:
    fprintf(stderr, "unknown case\n");
    return 99;
  }

  int rc = semantic_analysis(root);
  printf("semantic_analysis returned %d\n", rc);
  return rc;
}