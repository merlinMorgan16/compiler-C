#include <stdio.h>
#include <stdlib.h>
#include "lexer.h"

// High-level category for each token
static const char *token_category(TokenType t) {
    switch (t) {
        // Keywords
        case T_INT:
        case T_IF:
        case T_ELSE:
            return "KEYWORD";

        // Identifiers
        case T_IDENTIFIER:
            return "IDENTIFIER";

        // Literals
        case T_NUMBER:
            return "LITERAL";

        // Operators
        case T_PLUS:
        case T_MINUS:
        case T_STAR:
        case T_SLASH:
        case T_PLUSPLUS:
        case T_MINUSMINUS:
        case T_LT:
        case T_LE:
        case T_GT:
        case T_GE:
        case T_EQ:
        case T_NE:
            return "OPERATOR";

        // Separators / punctuation
        case T_LPAREN:
        case T_RPAREN:
        case T_LBRACE:
        case T_RBRACE:
        case T_SEMI:
        case T_ASSIGN:
            return "SEPARATOR";

        // End of file
        case T_EOF:
            return "EOF";

        default:
            return "UNKNOWN";
    }
}

// Exact token type name
static const char *token_type_name(TokenType t) {
    switch (t) {
        case T_EOF:         return "T_EOF";

        case T_INT:         return "T_INT";
        case T_IF:          return "T_IF";
        case T_ELSE:        return "T_ELSE";

        case T_IDENTIFIER:  return "T_IDENTIFIER";
        case T_NUMBER:      return "T_NUMBER";

        case T_LPAREN:      return "T_LPAREN";
        case T_RPAREN:      return "T_RPAREN";
        case T_LBRACE:      return "T_LBRACE";
        case T_RBRACE:      return "T_RBRACE";
        case T_SEMI:        return "T_SEMI";
        case T_ASSIGN:      return "T_ASSIGN";

        case T_PLUS:        return "T_PLUS";
        case T_MINUS:       return "T_MINUS";
        case T_STAR:        return "T_STAR";
        case T_SLASH:       return "T_SLASH";
        case T_PLUSPLUS:    return "T_PLUSPLUS";
        case T_MINUSMINUS:  return "T_MINUSMINUS";

        case T_LT:          return "T_LT";
        case T_LE:          return "T_LE";
        case T_GT:          return "T_GT";
        case T_GE:          return "T_GE";
        case T_EQ:          return "T_EQ";
        case T_NE:          return "T_NE";

        default:            return "T_UNKNOWN";
    }
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <source-file>\n", argv[0]);
        return 1;
    }

    const char *filename = argv[1];
    FILE *f = fopen(filename, "r");
    if (!f) {
        perror("Could not open source file");
        return 1;
    }

    lexer_init(f);

    //printf("Token dump for %s:\n\n", filename);
    // printf("%-11s %-14s %-12s %-6s %s\n",
    //        "CATEGORY", "TYPE", "LEXEME", "LINE", "EXTRA");
    // printf("---------------------------------------------------------------\n");

    printf("Token dump for %s:\n\n", filename);
    printf("%-11s %-16s %-6s\n", "CATEGORY", "LEXEME", "LINE");
    printf("----------------------------------------\n");

    while (1) {
        Token tok = lexer_next_token();

        // printf("%-11s %-14s %-12s %-6d",
        //        token_category(tok.type),
        //        token_type_name(tok.type),
        //        tok.lexeme,
        //        tok.line);

        printf("%-11s %-16s %-6d\n",
               token_category(tok.type),
               tok.lexeme,
               tok.line);

        // if (tok.type == T_NUMBER) {
        //     printf(" value=%d", tok.value);
        // }

        printf("\n");

        if (tok.type == T_EOF) {
            break;
        }
    }

    fclose(f);
    return 0;
}
