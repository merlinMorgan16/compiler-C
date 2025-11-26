#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include "lexer.h"

typedef enum {
    EXPR_INT,
    EXPR_VAR,
    EXPR_BINOP
} ExprKind;

typedef enum {
    BINOP_ADD,
    BINOP_SUB,
    BINOP_MUL,
    BINOP_DIV
} BinOpKind;

struct Expr;
typedef struct Expr Expr;

struct Expr {
    ExprKind kind;
    int line;
    union {
        struct { int value; } int_lit;
        struct { char name[64]; } var;
        struct {
            BinOpKind op;
            Expr *left;
            Expr *right;
        } binop;
    } as;
};

typedef enum {
    RELOP_LT,
    RELOP_LE,
    RELOP_GT,
    RELOP_GE,
    RELOP_EQ,
    RELOP_NE
} RelOp;

typedef struct Condition {
    RelOp op;
    Expr *left;
    Expr *right;
    int line;
} Condition;

typedef enum {
    STMT_VAR_DECL,  // int x = expr;
    STMT_ASSIGN,    // x = expr;
    STMT_IF,        // if (cond) { ... }
    STMT_INC,       // x++;
    STMT_DEC        // x--;
} StmtKind;

struct Stmt;
typedef struct Stmt Stmt;

typedef struct StmtList {
    Stmt *stmt;
    struct StmtList *next;
} StmtList;

struct Stmt {
    StmtKind kind;
    int line;
    union {
        struct {
            char name[64];
            Expr *init;
        } var_decl;
        struct {
            char name[64];
            Expr *expr;
        } assign;
        struct {
            Condition *cond;
            StmtList *then_branch;
            StmtList *else_branch;
        } if_stmt;
        struct {
            char name[64];
        } inc_stmt;
        struct {  
            char name[64];
        } dec_stmt;
    } as;
};

typedef struct Program {
    StmtList *body; // body of main()
} Program;

void parser_init(FILE *source);
Program *parser_parse_program(void);
void parser_free_program(Program *prog);
int parser_had_error(void);

#endif // PARSER_H
