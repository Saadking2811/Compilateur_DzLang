/**
 * @file quadruples.h
 * @brief Génération de code intermédiaire (Quadruplets) pour DzLang
 * 
 * Format d'un quadruplet: (opérateur, opérande1, opérande2, résultat)
 * Exemple: (ADD, a, b, t1) représente t1 = a + b
 */

#ifndef QUADRUPLES_H
#define QUADRUPLES_H

#include <stdio.h>

/* Types d'opérateurs pour les quadruplets */
typedef enum {
    /* Opérations arithmétiques */
    Q_ADD,          /* Addition: t = a + b */
    Q_SUB,          /* Soustraction: t = a - b */
    Q_MUL,          /* Multiplication: t = a * b */
    Q_DIV,          /* Division: t = a / b */
    Q_MOD,          /* Modulo: t = a % b */
    Q_UMINUS,       /* Négation unaire: t = -a */

    /* Opérations de comparaison */
    Q_EQ,           /* Égalité: t = (a == b) */
    Q_NE,           /* Différent: t = (a != b) */
    Q_LT,           /* Inférieur: t = (a < b) */
    Q_LE,           /* Inférieur ou égal: t = (a <= b) */
    Q_GT,           /* Supérieur: t = (a > b) */
    Q_GE,           /* Supérieur ou égal: t = (a >= b) */

    /* Opérations logiques */
    Q_AND,          /* ET logique: t = a w b */
    Q_OR,           /* OU logique: t = a wala b */
    Q_NOT,          /* NON logique: t = machi a */

    /* Affectation */
    Q_ASSIGN,       /* Affectation: a = b */
    Q_ASSIGN_IDX,   /* Affectation tableau: a[i] = b */
    Q_LOAD_IDX,     /* Chargement tableau: t = a[i] */

    /* Contrôle de flux */
    Q_JUMP,         /* Saut inconditionnel: goto label */
    Q_JUMP_FALSE,   /* Saut si faux: if !a goto label */
    Q_JUMP_TRUE,    /* Saut si vrai: if a goto label */
    Q_LABEL,        /* Étiquette: label: */

    /* Entrée/Sortie */
    Q_READ,         /* Lecture: aqra(a) */
    Q_WRITE,        /* Écriture: kteb(a) */

    /* Appels de fonction/procédure */
    Q_PARAM,        /* Paramètre: param a */
    Q_CALL,         /* Appel: call f, n (n = nombre de params) */
    Q_RETURN,       /* Retour: return a */

    /* Programme */
    Q_BEGIN_PROG,   /* Début programme: barnamej */
    Q_END_PROG      /* Fin programme */
} QuadOp;

/* Structure d'un quadruplet */
typedef struct Quadruple {
    int index;          /* Numéro du quadruplet */
    QuadOp op;          /* Opérateur */
    char *arg1;         /* Premier opérande */
    char *arg2;         /* Deuxième opérande */
    char *result;       /* Résultat */
    struct Quadruple *next;
} Quadruple;

/* Liste de quadruplets */
typedef struct {
    Quadruple *head;
    Quadruple *tail;
    int count;          /* Nombre total de quadruplets */
    int temp_count;     /* Compteur de variables temporaires */
    int label_count;    /* Compteur d'étiquettes */
} QuadList;

/* ========== Fonctions de gestion ========== */

/**
 * Initialise une nouvelle liste de quadruplets
 */
QuadList *quad_init(void);

/**
 * Libère la mémoire d'une liste de quadruplets
 */
void quad_free(QuadList *list);

/**
 * Génère un nouveau nom de variable temporaire (t0, t1, t2, ...)
 */
char *quad_new_temp(QuadList *list);

/**
 * Génère un nouveau nom d'étiquette (L0, L1, L2, ...)
 */
char *quad_new_label(QuadList *list);

/**
 * Génère un quadruplet et l'ajoute à la liste
 * Retourne l'index du quadruplet créé
 */
int quad_gen(QuadList *list, QuadOp op, const char *arg1, const char *arg2, const char *result);

/**
 * Obtient le prochain index de quadruplet (utile pour les backpatching)
 */
int quad_next_index(QuadList *list);

/**
 * Met à jour le résultat d'un quadruplet (backpatching)
 */
void quad_patch(QuadList *list, int index, const char *result);

/* ========== Fonctions d'affichage ========== */

/**
 * Retourne le nom de l'opérateur sous forme de chaîne
 */
const char *quad_op_name(QuadOp op);

/**
 * Affiche un quadruplet
 */
void quad_print(Quadruple *q, FILE *out);

/**
 * Affiche toute la liste des quadruplets
 */
void quad_print_all(QuadList *list, FILE *out);

/* ========== Génération de code simplifiée ========== */

/**
 * Génère un quadruplet d'affectation: result = arg1
 */
int quad_assign(QuadList *list, const char *result, const char *arg1);

/**
 * Génère un quadruplet arithmétique: result = arg1 op arg2
 */
char *quad_arith(QuadList *list, QuadOp op, const char *arg1, const char *arg2);

/**
 * Génère un quadruplet de comparaison: result = arg1 op arg2
 */
char *quad_compare(QuadList *list, QuadOp op, const char *arg1, const char *arg2);

/**
 * Génère un quadruplet logique
 */
char *quad_logic(QuadList *list, QuadOp op, const char *arg1, const char *arg2);

/**
 * Génère un saut inconditionnel
 */
int quad_jump(QuadList *list);

/**
 * Génère un saut conditionnel (si faux)
 */
int quad_jump_false(QuadList *list, const char *cond);

/**
 * Génère un saut conditionnel (si vrai)
 */
int quad_jump_true(QuadList *list, const char *cond);

/**
 * Génère une étiquette
 */
int quad_label(QuadList *list, const char *label);

/**
 * Génère une instruction de lecture
 */
int quad_read(QuadList *list, const char *var);

/**
 * Génère une instruction d'écriture
 */
int quad_write(QuadList *list, const char *expr);

#endif /* QUADRUPLES_H */
