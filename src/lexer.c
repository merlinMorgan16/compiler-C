#include "lexer.h"

#include <ctype.h>
#include <string.h>
#include <stdlib.h>

static FILE *src = NULL;
static int current_char = 0;
static int line_no = 1;

static void next_char(void) {
    current_char = fgetc(src);
    if (current_char == '\n') {
        line_no++;
    }
}

static void skip_whitespace_and_comments(void) {
    while (1) {
        while (current_char != EOF && isspace(current_char)) {
            next_char();
        }

        if (current_char == '/') {
            int c2 = fgetc(src); 

            if (c2 == '/') {
                while (current_char != EOF && current_char != '\n') {
                    next_char();
                }
                continue;
            } else {
                ungetc(c2, src);
            }
        }

        break;
    }
}


static void read_identifier_or_keyword(Token *tok) {
    int len = 0;
    char buf[64];

    while (current_char != EOF && (isalnum(current_char) || current_char == '_')) {
        if (len < (int)sizeof(buf) - 1) {
            buf[len++] = (char)current_char;
        }
        next_char();
    }
    buf[len] = '\0';

    tok->line = line_no;
    strncpy(tok->lexeme, buf, sizeof(tok->lexeme));
    tok->lexeme[sizeof(tok->lexeme) - 1] = '\0';

    if (strcmp(buf, "int") == 0) {
        tok->type = T_INT;
    } else if (strcmp(buf, "if") == 0) {
        tok->type = T_IF;
    } else if (strcmp(buf, "else") == 0) {
        tok->type = T_ELSE;
    }else {
        tok->type = T_IDENTIFIER;
    }
}

static void read_number(Token *tok) {
    int len = 0;
    char buf[64];

    while (current_char != EOF && isdigit(current_char)) {
        if (len < (int)sizeof(buf) - 1) {
            buf[len++] = (char)current_char;
        }
        next_char();
    }
    buf[len] = '\0';

    tok->line = line_no;
    tok->type = T_NUMBER;
    strncpy(tok->lexeme, buf, sizeof(tok->lexeme));
    tok->lexeme[sizeof(tok->lexeme) - 1] = '\0';
    tok->value = atoi(buf);
}

void lexer_init(FILE *source) {
    src = source;
    line_no = 1;
    current_char = 0;
    next_char();
}

Token lexer_next_token(void) {
    Token tok;
    tok.lexeme[0] = '\0';
    tok.value = 0;
    tok.type = T_EOF;
    tok.line = line_no;

    skip_whitespace_and_comments();

    tok.line = line_no;

    if (current_char == EOF) {
        tok.type = T_EOF;
        strcpy(tok.lexeme, "EOF");
        return tok;
    }

    if (isalpha(current_char) || current_char == '_') {
        read_identifier_or_keyword(&tok);
        return tok;
    }

    if (isdigit(current_char)) {
        read_number(&tok);
        return tok;
    }

    // multi-char operators first
    if (current_char == '+') {
        next_char();
        if (current_char == '+') {
            tok.type = T_PLUSPLUS;
            strcpy(tok.lexeme, "++");
            next_char();
            return tok;
        }
        tok.type = T_PLUS;
        strcpy(tok.lexeme, "+");
        return tok;
    }

    if (current_char == '-') {
        next_char();
        if (current_char == '-') {
            tok.type = T_MINUSMINUS;
            strcpy(tok.lexeme, "--");
            next_char();
            return tok;
        }
        tok.type = T_MINUS;
        strcpy(tok.lexeme, "-");
        return tok;
    }

    if (current_char == '<') {
        next_char();
        if (current_char == '=') {
            tok.type = T_LE;
            strcpy(tok.lexeme, "<=");
            next_char();
            return tok;
        }
        tok.type = T_LT;
        strcpy(tok.lexeme, "<");
        return tok;
    }

    if (current_char == '>') {
        next_char();
        if (current_char == '=') {
            tok.type = T_GE;
            strcpy(tok.lexeme, ">=");
            next_char();
            return tok;
        }
        tok.type = T_GT;
        strcpy(tok.lexeme, ">");
        return tok;
    }

    if (current_char == '=') {
        next_char();
        if (current_char == '=') {
            tok.type = T_EQ;
            strcpy(tok.lexeme, "==");
            next_char();
            return tok;
        }
        tok.type = T_ASSIGN;
        strcpy(tok.lexeme, "=");
        return tok;
    }

    if (current_char == '!') {
        next_char();
        if (current_char == '=') {
            tok.type = T_NE;
            strcpy(tok.lexeme, "!=");
            next_char();
            return tok;
        }
        tok.type = T_EOF;
        tok.lexeme[0] = '!';
        tok.lexeme[1] = '\0';
        return tok;
    }

    // single-char tokens
    switch (current_char) {
        case ';':
            tok.type = T_SEMI;
            strcpy(tok.lexeme, ";");
            next_char();
            break;
        case '(':
            tok.type = T_LPAREN;
            strcpy(tok.lexeme, "(");
            next_char();
            break;
        case ')':
            tok.type = T_RPAREN;
            strcpy(tok.lexeme, ")");
            next_char();
            break;
        case '{':
            tok.type = T_LBRACE;
            strcpy(tok.lexeme, "{");
            next_char();
            break;
        case '}':
            tok.type = T_RBRACE;
            strcpy(tok.lexeme, "}");
            next_char();
            break;
        case '*':
            tok.type = T_STAR;
            strcpy(tok.lexeme, "*");
            next_char();
            break;
        case '/':
            tok.type = T_SLASH;
            strcpy(tok.lexeme, "/");
            next_char();
            break;
        default:
            tok.type = T_EOF;
            tok.lexeme[0] = (char)current_char;
            tok.lexeme[1] = '\0';
            next_char();
            break;
    }

    return tok;
}
