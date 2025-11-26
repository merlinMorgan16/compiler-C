#include "generation.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

typedef struct Var {
    char name[64];
    struct Var *next;
} Var;

static Var *var_list = NULL;
static int next_label = 0;

static void add_var(const char *name) {
    for (Var *v = var_list; v; v = v->next) {
        if (strcmp(v->name, name) == 0) return;
    }
    Var *v = (Var *)malloc(sizeof(Var));
    if (!v) { perror("malloc"); exit(1); }
    strncpy(v->name, name, sizeof(v->name));
    v->name[sizeof(v->name) - 1] = '\0';
    v->next = var_list;
    var_list = v;
}

static void collect_expr(const Expr *expr) {
    if (!expr) return;
    switch (expr->kind) {
        case EXPR_INT:
            break;
        case EXPR_VAR:
            break;
        case EXPR_BINOP:
            collect_expr(expr->as.binop.left);
            collect_expr(expr->as.binop.right);
            break;
    }
}

static void collect_condition(const Condition *cond) {
    if (!cond) return;
    collect_expr(cond->left);
    collect_expr(cond->right);
}

static void collect_stmt(const Stmt *stmt) {
    if (!stmt) return;
    switch (stmt->kind) {
        case STMT_VAR_DECL:
            add_var(stmt->as.var_decl.name);
            collect_expr(stmt->as.var_decl.init);
            break;
        case STMT_ASSIGN:
            collect_expr(stmt->as.assign.expr);
            break;
        case STMT_IF: {
            collect_condition(stmt->as.if_stmt.cond);
            for (StmtList *p = stmt->as.if_stmt.then_branch; p; p = p->next) {
                collect_stmt(p->stmt);
            }
            for (StmtList *p = stmt->as.if_stmt.else_branch; p; p = p->next) {
                collect_stmt(p->stmt);
            }
            break;
        }
        case STMT_INC:
            add_var(stmt->as.inc_stmt.name);
            break;
        case STMT_DEC: 
            add_var(stmt->as.dec_stmt.name);
            break;
    }
}

static void collect_program(const Program *prog) {
    var_list = NULL;
    next_label = 0;
    for (StmtList *p = prog->body; p; p = p->next) {
        collect_stmt(p->stmt);
    }
}

static void gen_expr(const Expr *expr, FILE *out) {
    switch (expr->kind) {
        case EXPR_INT:
            fprintf(out, "MOV EAX, %d\n", expr->as.int_lit.value);
            break;
        case EXPR_VAR:
            fprintf(out, "MOV EAX, %s\n", expr->as.var.name);
            break;
        case EXPR_BINOP:
            gen_expr(expr->as.binop.left, out);
            fprintf(out, "PUSH EAX\n");
            gen_expr(expr->as.binop.right, out);
            fprintf(out, "MOV EBX, EAX\n");
            fprintf(out, "POP EAX\n");
            switch (expr->as.binop.op) {
                case BINOP_ADD:
                    fprintf(out, "ADD EAX, EBX\n");
                    break;
                case BINOP_SUB:
                    fprintf(out, "SUB EAX, EBX\n");
                    break;
                case BINOP_MUL:
                    fprintf(out, "IMUL EAX, EBX\n");
                    break;
                case BINOP_DIV:
                    fprintf(out, "MOV EDX, 0\n");
                    fprintf(out, "IDIV EBX\n");
                    break;
            }
            break;
    }
}

static void gen_condition(const Condition *cond, int false_label, FILE *out) {
    gen_expr(cond->left, out);
    fprintf(out, "PUSH EAX\n");
    gen_expr(cond->right, out);
    fprintf(out, "MOV EBX, EAX\n");
    fprintf(out, "POP EAX\n");
    fprintf(out, "CMP EAX, EBX\n");

    switch (cond->op) {
        case RELOP_LE:
            fprintf(out, "JG skip%d\n", false_label);
            break;
        case RELOP_LT:
            fprintf(out, "JGE skip%d\n", false_label);
            break;
        case RELOP_GE:
            fprintf(out, "JL skip%d\n", false_label);
            break;
        case RELOP_GT:
            fprintf(out, "JLE skip%d\n", false_label);
            break;
        case RELOP_EQ:
            fprintf(out, "JNE skip%d\n", false_label);
            break;
        case RELOP_NE:
            fprintf(out, "JE skip%d\n", false_label);
            break;
    }
}

static void gen_stmt(const Stmt *stmt, FILE *out) {
    switch (stmt->kind) {
        case STMT_VAR_DECL:
            gen_expr(stmt->as.var_decl.init, out);
            fprintf(out, "MOV %s, EAX\n", stmt->as.var_decl.name);
            break;
        case STMT_ASSIGN:
            gen_expr(stmt->as.assign.expr, out);
            fprintf(out, "MOV %s, EAX\n", stmt->as.assign.name);
            break;
        case STMT_IF: {
            int false_label = next_label++;
            int end_label   = next_label++;

            // Jump to false_label if condition is false
            gen_condition(stmt->as.if_stmt.cond, false_label, out);

            // THEN part
            for (StmtList *p = stmt->as.if_stmt.then_branch; p; p = p->next) {
                gen_stmt(p->stmt, out);
            }

            // After THEN, skip ELSE
            fprintf(out, "JMP skip%d\n", end_label);

            // FALSE label = start of ELSE
            fprintf(out, "skip%d:\n", false_label);
            for (StmtList *p = stmt->as.if_stmt.else_branch; p; p = p->next) {
                gen_stmt(p->stmt, out);
            }

            // END label
            fprintf(out, "skip%d:\n", end_label);
            break;
        }
        case STMT_INC:
            fprintf(out, "INC %s\n", stmt->as.inc_stmt.name);
            break;
        case STMT_DEC:
            fprintf(out, "DEC %s\n", stmt->as.dec_stmt.name);
            break;
    }
}

void generate_program(const Program *prog, FILE *out) {
    collect_program(prog);

    fprintf(out, ".386\n");
    fprintf(out, ".model flat, stdcall\n");
    fprintf(out, ".stack 4096\n");
    fprintf(out, "ExitProcess PROTO, dwExitCode:DWORD\n\n");

    fprintf(out, ".data\n");
    for (Var *v = var_list; v; v = v->next) {
        fprintf(out, "%s DWORD ?\n", v->name);
    }
    fprintf(out, "\n.code\n");
    fprintf(out, "main proc\n");

    for (StmtList *p = prog->body; p; p = p->next) {
        gen_stmt(p->stmt, out);
    }

    fprintf(out, "invoke ExitProcess, 0\n");
    fprintf(out, "main endp\n");
    fprintf(out, "END main\n");

    Var *v = var_list;
    while (v) {
        Var *next = v->next;
        free(v);
        v = next;
    }
    var_list = NULL;
}
