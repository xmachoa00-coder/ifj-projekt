#include "builtin.h"
#include "ast.h"
#include <stdio.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

/* One variable: its name, its number (LF@$v<id>) and its type */
typedef struct { const char *name; int id; DataType type; } Sym;
static Sym syms[1024];
static int sym_top = 0; /* how many variables we know right now */
static int next_id = 0; /* the next free variable number */

/* One function: its name and the types of its parameters */
typedef struct { const char *name; DataType params[16]; int n; } FuncSig;
static FuncSig sigs[256];
static int sig_count = 0;

/* Print an error and stop the compiler (exit code 99) */
static void gen_error(const char *msg){
    fprintf(stderr, "generator: %s\n", msg);
    exit(99);
}

/* Remember a new variable */
static void sym_add(const char *name, int id, DataType type){
    if(sym_top >= 1024) gen_error("too many variables");
    syms[sym_top].name = name;
    syms[sym_top].id = id;
    syms[sym_top].type = type;
    sym_top++;
}

/* Find a variable. We search from the end, so the newest one wins. */
static Sym *sym_find(const char *name){
    for(int i = sym_top - 1; i >= 0; i--){
        if(strcmp(syms[i].name, name) == 0) return &syms[i];
    }
    gen_error("undefined variable");
    return NULL;
}

/* Find a function by name (NULL if we do not know it) */
static FuncSig *sig_find(const char *name){
    for(int i = 0; i < sig_count; i++){
        if(strcmp(sigs[i].name, name) == 0) return &sigs[i];
    }
    return NULL;
}

/* Change the value on top of the stack from type 'from' to type 'to'.
   Only Int -> Double is allowed. */
static void convert(DataType from, DataType to){
    if(from == TYPE_INT && to == TYPE_DOUBLE){
        printf("INT2FLOATS\n");
    }
}

/* Count how many local variables a function needs.
   We need this number to write all DEFVARs at the start of the function. */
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
        c = 1 + count_vars(n->data.var_def.value);
        break;

    case NODE_ASSIGN:
        c = count_vars(n->data.assign.value);
        break;

    case NODE_EXPR_STMT:
        c = count_vars(n->data.expr_stmt.expr);
        break;

    case NODE_RETURN:
        c = count_vars(n->data.return_stmt.value);
        break;

    case NODE_BINARY_OP:
        c = count_vars(n->data.binary_op.valL) + count_vars(n->data.binary_op.valR);
        break;

    case NODE_UNARY_OP:
        c = count_vars(n->data.unary_op.val);
        break;

    case NODE_CALL:
        for(AstNode *cl = n->data.call.first_arg; cl != NULL; cl = cl->next){
            c += count_vars(cl);
        }
        break;

    case NODE_IF:
        c = count_vars(n->data.if_stmt.then_body) + count_vars(n->data.if_stmt.else_body) + count_vars(n->data.if_stmt.condition);
        break;
    case NODE_WHILE:
        c = count_vars(n->data.while_stmt.body) + count_vars(n->data.while_stmt.condition);
        break;

    case NODE_FOR:
        /* 3 hidden variables: loop variable, end value and step */
        c = count_vars(n->data.for_stmt.body) + 3;
        break;

    default:
        break;
    }
    return c;
}

/* Declaration: code() calls itself */
void code(AstNode *node, bool is_last);

/* Start of the generator: writes the header and the call of main */
void ifj_code(AstNode *node){
    printf(".IFJcode26\n");

    /* global helper variables, used for temporary values */
    printf("DEFVAR GF@$x\n");
    printf("DEFVAR GF@$y\n");
    printf("DEFVAR GF@$z\n");

    /* find @main, call it and then end the program */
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
    /* all functions of the user */
    code(node, false); 
    /* built-in functions */
    built_func();
}

/* Main generator. It writes the code for one AST node.
   is_last = true means: this is the last statement of a function (or of an
   if-branch that gives a value), so its value must stay on the stack. */
void code(AstNode *node, bool is_last){
    if(node == NULL){
        return;
    }
    static int count = 0;   /* counter for unique label names, so two ifs never share a label */
    static DataType return_type = TYPE_UNKNOWN; /* return type of the function we are writing code for right now */
    static bool keep_value = false; /* keep_value = true  -> the last statement must leave its value on the stack */
    static DataType value_type = TYPE_UNKNOWN; /* value_type -> the type that this value must have */

    switch (node->kind)
    {

    /* assignment:  name = value
        calculate the value (the result is on the stack)
        convert it to the type of the variable (Int -> Double)
        take it from the stack and store it in the variable */
    case NODE_ASSIGN:{
        Sym *s = sym_find(node->data.assign.name);
        code(node->data.assign.value, false);
        convert(node->data.assign.value->data_type, s->type);
        printf("POPS LF@$v%d\n", s->id);
        break;
    }
    
    /* binary operators:  a + b, a < b, a && b ... */
    case NODE_BINARY_OP:
        /* && and ||: the right side is calculated only when it is needed */
        if(node->data.binary_op.op == OP_AND || node->data.binary_op.op == OP_OR){
            int id = count++;
            code(node->data.binary_op.valL, false);

            /* AND: left is false -> result is false.
             * OR: left is true -> result is true. */
            printf("PUSHS bool@%s\n", node->data.binary_op.op == OP_AND ? "false" : "true");
            printf("JUMPIFEQS lb$v%i_bool\n", id);
            code(node->data.binary_op.valR, false);
            printf("JUMP lb$v%i_end\n", id);
            
            printf("LABEL lb$v%i_bool\n", id);
            printf("PUSHS bool@%s\n", node->data.binary_op.op == OP_AND ? "false" : "true");

            printf("LABEL lb$v%i_end\n", id);
            break;
        }
        /* put both sides on the stack: left first, right on top */
        code(node->data.binary_op.valL,false);
        code(node->data.binary_op.valR, false);

        /* In every case below: if one side is Int and the other is Double, we change the Int side to Double.
           The right side is on top of the stack. To reach the left side,
           we first save the right side to GF@$x and then put it back. */
        switch (node->data.binary_op.op)
        {
        case OP_ADD:
            if(node->data.binary_op.valL->data_type == TYPE_STRING){
                /* string + string: the right string is on top of the stack,
                   the left one is below it. We take both off the stack,
                   join them (left first) and push the result back. */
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
                printf("IDIVS\n");  /* Int / Int = whole-number division */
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

    /* unary operators:  -x  and  !x */
    case NODE_UNARY_OP:
        switch (node->data.unary_op.op)
        {
            case OP_NEG:
                /* -x is the same as 0 - x */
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
    
    /*  block : variables inside live only inside the block  */
    case NODE_BLOCK:{
        int save = sym_top; /* remember how many variables we had */
        AstNode *current = node->data.block.first;
        while (current != NULL){
            /* only the last statement gets is_last = true */
            if(current->next == NULL && is_last){
                code(current, true);
            }
            else{
                code(current, false);
            }
            current = current->next;
        }
        sym_top = save; /* forget the variables of this block */
        break;
    }

    /* function call */
    case NODE_CALL:{
        FuncSig *sig = sig_find(node->data.call.name);
        AstNode *pt = node->data.call.first_arg;
        int arg_count = 0;

        /* put the arguments on the stack one by one and convert them */
        while(pt != NULL){
            code(pt, false);
            if(sig != NULL && arg_count < sig->n){
                convert(pt->data_type, sig->params[arg_count]);
            }
            pt = pt->next;
            arg_count += 1;
        }
        /* new frame for the called function; we take the arguments from
           the stack (the last one is on top, so we go backwards) */
        printf("CREATEFRAME\n");
        for(int i = arg_count; i > 0; i--){
            printf("DEFVAR TF@$%i\n", i);
            printf("POPS TF@$%i\n", i);
        }
        printf("CALL %s\n", node->data.call.name);
        break;
    }
    
    /* literals (numbers, strings, nil, true/false) */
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
            /* space, special characters, # and \ must be written as \ddd */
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

    /* variable definition:  val/var name = value */
    case NODE_VAR_DEF:{
        AstNode *var = node->data.var_def.value;
        code(var, false);   /* calculate the value first */
        DataType t = node->data.var_def.declared_type;
        if(t != TYPE_UNKNOWN){
            convert(var->data_type, t); /* the type written by the user */
        }
        else{
            t = var->data_type; /* otherwise the type of the value */
        }
        int id = next_id++;
        sym_add(node->data.var_def.name, id, t);
        printf("POPS LF@$v%d\n", id);
        break;
    }
    
    /* expression used as a statement */
    case NODE_EXPR_STMT:
        code(node->data.expr_stmt.expr, false);
        if(keep_value && is_last){
            /* the value stays on the stack */
            convert(node->data.expr_stmt.expr->data_type, value_type);
        }
        else{
            printf("POPS GF@$x\n");
        }
        break;

    /* function definition */
    case NODE_FUNC_DEF:{
        return_type = node->data.func_def.return_type;

        /* the last statement of the function keeps its value
           when the function returns something other than Unit */
        keep_value = (return_type != TYPE_UNIT);
        value_type = return_type;
        sym_top = 0;
        next_id = 0;
        printf("LABEL %s\n", node->data.func_def.name);
        printf("PUSHFRAME\n");

        /* count the parameters */
        AstNode *func = node->data.func_def.first_param;
        int params = 0;

        while(func != NULL){
            params++;
            func = func->next;
        }
        /* write all DEFVARs (a DEFVAR inside a loop would fail) */
        int total = params + count_vars(node->data.func_def.body);
        for(int i = 0; i < total; i++){
            printf("DEFVAR LF@$v%d\n", i);
        }
        /* copy the parameters from LF@$1, LF@$2 ... into our variables */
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

        /* a Unit function returns nil */
        if(return_type == TYPE_UNIT){
            printf("PUSHS nil@nil\n");
        }
        printf("POPFRAME\n");
        printf("RETURN\n");
        break;
    }
    
    /* use of a variable */
    case NODE_IDENT:{
        Sym *s = sym_find(node->data.ident.name);
        printf("PUSHS LF@$v%d\n", s->id);
        break;
    }
    
    /* if / else */
    case NODE_IF:{
        int id = count;
        count = 1 + count;
        bool gives_value = (node->data_type != TYPE_UNIT && node->data.if_stmt.else_body != NULL);
        bool old_keep = keep_value; /* save the old settings */
        DataType old_type = value_type;
        if(gives_value == true){
            keep_value = true;  /* branches keep their last value */
            value_type = node->data_type;   /* and convert it to the type of the if */
        }

        code(node->data.if_stmt.condition, false);
        printf("PUSHS bool@true\n");
        printf("JUMPIFNEQS $else$%i\n", id);
        code(node->data.if_stmt.then_body, gives_value);
        printf("JUMP $end$%i\n", id);
        printf("LABEL $else$%i\n", id);
        code(node->data.if_stmt.else_body, gives_value);
        printf("LABEL $end$%i\n", id);

        /* put the old settings back */
        keep_value = old_keep;
        value_type = old_type;

        /* If this if is the last statement of a function (or of a
           bigger if), change its value to the type that is expected there. */
        if(gives_value && keep_value && is_last){
            convert(node->data_type, value_type);
        }
        break;
    }
    
    /* while loop */
    case NODE_WHILE:{
        int id = count;
        count = 1 + count;
        printf("LABEL $start$%i\n", id);
        code(node->data.while_stmt.condition, false);
        printf("PUSHS bool@true\n");
        printf("JUMPIFNEQS $end$%i\n", id); /* condition is false -> leave the loop */
        code(node->data.while_stmt.body, false);
        printf("JUMP $start$%i\n", id);
        printf("LABEL $end$%i\n", id);
        break;
    }

    /* for loop (CONTROL extension) */
    case NODE_FOR:{
        int id = count++;
        int var_id = next_id++; /* the loop variable */
        int end_id = next_id++; /* where the loop ends */
        int step_id = next_id++;    /* how much we add each time */

        /* calculate start, end and step once, before the loop */
        code(node->data.for_stmt.value_from, false);
        printf("POPS LF@$v%d\n", var_id);
        code(node->data.for_stmt.value_to, false);
        printf("POPS LF@$v%d\n", end_id);

        if(node->data.for_stmt.jump != NULL){
            code(node->data.for_stmt.jump, false);
            printf("POPS LF@$v%d\n", step_id);
        }
        else{
            printf("MOVE LF@$v%d int@1\n", step_id);    /* default step is 1 */
        }
        /* the step must not be 0 (otherwise exit with error 40) */
        printf("PUSHS LF@$v%d\n", step_id);
        printf("PUSHS int@0\n");
        printf("JUMPIFNEQS $%istep_ok\n", id);
        printf("EXIT int@40\n");
        
        printf("LABEL $%istep_ok\n", id);
        printf("LABEL $%ibool_start\n", id); /* the loop test starts here */
        printf("PUSHS LF@$v%d\n", step_id);
        printf("PUSHS int@0\n");
        printf("GTS\n");
        printf("PUSHS bool@true\n");
        printf("JUMPIFEQS $%ipositive\n", id);
        printf("JUMP $%inegative\n", id);

        /* positive step: stop when var > end (to) or var >= end (until) */
        printf("LABEL $%ipositive\n", id);
        if(node->data.for_stmt.until_to == false){
            printf("PUSHS LF@$v%d\n", var_id);
            printf("PUSHS LF@$v%d\n", end_id);
            printf("GTS\n");
            printf("PUSHS bool@true\n");
            printf("JUMPIFEQS $%ibool_end\n", id);
        }
        else{
            printf("PUSHS LF@$v%d\n", var_id);
            printf("PUSHS LF@$v%d\n", end_id);
            printf("LTS\n");
            printf("PUSHS bool@false\n");   /* not (var < end) -> stop */
            printf("JUMPIFEQS $%ibool_end\n", id);
        }
        printf("JUMP $%ibool_body\n", id);

        /* negative step: stop when var < end (to) or var <= end (until) */
        printf("LABEL $%inegative\n", id);
        if(node->data.for_stmt.until_to == false){
            printf("PUSHS LF@$v%d\n", var_id);
            printf("PUSHS LF@$v%d\n", end_id);
            printf("LTS\n");
            printf("PUSHS bool@true\n");
            printf("JUMPIFEQS $%ibool_end\n", id);
        }
        else{
            printf("PUSHS LF@$v%d\n", var_id);
            printf("PUSHS LF@$v%d\n", end_id);
            printf("GTS\n");
            printf("PUSHS bool@false\n");   /* not (var > end) -> stop */
            printf("JUMPIFEQS $%ibool_end\n", id);
        }
        /* the loop variable can be used in the guards and in the body */
        int top = sym_top;
        sym_add(node->data.for_stmt.var_name, var_id, TYPE_INT);

        printf("LABEL $%ibool_body\n", id);
        /* guards: if one is false, skip the body (but still do the step) */
        AstNode *guard = node->data.for_stmt.first_guard;
        while(guard != NULL)
        {
            code(guard, false);
            printf("PUSHS bool@false\n");
            printf("JUMPIFEQS $%ibool_next\n", id);
            guard = guard->next;
        }
        
        code(node->data.for_stmt.body, false);
        printf("LABEL $%ibool_next\n", id);
        printf("PUSHS LF@$v%d\n", var_id);
        printf("PUSHS LF@$v%d\n", step_id);
        printf("ADDS\n");
        printf("POPS LF@$v%d\n", var_id);
        printf("JUMP $%ibool_start\n", id);
        printf("LABEL $%ibool_end\n", id);
        sym_top = top;  /* the loop variable is not visible anymore */
        break;
    }

    /* whole program */
    case NODE_PROGRAM:{
        /* first remember the parameter types of all functions
           (we need them to convert the arguments in calls) */
        sig_count = 0;
        for(AstNode *f = node->data.program.first_func; f != NULL; f = f->next){
            FuncSig *s = &sigs[sig_count++];
            s->name = f->data.func_def.name;
            s->n = 0;
            for(AstNode *p = f->data.func_def.first_param; p != NULL; p = p->next){
                s->params[s->n++] = p->data.param.type;
            }
        }
        /* built-in function toInt(Double) */
        sigs[sig_count].name = "toInt";
        sigs[sig_count].params[0] = TYPE_DOUBLE;
        sigs[sig_count].n = 1;
        sig_count++;

        /* then generate every function */
        AstNode *prog = node->data.program.first_func;
        while (prog != NULL)
        {
            code(prog, false);
            prog = prog->next;
        }
        break;
    }
    
    /* return */
    case NODE_RETURN:
        if(node->data.return_stmt.value != NULL){
            code(node->data.return_stmt.value, false);
            if(return_type == TYPE_UNIT){
                /* Unit function: throw the value away and return nil */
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