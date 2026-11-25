/*
 * Project: IFJ26 compiler
 * File: parser.c
 * Description: Syntax analysis (recursive descent)
 * Authors: Jeremy Šubrt(xsubrtj00)
 */

#include "parser.h"
#include "error.h"
#include "expression.h"
#include "scanner.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Token currentT;
static DataType ret_type(void);
static AstNode *statement_list(void);
static bool last_dedent=false;
static AstNode *body(void);

/**
 * @brief Loads the next token from the scanner into currentT.
 *
 */
static void advance(void) { last_dedent=(currentT.type==TOKEN_DEDENT); currentT = get_next_token();}

/**
 * @brief Controlling if currentT is same as expected token a jump on another
 * token.
 *
 */
static void expect(TokenType expectT) {

  if (expectT == currentT.type) {
    advance();
  } else {
    error_exit(ERR_SYNTAX, currentT.line, "Not expected token.");
  }
}

/**
 * @brief Controlling header of trenslatet file.
 *
 */
static void prolog(void) {
  expect(TOKEN_KW_IMPORT);
  if (currentT.type != TOKEN_IDENTIFIER ||
      strcmp(currentT.string_value, "ifj26") != 0) {
    free(currentT.string_value);
    error_exit(ERR_SYNTAX, currentT.line, "Wrong programming language.");
  }
  free(currentT.string_value);
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_DOT);
  expect(TOKEN_MULTIPLY);
  expect(TOKEN_EOL);
}

/**
 * @brief Controlling end of statement.
 *
 */
static void end_of_statement(void){
    if (currentT.type==TOKEN_EOL)
    {
        expect(TOKEN_EOL);
    }else if (currentT.type==TOKEN_SEMICOLON)
    {
        expect(TOKEN_SEMICOLON);
    }else if (last_dedent==true)
    {
      // tatement enden witch a block (DEDENT already read), nothing to do
    }
    else{
        error_exit(ERR_SYNTAX,currentT.line,"Wrong end of statement.");
    }
    
    
}


/**
 * @brief Controlling return statement.
 *
 */
static AstNode *parse_return(void) {
  AstNode *re=ast_new_node(NODE_RETURN,currentT.line);
  expect(TOKEN_KW_RETURN);
  if (currentT.type != TOKEN_EOL && currentT.type!= TOKEN_SEMICOLON) {
    re->data.return_stmt.value = expression(&currentT);
  }
  end_of_statement();
  return re;
}

/**
 * @brief Controlling assign.
 *
 */
static AstNode *parse_assign(void) {
  AstNode *as=ast_new_node(NODE_ASSIGN,currentT.line);
  as->data.assign.name=currentT.string_value;    
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_ASSIGN);
  as->data.assign.value=expression(&currentT);
  end_of_statement();
  return as;
}

/**
 * @brief Controlling while cycle.
 *
 */
static AstNode* parse_while(void) {
  AstNode *wh=ast_new_node(NODE_WHILE,currentT.line);
  expect(TOKEN_KW_WHILE);
  wh->data.while_stmt.condition=expression(&currentT);
  expect(TOKEN_KW_DO);
  expect(TOKEN_EOL);
  expect(TOKEN_INDENT);
  wh->data.while_stmt.body=statement_list();
  expect(TOKEN_DEDENT);
  return wh;
}

/**
 * @brief Controlling for cycle.
 *
 */
static AstNode *parse_for(void){
  AstNode *fo=ast_new_node(NODE_FOR,currentT.line);
  AstNode *first=NULL;
  AstNode *lats=NULL;
  expect(TOKEN_KW_FOR);
  bool more_line=currentT.type==TOKEN_EOL;
  if (more_line==true)
  {
    expect(TOKEN_EOL);
    expect(TOKEN_INDENT);
  }
  fo->data.for_stmt.var_name=currentT.string_value;
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_LARROW);
  fo->data.for_stmt.value_from=expression(&currentT);
  if (currentT.type==TOKEN_IDENTIFIER&&(strcmp(currentT.string_value,"to")==0||strcmp(currentT.string_value,"until")==0))
  {
    if (strcmp(currentT.string_value,"until")==0)
    {
      fo->data.for_stmt.until_to=true;
    }
    free(currentT.string_value);
    expect(TOKEN_IDENTIFIER);
  }else{
    error_exit(ERR_SYNTAX,currentT.line,"Expect until or to.");
  }
  
  fo->data.for_stmt.value_to=expression(&currentT);
  if (fo->data.for_stmt.until_to!=true&&currentT.type==TOKEN_IDENTIFIER&&(strcmp(currentT.string_value,"by")==0)) 
  {
    free(currentT.string_value);
    expect(TOKEN_IDENTIFIER);
    fo->data.for_stmt.jump=expression(&currentT);
  }
  if (more_line==true)
  {
    expect(TOKEN_EOL);
  }
  while (currentT.type==TOKEN_KW_IF)
  {
    expect(TOKEN_KW_IF);
    AstNode* w=expression(&currentT);
    if (first==NULL)
    {
      first=w;
    }else{
      lats->next=w;
    }
    lats=w;
    fo->data.for_stmt.first_guard=first;
    if (more_line==true)
    {
      expect(TOKEN_EOL);
    }
    
  }
  if (more_line==true)
  {
    expect(TOKEN_DEDENT);
  }
  expect(TOKEN_KW_DO);
  fo->data.for_stmt.body=body();
  return fo;

}

/**
 * @brief Controlling body of if, if it is on line or in block.
 *
 */
static AstNode *body_branch(void){
  AstNode * bo=NULL;
  if (currentT.type == TOKEN_EOL) {
    expect(TOKEN_EOL);
    expect(TOKEN_INDENT);
    bo=statement_list();
    expect(TOKEN_DEDENT);
    return bo;

  } else {
    bo=ast_new_node(NODE_BLOCK,currentT.line);
    AstNode *bo1=ast_new_node(NODE_EXPR_STMT,currentT.line);
    bo1->data.expr_stmt.expr=expression(&currentT);
    bo->data.block.first=bo1;
    return bo;
  }
}

/**
 * @brief Controlling if, else, else if.
 *
 */
AstNode *parse_if(void) {
  AstNode *node_if=ast_new_node(NODE_IF,currentT.line);
  expect(TOKEN_KW_IF);
  node_if->data.if_stmt.condition=expression(&currentT);
  expect(TOKEN_KW_THEN);
  node_if->data.if_stmt.then_body=body_branch();
    
    if (currentT.type == TOKEN_KW_ELSE) {
      expect(TOKEN_KW_ELSE);
      if (currentT.type == TOKEN_KW_IF) {
        node_if->data.if_stmt.else_body=parse_if();
      } else {
        node_if->data.if_stmt.else_body=body_branch();
      }
    }
  
  
  
  return node_if;
}

/**
 * @brief Controlling var or val structure.
 *
 */
static AstNode *parse_var_def(void) {
  AstNode * va=ast_new_node(NODE_VAR_DEF,currentT.line);
  if (currentT.type == TOKEN_KW_VAR) {
     va->data.var_def.is_mutable=true;
     expect(TOKEN_KW_VAR);
  } else {
    va->data.var_def.is_mutable=false;
    expect(TOKEN_KW_VAL);
  }
  va->data.var_def.name=currentT.string_value;
  expect(TOKEN_IDENTIFIER);
  va->data.var_def.declared_type=ret_type();
  expect(TOKEN_ASSIGN);
  va->data.var_def.value=expression(&currentT);
  end_of_statement();
  return va;
}

/**
 * @brief creating AST for NODE_EXPR_STMT.
 *
 */
static AstNode *node_expr_stmt(void){
    AstNode *expr=ast_new_node(NODE_EXPR_STMT,currentT.line);
    expr->data.expr_stmt.expr=expression(&currentT);
    end_of_statement();
    return expr;
}

/**
 * @brief Controlling each statement.
 *
 * Using switch and calls expression.
 */
static AstNode *statement(void) {
  switch (currentT.type) {
  case TOKEN_KW_VAL:
  case TOKEN_KW_VAR:
    return parse_var_def();

  case TOKEN_KW_WHILE:
    return parse_while();

  case TOKEN_KW_IF:
  {
    AstNode *if_n = parse_if();
    if (currentT.type==TOKEN_EOL|| currentT.type==TOKEN_SEMICOLON)  
    {
      end_of_statement();
    }
    return if_n;
  }

  case TOKEN_IDENTIFIER:
    if (scanner_peek(0).type == TOKEN_ASSIGN) {
      return parse_assign();
    } else {
      return node_expr_stmt();
    }
    break;

  case TOKEN_KW_RETURN:
    return parse_return();

  case TOKEN_KW_FOR:
    return parse_for();

  default:
    return node_expr_stmt();    
  }
}

/**
 * @brief Controlling list of statements.
 *
 */
static AstNode *statement_list(void) {
  AstNode *list=ast_new_node(NODE_BLOCK,currentT.line);
  AstNode *first=NULL;
  AstNode *last=first;
  while (currentT.type != TOKEN_DEDENT) {
    AstNode *w =statement();
    if (first==NULL)
    {
        first=w;
    }else{
        last->next=w;
    }
    last=w;
  }
  list->data.block.first=first;
  return list;
}

/**
 * @brief Controlling body in function.
 *
 */
static AstNode *body(void) {
  AstNode * bo=NULL;
  if (currentT.type == TOKEN_EOL) {
    expect(TOKEN_EOL);
    expect(TOKEN_INDENT);
    bo=statement_list();
    expect(TOKEN_DEDENT);
    return bo;

  } else {
    bo=ast_new_node(NODE_BLOCK,currentT.line);
    bo->data.block.first=node_expr_stmt();
    return bo;
  }
 
}

/**
 * @brief Controllimg data type in functions.
 *
 */
static DataType data_type(void) {
  switch (currentT.type)
        {
        case TOKEN_KW_INT:
            advance();
            return TYPE_INT;
    
        case TOKEN_KW_DOUBLE:
            advance();
            return TYPE_DOUBLE;

        case TOKEN_KW_STRING:
            advance();
            return TYPE_STRING;

        case TOKEN_KW_BOOLEAN:
            advance();
            return TYPE_BOOLEAN;

        case TOKEN_KW_UNIT:
            advance();
            return TYPE_UNIT;

        default:
            error_exit(ERR_SYNTAX, currentT.line, "Unknown data type.");
            return TYPE_UNKNOWN;
        }
    
}

/**
 * @brief Controlling return type of function.
 *
 */
static DataType ret_type(void) {
  if (currentT.type == TOKEN_COLON) {
    expect(TOKEN_COLON);
    return data_type();
  }
  return TYPE_UNKNOWN;
}

/**
 * @brief Controlling one parametr in function.
 *
 */
static AstNode *param_one(void) {
  AstNode *pa=ast_new_node(NODE_PARAM,currentT.line);
  pa->data.param.name=currentT.string_value;
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_COLON);
  pa->data.param.type=data_type();
  return pa;
}

/**
 * @brief Controlling list of parametrs in function.
 *
 */
static AstNode *param(void) {
  AstNode *last=NULL;
  AstNode *first=NULL;
  if (currentT.type == TOKEN_IDENTIFIER) {
    first=param_one();
    last=first;
    while (currentT.type == TOKEN_COMMA) {
      expect(TOKEN_COMMA);
      if (currentT.type==TOKEN_RPAREN)
            {
                if (currentT.nl_before==true)
                {
                    break;
                }
                error_exit(ERR_SYNTAX,currentT.line,"Comma must by followed by new line.");
            }
      last->next=param_one();
      last=last->next;
      
    }
  }
  return first;
}

/**
 * @brief Controlling function.
 *
 */
static AstNode* function(void) {
  AstNode *fun=ast_new_node(NODE_FUNC_DEF,currentT.line);
  if (currentT.type == TOKEN_ATMAIN) {
    fun->data.func_def.is_main=true;
    expect(TOKEN_ATMAIN);
    if (currentT.type == TOKEN_EOL) {
      expect(TOKEN_EOL);
    }
  }
  expect(TOKEN_KW_DEF);
  fun->data.func_def.name=currentT.string_value;
  expect(TOKEN_IDENTIFIER);
  expect(TOKEN_LPAREN);
  fun->data.func_def.first_param=param();
  expect(TOKEN_RPAREN);
  fun->data.func_def.return_type=ret_type();
  expect(TOKEN_ASSIGN);
  fun->data.func_def.body=body();

  return fun;
}

/**
 * @brief Controlling list of function.
 *
 */
static AstNode *function_list(void) {
  AstNode *first=NULL;
  AstNode *last=NULL;

  while (currentT.type == TOKEN_ATMAIN || currentT.type == TOKEN_KW_DEF) {
    if (first==NULL)
    {
        first=function();
        last=first;
    }else{
        last->next=function();
        last=last->next;
    }
  }
  return first;
}

/**
 * @brief Controlling the program.
 *
 */
static AstNode *program(void) {
  AstNode * pro=ast_new_node(NODE_PROGRAM,currentT.line);
  prolog();
  pro->data.program.first_func=function_list();
  expect(TOKEN_EOF);
  return pro;
}

AstNode *parse(void) {
  advance();
  return program();
}
