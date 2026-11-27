#include "semantic.h"
#include "ast.h"
#include "error.h"
#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Symtable *symtable = NULL; // symbol table for semantic analysis
static Symbol *current_func =
    NULL; // to keep track of the current function for return type checking
static AstNode *program_root =
    NULL; // AST root; lets find_func_node() locate a function definition.

/*Forward declarations: these functions call each other (mutual recursion),
   so they must be known before their definitions.*/
static void check_block(AstNode *block);
static void check_statement(AstNode *stmt);
static DataType check_expr(AstNode *node);
static DataType check_call(AstNode *call);
static bool block_ends_with_return(AstNode *block);
static void analyze_function(AstNode *func);
static DataType check_if(AstNode *if_stmt, bool as_expr);

/* type is numeric*/
static bool is_numeric(DataType type) {
  return (type == TYPE_INT || type == TYPE_DOUBLE);
}

/*both int return int, otherwise double*/
static DataType numeric_result(DataType l, DataType r) {
  return (l == TYPE_INT && r == TYPE_INT) ? TYPE_INT : TYPE_DOUBLE;
}

/* both numeric (mixed Int/Double allowed) */
static bool both_numeric(DataType l, DataType r) {
  return is_numeric(l) && is_numeric(r);
}

/* Deals with implicit conversion*/
static bool is_assignable(DataType target, DataType value) {
  if (target == TYPE_UNKNOWN || value == TYPE_UNKNOWN) {
    return false;
  }
  if (target == value) {
    return true;
  }
  // implicit conversion from int to double (can be only one way int->double)
  if (target == TYPE_DOUBLE && value == TYPE_INT) {
    return true;
  }
  return false;
}
/* Support func, check allowed var type*/
static bool is_allowed_var_type(DataType type) {
  return (type == TYPE_INT || type == TYPE_DOUBLE || type == TYPE_STRING ||
          type == TYPE_UNIT || type == TYPE_BOOLEAN);
}

/* Goes through ast and looks for func node */
static AstNode *find_func_node(const char *name) {
  for (AstNode *f = program_root->data.program.first_func; f != NULL;
       f = f->next) {
    if (strcmp(f->data.func_def.name, name) == 0) {
      return f;
    }
  }
  return NULL;
}

/* Support func for finding last statement*/
static AstNode *last_stmt(AstNode *block) {
  if (block == NULL || block->data.block.first == NULL) {
    return NULL;
  }
  AstNode *l = block->data.block.first;
  while (l->next != NULL) {
    l = l->next;
  }
  return l;
}
/*replaces the AST-owned name with a copy of the symbol’s unique name (never
 * store the symbol’s pointer)*/
static void replace_with_unique_name(char **ast_name, const char *unique_name,
                                     int line) {
  if (ast_name == NULL || unique_name == NULL) {
    return;
  }
  size_t len = strlen(unique_name) + 1;
  char *copy = malloc(len);
  if (copy == NULL) {
    error_exit(ERR_INTERNAL, line, "Memory allocation failed");
  }
  memcpy(copy, unique_name, len);
  free(*ast_name);
  *ast_name = copy;
}

/* Checks whether a statement always ends the function with return, and check
 * else branch and every branch (including chained else-if) ends with return. */
static bool stmt_ends_with_return(AstNode *stmt) {
  if (stmt == NULL) {
    return false;
  }
  if (stmt->kind == NODE_RETURN) {
    return true;
  }
  // if kind IF
  if (stmt->kind == NODE_IF) {
    AstNode *else_body = stmt->data.if_stmt.else_body;
    if (else_body == NULL) {
      return false;
    }
    if (!block_ends_with_return(stmt->data.if_stmt.then_body)) {
      return false;
    }
    if (else_body->kind == NODE_IF) {
      return stmt_ends_with_return(else_body);
    }
    return block_ends_with_return(else_body);
  }
  return false;
}

/* Checks whether every path through a block ends with return. */
static bool block_ends_with_return(AstNode *block) {
  if (block == NULL || block->data.block.first == NULL) {
    return false;
  }
  return stmt_ends_with_return(last_stmt(block));
}

/* Returns the type of the value a block produces.*/
static DataType block_result_type(AstNode *block) {
  AstNode *last = last_stmt(block);
  // An empty block yields Unit
  if (last == NULL) {
    return TYPE_UNIT;
  }
  switch (last->kind) {

  // expression or call yields its own type
  case NODE_EXPR_STMT:
    return last->data.expr_stmt.expr->data_type;
  /* bare expressions: see check_statement, removable later */
  case NODE_CALL:
  case NODE_BINARY_OP:
  case NODE_UNARY_OP:
  case NODE_IDENT:
  case NODE_INT_LIT:
  case NODE_DOUBLE_LIT:
  case NODE_STRING_LIT:
  case NODE_UNIT_LIT:
  case NODE_IF:
    return last->data_type;
  // variable definition, assignment, while, return or if yields Unit.
  case NODE_VAR_DEF:
  case NODE_ASSIGN:
  case NODE_WHILE:
  case NODE_FOR:
  case NODE_RETURN:
    return TYPE_UNIT;
    // unknown node kind yields TYPE_UNKNOWN
  default:
    return TYPE_UNKNOWN;
  }
}

/* Checks a function call and returns its result type*/
static DataType check_call(AstNode *call) {
  // find the called function
  Symbol *sym = symtable_lookup_func(symtable, call->data.call.name);
  if (sym == NULL) {
    error_exit(ERR_UNDEFINED, call->line_num, "Function not found");
  }
  // check arguments left to right: count (guards the param_types index)
  // and type of each one; accepts_any (print, toStr) skips the type check
  int arg_count = 0;
  for (AstNode *arg = call->data.call.first_arg; arg != NULL; arg = arg->next) {
    if (arg_count >= sym->param_count) {
      error_exit(ERR_ARGUMENTS, call->line_num, "Too many arguments");
    }
    DataType arg_type = check_expr(arg);
    if ((!sym->accepts_any) &&
        (!is_assignable(sym->param_types[arg_count], arg_type))) {
      error_exit(ERR_ARGUMENTS, call->line_num, "Argument type mismatch");
    }
    arg_count++;
  }
  // check count of arg
  if (arg_count != sym->param_count) {
    error_exit(ERR_ARGUMENTS, call->line_num, "Incorrect number of arguments");
  }
  // return type not given and function not analyzed yet:
  // analyze its body now
  if (!sym->explicit_type && !sym->is_analyzed && !sym->is_builtin) {
    AstNode *func = find_func_node(call->data.call.name);
    if (func == NULL) {
      error_exit(ERR_INTERNAL, call->line_num, "Function node not found");
    }
    analyze_function(func);
  }
  // the return type must be known by now, if not err_type
  if (sym->type == TYPE_UNKNOWN) {
    error_exit(ERR_TYPE, call->line_num, "Return type not inferred");
  }
  // store the result type in the node for the generator
  call->data_type = sym->type;
  return sym->type;
}

/* Checks the @main function for correctness*/
static void check_main(AstNode *func, int count, int *main_count) {
  (*main_count)++;
  if (*main_count > 1) {
    error_exit(ERR_REDEFINITION, func->line_num, "multiple @main");
  }
  if (count > 0) {
    error_exit(ERR_ARGUMENTS, func->line_num, "@main has parameters");
  }
  if (func->data.func_def.return_type != TYPE_UNKNOWN &&
      func->data.func_def.return_type != TYPE_UNIT) {
    error_exit(ERR_TYPE, func->line_num, "@main must return Unit");
  }
}
/* Checks the result of a symbol declaration and exits on redefinition or
 * allocation error */
static void check_decl_state(SymState state, int line, const char *redef_msg) {
  if (state == SYM_REDEFINED) {
    error_exit(ERR_REDEFINITION, line, redef_msg);
  } else if (state == SYM_NOMEM) {
    error_exit(ERR_INTERNAL, line, "Memory allocation failed.");
  }
}

/* Collects all functions of the program into the symbol table.*/
static void collect_functions(AstNode *program) {
  int main_count = 0;
  Symbol *sym = NULL;
  for (AstNode *func = program->data.program.first_func; func != NULL;
       func = func->next) {
    // count the parameters
    int count = 0;
    for (AstNode *param = func->data.func_def.first_param; param != NULL;
         param = param->next) {
      count++;
    }
    // build an array of parameter types (NULL when there are none
    DataType *types = NULL;
    if (count > 0) {
      types = malloc(count * sizeof(DataType));
      if (types == NULL) {
        error_exit(ERR_INTERNAL, 0, "Memory allocation failed");
      }
      int i = 0;
      for (AstNode *param = func->data.func_def.first_param; param != NULL;
           param = param->next) {
        types[i++] = param->data.param.type;
      }
    }
    // declare the function; the table keeps its own copy of the types
    SymState state = symtable_declare_func(
        symtable, func->data.func_def.name, func->data.func_def.return_type,
        func->data.func_def.return_type != TYPE_UNKNOWN,
        func->data.func_def.is_main, types, count, &sym);
    free(types);
    // redefinition -> error 4, allocation failure -> error 99
    check_decl_state(state, func->line_num, "Function redefined.");
    //@main-> single instance, no parameters, return type Unit
    if (func->data.func_def.is_main) {
      check_main(func, count, &main_count);
    }
  }
  // no main err 3
  if (main_count == 0) {
    error_exit(ERR_UNDEFINED, 0, "missing @main");
  }
}

/* Checks a binary operator expression and returns its type. Operands are
 * checked left to right return DataType*/
static DataType check_binary_op(AstNode *expr) {
  DataType l = check_expr(expr->data.binary_op.valL);
  DataType r = check_expr(expr->data.binary_op.valR);
  DataType t = TYPE_UNKNOWN;

  switch (expr->data.binary_op.op) {
  // + : String concatenation or numeric addition
  case OP_ADD:
    if (l == TYPE_STRING && r == TYPE_STRING) {
      t = TYPE_STRING;
    } else if (both_numeric(l, r)) {
      t = numeric_result(l, r);
    } else {
      error_exit(ERR_TYPE, expr->line_num, "Invalid operand types");
    }
    break;
  //  - * / : numeric only, Int op Int = Int, otherwise Double
  case OP_SUB:
  case OP_MUL:
  case OP_DIV:
    if (!both_numeric(l, r)) {
      error_exit(ERR_TYPE, expr->line_num, "Invalid operand types");
    }
    t = numeric_result(l, r);
    break;
  // < <= > >= : two numbers or two Strings, result is Boolean
  case OP_LT:
  case OP_LE:
  case OP_GT:
  case OP_GE:
    if (!both_numeric(l, r) && !(l == TYPE_STRING && r == TYPE_STRING)) {
      error_exit(ERR_TYPE, expr->line_num, "Operands not comparable");
    }
    t = TYPE_BOOLEAN;
    break;
  // == != : two numbers or two values of the same type
  case OP_EQ:
  case OP_NE:
    if (!both_numeric(l, r) && l != r) {
      error_exit(ERR_TYPE, expr->line_num, "Operands of different types");
    }
    t = TYPE_BOOLEAN;
    break;
  // BOOLTHEN
  case OP_AND:
  case OP_OR:
    if (l != TYPE_BOOLEAN || r != TYPE_BOOLEAN) {
      error_exit(ERR_TYPE, expr->line_num,
                 "Logical operators require Boolean operands");
    }
    t = TYPE_BOOLEAN;
    break;
  default:
    error_exit(ERR_INTERNAL, expr->line_num, "Unknown binary operator");
  }
  expr->data_type = t;
  return t;
}

/* Checks the type of an expression node and returns its DataType, return The
 * DataType of the expression */
static DataType check_expr(AstNode *expr) {
  switch (expr->kind) {
  // literals: the type is given by the node kind
  case NODE_INT_LIT:
    expr->data_type = TYPE_INT;
    return TYPE_INT;
  case NODE_DOUBLE_LIT:
    expr->data_type = TYPE_DOUBLE;
    return TYPE_DOUBLE;
  case NODE_STRING_LIT:
    expr->data_type = TYPE_STRING;
    return TYPE_STRING;
  case NODE_UNIT_LIT:
    expr->data_type = TYPE_UNIT;
    return TYPE_UNIT;
  // variable use: the name must be visible, type comes from the symbol
  case NODE_IDENT: {
    Symbol *sym = symtable_lookup_var(symtable, expr->data.ident.name);
    if (sym == NULL) {
      error_exit(ERR_UNDEFINED, expr->line_num, "Variable not found");
    }
    expr->data_type = sym->type;
    replace_with_unique_name(&expr->data.ident.name, sym->unique_name,
                             expr->line_num);
    return expr->data_type;
  }
  // BOOLTHEN - bool is alowed
  case NODE_BOOL_LIT:
    expr->data_type = TYPE_BOOLEAN;
    return TYPE_BOOLEAN;
  // unary operator: only numeric negation, the type is unchanged
  case NODE_UNARY_OP: {
    DataType operand_type = check_expr(expr->data.unary_op.val);
    if (expr->data.unary_op.op == OP_NOT) {
      if (operand_type != TYPE_BOOLEAN) {
        error_exit(ERR_TYPE, expr->line_num, "Operand of ! must be Boolean");
      }
      expr->data_type = TYPE_BOOLEAN;
      return TYPE_BOOLEAN;
    }
    if (expr->data.unary_op.op != OP_NEG || !is_numeric(operand_type)) {
      error_exit(ERR_TYPE, expr->line_num, "Operand must be numeric");
    }
    expr->data_type = operand_type;
    return expr->data_type;
  }
  // binary operator
  case NODE_BINARY_OP: {
    return check_binary_op(expr);
  }
  // function call
  case NODE_CALL: {
    return check_call(expr);
  }
  // ext. for control
  case NODE_IF:
    return check_if(expr, true);
  default:
    error_exit(ERR_INTERNAL, expr->line_num, "Unknown expression kind");
  }
  return TYPE_UNKNOWN; // not reached
}

/* Checks a block in its own new scope*/
static void check_scoped_block(AstNode *block) {
  if (block == NULL) {
    error_exit(ERR_INTERNAL, 0, "Expected a block node");
  }
  if (!symtable_push_scope(symtable)) {
    error_exit(ERR_INTERNAL, block ? block->line_num : 0,
               "Memory allocation failed");
  }
  check_block(block);
  if (!(symtable_pop_scope(symtable))) {
    error_exit(ERR_INTERNAL, block->line_num, "Memory allocation failed");
  }
}
/* Checks one branch of an if (can be NODE_BLOCK, nested NODE_IF, or a single
   expr/stmt) and returns its result type. */
static DataType check_if_branch(AstNode *branch, bool as_expr) {
  if (branch == NULL) {
    return TYPE_UNIT;
  }
  // Multi-statement block branch in its own lexical scope
  if (branch->kind == NODE_BLOCK) {
    if (!symtable_push_scope(symtable)) {
      error_exit(ERR_INTERNAL, branch->line_num, "Memory allocation failed");
    }
    AstNode *last = last_stmt(branch);
    for (AstNode *stmt = branch->data.block.first; stmt != NULL;
         stmt = stmt->next) {
      if (as_expr && stmt == last && stmt->kind == NODE_IF &&
          stmt->data.if_stmt.else_body != NULL) {
        check_if(stmt, true);
      } else {
        check_statement(stmt);
      }
    }
    if (!symtable_pop_scope(symtable)) {
      error_exit(ERR_INTERNAL, branch->line_num, "Memory allocation failed");
    }
    return block_result_type(branch);
  }
  // Chained else-if branch inherits expression mode directly
  if (branch->kind == NODE_IF) {
    return check_if(branch, as_expr);
  }
  // Single-line statement or expression in its own scope
  if (!symtable_push_scope(symtable)) {
    error_exit(ERR_INTERNAL, branch->line_num, "Memory allocation failed");
  }
  DataType res = TYPE_UNIT;
  if (branch->kind == NODE_VAR_DEF || branch->kind == NODE_ASSIGN ||
      branch->kind == NODE_WHILE || branch->kind == NODE_RETURN ||
      branch->kind == NODE_FOR) {
    check_statement(branch);
    res = TYPE_UNIT;
  } else if (branch->kind == NODE_EXPR_STMT) {
    res = check_expr(branch->data.expr_stmt.expr);
    branch->data_type = res;
  } else {
    res = check_expr(branch);
  }
  if (!symtable_pop_scope(symtable)) {
    error_exit(ERR_INTERNAL, branch->line_num, "Memory allocation failed");
  }
  return res;
}

/* Checks an if statement or if expression (including chained else-if) */
static DataType check_if(AstNode *if_stmt, bool as_expr) {
  DataType cond_type = check_expr(if_stmt->data.if_stmt.condition);
  if (cond_type != TYPE_BOOLEAN) {
    error_exit(ERR_TYPE, if_stmt->line_num, "Condition must be Boolean");
  }

  DataType then_type =
      check_if_branch(if_stmt->data.if_stmt.then_body, as_expr);
  AstNode *else_body = if_stmt->data.if_stmt.else_body;

  if (else_body == NULL) {
    if (as_expr) {
      error_exit(ERR_TYPE, if_stmt->line_num,
                 "If expression requires else branch");
    }
    if_stmt->data_type = TYPE_UNIT;
    return TYPE_UNIT;
  }

  DataType else_type = check_if_branch(else_body, as_expr);

  if (as_expr) {
    // Both branches must have compatible types (Int -> Double allowed)
    if (then_type == else_type) {
      if_stmt->data_type = then_type;
    } else if (both_numeric(then_type, else_type)) {
      if_stmt->data_type = numeric_result(then_type, else_type);
    } else {
      error_exit(ERR_TYPE, if_stmt->line_num,
                 "Incompatible types in if expression");
    }
    return if_stmt->data_type;
  }

  // Standalone statement: branch types do not need to match, result is Unit
  if_stmt->data_type = TYPE_UNIT;
  return TYPE_UNIT;
}

/* Checks a while loop */
static void check_while(AstNode *while_stmt) {
  // condition must be a relational expression
  DataType cond_type = check_expr(while_stmt->data.while_stmt.condition);
  if (cond_type != TYPE_BOOLEAN) {
    error_exit(ERR_TYPE, while_stmt->line_num, "Condition must be Boolean");
  }
  // loop body in its own scope
  check_scoped_block(while_stmt->data.while_stmt.body);
  while_stmt->data_type = TYPE_UNIT;
}

/* Checks a return statement against the current function */
static void check_return(AstNode *return_stmt) {
  if (current_func == NULL) {
    error_exit(ERR_INTERNAL, return_stmt->line_num,
               "Return outside of function");
  }
  AstNode *value = return_stmt->data.return_stmt.value;
  if (value == NULL) {
    // bare return: only for explicit Unit
    if (!current_func->explicit_type || current_func->type != TYPE_UNIT) {
      error_exit(ERR_OTHER_SEMANTIC, return_stmt->line_num,
                 "Return without value");
    }
  } else {
    // the value is checked first, so errors inside it take precedence
    DataType t = check_expr(value);
    // return with a value needs an explicit return type
    if (!current_func->explicit_type) {
      error_exit(ERR_TYPE, return_stmt->line_num,
                 "Return requires explicit return type");
    }
    // explicit Unit discards the value; otherwise the types must match
    if (current_func->type != TYPE_UNIT &&
        !is_assignable(current_func->type, t)) {
      error_exit(ERR_TYPE, return_stmt->line_num, "Return type mismatch");
    }
  }
  return_stmt->data_type = current_func->type;
}

/* Checks an assignment statement (id = expression) */
static void check_assign(AstNode *assign_stmt) {
  // the right side is checked first
  DataType value_type = check_expr(assign_stmt->data.assign.value);
  // the target variable must be visible
  Symbol *sym = symtable_lookup_var(symtable, assign_stmt->data.assign.name);
  if (sym == NULL) {
    error_exit(ERR_UNDEFINED, assign_stmt->line_num, "Variable not found");
  }
  // val and function parameters cannot be assigned to
  if (!sym->is_mutable) {
    error_exit(ERR_IMMUTABLE, assign_stmt->line_num,
               "Cannot assign to immutable variable");
  }
  // the type of a variable never changes (only Int -> Double is allowed)
  if (!is_assignable(sym->type, value_type)) {
    error_exit(ERR_TYPE, assign_stmt->line_num, "Assignment type mismatch");
  }
  // an assignment is a statement without a value
  assign_stmt->data_type = TYPE_UNIT;
  replace_with_unique_name(&assign_stmt->data.assign.name, sym->unique_name,
                           assign_stmt->line_num);
}

/* Checks the type of a block node and its statements*/
static void check_block(AstNode *block) {
  if (block == NULL) {
    error_exit(ERR_INTERNAL, 0, "Expected a block node");
  }
  for (AstNode *stmt = block->data.block.first; stmt != NULL;
       stmt = stmt->next) {
    check_statement(stmt);
  }
}
/* Checks if step expression is a compile-time zero literal (0 or -0) */
static bool is_zero_step_literal(AstNode *step) {
  if (step == NULL) {
    return false;
  }
  if (step->kind == NODE_INT_LIT && step->data.int_lit.val == 0) {
    return true;
  }
  if (step->kind == NODE_UNARY_OP && step->data.unary_op.op == OP_NEG) {
    return is_zero_step_literal(step->data.unary_op.val);
  }
  return false;
}

/* Checks a for loop (CONTROL extension) */
static void check_for(AstNode *for_stmt) {
  // check generator bounds and optional step BEFORE pushing loop variable scope
  DataType from_t = check_expr(for_stmt->data.for_stmt.value_from);
  DataType to_t = check_expr(for_stmt->data.for_stmt.value_to);
  if (from_t != TYPE_INT || to_t != TYPE_INT) {
    error_exit(ERR_TYPE, for_stmt->line_num, "For range bounds must be Int");
  }
  if (for_stmt->data.for_stmt.jump != NULL) {
    DataType step_t = check_expr(for_stmt->data.for_stmt.jump);
    if (step_t != TYPE_INT) {
      error_exit(ERR_TYPE, for_stmt->line_num, "For step must be Int");
    }
    if (is_zero_step_literal(for_stmt->data.for_stmt.jump)) {
      error_exit(ERR_OTHER_SEMANTIC, for_stmt->line_num,
                 "For loop step cannot be zero");
    }
  }

  // push scope and declare immutable loop variable of type Int
  if (!symtable_push_scope(symtable)) {
    error_exit(ERR_INTERNAL, for_stmt->line_num, "Memory allocation failed");
  }
  Symbol *var_sym = NULL;
  SymState state = symtable_declare_var(
      symtable, for_stmt->data.for_stmt.var_name, TYPE_INT, false, &var_sym);
  check_decl_state(state, for_stmt->line_num, "Loop variable redefined.");
  replace_with_unique_name(&for_stmt->data.for_stmt.var_name,
                           var_sym->unique_name, for_stmt->line_num);

  // check all guards (each must be Boolean, loop variable is visible here)
  for (AstNode *g = for_stmt->data.for_stmt.first_guard; g != NULL;
       g = g->next) {
    DataType g_type = check_expr(g);
    if (g_type != TYPE_BOOLEAN) {
      error_exit(ERR_TYPE, g->line_num, "For guard must be Boolean");
    }
  }

  // check loop body (can be NODE_BLOCK or a single-line statement)
  AstNode *body = for_stmt->data.for_stmt.body;
  if (body != NULL) {
    if (body->kind == NODE_BLOCK) {
      check_block(body);
    } else {
      check_statement(body);
    }
  }

  if (!symtable_pop_scope(symtable)) {
    error_exit(ERR_INTERNAL, for_stmt->line_num, "Memory allocation failed");
  }
  for_stmt->data_type = TYPE_UNIT;
}
/* Analyzes one function body exactly once and fixes its return type.*/
static void analyze_function(AstNode *func) {
  Symbol *sym = symtable_lookup_func(symtable, func->data.func_def.name);
  // must have been recorded by collect_functions
  if (sym == NULL) {
    error_exit(ERR_INTERNAL, func->line_num, "Function not found in symtable");
  }
  // already analysed
  if (sym->is_analyzed) {
    return;
  }
  // reached again while still being analyzed: recursion without explicit return
  // type -> error 6
  if (sym->in_progress) {
    error_exit(ERR_TYPE, func->line_num, "Cycle without expicit type.");
  }
  sym->in_progress = true;

  // save the context of the caller and hide its scopes
  Symbol *tmp_func = current_func;
  Scope *tmp_scope = symtable_detach_scopes(symtable);
  current_func = sym;

  if (!(symtable_push_scope(symtable))) {
    error_exit(ERR_INTERNAL, func->line_num, "Memory allocation failed");
  }
  // parameters are immutable local variables; Boolean is not allowed
  for (AstNode *param = func->data.func_def.first_param; param != NULL;
       param = param->next) {
    Symbol *param_sym = NULL;
    SymState state =
        symtable_declare_var(symtable, param->data.param.name,
                             param->data.param.type, false, &param_sym);

    check_decl_state(state, param->line_num, "Parameter redefined.");
    // here deleted bc. BOOLTHEN
    replace_with_unique_name(&param->data.param.name, param_sym->unique_name,
                             param->line_num);
  }
  // check the body, then close the scope
  AstNode *body = func->data.func_def.body;
  AstNode *last = last_stmt(body);
  bool last_if_as_expr = (last != NULL && last->kind == NODE_IF &&
                          last->data.if_stmt.else_body != NULL &&
                          !(sym->explicit_type && sym->type == TYPE_UNIT));

  for (AstNode *stmt = body->data.block.first; stmt != NULL;
       stmt = stmt->next) {
    if (stmt == last && last_if_as_expr) {
      check_if(stmt, true);
    } else {
      check_statement(stmt);
    }
  }
  if (!(symtable_pop_scope(symtable))) {
    error_exit(ERR_INTERNAL, func->line_num, "Memory allocation failed");
  }

  // return type not given: infer it from the last statement of the body
  if (!sym->explicit_type) {
    if (last != NULL && last->kind == NODE_IF) {
      sym->type = last->data_type; // TYPE_UNIT if without else, otherwise
                                   // inferred expr type
    } else {
      sym->type = block_result_type(body);
    }
    if (sym->type == TYPE_UNKNOWN) {
      error_exit(ERR_TYPE, func->line_num, "Cannot infer return type");
    }
    func->data.func_def.return_type = sym->type;
  }

  // return type given: the body must match it
  if (sym->explicit_type) {
    if (sym->type == TYPE_UNIT) {
      // ok, value will be lost
    } else if (block_ends_with_return(body)) {
      // ok, every path returns
    } else if (last != NULL && last->kind == NODE_IF) {
      if (last->data.if_stmt.else_body == NULL ||
          !is_assignable(sym->type, last->data_type)) {
        error_exit(ERR_TYPE, func->line_num,
                   "If expression type does not match return type");
      }
    } else if (!is_assignable(sym->type, block_result_type(body))) {
      error_exit(ERR_TYPE, func->line_num,
                 "Body type does not match return type");
    }
  }

  //@main must end up with return type Unit
  if (sym->is_main && (sym->type != TYPE_UNIT)) {
    error_exit(ERR_TYPE, func->line_num, "main must return type Unit.");
  }
  // in the end restore the context of the caller
  sym->in_progress = false;
  sym->is_analyzed = true;
  symtable_attach_scopes(symtable, tmp_scope);
  current_func = tmp_func;
}

/* Checks a variable definition (val/var id [: type] = expression) */
static void check_var_def(AstNode *var_def) {

  // initializer first, errors inside it take precedence
  DataType value_type = check_expr(var_def->data.var_def.value);
  DataType declared_type = var_def->data.var_def.declared_type;

  // declared type given: the value must fit it (Int -> Double is allowed)
  if ((declared_type != TYPE_UNKNOWN) &&
      !is_assignable(declared_type, value_type)) {
    error_exit(ERR_TYPE, var_def->line_num,
               "Declared type does not match value type.");
  }

  // declared type wins, otherwise infer it from the value
  DataType final_type =
      (declared_type != TYPE_UNKNOWN) ? declared_type : value_type;
  if (final_type == TYPE_UNKNOWN) {
    error_exit(ERR_TYPE, var_def->line_num,
               "Could not determine type of variable.");
  }
  // Boolean cannot be stored in a variable (until BOOLTHEN)!!
  if (!is_allowed_var_type(final_type)) {
    error_exit(ERR_TYPE, var_def->line_num, "Not allowed type.");
  }
  Symbol *sym = NULL;
  SymState state =
      symtable_declare_var(symtable, var_def->data.var_def.name, final_type,
                           var_def->data.var_def.is_mutable, &sym);
  check_decl_state(state, var_def->line_num, "Variable redefined.");
  // store the type for the generator
  var_def->data_type = final_type;
  replace_with_unique_name(&var_def->data.var_def.name, sym->unique_name,
                           var_def->line_num);
}

/* Checks the type of a statement node. */
static void check_statement(AstNode *stmt) {
  switch (stmt->kind) {
  // statements
  case NODE_VAR_DEF:
    check_var_def(stmt);
    break;
  case NODE_ASSIGN:
    check_assign(stmt);
    break;
  case NODE_IF:
    check_if(stmt, false);
    break;
  case NODE_WHILE:
    check_while(stmt);
    break;
  case NODE_RETURN:
    check_return(stmt);
    break;
  case NODE_EXPR_STMT:
    stmt->data_type = check_expr(stmt->data.expr_stmt.expr);
    break;
  case NODE_FOR:
    check_for(stmt);
    break;

  /* bare expressions: tolerated only for hand-built test ASTs.
     The parser always wraps an expression statement in NODE_EXPR_STMT,
     so this group can be removed once the tests wrap expressions too. */
  case NODE_CALL:
  case NODE_BINARY_OP:
  case NODE_UNARY_OP:
  case NODE_IDENT:
  case NODE_INT_LIT:
  case NODE_DOUBLE_LIT:
  case NODE_STRING_LIT:
  case NODE_UNIT_LIT:
    check_expr(stmt);
    break;

  default:
    error_exit(ERR_INTERNAL, stmt->line_num, "Unknown statement kind");
  }
}

/* Performs semantic analysis on the AST rooted at 'root' */
int semantic_analysis(AstNode *root) {
  if (root == NULL) {
    error_exit(ERR_INTERNAL, 0, "AST root is NULL");
  }
  program_root = root;
  symtable = symtable_create();
  if (symtable == NULL) {
    error_exit(ERR_INTERNAL, 0, "Failed to create symbol table");
  }
  // pass 1: function headers and @main checks
  collect_functions(root);
  // pass 2: bodies (functions already analyzed on demand are skipped)
  for (AstNode *func = root->data.program.first_func; func != NULL;
       func = func->next) {
    analyze_function(func);
  }

  symtable_destroy(symtable);
  symtable = NULL;
  program_root = NULL;
  return 0;
}
