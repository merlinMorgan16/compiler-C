# compiler-C
CMPE 152

gcc -Wall -Wextra -std=c11  src/main.c src/lexer.c src/parser.c src/generation.c src/printAST.c -o compiler

./compiler test/example0.c


gcc -Wall -Wextra -std=c11 src/token.c -o tokens

./tokens test/example0.c
