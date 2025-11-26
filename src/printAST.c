#include "printAST.h"

#include <stdio.h>

static void indent(int level) {
    for (int i = 0; i < level; i++) {
        printf("  ");
    }
}

static void print_expr(const Expr *expr, int level) {
    if (!expr) return;
    switch (expr->kind) {
        case EXPR_INT:
            indent(level);
            printf("NUMBER(%d)\n", expr->as.int_lit.value);
            break;
        case EXPR_VAR:
            indent(level);
            printf("IDENTIFIER(%s)\n", expr->as.var.name);
            break;
        case EXPR_BINOP:
            indent(level);
            printf("BINOP(");
            switch (expr->as.binop.op) {
                case BINOP_ADD: printf("+"); break;
                case BINOP_SUB: printf("-"); break;
                case BINOP_MUL: printf("*"); break;
                case BINOP_DIV: printf("/"); break;
            }
            printf(")\n");
            print_expr(expr->as.binop.left, level + 1);
            print_expr(expr->as.binop.right, level + 1);
            break;
    }
}

static void print_condition(const Condition *cond, int level) {
    if (!cond) return;
    indent(level);
    printf("COND(");
    switch (cond->op) {
        case RELOP_LT: printf("<"); break;
        case RELOP_LE: printf("<="); break;
        case RELOP_GT: printf(">"); break;
        case RELOP_GE: printf(">="); break;
        case RELOP_EQ: printf("=="); break;
        case RELOP_NE: printf("!="); break;
    }
    printf(")\n");
    print_expr(cond->left, level + 1);
    print_expr(cond->right, level + 1);
}

static void print_stmt(const Stmt *stmt, int level) {
    if (!stmt) return;
    switch (stmt->kind) {
        case STMT_VAR_DECL:
            indent(level);
            printf("VAR_DECL %s\n", stmt->as.var_decl.name);
            print_expr(stmt->as.var_decl.init, level + 1);
            break;
        case STMT_ASSIGN:
            indent(level);
            printf("ASSIGN %s\n", stmt->as.assign.name);
            print_expr(stmt->as.assign.expr, level + 1);
            break;
        case STMT_IF:
            indent(level);
            printf("IF\n");
            print_condition(stmt->as.if_stmt.cond, level + 1);

            indent(level);
            printf("THEN\n");
            for (StmtList *p = stmt->as.if_stmt.then_branch; p; p = p->next) {
                print_stmt(p->stmt, level + 1);
            }

            if (stmt->as.if_stmt.else_branch) {
                indent(level);
                printf("ELSE\n");
                for (StmtList *p = stmt->as.if_stmt.else_branch; p; p = p->next) {
                    print_stmt(p->stmt, level + 1);
                }
            }
            break;
        case STMT_INC:
            indent(level);
            printf("INC %s\n", stmt->as.inc_stmt.name);
            break;
        case STMT_DEC: 
            indent(level);
            printf("DEC %s\n", stmt->as.dec_stmt.name);
            break;
    }
}

void print_program(const Program *prog) {
    printf("MAIN\n");
    for (StmtList *p = prog->body; p; p = p->next) {
        print_stmt(p->stmt, 1);
    }
}
