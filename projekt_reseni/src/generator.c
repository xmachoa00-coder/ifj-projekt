#include "builtin.h"
#include "ast.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const char *name; int id; DataType type; } Sym;
static Sym syms[1024];
static int sym_top = 0;
static int next_id = 0;

typedef struct { const char *name; DataType params[16]; int n; } FuncSig;
static FuncSig sigs[256];
static int sig_count = 0;

static void gen_error(const char *msg){
    fprintf(stderr, "generator: %s\n", msg);
    exit(99);
}

static void sym_add(const char *name, int id, DataType type){
    if(sym_top >= 1024) gen_error("too many variables");
    syms[sym_top].name = name;
    syms[sym_top].id = id;
    syms[sym_top].type = type;
    sym_top++;
}

static Sym *sym_find(const char *name){
    for(int i = sym_top - 1; i >= 0; i--){
        if(strcmp(syms[i].name, name) == 0) return &syms[i];
    }
    gen_error("undefined variable");
    return NULL;
}

static FuncSig *sig_find(const char *name){
    for(int i = 0; i < sig_count; i++){
        if(strcmp(sigs[i].name, name) == 0) return &sigs[i];
    }
    return NULL;
}

static void convert(DataType from, DataType to){
    if(from == TYPE_INT && to == TYPE_DOUBLE){
        printf("INT2FLOATS\n");
    }
}

static int count_vars(AstNode *n){
    if(n == NULL) return 0;
    int c = 0;
    switch(n->kind){
    case NODE_BLOCK:
        for(AstNode *s = n->data.block.first; s != NULL; s = s->next){
            c += count_vars(s);
        }
        break;
    case NODE_VAR_DEF:
        c = 1;
        break;
    case NODE_IF:
        c = count_vars(n->data.if_stmt.then_body) + count_vars(n->data.if_stmt.else_body);
        break;
    case NODE_WHILE:
        c = count_vars(n->data.while_stmt.body);
        break;

    case NODE_FOR:
        c = count_vars(n->data.for_stmt.body) + 3;
        break;

    default:
        break;
    }
    return c;
}

void code(AstNode *node, bool is_last);

void ifj_code(AstNode *node){
    printf(".IFJcode26\n");
    printf("DEFVAR GF@$x\n");
    printf("DEFVAR GF@$y\n");
    printf("DEFVAR GF@$z\n");
    AstNode *cur = node->data.program.first_func;
    while (cur != NULL)
    {
        if(cur->data.func_def.is_main == true){
            printf("CREATEFRAME\n");
            printf("CALL %s\n", cur->data.func_def.name);
            printf("EXIT int@0\n");
            break;
        }
        else{
            cur = cur->next;
        }
    }
    code(node, false);
    built_func();
}

void code(AstNode *node, bool is_last){
    if(node == NULL){
        return;
    }
    static int count = 0;
    static DataType return_type = TYPE_UNKNOWN;

    switch (node->kind)
    {
    case NODE_ASSIGN:{
        Sym *s = sym_find(node->data.assign.name);
        code(node->data.assign.value, false);
        convert(node->data.assign.value->data_type, s->type);
        printf("POPS LF@$v%d\n", s->id);
        break;
    }
    
    case NODE_BINARY_OP:
        if(node->data.binary_op.op == OP_AND || node->data.binary_op.op == OP_OR){
            int id = count++;
            code(node->data.binary_op.valL, false);
            printf("PUSHS bool@%s\n", node->data.binary_op.op == OP_AND ? "false" : "true");
            printf("JUMPIFEQS lb%i_bool\n", id);
            code(node->data.binary_op.valR, false);
            printf("JUMP lb%i_end\n", id);
            
            printf("LABEL lb%i_bool\n", id);
            printf("PUSHS bool@%s\n", node->data.binary_op.op == OP_AND ? "false" : "true");

            printf("LABEL lb%i_end\n", id);
            break;
        }

        code(node->data.binary_op.valL,false);
        code(node->data.binary_op.valR, false);

        switch (node->data.binary_op.op)
        {
        case OP_ADD:
            if(node->data.binary_op.valL->data_type == TYPE_STRING){
                printf("POPS GF@$x\n");
                printf("POPS GF@$y\n");
                printf("CONCAT GF@$z GF@$y GF@$x\n");
                printf("PUSHS GF@$z\n");
            }
            else if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
                printf("ADDS\n");
            }
            
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
                printf("ADDS\n");
            }
            else{
                printf("ADDS\n");
            }
            break;
        
        case OP_DIV:
            if((node->data.binary_op.valL->data_type == TYPE_INT) && (node->data.binary_op.valR->data_type == TYPE_INT)){
                printf("IDIVS\n");
            }
            else if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
                printf("DIVS\n");
            }
            
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
                printf("DIVS\n");
            }
            else{
                printf("DIVS\n");
            }
            break;
        
        case OP_SUB:
            if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
            }
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
            }
            printf("SUBS\n");
            break;
        
        case OP_MUL:
            if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
            }
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
            }

            printf("MULS\n");
            break;

        case OP_EQ:
            if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
            }
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
            }

            printf("EQS\n");
            break;

        case OP_GE:
            if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
            }
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
            }
            printf("LTS\n");
            printf("NOTS\n");
            break;

        case OP_GT:
            if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
            }
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
            }
            printf("GTS\n");
            break;
            
        case OP_LE:
            if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
            }
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
            }
            printf("GTS\n");
            printf("NOTS\n");
            break;

        case OP_LT:
            if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
            }
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
            }
            printf("LTS\n");
            break;
        
        case OP_NE:
            if (node->data.binary_op.valL->data_type == TYPE_INT && node->data.binary_op.valR->data_type == TYPE_DOUBLE)
            {
                printf("POPS GF@$x\n");
                printf("INT2FLOATS\n");
                printf("PUSHS GF@$x\n");
            }
            else if ((node->data.binary_op.valL->data_type == TYPE_DOUBLE) && (node->data.binary_op.valR->data_type == TYPE_INT))
            {
                printf("INT2FLOATS\n");
            }
            printf("EQS\n");
            printf("NOTS\n");
            break;

        default:
            gen_error("unknown binary operator");
            break;
        }
        break;

    case NODE_UNARY_OP:
        switch (node->data.unary_op.op)
        {
            case OP_NEG:
                switch (node->data.unary_op.val->data_type)
                {
                case TYPE_INT:
                    printf("PUSHS int@0\n");
                    break;
                
                case TYPE_DOUBLE:
                    printf("PUSHS float@0x0p+0\n");
                    break;

                default:
                    gen_error("unary minus on unsupported type");
                    break;
                }
                code(node->data.unary_op.val, false);
                printf("SUBS\n");
                break;
            
            case OP_NOT:
                code(node->data.unary_op.val, false);
                printf("NOTS\n");
                break;

            default:
                gen_error("unknown unary operator");
                break;
        }
        break;
    
    case NODE_BLOCK:{
        int save = sym_top;
        AstNode *current = node->data.block.first;
        while (current != NULL){
            if(current->next == NULL && is_last){
                code(current, true);
            }
            else{
                code(current, false);
            }
            current = current->next;
        }
        sym_top = save;
        break;
    }

    case NODE_CALL:{
        FuncSig *sig = sig_find(node->data.call.name);
        AstNode *pt = node->data.call.first_arg;
        int arg_count = 0;
        while(pt != NULL){
            code(pt, false);
            if(sig != NULL && arg_count < sig->n){
                convert(pt->data_type, sig->params[arg_count]);
            }
            pt = pt->next;
            arg_count += 1;
        }
        printf("CREATEFRAME\n");
        for(int i = arg_count; i > 0; i--){
            printf("DEFVAR TF@$%i\n", i);
            printf("POPS TF@$%i\n", i);
        }
        printf("CALL %s\n", node->data.call.name);
        break;
    }
    
    case NODE_INT_LIT:
        printf("PUSHS int@%i\n", node->data.int_lit.val);
        break;

    case NODE_DOUBLE_LIT:
        printf("PUSHS float@%a\n", node->data.double_lit.val);
        break;
    
    case NODE_STRING_LIT:{
        printf("PUSHS string@");
        unsigned char *idx = (unsigned char*) node->data.string_lit.val;
        for(int i = 0; idx[i] != '\0'; i++){
            if(idx[i] <= 32 || idx[i] == 35 || idx[i] == 92){
                printf("\\%03i", idx[i]);
            }
            else{
                printf("%c",idx[i]);
            }
        }
        printf("\n");
        break;
    }

    case NODE_UNIT_LIT:
        printf("PUSHS nil@nil\n");
        break;

    case NODE_BOOL_LIT:
        printf("PUSHS bool@%s\n", node->data.bool_lit.val ? "true" : "false");
        break;

    case NODE_VAR_DEF:{
        AstNode *var = node->data.var_def.value;
        code(var, false);
        DataType t = node->data.var_def.declared_type;
        if(t != TYPE_UNKNOWN){
            convert(var->data_type, t);
        }
        else{
            t = var->data_type;
        }
        int id = next_id++;
        sym_add(node->data.var_def.name, id, t);
        printf("POPS LF@$v%d\n", id);
        break;
    }
    
    case NODE_EXPR_STMT:
        code(node->data.expr_stmt.expr, false);
        if(return_type != TYPE_UNIT && is_last){
            convert(node->data.expr_stmt.expr->data_type, return_type);
        }
        else{
            printf("POPS GF@$x\n");
        }
        break;

    case NODE_FUNC_DEF:{
        return_type = node->data.func_def.return_type;
        sym_top = 0;
        next_id = 0;
        printf("LABEL %s\n", node->data.func_def.name);
        printf("PUSHFRAME\n");
        AstNode *func = node->data.func_def.first_param;
        int params = 0;

        while(func != NULL){
            params++;
            func = func->next;
        }
        int total = params + count_vars(node->data.func_def.body);
        for(int i = 0; i < total; i++){
            printf("DEFVAR LF@$v%d\n", i);
        }

        func = node->data.func_def.first_param;
        int par_idx = 1;
        while (func != NULL){
            int id = next_id ++;
            sym_add(func->data.param.name, id, func->data.param.type);
            printf("MOVE LF@$v%d LF@$%d\n", id, par_idx);
            par_idx++;
            func = func->next;
        }
        
        code(node->data.func_def.body, true);
        if(return_type == TYPE_UNIT){
            printf("PUSHS nil@nil\n");
        }
        printf("POPFRAME\n");
        printf("RETURN\n");
        break;
    }
    
    case NODE_IDENT:{
        Sym *s = sym_find(node->data.ident.name);
        printf("PUSHS LF@$v%d\n", s->id);
        break;
    }
    
    case NODE_IF:{
        int id = count;
        count = 1 + count;
        code(node->data.if_stmt.condition, false);
        printf("PUSHS bool@true\n");
        printf("JUMPIFNEQS $else$%i\n", id);
        code(node->data.if_stmt.then_body, is_last);
        printf("JUMP $end$%i\n", id);
        printf("LABEL $else$%i\n", id);
        code(node->data.if_stmt.else_body, is_last);
        printf("LABEL $end$%i\n", id);
        break;
    }
    
    case NODE_WHILE:{
        int id = count;
        count = 1 + count;
        printf("LABEL $start$%i\n", id);
        code(node->data.while_stmt.condition, false);
        printf("PUSHS bool@true\n");
        printf("JUMPIFNEQS $end$%i\n", id);
        code(node->data.while_stmt.body, false);
        printf("JUMP $start$%i\n", id);
        printf("LABEL $end$%i\n", id);
        break;
    }

    /*case NODE_FOR:{
        int id = count++;
        int var_id = next_id++;
        int end_id = next_id++;
        int step_id = next_id++;

        code(node->data.for_stmt.value_from, true);
        printf("POPS LF@$v%d\n", var_id);
        code(node->data.for_stmt.value_to, true);
        printf("POPS LF@$v%d\n", end_id);

        if(node->data.for_stmt.jump != NULL){
            if(node->data.for_stmt.jump == TYPE_INT){
                printf("EXIT int@40\n");
            }
        }
        else{
            printf("MOVE LF@$v%d int@1\n", step_id);
        }
        break;
    } */

    case NODE_PROGRAM:{
        sig_count = 0;
        for(AstNode *f = node->data.program.first_func; f != NULL; f = f->next){
            FuncSig *s = &sigs[sig_count++];
            s->name = f->data.func_def.name;
            s->n = 0;
            for(AstNode *p = f->data.func_def.first_param; p != NULL; p = p->next){
                s->params[s->n++] = p->data.param.type;
            }
        }
        sigs[sig_count].name = "toInt";
        sigs[sig_count].params[0] = TYPE_DOUBLE;
        sigs[sig_count].n = 1;
        sig_count++;

        AstNode *prog = node->data.program.first_func;
        while (prog != NULL)
        {
            code(prog, false);
            prog = prog->next;
        }
        break;
    }
    
    case NODE_RETURN:
        if(node->data.return_stmt.value != NULL){
            code(node->data.return_stmt.value, false);
            if(return_type == TYPE_UNIT){
                printf("POPS GF@$x\n");
                printf("PUSHS nil@nil\n");
            }
            else{
                convert(node->data.return_stmt.value->data_type, return_type);
            }
        }
        else{
            printf("PUSHS nil@nil\n");
        }
        printf("POPFRAME\n");
        printf("RETURN\n");
        break;

    default:
        fprintf(stderr, "generator: unknown kind type (kind=%d)\n", node->kind);
        gen_error("unknown kind type");
        break;
    }
}