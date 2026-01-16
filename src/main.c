/**
 * @file main.c
 * @brief Point d'entrée principal du compilateur DzLang
 * 
 * Ce fichier intègre l'analyseur lexical (Flex) et l'analyseur
 * syntaxique (Bison) pour former le compilateur complet.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbolsTable.h"
#include "quadruples.h"

/* Fonctions externes de Bison */
extern int yyparse(void);
extern FILE *yyin;
extern int yylineno;

/* Fonctions du parser */
extern void parser_init(void);
extern void parser_cleanup(void);
extern Symbol *parser_get_symbols(void);
extern QuadList *parser_get_quads(void);
extern int parser_get_errors(void);

/* Mode de sortie */
static int verbose_mode = 0;
static int show_symbols = 1;
static int show_quads = 1;

static void print_usage(const char *prog)
{
    fprintf(stderr, "Usage: %s [options] <fichier.dz>\n", prog);
    fprintf(stderr, "\nOptions:\n");
    fprintf(stderr, "  -v, --verbose    Mode verbeux\n");
    fprintf(stderr, "  -s, --no-symbols Ne pas afficher la table des symboles\n");
    fprintf(stderr, "  -q, --no-quads   Ne pas afficher les quadruplets\n");
    fprintf(stderr, "  -h, --help       Afficher cette aide\n");
    fprintf(stderr, "\nExemples:\n");
    fprintf(stderr, "  %s tests/test.dz\n", prog);
    fprintf(stderr, "  %s -v program.dz\n", prog);
}

int main(int argc, char **argv)
{
    const char *input_file = NULL;

    /* Traitement des arguments */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-v") == 0 || strcmp(argv[i], "--verbose") == 0) {
            verbose_mode = 1;
        } else if (strcmp(argv[i], "-s") == 0 || strcmp(argv[i], "--no-symbols") == 0) {
            show_symbols = 0;
        } else if (strcmp(argv[i], "-q") == 0 || strcmp(argv[i], "--no-quads") == 0) {
            show_quads = 0;
        } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            print_usage(argv[0]);
            return 0;
        } else if (argv[i][0] != '-') {
            input_file = argv[i];
        } else {
            fprintf(stderr, "Option inconnue: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    /* Fichier par défaut si non spécifié */
    if (!input_file) {
        input_file = "tests/test.dz";
    }

    /* Ouvrir le fichier source */
    FILE *f = fopen(input_file, "r");
    if (!f) {
        fprintf(stderr, "Erreur: Impossible d'ouvrir le fichier '%s'\n", input_file);
        return 1;
    }

    if (verbose_mode) {
        printf("╔══════════════════════════════════════════════════════════╗\n");
        printf("║           Compilateur DzLang - Version 1.0               ║\n");
        printf("╚══════════════════════════════════════════════════════════╝\n\n");
        printf("Compilation de: %s\n\n", input_file);
    }

    /* Initialiser le parser */
    parser_init();
    yyin = f;

    /* Lancer l'analyse */
    if (verbose_mode) {
        printf(">>> Analyse lexicale et syntaxique...\n");
    }

    int parse_result = yyparse();
    fclose(f);

    int semantic_errors = parser_get_errors();
    int total_errors = parse_result + semantic_errors;

    /* Afficher les résultats */
    if (total_errors > 0) {
        printf("\n");
        printf("══════════════════════════════════════════════════════════\n");
        printf("  COMPILATION ÉCHOUÉE: %d erreur(s) détectée(s)\n", total_errors);
        printf("══════════════════════════════════════════════════════════\n");
    } else {
        if (verbose_mode) {
            printf(">>> Analyse terminée avec succès!\n\n");
        }

        /* Afficher la table des symboles */
        if (show_symbols) {
            printf("\n═══════════════ TABLE DES SYMBOLES ═══════════════\n");
            display_symbols(parser_get_symbols(), stdout);
        }

        /* Afficher les quadruplets */
        if (show_quads) {
            quad_print_all(parser_get_quads(), stdout);
        }

        printf("\n══════════════════════════════════════════════════════════\n");
        printf("  COMPILATION RÉUSSIE\n");
        printf("══════════════════════════════════════════════════════════\n");
    }

    /* Nettoyage */
    parser_cleanup();

    return total_errors > 0 ? 1 : 0;
}
