#include "parser.h"
#include "lexer.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static Token current;
static int hadError = 0;

static void advance(void) {
    current = lexer_next_token();
}

static void error_at_current(const char *msg) {
    fprintf(stderr, "[line %d] Error: %s near '%s'\n", current.line, msg, current.lexeme);
    hadError = 1;
    exit(1); // stop on first error (simple)
}

static void consume(TokenType type, const char *msg) {
    if (current.type == type) {
        advance();
    } else {
        error_at_current(msg);
    }
}

static Expr *new_int_expr(int value, int line) {
    Expr *e = (Expr *)malloc(sizeof(Expr));
    if (!e) { perror("malloc"); exit(1); }
    e->kind = EXPR_INT;
    e->line = line;
    e->as.int_lit.value = value;
    return e;
}

static Expr *new_var_expr(const char *name, int line) {
    Expr *e = (Expr *)malloc(sizeof(Expr));
    if (!e) { perror("malloc"); exit(1); }
    e->kind = EXPR_VAR;
    e->line = line;
    strncpy(e->as.var.name, name, sizeof(e->as.var.name));
    e->as.var.name[sizeof(e->as.var.name) - 1] = '\0';
    return e;
}

static Expr *new_binop_expr(BinOpKind op, Expr *left, Expr *right, int line) {
    Expr *e = (Expr *)malloc(sizeof(Expr));
    if (!e) { perror("malloc"); exit(1); }
    e->kind = EXPR_BINOP;
    e->line = line;
    e->as.binop.op = op;
    e->as.binop.left = left;
    e->as.binop.right = right;
    return e;
}

static Condition *new_condition(RelOp op, Expr *left, Expr *right, int line) {
    Condition *c = (Condition *)malloc(sizeof(Condition));
    if (!c) { perror("malloc"); exit(1); }
    c->op = op;
    c->left = left;
    c->right = right;
    c->line = line;
    return c;
}

static Stmt *new_var_decl_stmt(const char *name, Expr *init, int line) {
    Stmt *s = (Stmt *)malloc(sizeof(Stmt));
    if (!s) { perror("malloc"); exit(1); }
    s->kind = STMT_VAR_DECL;
    s->line = line;
    strncpy(s->as.var_decl.name, name, sizeof(s->as.var_decl.name));
    s->as.var_decl.name[sizeof(s->as.var_decl.name) - 1] = '\0';
    s->as.var_decl.init = init;
    return s;
}

static Stmt *new_assign_stmt(const char *name, Expr *expr, int line) {
    Stmt *s = (Stmt *)malloc(sizeof(Stmt));
    if (!s) { perror("malloc"); exit(1); }
    s->kind = STMT_ASSIGN;
    s->line = line;
    strncpy(s->as.assign.name, name, sizeof(s->as.assign.name));
    s->as.assign.name[sizeof(s->as.assign.name) - 1] = '\0';
    s->as.assign.expr = expr;
    return s;
}

static Stmt *new_if_stmt(Condition *cond, StmtList *then_branch, StmtList *else_branch, int line) {
    Stmt *s = (Stmt *)malloc(sizeof(Stmt));
    if (!s) { perror("malloc"); exit(1); }
    s->kind = STMT_IF;
    s->line = line;
    s->as.if_stmt.cond = cond;
    s->as.if_stmt.then_branch = then_branch;
    s->as.if_stmt.else_branch = else_branch;
    return s;
}

static Stmt *new_inc_stmt(const char *name, int line) {
    Stmt *s = (Stmt *)malloc(sizeof(Stmt));
    if (!s) { perror("malloc"); exit(1); }
    s->kind = STMT_INC;
    s->line = line;
    strncpy(s->as.inc_stmt.name, name, sizeof(s->as.inc_stmt.name));
    s->as.inc_stmt.name[sizeof(s->as.inc_stmt.name) - 1] = '\0';
    return s;
}

static Stmt *new_dec_stmt(const char *name, int line) { 
    Stmt *s = (Stmt *)malloc(sizeof(Stmt));
    if (!s) { perror("malloc"); exit(1); }
    s->kind = STMT_DEC;
    s->line = line;
    strncpy(s->as.dec_stmt.name, name, sizeof(s->as.dec_stmt.name));
    s->as.dec_stmt.name[sizeof(s->as.dec_stmt.name) - 1] = '\0';
    return s;
}

static StmtList *append_stmt(StmtList *list, Stmt *stmt) {
    StmtList *node = (StmtList *)malloc(sizeof(StmtList));
    if (!node) { perror("malloc"); exit(1); }
    node->stmt = stmt;
    node->next = NULL;
    if (!list) return node;
    StmtList *p = list;
    while (p->next) p = p->next;
    p->next = node;
    return list;
}

// forward declarations
static Expr *parse_expr(void);
static Stmt *parse_stmt(void);
static StmtList *parse_stmt_list(void);
static Condition *parse_condition(void);

void parser_init(FILE *source) {
    lexer_init(source);
    advance();
}

Program *parser_parse_program(void) {
    // expect: int main() { stmt_list }
    if (current.type != T_INT) {
        error_at_current("Expected 'int' at start of program");
    }
    advance();

    if (current.type != T_IDENTIFIER || strcmp(current.lexeme, "main") != 0) {
        error_at_current("Expected 'main' after 'int'");
    }
    advance();

    consume(T_LPAREN, "Expected '(' after main");
    consume(T_RPAREN, "Expected ')' after main()");
    consume(T_LBRACE, "Expected '{' to start main body");

    StmtList *body = parse_stmt_list();

    consume(T_RBRACE, "Expected '}' at end of main body");
    if (current.type != T_EOF) {
        error_at_current("Expected end of file after main body");
    }

    Program *prog = (Program *)malloc(sizeof(Program));
    if (!prog) { perror("malloc"); exit(1); }
    prog->body = body;
    return prog;
}

static StmtList *parse_stmt_list(void) {
    StmtList *list = NULL;
    while (current.type != T_RBRACE && current.type != T_EOF) {
        Stmt *s = parse_stmt();
        list = append_stmt(list, s);
    }
    return list;
}

// stmt
//   -> int IDENT = expr ;
//   -> IDENT = expr ;
//   -> IDENT ++ ;
//   -> if ( condition ) { stmt_list }
static Stmt *parse_stmt(void) {
    if (current.type == T_INT) {
        // variable declaration
        int line = current.line;
        advance();
        if (current.type != T_IDENTIFIER) {
            error_at_current("Expected identifier after 'int'");
        }
        char name[64];
        strncpy(name, current.lexeme, sizeof(name));
        name[sizeof(name) - 1] = '\0';
        advance();
        consume(T_ASSIGN, "Expected '=' in variable declaration");
        Expr *init = parse_expr();
        consume(T_SEMI, "Expected ';' after variable declaration");
        return new_var_decl_stmt(name, init, line);
    }

    if (current.type == T_IF) {
        int line = current.line;
        advance();
        consume(T_LPAREN, "Expected '(' after 'if'");
        Condition *cond = parse_condition();
        consume(T_RPAREN, "Expected ')' after if condition");
        consume(T_LBRACE, "Expected '{' to start if body");
        StmtList *then_body = parse_stmt_list();
        consume(T_RBRACE, "Expected '}' to end if body");
        StmtList *else_body = NULL;
        if (current.type == T_ELSE) {
            advance();
            consume(T_LBRACE, "Expected '{' to start else body");
            else_body = parse_stmt_list();
            consume(T_RBRACE, "Expected '}' to end else body");
        }

        return new_if_stmt(cond, then_body, else_body, line);
    }

    if (current.type == T_IDENTIFIER) {
        char name[64];
        int line = current.line;
        strncpy(name, current.lexeme, sizeof(name));
        name[sizeof(name) - 1] = '\0';
        advance();

        if (current.type == T_ASSIGN) {
            advance();
            Expr *expr = parse_expr();
            consume(T_SEMI, "Expected ';' after assignment");
            return new_assign_stmt(name, expr, line);
        }

        if (current.type == T_PLUSPLUS) {
            advance();
            consume(T_SEMI, "Expected ';' after '++'");
            return new_inc_stmt(name, line);
        }

        if (current.type == T_MINUSMINUS) { 
            advance();
            consume(T_SEMI, "Expected ';' after '--'");
            return new_dec_stmt(name, line);
        }

        error_at_current("Expected '=' or '++' or '--' after identifier");
    }

    error_at_current("Expected statement");
    return NULL;
}

// condition -> expr relop expr
static Condition *parse_condition(void) {
    Expr *left = parse_expr();
    RelOp op;
    switch (current.type) {
        case T_LT: op = RELOP_LT; break;
        case T_LE: op = RELOP_LE; break;
        case T_GT: op = RELOP_GT; break;
        case T_GE: op = RELOP_GE; break;
        case T_EQ: op = RELOP_EQ; break;
        case T_NE: op = RELOP_NE; break;
        default:
            error_at_current("Expected relational operator in condition");
    }
    int line = current.line;
    advance();
    Expr *right = parse_expr();
    return new_condition(op, left, right, line);
}

// expression grammar
// expr -> term (('+' | '-') term)*
// term -> factor (('*' | '/') factor)*
// factor -> NUMBER | IDENT | '(' expr ')'

static Expr *parse_term(void);
static Expr *parse_factor(void);

static Expr *parse_expr(void) {
    Expr *left = parse_term();
    while (current.type == T_PLUS || current.type == T_MINUS) {
        TokenType opTok = current.type;
        int line = current.line;
        advance();
        Expr *right = parse_term();
        BinOpKind op = (opTok == T_PLUS) ? BINOP_ADD : BINOP_SUB;
        left = new_binop_expr(op, left, right, line);
    }
    return left;
}

static Expr *parse_term(void) {
    Expr *left = parse_factor();
    while (current.type == T_STAR || current.type == T_SLASH) {
        TokenType opTok = current.type;
        int line = current.line;
        advance();
        Expr *right = parse_factor();
        BinOpKind op = (opTok == T_STAR) ? BINOP_MUL : BINOP_DIV;
        left = new_binop_expr(op, left, right, line);
    }
    return left;
}

static Expr *parse_factor(void) {
    if (current.type == T_NUMBER) {
        int value = current.value;
        int line = current.line;
        advance();
        return new_int_expr(value, line);
    }
    if (current.type == T_IDENTIFIER) {
        char name[64];
        int line = current.line;
        strncpy(name, current.lexeme, sizeof(name));
        name[sizeof(name) - 1] = '\0';
        advance();
        return new_var_expr(name, line);
    }
    if (current.type == T_LPAREN) {
        advance();
        Expr *inner = parse_expr();
        consume(T_RPAREN, "Expected ')' after expression");
        return inner;
    }
    error_at_current("Expected expression");
    return NULL;
}

// ===== Freeing AST =====

static void free_expr(Expr *expr) {
    if (!expr) return;
    switch (expr->kind) {
        case EXPR_INT:
        case EXPR_VAR:
            break;
        case EXPR_BINOP:
            free_expr(expr->as.binop.left);
            free_expr(expr->as.binop.right);
            break;
    }
    free(expr);
}

static void free_condition(Condition *cond) {
    if (!cond) return;
    free_expr(cond->left);
    free_expr(cond->right);
    free(cond);
}

static void free_stmt(Stmt *stmt) {
    if (!stmt) return;
    switch (stmt->kind) {
        case STMT_VAR_DECL:
            free_expr(stmt->as.var_decl.init);
            break;
        case STMT_ASSIGN:
            free_expr(stmt->as.assign.expr);
            break;
        case STMT_IF: {
            free_condition(stmt->as.if_stmt.cond);
            StmtList *p = stmt->as.if_stmt.then_branch;
            while (p) {
                StmtList *next = p->next;
                free_stmt(p->stmt);
                free(p);
                p = next;
            }
            p = stmt->as.if_stmt.else_branch;          // <-- NEW
            while (p) {
                StmtList *next = p->next;
                free_stmt(p->stmt);
                free(p);
                p = next;
            }
            break;
        }
        case STMT_INC:
            break;
        case STMT_DEC:
            break;
    }
    free(stmt);
}

void parser_free_program(Program *prog) {
    if (!prog) return;
    StmtList *p = prog->body;
    while (p) {
        StmtList *next = p->next;
        free_stmt(p->stmt);
        free(p);
        p = next;
    }
    free(prog);
}

int parser_had_error(void) {
    return hadError;
}
