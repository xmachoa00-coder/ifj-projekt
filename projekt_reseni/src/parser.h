/*
 * Project: IFJ26 compiler
 * File: parser.h
 * Description: Syntax analysis (recursive descent)
 * Authors: Jeremy Šubrt(xsubrtj00)
 */


#ifndef PARSER_H
#define PARSER_H

#include "ast.h"

AstNode *parse(void);
AstNode *parse_if(void);

#endif
