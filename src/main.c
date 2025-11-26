#include <stdio.h>
#include <stdlib.h>

#include "parser.h"
#include "generation.h"
#include "printAST.h"

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <source-file>\n", argv[0]);
        return 1;
    }

    remove("output.asm");

    const char *src_name = argv[1];
    FILE *src = fopen(src_name, "r");
    if (!src) {
        perror("Could not open source file");
        return 1;
    }

    parser_init(src);
    Program *prog = parser_parse_program();
    fclose(src);

    if (parser_had_error() || !prog) {
        fprintf(stderr, "Parsing failed.\n");
        return 1;
    }

    printf("=== AST ===\n");
    print_program(prog);

    FILE *out = fopen("output.asm", "w");
    if (!out) {
        perror("Could not open output.asm for writing");
        parser_free_program(prog);
        return 1;
    }

    generate_program(prog, out);
    fclose(out);

    parser_free_program(prog);

    fprintf(stderr, "Compilation successful. Assembly written to output.asm\n");
    return 0;
}
