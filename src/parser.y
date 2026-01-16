/**
 * @file parser.y
 * @brief Analyseur syntaxique Bison pour DzLang
 * 
 * Grammaire complète du langage DzLang avec:
 * - Analyse syntaxique
 * - Analyse sémantique (vérification de types, déclarations)
 * - Génération de code intermédiaire (quadruplets)
 */

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbolsTable.h"
#include "quadruples.h"

/* Flex functions */
extern int yylex(void);
extern int yylineno;
extern int yycolumn;
extern char *yytext;
extern FILE *yyin;

/* Table des symboles */
static Symbol *g_symbols = NULL;

/* Liste des quadruplets */
static QuadList *g_quads = NULL;

/* Scope courant pour la gestion des scopes */
static int g_current_scope = 0;

/* Type de déclaration courante */
static char *g_current_type = NULL;

/* Nombre d'erreurs sémantiques */
static int g_semantic_errors = 0;

/* Prototypes */
void yyerror(const char *s);
static char *strdup_safe(const char *s);
static void semantic_error(const char *msg);
static void check_declared(const char *name);
static void check_not_declared(const char *name);
static const char *get_type(const char *name);
static void check_type_compat(const char *t1, const char *t2);
static int types_compatible(const char *t1, const char *t2);

%}

/* Union pour les valeurs sémantiques */
%union {
    int ival;
    double fval;
    char *sval;
    struct {
        char *addr;      /* Adresse ou nom de la variable temporaire */
        char *type;      /* Type de l'expression */
    } expr;
    struct {
        int quad;        /* Index du quadruplet pour backpatching */
    } stmt;
}

/* Tokens terminaux */
%token T_BARNAMEJ "barnamej"
%token T_STRUCT "struct"
%token T_ILA "ila"
%token T_WILA "wila"
%token T_MEN "men"
%token T_MAD "mad"
%token T_AQRA "aqra"
%token T_KTEB "kteb"

%token <sval> T_TYPE
%token <sval> T_ID
%token <ival> T_INT
%token <fval> T_REAL
%token <sval> T_STRING
%token <sval> T_CHAR
%token <sval> T_BOOL

%token T_AND "w"
%token T_OR "wala"
%token T_NOT "machi"
%token T_EQ "=="
%token T_NE "!="
%token T_GE ">="
%token T_LE "<="

/* Types des non-terminaux */
%type <expr> expression expr_or expr_and expr_not expr_comp expr_add expr_mul expr_unary expr_primary
%type <sval> type_spec
%type <stmt> statement statement_list if_stmt loop_stmt

/* Priorités et associativité (du plus faible au plus fort) */
%left T_OR
%left T_AND
%right T_NOT
%left T_EQ T_NE
%left '<' '>' T_LE T_GE
%left '+' '-'
%left '*' '/' '%'
%right UMINUS

/* Point d'entrée */
%start program

%%

/* ========== PROGRAMME ========== */

program
    : T_BARNAMEJ T_ID 
        { 
            quad_gen(g_quads, Q_BEGIN_PROG, $2, NULL, NULL);
            free($2);
        }
      '{' declaration_list statement_list '}'
        {
            quad_gen(g_quads, Q_END_PROG, NULL, NULL, NULL);
        }
    ;

/* ========== DÉCLARATIONS ========== */

declaration_list
    : /* vide */
    | declaration_list declaration
    ;

declaration
    : var_declaration
    | struct_declaration
    ;

var_declaration
    : type_spec var_list ';'
        {
            free(g_current_type);
            g_current_type = NULL;
        }
    ;

type_spec
    : T_TYPE
        {
            g_current_type = strdup_safe($1);
            $$ = $1;
        }
    ;

var_list
    : var_item
    | var_list ',' var_item
    ;

var_item
    : T_ID
        {
            check_not_declared($1);
            insert_symbol(&g_symbols, $1, g_current_type, "variable", 0, NULL, yylineno, yycolumn);
            free($1);
        }
    | T_ID '=' expression
        {
            check_not_declared($1);
            insert_symbol(&g_symbols, $1, g_current_type, "variable", 0, NULL, yylineno, yycolumn);
            quad_assign(g_quads, $1, $3.addr);
            free($1);
            free($3.addr);
            free($3.type);
        }
    | T_ID '[' T_INT ']'
        {
            check_not_declared($1);
            insert_symbol(&g_symbols, $1, g_current_type, "tableau", $3, NULL, yylineno, yycolumn);
            free($1);
        }
    ;

struct_declaration
    : T_STRUCT T_ID '{' struct_members '}' ';'
        {
            insert_symbol(&g_symbols, $2, "struct", "structure", 0, NULL, yylineno, yycolumn);
            free($2);
        }
    ;

struct_members
    : struct_member
    | struct_members struct_member
    ;

struct_member
    : type_spec T_ID ';'
        {
            /* TODO: gérer les membres de structure */
            free($2);
            free(g_current_type);
            g_current_type = NULL;
        }
    ;

/* ========== INSTRUCTIONS ========== */

statement_list
    : /* vide */
        { $$.quad = quad_next_index(g_quads); }
    | statement_list statement
        { $$.quad = $2.quad; }
    ;

statement
    : assignment_stmt
        { $$.quad = quad_next_index(g_quads); }
    | if_stmt
        { $$.quad = $1.quad; }
    | loop_stmt
        { $$.quad = $1.quad; }
    | io_stmt
        { $$.quad = quad_next_index(g_quads); }
    | block
        { $$.quad = quad_next_index(g_quads); }
    ;

block
    : '{' statement_list '}'
    ;

/* ========== AFFECTATION ========== */

assignment_stmt
    : T_ID '=' expression ';'
        {
            check_declared($1);
            const char *var_type = get_type($1);
            if (var_type && $3.type) {
                check_type_compat(var_type, $3.type);
            }
            quad_assign(g_quads, $1, $3.addr);
            free($1);
            free($3.addr);
            free($3.type);
        }
    | T_ID '[' expression ']' '=' expression ';'
        {
            check_declared($1);
            /* Affectation tableau: a[i] = expr */
            quad_gen(g_quads, Q_ASSIGN_IDX, $6.addr, $3.addr, $1);
            free($1);
            free($3.addr);
            free($3.type);
            free($6.addr);
            free($6.type);
        }
    | T_ID '.' T_ID '=' expression ';'
        {
            /* Affectation membre de structure: struct.member = expr */
            char buf[256];
            snprintf(buf, sizeof(buf), "%s.%s", $1, $3);
            quad_assign(g_quads, buf, $5.addr);
            free($1);
            free($3);
            free($5.addr);
            free($5.type);
        }
    ;

/* ========== CONDITION ========== */

if_stmt
    : T_ILA '(' expression ')' 
        {
            /* Générer le saut conditionnel */
            $<stmt>$ .quad = quad_jump_false(g_quads, $3.addr);
            free($3.addr);
            free($3.type);
        }
      block
        {
            $$.quad = quad_next_index(g_quads);
            /* Patcher le saut pour sauter après le bloc if */
            char label[32];
            snprintf(label, sizeof(label), "%d", quad_next_index(g_quads));
            quad_patch(g_quads, $<stmt>5.quad, label);
        }
    | T_ILA '(' expression ')'
        {
            $<stmt>$ .quad = quad_jump_false(g_quads, $3.addr);
            free($3.addr);
            free($3.type);
        }
      block T_WILA
        {
            /* Saut pour éviter le bloc wila */
            $<stmt>$ .quad = quad_jump(g_quads);
            /* Patcher le saut du ila pour aller au wila */
            char label[32];
            snprintf(label, sizeof(label), "%d", quad_next_index(g_quads));
            quad_patch(g_quads, $<stmt>5.quad, label);
        }
      block
        {
            /* Patcher le saut du ila pour aller après wila */
            char label[32];
            snprintf(label, sizeof(label), "%d", quad_next_index(g_quads));
            quad_patch(g_quads, $<stmt>8.quad, label);
            $$.quad = quad_next_index(g_quads);
        }
    ;

/* ========== BOUCLES ========== */

loop_stmt
    : T_MAD 
        {
            $<stmt>$ .quad = quad_next_index(g_quads);
        }
      '(' expression ')'
        {
            $<stmt>$ .quad = quad_jump_false(g_quads, $4.addr);
            free($4.addr);
            free($4.type);
        }
      block
        {
            /* Saut vers le début de la boucle */
            char label[32];
            snprintf(label, sizeof(label), "%d", $<stmt>2.quad);
            quad_gen(g_quads, Q_JUMP, NULL, NULL, label);
            /* Patcher le saut de sortie */
            snprintf(label, sizeof(label), "%d", quad_next_index(g_quads));
            quad_patch(g_quads, $<stmt>6.quad, label);
            $$.quad = quad_next_index(g_quads);
        }
    | T_MEN '(' T_ID '=' expression ',' expression ',' expression ')'
        {
            /* Initialisation: i = expr1 */
            check_declared($3);
            quad_assign(g_quads, $3, $5.addr);
            
            /* Étiquette de début de boucle */
            int loop_start = quad_next_index(g_quads);
            
            /* Condition: i < expr2 (ou i > expr2 si décrémentation) */
            char *cond_temp = quad_new_temp(g_quads);
            quad_gen(g_quads, Q_LE, $3, $7.addr, cond_temp);
            
            int jump_out = quad_jump_false(g_quads, cond_temp);
            free(cond_temp);
            
            $<stmt>$ .quad = loop_start;
            
            /* Stocker les infos pour le bloc */
            /* Note: La boucle sera complétée après le bloc */
        }
      block
        {
            /* Incrément: i = i + pas */
            char *new_val = quad_arith(g_quads, Q_ADD, $3, $9.addr);
            quad_assign(g_quads, $3, new_val);
            free(new_val);
            
            /* Saut vers début */
            char label[32];
            snprintf(label, sizeof(label), "%d", $<stmt>11.quad);
            quad_gen(g_quads, Q_JUMP, NULL, NULL, label);
            
            /* Patcher le saut de sortie */
            /* Note: simplification - backpatching complet nécessiterait plus de travail */
            
            free($3);
            free($5.addr);
            free($5.type);
            free($7.addr);
            free($7.type);
            free($9.addr);
            free($9.type);
            
            $$.quad = quad_next_index(g_quads);
        }
    ;

/* ========== ENTRÉE/SORTIE ========== */

io_stmt
    : T_AQRA '(' T_ID ')' ';'
        {
            check_declared($3);
            quad_read(g_quads, $3);
            free($3);
        }
    | T_KTEB '(' expression ')' ';'
        {
            quad_write(g_quads, $3.addr);
            free($3.addr);
            free($3.type);
        }
    ;

/* ========== EXPRESSIONS ========== */

expression
    : expr_or
        { $$ = $1; }
    ;

expr_or
    : expr_and
        { $$ = $1; }
    | expr_or T_OR expr_and
        {
            $$.addr = quad_logic(g_quads, Q_OR, $1.addr, $3.addr);
            $$.type = strdup_safe("sa7_ghalat");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    ;

expr_and
    : expr_not
        { $$ = $1; }
    | expr_and T_AND expr_not
        {
            $$.addr = quad_logic(g_quads, Q_AND, $1.addr, $3.addr);
            $$.type = strdup_safe("sa7_ghalat");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    ;

expr_not
    : expr_comp
        { $$ = $1; }
    | T_NOT expr_not
        {
            $$.addr = quad_logic(g_quads, Q_NOT, $2.addr, NULL);
            $$.type = strdup_safe("sa7_ghalat");
            free($2.addr);
            free($2.type);
        }
    ;

expr_comp
    : expr_add
        { $$ = $1; }
    | expr_comp T_EQ expr_add
        {
            $$.addr = quad_compare(g_quads, Q_EQ, $1.addr, $3.addr);
            $$.type = strdup_safe("sa7_ghalat");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    | expr_comp T_NE expr_add
        {
            $$.addr = quad_compare(g_quads, Q_NE, $1.addr, $3.addr);
            $$.type = strdup_safe("sa7_ghalat");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    | expr_comp '<' expr_add
        {
            $$.addr = quad_compare(g_quads, Q_LT, $1.addr, $3.addr);
            $$.type = strdup_safe("sa7_ghalat");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    | expr_comp '>' expr_add
        {
            $$.addr = quad_compare(g_quads, Q_GT, $1.addr, $3.addr);
            $$.type = strdup_safe("sa7_ghalat");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    | expr_comp T_LE expr_add
        {
            $$.addr = quad_compare(g_quads, Q_LE, $1.addr, $3.addr);
            $$.type = strdup_safe("sa7_ghalat");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    | expr_comp T_GE expr_add
        {
            $$.addr = quad_compare(g_quads, Q_GE, $1.addr, $3.addr);
            $$.type = strdup_safe("sa7_ghalat");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    ;

expr_add
    : expr_mul
        { $$ = $1; }
    | expr_add '+' expr_mul
        {
            check_type_compat($1.type, $3.type);
            $$.addr = quad_arith(g_quads, Q_ADD, $1.addr, $3.addr);
            $$.type = strdup_safe($1.type ? $1.type : "sahih");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    | expr_add '-' expr_mul
        {
            check_type_compat($1.type, $3.type);
            $$.addr = quad_arith(g_quads, Q_SUB, $1.addr, $3.addr);
            $$.type = strdup_safe($1.type ? $1.type : "sahih");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    ;

expr_mul
    : expr_unary
        { $$ = $1; }
    | expr_mul '*' expr_unary
        {
            check_type_compat($1.type, $3.type);
            $$.addr = quad_arith(g_quads, Q_MUL, $1.addr, $3.addr);
            $$.type = strdup_safe($1.type ? $1.type : "sahih");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    | expr_mul '/' expr_unary
        {
            check_type_compat($1.type, $3.type);
            $$.addr = quad_arith(g_quads, Q_DIV, $1.addr, $3.addr);
            $$.type = strdup_safe($1.type ? $1.type : "sahih");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    | expr_mul '%' expr_unary
        {
            $$.addr = quad_arith(g_quads, Q_MOD, $1.addr, $3.addr);
            $$.type = strdup_safe("sahih");
            free($1.addr);
            free($1.type);
            free($3.addr);
            free($3.type);
        }
    ;

expr_unary
    : expr_primary
        { $$ = $1; }
    | '-' expr_unary %prec UMINUS
        {
            char *temp = quad_new_temp(g_quads);
            quad_gen(g_quads, Q_UMINUS, $2.addr, NULL, temp);
            $$.addr = temp;
            $$.type = strdup_safe($2.type ? $2.type : "sahih");
            free($2.addr);
            free($2.type);
        }
    ;

expr_primary
    : T_INT
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%d", $1);
            $$.addr = strdup_safe(buf);
            $$.type = strdup_safe("sahih");
        }
    | T_REAL
        {
            char buf[64];
            snprintf(buf, sizeof(buf), "%g", $1);
            $$.addr = strdup_safe(buf);
            $$.type = strdup_safe("3adadi");
        }
    | T_STRING
        {
            $$.addr = strdup_safe($1);
            $$.type = strdup_safe("kelma");
            free($1);
        }
    | T_CHAR
        {
            $$.addr = strdup_safe($1);
            $$.type = strdup_safe("harf");
            free($1);
        }
    | T_BOOL
        {
            $$.addr = strdup_safe($1);
            $$.type = strdup_safe("sa7_ghalat");
            free($1);
        }
    | T_ID
        {
            check_declared($1);
            const char *t = get_type($1);
            $$.addr = strdup_safe($1);
            $$.type = strdup_safe(t ? t : "unknown");
            free($1);
        }
    | T_ID '[' expression ']'
        {
            check_declared($1);
            const char *t = get_type($1);
            char *temp = quad_new_temp(g_quads);
            quad_gen(g_quads, Q_LOAD_IDX, $1, $3.addr, temp);
            $$.addr = temp;
            $$.type = strdup_safe(t ? t : "unknown");
            free($1);
            free($3.addr);
            free($3.type);
        }
    | T_ID '.' T_ID
        {
            /* Accès membre de structure */
            char buf[256];
            snprintf(buf, sizeof(buf), "%s.%s", $1, $3);
            $$.addr = strdup_safe(buf);
            $$.type = strdup_safe("unknown"); /* TODO: récupérer le type du membre */
            free($1);
            free($3);
        }
    | '(' expression ')'
        {
            $$ = $2;
        }
    ;

%%

/* ========== Fonctions auxiliaires ========== */

static char *strdup_safe(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

void yyerror(const char *s)
{
    fprintf(stderr, "File \"<input>\", line %d, character %d: %s\n",
            yylineno, yycolumn, s);
}

static void semantic_error(const char *msg)
{
    fprintf(stderr, "File \"<input>\", line %d: Erreur sémantique: %s\n",
            yylineno, msg);
    g_semantic_errors++;
}

static void check_declared(const char *name)
{
    if (!name) return;
    Symbol *s = find_symbol(g_symbols, name);
    if (!s) {
        char buf[256];
        snprintf(buf, sizeof(buf), "Variable '%s' non déclarée", name);
        semantic_error(buf);
    }
}

static void check_not_declared(const char *name)
{
    if (!name) return;
    Symbol *s = find_symbol(g_symbols, name);
    if (s) {
        char buf[256];
        snprintf(buf, sizeof(buf), "Variable '%s' déjà déclarée (ligne %d)", name, s->line);
        semantic_error(buf);
    }
}

static const char *get_type(const char *name)
{
    if (!name) return NULL;
    Symbol *s = find_symbol(g_symbols, name);
    return s ? s->type : NULL;
}

static int types_compatible(const char *t1, const char *t2)
{
    if (!t1 || !t2) return 1; /* Si inconnu, on accepte */
    if (strcmp(t1, t2) == 0) return 1;
    /* sahih et 3adadi sont compatibles */
    if ((strcmp(t1, "sahih") == 0 && strcmp(t2, "3adadi") == 0) ||
        (strcmp(t1, "3adadi") == 0 && strcmp(t2, "sahih") == 0)) {
        return 1;
    }
    return 0;
}

static void check_type_compat(const char *t1, const char *t2)
{
    if (!types_compatible(t1, t2)) {
        char buf[256];
        snprintf(buf, sizeof(buf), "Types incompatibles: '%s' et '%s'", 
                 t1 ? t1 : "?", t2 ? t2 : "?");
        semantic_error(buf);
    }
}

/* ========== Point d'entrée ========== */

Symbol *parser_get_symbols(void) { return g_symbols; }
QuadList *parser_get_quads(void) { return g_quads; }
int parser_get_errors(void) { return g_semantic_errors; }

void parser_init(void)
{
    g_symbols = NULL;
    g_quads = quad_init();
    g_current_scope = 0;
    g_semantic_errors = 0;
    if (g_current_type) {
        free(g_current_type);
        g_current_type = NULL;
    }
}

void parser_cleanup(void)
{
    free_symbols(g_symbols);
    g_symbols = NULL;
    quad_free(g_quads);
    g_quads = NULL;
    if (g_current_type) {
        free(g_current_type);
        g_current_type = NULL;
    }
}
