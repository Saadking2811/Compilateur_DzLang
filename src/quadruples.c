/**
 * @file quadruples.c
 * @brief Implémentation de la génération de code intermédiaire (Quadruplets)
 */

#include "quadruples.h"
#include <stdlib.h>
#include <string.h>

/* ========== Fonctions utilitaires ========== */

static char *strdup_safe(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

static void free_quad(Quadruple *q)
{
    if (!q) return;
    free(q->arg1);
    free(q->arg2);
    free(q->result);
    free(q);
}

/* ========== Fonctions de gestion ========== */

QuadList *quad_init(void)
{
    QuadList *list = malloc(sizeof(QuadList));
    if (!list) return NULL;
    
    list->head = NULL;
    list->tail = NULL;
    list->count = 0;
    list->temp_count = 0;
    list->label_count = 0;
    
    return list;
}

void quad_free(QuadList *list)
{
    if (!list) return;
    
    Quadruple *cur = list->head;
    while (cur) {
        Quadruple *next = cur->next;
        free_quad(cur);
        cur = next;
    }
    
    free(list);
}

char *quad_new_temp(QuadList *list)
{
    if (!list) return NULL;
    
    char buf[32];
    snprintf(buf, sizeof(buf), "t%d", list->temp_count++);
    return strdup_safe(buf);
}

char *quad_new_label(QuadList *list)
{
    if (!list) return NULL;
    
    char buf[32];
    snprintf(buf, sizeof(buf), "L%d", list->label_count++);
    return strdup_safe(buf);
}

int quad_gen(QuadList *list, QuadOp op, const char *arg1, const char *arg2, const char *result)
{
    if (!list) return -1;
    
    Quadruple *q = malloc(sizeof(Quadruple));
    if (!q) return -1;
    
    q->index = list->count;
    q->op = op;
    q->arg1 = strdup_safe(arg1);
    q->arg2 = strdup_safe(arg2);
    q->result = strdup_safe(result);
    q->next = NULL;
    
    if (!list->head) {
        list->head = q;
        list->tail = q;
    } else {
        list->tail->next = q;
        list->tail = q;
    }
    
    list->count++;
    return q->index;
}

int quad_next_index(QuadList *list)
{
    return list ? list->count : 0;
}

void quad_patch(QuadList *list, int index, const char *result)
{
    if (!list || index < 0) return;
    
    Quadruple *cur = list->head;
    while (cur) {
        if (cur->index == index) {
            free(cur->result);
            cur->result = strdup_safe(result);
            return;
        }
        cur = cur->next;
    }
}

/* ========== Fonctions d'affichage ========== */

const char *quad_op_name(QuadOp op)
{
    switch (op) {
        /* Arithmétique */
        case Q_ADD:         return "ADD";
        case Q_SUB:         return "SUB";
        case Q_MUL:         return "MUL";
        case Q_DIV:         return "DIV";
        case Q_MOD:         return "MOD";
        case Q_UMINUS:      return "UMINUS";
        
        /* Comparaison */
        case Q_EQ:          return "EQ";
        case Q_NE:          return "NE";
        case Q_LT:          return "LT";
        case Q_LE:          return "LE";
        case Q_GT:          return "GT";
        case Q_GE:          return "GE";
        
        /* Logique */
        case Q_AND:         return "AND";
        case Q_OR:          return "OR";
        case Q_NOT:         return "NOT";
        
        /* Affectation */
        case Q_ASSIGN:      return "ASSIGN";
        case Q_ASSIGN_IDX:  return "ASSIGN_IDX";
        case Q_LOAD_IDX:    return "LOAD_IDX";
        
        /* Contrôle */
        case Q_JUMP:        return "JUMP";
        case Q_JUMP_FALSE:  return "JMP_FALSE";
        case Q_JUMP_TRUE:   return "JMP_TRUE";
        case Q_LABEL:       return "LABEL";
        
        /* E/S */
        case Q_READ:        return "READ";
        case Q_WRITE:       return "WRITE";
        
        /* Fonctions */
        case Q_PARAM:       return "PARAM";
        case Q_CALL:        return "CALL";
        case Q_RETURN:      return "RETURN";
        
        /* Programme */
        case Q_BEGIN_PROG:  return "BEGIN";
        case Q_END_PROG:    return "END";
        
        default:            return "???";
    }
}

void quad_print(Quadruple *q, FILE *out)
{
    if (!q || !out) return;
    
    fprintf(out, "%4d: (%-10s, %-10s, %-10s, %-10s)\n",
            q->index,
            quad_op_name(q->op),
            q->arg1 ? q->arg1 : "-",
            q->arg2 ? q->arg2 : "-",
            q->result ? q->result : "-");
}

void quad_print_all(QuadList *list, FILE *out)
{
    if (!list) return;
    if (!out) out = stdout;
    
    fprintf(out, "\n========== Code Intermédiaire (Quadruplets) ==========\n");
    fprintf(out, "%-6s %-12s %-12s %-12s %-12s\n", 
            "Index", "Opérateur", "Arg1", "Arg2", "Résultat");
    fprintf(out, "------------------------------------------------------\n");
    
    Quadruple *cur = list->head;
    while (cur) {
        quad_print(cur, out);
        cur = cur->next;
    }
    
    fprintf(out, "======================================================\n");
    fprintf(out, "Total: %d quadruplets, %d temporaires, %d étiquettes\n\n",
            list->count, list->temp_count, list->label_count);
}

/* ========== Génération de code simplifiée ========== */

int quad_assign(QuadList *list, const char *result, const char *arg1)
{
    return quad_gen(list, Q_ASSIGN, arg1, NULL, result);
}

char *quad_arith(QuadList *list, QuadOp op, const char *arg1, const char *arg2)
{
    char *temp = quad_new_temp(list);
    quad_gen(list, op, arg1, arg2, temp);
    return temp;
}

char *quad_compare(QuadList *list, QuadOp op, const char *arg1, const char *arg2)
{
    char *temp = quad_new_temp(list);
    quad_gen(list, op, arg1, arg2, temp);
    return temp;
}

char *quad_logic(QuadList *list, QuadOp op, const char *arg1, const char *arg2)
{
    char *temp = quad_new_temp(list);
    quad_gen(list, op, arg1, arg2, temp);
    return temp;
}

int quad_jump(QuadList *list)
{
    return quad_gen(list, Q_JUMP, NULL, NULL, NULL);
}

int quad_jump_false(QuadList *list, const char *cond)
{
    return quad_gen(list, Q_JUMP_FALSE, cond, NULL, NULL);
}

int quad_jump_true(QuadList *list, const char *cond)
{
    return quad_gen(list, Q_JUMP_TRUE, cond, NULL, NULL);
}

int quad_label(QuadList *list, const char *label)
{
    return quad_gen(list, Q_LABEL, label, NULL, NULL);
}

int quad_read(QuadList *list, const char *var)
{
    return quad_gen(list, Q_READ, NULL, NULL, var);
}

int quad_write(QuadList *list, const char *expr)
{
    return quad_gen(list, Q_WRITE, expr, NULL, NULL);
}
