#include "symbolsTable.h"
#include <stdlib.h>
#include <string.h>

static char *strdup_local(const char *s)
{
    if (!s)
        return NULL;
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d)
        memcpy(d, s, n);
    return d;
}

static void free_symbol_node(Symbol *s)
{
    if (!s)
        return;
    free(s->name);
    free(s->type);
    free(s->categorie);
    free(s->valeur);
    free(s);
}

Symbol *create_symbol(const char *name,
                      const char *type,
                      const char *categorie,
                      int taille,
                      const char *valeur,
                      int line,
                      int column)
{
    if (!name)
        return NULL;

    Symbol *s = malloc(sizeof(Symbol));
    if (!s)
        return NULL;

    s->name = strdup_local(name);
    s->type = strdup_local(type);
    s->categorie = strdup_local(categorie);
    s->taille = taille;
    s->valeur = strdup_local(valeur);
    s->line = line;
    s->column = column;
    s->next = NULL;

    if (!s->name)
    {
        free_symbol_node(s);
        return NULL;
    }
    return s;
}

Symbol *find_symbol(Symbol *head, const char *name)
{
    if (!head || !name)
        return NULL;
    for (Symbol *cur = head; cur; cur = cur->next)
    {
        if (cur->name && strcmp(cur->name, name) == 0)
            return cur;
    }
    return NULL;
}

int insert_symbol(Symbol **head,
                  const char *name,
                  const char *type,
                  const char *categorie,
                  int taille,
                  const char *valeur,
                  int line,
                  int column)
{
    if (!head || !name)
        return -1;

    if (find_symbol(*head, name))
        return 0;

    Symbol *s = create_symbol(name, type, categorie, taille, valeur, line, column);
    if (!s)
        return -1;

    if (!*head)
    {
        *head = s;
        return 1;
    }

    Symbol *cur = *head;
    while (cur->next)
        cur = cur->next;
    cur->next = s;
    return 1;
}

void display_symbols(Symbol *head, FILE *out)
{
    if (!out)
        out = stdout;
    fprintf(out, "Symbols:\n");
    fprintf(out, "%-20s %-12s %-12s %-7s %-12s %-6s %-6s\n",
            "name", "type", "categorie", "taille", "valeur", "line", "col");
    for (Symbol *cur = head; cur; cur = cur->next)
    {
        fprintf(out, "%-20s %-12s %-12s %-7d %-12s %-6d %-6d\n",
                cur->name ? cur->name : "-",
                cur->type ? cur->type : "-",
                cur->categorie ? cur->categorie : "-",
                cur->taille,
                cur->valeur ? cur->valeur : "-",
                cur->line,
                cur->column);
    }
}

void free_symbols(Symbol *head)
{
    Symbol *cur = head;
    while (cur)
    {
        Symbol *next = cur->next;
        free_symbol_node(cur);
        cur = next;
    }
}
