#include "semantic.h"
#include "ast.h"
#include "error.h"
#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>

static Symtable *symtable = NULL; // symbol table for semantic analysis
static Symbol *current_func =
    NULL; // to keep track of the current function for return type checking

static void check_block(AstNode *block);
static void check_statement(AstNode *stmt);
static DataType check_expr(AstNode *node);
static DataType check_call(AstNode *call);

/* pomocne funkce*/
static bool is_numeric(DataType type) {
  return (type == TYPE_INT || type == TYPE_DOUBLE);
}
static DataType numeric_result(DataType l, DataType r) {
  return (l == TYPE_INT && r == TYPE_INT) ? TYPE_INT : TYPE_DOUBLE;
}
/* both numeric (mixed Int/Double allowed) */
static bool both_numeric(DataType l, DataType r) {
  return is_numeric(l) && is_numeric(r);
}
bool is_assignable(DataType target, DataType value) {
  if (target == TYPE_UNKNOWN || value == TYPE_UNKNOWN) {
    return false;
  }
  if (target == value) {
    return true;
  }
  // implicit conversion from int to double
  if (target == TYPE_DOUBLE && value == TYPE_INT) {
    return true;
  }
  return false;
}
bool is_allowed_var_type(DataType type) {
  return (type == TYPE_INT || type == TYPE_DOUBLE || type == TYPE_STRING ||
          type == TYPE_UNIT);
}

// check function call, but not so sure how and im crying
static DataType check_call(AstNode *call) {
  Symbol *sym = symtable_lookup_func(symtable, call->data.call.name);
  if (sym == NULL) {
    error_exit(ERR_UNDEFINED, call->line_num, "Function not found");
  }
  int arg_count = 0;
  for (AstNode *arg = call->data.call.first_arg; arg != NULL; arg = arg->next) {
    if (arg_count >= sym->param_count) {
      error_exit(ERR_ARGUMENTS, call->line_num, "Too many arguments");
    }
    DataType arg_type = check_expr(arg);
    if (sym->accepts_any) {
      if (arg_type == TYPE_BOOLEAN) {
        error_exit(ERR_ARGUMENTS, call->line_num, "Boolean not allowed");
      }
    } else if (!is_assignable(sym->param_types[arg_count], arg_type)) {
      error_exit(ERR_ARGUMENTS, call->line_num, "Argument type mismatch");
    }
    arg_count++;
  }
  if (arg_count != sym->param_count) {
    error_exit(ERR_ARGUMENTS, call->line_num, "Incorrect number of arguments");
  }
  if (sym->type == TYPE_UNKNOWN) {
    error_exit(ERR_TYPE, call->line_num, "Return type not inferred");
  }
  call->data_type = sym->type;
  return sym->type;
}

/**
 * Checks the @main function for correctness.
 * @param func The function node to check.
 * @param count The number of parameters in the function.
 * @param main_count Pointer to the count of @main functions found so far.
 */
void check_main(AstNode *func, int count, int *main_count) {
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

/**
 * Collects all functions in the program and checks their definitions.
 * @param program The root node of the program.
 */
static void collect_functions(AstNode *program) {
  int main_count = 0;
  Symbol *sym = NULL;
  for (AstNode *func = program->data.program.first_func; func != NULL;
       func = func->next) {
    int count = 0;
    for (AstNode *param = func->data.func_def.first_param; param != NULL;
         param = param->next) {
      count++;
    }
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
    SymState state = symtable_declare_func(
        symtable, func->data.func_def.name, func->data.func_def.return_type,
        func->data.func_def.return_type != TYPE_UNKNOWN,
        func->data.func_def.is_main, types, count, &sym);
    free(types);
    if (state == SYM_REDEFINED) {
      error_exit(ERR_REDEFINITION, func->line_num, "Function redefined.");
    } else if (state == SYM_NOMEM) {
      error_exit(ERR_INTERNAL, func->line_num, "Memory allocation failed.");
    }
    if (func->data.func_def.is_main) {
      check_main(func, count, &main_count);
    }
  }
  if (main_count == 0) {
    error_exit(ERR_UNDEFINED, 0, "missing @main");
  }
}

/**
 * Checks the type of an expression node and returns its DataType.
 * @param expr The expression node to check.
 * @return The DataType of the expression.
 */
//its ugly as fuck, and wtf i dont know how to do it simplier
DataType check_expr(AstNode *expr) {
  switch (expr->kind) {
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

    // nejak udela unic name ale nejaky problem ze stratim nazev tak aby to
    // nedelalo bordel ztim tkto
  case NODE_IDENT: {
    Symbol *sym = symtable_lookup_var(symtable, expr->data.ident.name);
    if (sym == NULL) {
      error_exit(ERR_UNDEFINED, expr->line_num, "Variable not found");
    }
    expr->data_type = sym->type;
    return expr->data_type;
  }
  // uranri operation 1
  case NODE_UNARY_OP: {
    DataType operand_type = check_expr(expr->data.unary_op.val);
    if (expr->data.unary_op.op != OP_NEG || !is_numeric(operand_type)) {
      error_exit(ERR_TYPE, expr->line_num, "Operand must be numeric");
    }
    expr->data_type = operand_type;
    return expr->data_type;
  }
  // binari opertion 2
  case NODE_BINARY_OP: {
    DataType l = check_expr(expr->data.binary_op.valL);
    DataType r = check_expr(expr->data.binary_op.valR);
    DataType t = TYPE_UNKNOWN;

    switch (expr->data.binary_op.op) {
    case OP_ADD:
      if (l == TYPE_STRING && r == TYPE_STRING) {
        t = TYPE_STRING;
      } else if (both_numeric(l, r)) {
        t = numeric_result(l, r);
      } else {
        error_exit(ERR_TYPE, expr->line_num, "Invalid operand types");
      }
      break;
    case OP_SUB:
    case OP_MUL:
    case OP_DIV:
      if (!both_numeric(l, r)) {
        error_exit(ERR_TYPE, expr->line_num, "Invalid operand types");
      }
      t = numeric_result(l, r);
      break;
    case OP_LT:
    case OP_LE:
    case OP_GT:
    case OP_GE:
      if (!both_numeric(l, r) && !(l == TYPE_STRING && r == TYPE_STRING)) {
        error_exit(ERR_TYPE, expr->line_num, "Operands not comparable");
      }
      t = TYPE_BOOLEAN;
      break;
    case OP_EQ:
    case OP_NE:
      if (!both_numeric(l, r) && l != r) {
        error_exit(ERR_TYPE, expr->line_num, "Operands of different types");
      }
      t = TYPE_BOOLEAN;
      break;
    default:
      error_exit(ERR_INTERNAL, expr->line_num, "Unknown binary operator");
    }

    expr->data_type = t;
    return t;
  }

  case NODE_CALL: {
    return check_call(expr);
  }
  default:
    error_exit(ERR_INTERNAL, expr->line_num, "Unknown expression kind");
  }
  return TYPE_UNKNOWN;
}

/**
 * Checks the type of an expression statement node and returns its DataType.
 * @param expr The expression statement node to check.
 * @return The DataType of the expression statement.
 */
static void check_expr_stmt(AstNode *expr) {
  expr->data_type = check_expr(expr->data.expr_stmt.expr);
}

static void check_scoped_block(AstNode *block) {
  if (!symtable_push_scope(symtable)) {
    error_exit(ERR_INTERNAL, block ? block->line_num : 0,
               "Memory allocation failed");
  }
  check_block(block);
  symtable_pop_scope(symtable);
}

static void check_if(AstNode *if_stmt) {
  DataType cond_type = check_expr(if_stmt->data.if_stmt.condition);
  if (cond_type != TYPE_BOOLEAN) {
    error_exit(ERR_TYPE, if_stmt->line_num, "Condition must be Boolean");
  }
  check_scoped_block(if_stmt->data.if_stmt.then_body);
  AstNode *else_body = if_stmt->data.if_stmt.else_body;
  if (else_body != NULL) {
    if (else_body->kind == NODE_IF) {
      check_if(else_body);
    }else{
    check_scoped_block(else_body);
    }
  }

  if_stmt->data_type = TYPE_UNIT; // if statement itself has no value
}
static void check_while(AstNode *while_stmt) {
  DataType cond_type = check_expr(while_stmt->data.while_stmt.condition);
  if (cond_type != TYPE_BOOLEAN) {
    error_exit(ERR_TYPE, while_stmt->line_num, "Condition must be Boolean");
  }

  check_scoped_block(while_stmt->data.while_stmt.body);
  while_stmt->data_type = TYPE_UNIT;
}
static void check_return(AstNode *return_stmt) {
  if (current_func == NULL) {
    error_exit(ERR_INTERNAL, return_stmt->line_num,
               "return outside of function");
  }
  AstNode *value = return_stmt->data.return_stmt.value;
  if (value == NULL) {
    if (!current_func->explicit_type || current_func->type != TYPE_UNIT) {
      error_exit(ERR_OTHER_SEMANTIC, return_stmt->line_num,
                 "Return without value");
    }
  } else {
    DataType t = check_expr(value);
    if (!current_func->explicit_type) {
      error_exit(ERR_TYPE, return_stmt->line_num,
                 "return requires explicit return type");
    }
    if (current_func->type != TYPE_UNIT &&
        !is_assignable(current_func->type, t)) {
      error_exit(ERR_TYPE, return_stmt->line_num, "Return type mismatch");
    }
  }
  return_stmt->data_type = current_func->type;
}

static void check_assign(AstNode *assign_stmt) {
  DataType value_type = check_expr(assign_stmt->data.assign.value);
  Symbol *sym = symtable_lookup_var(symtable, assign_stmt->data.assign.name);
  if (sym == NULL) {
    error_exit(ERR_UNDEFINED, assign_stmt->line_num, "Variable not found");
  }
  if (!sym->is_mutable) {
    error_exit(ERR_IMMUTABLE, assign_stmt->line_num,
               "Cannot assign to immutable variable");
  }
  if (!is_assignable(sym->type, value_type)) {
    error_exit(ERR_TYPE, assign_stmt->line_num, "Assignment type mismatch");
  }
  assign_stmt->data_type = TYPE_UNIT;
  // Update to unique name? generator needs uniquename?
}
/**
 * Checks the type of a block node and its statements.
 * @param block The block node to check.
 */
static void check_block(AstNode *block) {
  if (block == NULL) {
    error_exit(ERR_INTERNAL, 0, "Expected a block node");
  }
  for (AstNode *stmt = block->data.block.first; stmt != NULL;
       stmt = stmt->next) {
    check_statement(stmt);
  }
}

/**
 * Checks the type of a function node and its parameters and body.
 * push_scope, parametry přes declare_var (is_mutable = false), check_block
 * těla, pop_scope.
 * @param func The function node to check.
 */
static void check_function(AstNode *func) {
  // declaring actual function
  current_func = symtable_lookup_func(symtable, func->data.func_def.name);
  if (current_func == NULL) {
    error_exit(ERR_INTERNAL, func->line_num, "Function not found in symtable");
  }
  if (!(symtable_push_scope(symtable))) {
    error_exit(ERR_INTERNAL, func->line_num, "Memory allocation failed");
  }

  Symbol *sym = NULL;
  for (AstNode *param = func->data.func_def.first_param; param != NULL;
       param = param->next) {
    SymState state = symtable_declare_var(symtable, param->data.param.name,
                                          param->data.param.type, false, &sym);
    if (state == SYM_REDEFINED) {
      error_exit(ERR_REDEFINITION, param->line_num, "Parameter redefined.");
    } else if (state == SYM_NOMEM) {
      error_exit(ERR_INTERNAL, param->line_num, "Memory allocation failed.");
    }
    if (param->data.param.type == TYPE_BOOLEAN) {
      error_exit(ERR_TYPE, param->line_num,
                 "Parameter cannot be of type Boolean.");
    }
  }
  check_block(func->data.func_def.body);
  if (!(symtable_pop_scope(symtable))) {
    error_exit(ERR_INTERNAL, func->line_num, "Memory allocation failed");
  }
  current_func = NULL; // reset current function after checking
}

/**
 * Checks the type of a variable definition node.
 * @param var_def The variable definition node to check.
 */
static void check_var_def(AstNode *var_def) {
  DataType value_type = check_expr(var_def->data.var_def.value);
  DataType declared_type = var_def->data.var_def.declared_type;

  // iplicitni konverze (co to je?) pretypovan z int na double, ale ne naopak
  bool implicit_con =
      ((declared_type == value_type) ||
       (declared_type == TYPE_DOUBLE && value_type == TYPE_INT));

  if (declared_type != TYPE_UNKNOWN && !implicit_con) {
    error_exit(ERR_TYPE, var_def->line_num,
               "Declared type does not match value type.");
  }
  DataType final_type =
      (declared_type != TYPE_UNKNOWN) ? declared_type : value_type;
  if (final_type == TYPE_UNKNOWN) {
    error_exit(ERR_TYPE, var_def->line_num,
               "Could not determine type of variable.");
  }
  if (!is_allowed_var_type(final_type)){
    error_exit(ERR_TYPE, var_def->line_num,"Not allowed type.");
  }
  Symbol *sym = NULL;
  SymState state =
      symtable_declare_var(symtable, var_def->data.var_def.name, final_type,
                           var_def->data.var_def.is_mutable, &sym);
  if (state == SYM_REDEFINED) {
    error_exit(ERR_REDEFINITION, var_def->line_num, "Variable redefined.");
  } else if (state == SYM_NOMEM) {
    error_exit(ERR_INTERNAL, var_def->line_num, "Memory allocation failed.");
  }
  var_def->data_type = final_type;
  //free(var_def->data.var_def.name);
  //need to be solved in furure var_def->data.var_def.name = sym->unique_name;
}

/**
 * Checks the type of a statement node.
 * @param stmt The statement node to check.
 */
void check_statement(AstNode *stmt) {
  switch (stmt->kind) {
  /* statements */
  case NODE_VAR_DEF:
    check_var_def(stmt);
    break;
  case NODE_ASSIGN:
    check_assign(stmt);
    break;
  case NODE_IF:
    check_if(stmt);
    break;
  case NODE_WHILE:
    check_while(stmt);
    break;
  case NODE_RETURN:
    check_return(stmt);
    break;
  case NODE_EXPR_STMT:
    check_expr_stmt(stmt); /* nebo check_expr(stmt->data.expr_stmt.expr); */
    break;

  /* bare expressions (tolerated until the parser form is agreed) */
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

    /* extensions: add the AST node kinds first, then uncomment
    case NODE_FOR:     // CONTROL
    case NODE_MATCH:   // ALGEBDT
    case NODE_LAMBDA:  // LAMBDAS
    case NODE_LIST:    // LISTS
    */

  default:
    error_exit(ERR_INTERNAL, stmt->line_num, "Unknown statement kind");
  }
}

/**
 * Performs semantic analysis on the AST rooted at 'root'.
 * @param root The root of the AST.
 * @return 0 on success, non-zero on failure.
 */
int semantic_analysis(struct AstNode *root) {
  if (root == NULL) {
    error_exit(ERR_INTERNAL, 0, "AST root is NULL");
  }
  symtable = symtable_create();
  if (symtable == NULL) {
    error_exit(ERR_INTERNAL, 0, "Failed to create symbol table");
  }

  collect_functions(root);

  for (AstNode *func = root->data.program.first_func; func != NULL;
       func = func->next) {
    if (func->kind == NODE_FUNC_DEF) {
      check_function(func);
    }
  }

  symtable_destroy(symtable);
  symtable = NULL;
  return 0;
}
