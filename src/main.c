#include <stdio.h>
#include <stdlib.h>

#include "parser.h"

extern FILE *yyin;
int yylex_destroy(void);

int main(int argc, char *argv[])
{
    if (argc > 2) {
        fprintf(stderr, "Uso: %s [arquivo]\n", argv[0]);
        return EXIT_FAILURE;
    }

    FILE *input = stdin;
    if (argc == 2) {
        input = fopen(argv[1], "r");
        if (!input) {
            perror(argv[1]);
            return EXIT_FAILURE;
        }
    }

    yyin = input;
    Runtime runtime = {0};
    int result = yyparse(&runtime);
    yylex_destroy();
    runtime_destroy(&runtime);

    if (input != stdin) {
        fclose(input);
    }

    if (fflush(stdout) == EOF || ferror(stdout)) {
        fputs("Erro: falha ao gravar a saída.\n", stderr);
        return EXIT_FAILURE;
    }

    return result == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
