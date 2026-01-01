#ifndef SYMBOLS_TABLE_H
#define SYMBOLS_TABLE_H

#include <stdio.h>

/*
    Symbol structure representing an entry in the symbols table.
 */
typedef struct Symbol
{
    char *name;
    char *type;
    char *categorie;
    int taille;
    char *valeur;
    int line;
    int column;
    struct Symbol *next;
} Symbol;

Symbol *create_symbol(const char *name,
                      const char *type,
                      const char *categorie,
                      int taille,
                      const char *valeur,
                      int line,
                      int column);

/* Insert only if the symbol name does not exist yet.
 Returns: 1 inserted, 0 already exists, -1 allocation failure.
    */
int insert_symbol(Symbol **head,
                  const char *name,
                  const char *type,
                  const char *categorie,
                  int taille,
                  const char *valeur,
                  int line,
                  int column);

/*
    Returns pointer to the symbol if found, NULL otherwise.
*/
Symbol *find_symbol(Symbol *head, const char *name);

/*
    Display the symbols in the given output stream. If out is NULL, uses stdout.
*/
void display_symbols(Symbol *head, FILE *out);

/*
    Free the entire symbols list.
*/
void free_symbols(Symbol *head);

#endif
