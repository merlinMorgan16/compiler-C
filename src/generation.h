#ifndef GENERATION_H
#define GENERATION_H

#include <stdio.h>
#include "parser.h"

void generate_program(const Program *prog, FILE *out);

#endif // GENERATION_H
