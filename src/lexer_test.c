#include <stdio.h>
#include <stdlib.h>

#include "analyse_lexicale.h"

int main(int argc, char **argv)
{
    const char *path = (argc >= 2) ? argv[1] : "tests/test.dz";

    FILE *f = fopen(path, "rb");
    if (!f)
    {
        fprintf(stderr, "Cannot open input file: %s\n", path);
        return 1;
    }

    yyin = f;

    int tok;
    long token_count = 0;
    while ((tok = yylex()) != 0)
    {
        (void)tok;
        token_count++;
    }

    fclose(f);

    printf("Scanned %ld tokens from %s\n\n", token_count, path);
    dz_print_symbols(stdout);

    free_symbols(dz_get_symbols());

    return 0;
}
