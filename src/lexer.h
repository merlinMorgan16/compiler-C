#ifndef LEXER_H
#define LEXER_H

#include <stdio.h>

typedef enum {
    T_EOF = 0,
    T_INT,
    T_IF,
    T_ELSE,
    T_IDENTIFIER,
    T_NUMBER,

    T_LPAREN,   // (
    T_RPAREN,   // )
    T_LBRACE,   // {
    T_RBRACE,   // }
    T_SEMI,     // ;
    T_ASSIGN,   // =

    T_PLUS,     // +
    T_MINUS,    // -
    T_STAR,     // *
    T_SLASH,    // /
    T_PLUSPLUS, // ++
    T_MINUSMINUS, // --

    T_LT,       // <
    T_LE,       // <=
    T_GT,       // >
    T_GE,       // >=
    T_EQ,       // ==
    T_NE        // !=
} TokenType;

typedef struct {
    TokenType type;
    char lexeme[64];
    int line;
    int value; // for numbers
} Token;

void lexer_init(FILE *source);
Token lexer_next_token(void);

#endif // LEXER_H
