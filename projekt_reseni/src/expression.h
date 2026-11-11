/*
 * Project: IFJ26 compiler
 * File: expression.h
 * Description: Expression analysis
 * Authors: Jeremy Šubrt(xsubrtj00)
 */

 #include "scanner.h"
 #include "ast.h"

 #ifndef EXPRESSION_H
 #define EXPRESSION_H

 AstNode *expression(Token *current); 

 #endif
