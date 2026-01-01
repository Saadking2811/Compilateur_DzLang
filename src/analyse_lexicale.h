#ifndef ANALYSE_LEXICALE_H
#define ANALYSE_LEXICALE_H

#include <stdio.h>
#include "symbolsTable.h"

extern FILE *yyin;
int yylex(void);

extern int yycolumn;

Symbol *dz_get_symbols(void);
void dz_print_symbols(FILE *out);

#endif
