/**
 * @file parser_manual.c
 * @brief Analyseur syntaxique manuel pour DzLang (sans Bison)
 * 
 * Implémentation d'un analyseur syntaxique descendant récursif (LL(1))
 * pour un sous-ensemble du langage DzLang.
 * 
 * Cette implémentation utilise la méthode d'analyse descendante prédictive.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "symbolsTable.h"
#include "quadruples.h"

/* ========== Définition des tokens (même que lexer_manual.c) ========== */

typedef enum DzTokenType {
    TOK_EOF = 0,
    TOK_ERROR = -1,
    TOK_BARNAMEJ = 256,
    TOK_STRUCT,
    TOK_ILA,
    TOK_WILA,
    TOK_MEN,
    TOK_MAD,
    TOK_AQRA,
    TOK_KTEB,
    TOK_TYPE_SAHIH,
    TOK_TYPE_3ADADI,
    TOK_TYPE_HARF,
    TOK_TYPE_KELMA,
    TOK_TYPE_BOOL,
    TOK_INT_LIT,
    TOK_REAL_LIT,
    TOK_STRING_LIT,
    TOK_CHAR_LIT,
    TOK_BOOL_LIT,
    TOK_ID,
    TOK_AND,
    TOK_OR,
    TOK_NOT,
    TOK_EQ,
    TOK_NE,
    TOK_LE,
    TOK_GE,
    TOK_LT,
    TOK_GT,
    TOK_PLUS,
    TOK_MINUS,
    TOK_MUL,
    TOK_DIV,
    TOK_MOD,
    TOK_ASSIGN,
    TOK_SEMICOLON,
    TOK_COMMA,
    TOK_DOT,
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_LBRACKET,
    TOK_RBRACKET
} DzTokenType;

/* Structure d'un token */
typedef struct {
    DzTokenType type;
    char lexeme[256];
    int line;
    int column;
    union {
        int int_val;
        double real_val;
    } value;
} Token;

/* ========== Lexer intégré (simplifié) ========== */

typedef struct {
    FILE *input;
    int current_char;
    int line;
    int column;
    Token current_token;
    Symbol *symbols;
    QuadList *quads;
    int error_count;
    char *current_type;
} Parser;

/* Prototypes des fonctions du lexer intégré */
static void parser_advance_char(Parser *p);
static Token parser_next_token(Parser *p);
static int parser_peek_char(Parser *p);

/* Prototypes des règles de grammaire */
static void parse_program(Parser *p);
static void parse_declarations(Parser *p);
static void parse_declaration(Parser *p);
static void parse_statements(Parser *p);
static void parse_statement(Parser *p);
static void parse_assignment(Parser *p);
static void parse_if_statement(Parser *p);
static void parse_while_statement(Parser *p);
static void parse_for_statement(Parser *p);
static void parse_io_statement(Parser *p);
static char *parse_expression(Parser *p);
static char *parse_term(Parser *p);
static char *parse_factor(Parser *p);

/* ========== Fonctions utilitaires ========== */

static char *strdup_safe(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

static void syntax_error(Parser *p, const char *expected)
{
    fprintf(stderr, "\033[1;91m✗ Erreur syntaxique\033[0m \033[90mFile \"<input>\", ligne %d, col %d:\033[0m\n",
            p->current_token.line, p->current_token.column);
    fprintf(stderr, "  \033[93mAttendu:\033[0m %s\n", expected);
    fprintf(stderr, "  \033[93mTrouvé:\033[0m  '%s'\n\n", p->current_token.lexeme);
    p->error_count++;
}

static void semantic_error(Parser *p, const char *msg)
{
    fprintf(stderr, "\033[1;95m✗ Erreur sémantique\033[0m \033[90mFile \"<input>\", ligne %d:\033[0m\n",
            p->current_token.line);
    fprintf(stderr, "  \033[93m%s\033[0m\n\n", msg);
    p->error_count++;
}

/* Vérifie et consomme un token */
static int match(Parser *p, DzTokenType expected)
{
    if (p->current_token.type == expected) {
        p->current_token = parser_next_token(p);
        return 1;
    }
    return 0;
}

/* Vérifie et consomme un token, avec erreur si échec */
static void expect(Parser *p, DzTokenType expected, const char *name)
{
    if (!match(p, expected)) {
        syntax_error(p, name);
        /* Récupération d'erreur simple: avancer jusqu'au prochain token pertinent */
        while (p->current_token.type != TOK_EOF &&
               p->current_token.type != TOK_SEMICOLON &&
               p->current_token.type != TOK_RBRACE) {
            p->current_token = parser_next_token(p);
        }
        if (p->current_token.type == TOK_SEMICOLON) {
            p->current_token = parser_next_token(p);
        }
    }
}

/* ========== Lexer intégré ========== */

static void parser_advance_char(Parser *p)
{
    if (p->current_char == '\n') {
        p->line++;
        p->column = 0;
    }
    p->current_char = fgetc(p->input);
    p->column++;
}

static int parser_peek_char(Parser *p)
{
    int c = fgetc(p->input);
    if (c != EOF) {
        ungetc(c, p->input);
    }
    return c;
}

static void skip_whitespace(Parser *p)
{
    while (1) {
        while (p->current_char != EOF && 
               (p->current_char == ' ' || p->current_char == '\t' || 
                p->current_char == '\r' || p->current_char == '\n')) {
            parser_advance_char(p);
        }
        if (p->current_char == '-' && parser_peek_char(p) == '-') {
            while (p->current_char != EOF && p->current_char != '\n') {
                parser_advance_char(p);
            }
            continue;
        }
        break;
    }
}

/* Table des mots-clés */
static DzTokenType lookup_keyword(const char *lexeme)
{
    static const struct { const char *kw; DzTokenType type; } keywords[] = {
        {"barnamej",    TOK_BARNAMEJ},
        {"struct",      TOK_STRUCT},
        {"ila",         TOK_ILA},
        {"wila",        TOK_WILA},
        {"men",         TOK_MEN},
        {"mad",         TOK_MAD},
        {"aqra",        TOK_AQRA},
        {"kteb",        TOK_KTEB},
        {"sahih",       TOK_TYPE_SAHIH},
        {"3adadi",      TOK_TYPE_3ADADI},
        {"harf",        TOK_TYPE_HARF},
        {"kelma",       TOK_TYPE_KELMA},
        {"sa7_ghalat",  TOK_TYPE_BOOL},
        {"sa7",         TOK_BOOL_LIT},
        {"ghalat",      TOK_BOOL_LIT},
        {"w",           TOK_AND},
        {"wala",        TOK_OR},
        {"machi",       TOK_NOT},
        {NULL,          TOK_EOF}
    };
    
    for (int i = 0; keywords[i].kw != NULL; i++) {
        if (strcmp(lexeme, keywords[i].kw) == 0) {
            return keywords[i].type;
        }
    }
    return TOK_ID;
}

static Token parser_next_token(Parser *p)
{
    Token tok;
    tok.value.int_val = 0;
    
    skip_whitespace(p);
    
    tok.line = p->line;
    tok.column = p->column;
    tok.lexeme[0] = '\0';
    
    if (p->current_char == EOF) {
        tok.type = TOK_EOF;
        strcpy(tok.lexeme, "EOF");
        return tok;
    }
    
    /* Cas spécial: 3adadi (commence par un chiffre mais est un mot-clé) */
    if (p->current_char == '3') {
        int next = parser_peek_char(p);
        if (isalpha(next)) {
            /* C'est probablement 3adadi */
            int i = 0;
            while (isalnum(p->current_char) || p->current_char == '_') {
                tok.lexeme[i++] = p->current_char;
                parser_advance_char(p);
            }
            tok.lexeme[i] = '\0';
            tok.type = lookup_keyword(tok.lexeme);
            if (tok.type == TOK_ID) {
                /* Ce n'était pas un mot-clé connu, traiter comme ID */
            }
            return tok;
        }
    }
    
    /* Nombres */
    if (isdigit(p->current_char)) {
        int i = 0;
        int has_dot = 0;
        while (isdigit(p->current_char) || (p->current_char == '.' && !has_dot)) {
            if (p->current_char == '.') has_dot = 1;
            tok.lexeme[i++] = p->current_char;
            parser_advance_char(p);
        }
        tok.lexeme[i] = '\0';
        if (has_dot) {
            tok.type = TOK_REAL_LIT;
            tok.value.real_val = atof(tok.lexeme);
        } else {
            tok.type = TOK_INT_LIT;
            tok.value.int_val = atoi(tok.lexeme);
        }
        return tok;
    }
    
    /* Identifiants et mots-clés */
    if (isalpha(p->current_char) || p->current_char == '_') {
        int i = 0;
        while (isalnum(p->current_char) || p->current_char == '_') {
            tok.lexeme[i++] = p->current_char;
            parser_advance_char(p);
        }
        tok.lexeme[i] = '\0';
        tok.type = lookup_keyword(tok.lexeme);
        return tok;
    }
    
    /* Chaînes */
    if (p->current_char == '"') {
        int i = 0;
        tok.lexeme[i++] = p->current_char;
        parser_advance_char(p);
        while (p->current_char != EOF && p->current_char != '"' && p->current_char != '\n') {
            if (p->current_char == '\\') {
                tok.lexeme[i++] = p->current_char;
                parser_advance_char(p);
            }
            if (p->current_char != EOF && p->current_char != '\n') {
                tok.lexeme[i++] = p->current_char;
                parser_advance_char(p);
            }
        }
        if (p->current_char == '"') {
            tok.lexeme[i++] = p->current_char;
            parser_advance_char(p);
        }
        tok.lexeme[i] = '\0';
        tok.type = TOK_STRING_LIT;
        return tok;
    }
    
    /* Caractères */
    if (p->current_char == '\'') {
        int i = 0;
        tok.lexeme[i++] = p->current_char;
        parser_advance_char(p);
        if (p->current_char == '\\') {
            tok.lexeme[i++] = p->current_char;
            parser_advance_char(p);
        }
        if (p->current_char != EOF && p->current_char != '\'') {
            tok.lexeme[i++] = p->current_char;
            parser_advance_char(p);
        }
        if (p->current_char == '\'') {
            tok.lexeme[i++] = p->current_char;
            parser_advance_char(p);
        }
        tok.lexeme[i] = '\0';
        tok.type = TOK_CHAR_LIT;
        return tok;
    }
    
    /* Opérateurs et ponctuation */
    int c = p->current_char;
    parser_advance_char(p);
    
    switch (c) {
        case '+': tok.type = TOK_PLUS; strcpy(tok.lexeme, "+"); return tok;
        case '-': tok.type = TOK_MINUS; strcpy(tok.lexeme, "-"); return tok;
        case '*': tok.type = TOK_MUL; strcpy(tok.lexeme, "*"); return tok;
        case '/': tok.type = TOK_DIV; strcpy(tok.lexeme, "/"); return tok;
        case '%': tok.type = TOK_MOD; strcpy(tok.lexeme, "%"); return tok;
        
        case '=':
            if (p->current_char == '=') {
                parser_advance_char(p);
                tok.type = TOK_EQ;
                strcpy(tok.lexeme, "==");
            } else {
                tok.type = TOK_ASSIGN;
                strcpy(tok.lexeme, "=");
            }
            return tok;
        
        case '!':
            if (p->current_char == '=') {
                parser_advance_char(p);
                tok.type = TOK_NE;
                strcpy(tok.lexeme, "!=");
            } else {
                tok.type = TOK_ERROR;
                strcpy(tok.lexeme, "!");
            }
            return tok;
        
        case '<':
            if (p->current_char == '=') {
                parser_advance_char(p);
                tok.type = TOK_LE;
                strcpy(tok.lexeme, "<=");
            } else {
                tok.type = TOK_LT;
                strcpy(tok.lexeme, "<");
            }
            return tok;
        
        case '>':
            if (p->current_char == '=') {
                parser_advance_char(p);
                tok.type = TOK_GE;
                strcpy(tok.lexeme, ">=");
            } else {
                tok.type = TOK_GT;
                strcpy(tok.lexeme, ">");
            }
            return tok;
        
        case ';': tok.type = TOK_SEMICOLON; strcpy(tok.lexeme, ";"); return tok;
        case ',': tok.type = TOK_COMMA; strcpy(tok.lexeme, ","); return tok;
        case '.': tok.type = TOK_DOT; strcpy(tok.lexeme, "."); return tok;
        case '{': tok.type = TOK_LBRACE; strcpy(tok.lexeme, "{"); return tok;
        case '}': tok.type = TOK_RBRACE; strcpy(tok.lexeme, "}"); return tok;
        case '(': tok.type = TOK_LPAREN; strcpy(tok.lexeme, "("); return tok;
        case ')': tok.type = TOK_RPAREN; strcpy(tok.lexeme, ")"); return tok;
        case '[': tok.type = TOK_LBRACKET; strcpy(tok.lexeme, "["); return tok;
        case ']': tok.type = TOK_RBRACKET; strcpy(tok.lexeme, "]"); return tok;
        
        default:
            tok.type = TOK_ERROR;
            tok.lexeme[0] = c;
            tok.lexeme[1] = '\0';
            return tok;
    }
}

/* ========== Règles de grammaire (Analyse descendante) ========== */

/*
 * GRAMMAIRE SIMPLIFIÉE:
 * 
 * program      -> BARNAMEJ ID '{' declarations statements '}'
 * declarations -> (declaration)*
 * declaration  -> type ID ('=' expression)? ';'
 * type         -> SAHIH | 3ADADI | HARF | KELMA | SA7_GHALAT
 * statements   -> (statement)*
 * statement    -> assignment | if_stmt | while_stmt | io_stmt
 * assignment   -> ID '=' expression ';'
 * if_stmt      -> ILA '(' expression ')' '{' statements '}' (WILA '{' statements '}')?
 * while_stmt   -> MAD '(' expression ')' '{' statements '}'
 * io_stmt      -> AQRA '(' ID ')' ';' | KTEB '(' expression ')' ';'
 * expression   -> term (('+' | '-' | '>' | '<' | EQ | NE | LE | GE | AND | OR) term)*
 * term         -> factor (('*' | '/' | '%') factor)*
 * factor       -> INT | REAL | STRING | CHAR | BOOL | ID | '(' expression ')' | '-' factor
 */

/* program -> BARNAMEJ ID '{' declarations statements '}' */
static void parse_program(Parser *p)
{
    expect(p, TOK_BARNAMEJ, "'barnamej'");
    
    if (p->current_token.type == TOK_ID) {
        char prog_name[256];
        strcpy(prog_name, p->current_token.lexeme);
        quad_gen(p->quads, Q_BEGIN_PROG, prog_name, NULL, NULL);
        p->current_token = parser_next_token(p);
    } else {
        syntax_error(p, "nom du programme");
    }
    
    expect(p, TOK_LBRACE, "'{'");
    parse_declarations(p);
    parse_statements(p);
    expect(p, TOK_RBRACE, "'}'");
    
    quad_gen(p->quads, Q_END_PROG, NULL, NULL, NULL);
}

/* declarations -> (declaration)* */
static void parse_declarations(Parser *p)
{
    while (p->current_token.type == TOK_TYPE_SAHIH ||
           p->current_token.type == TOK_TYPE_3ADADI ||
           p->current_token.type == TOK_TYPE_HARF ||
           p->current_token.type == TOK_TYPE_KELMA ||
           p->current_token.type == TOK_TYPE_BOOL) {
        parse_declaration(p);
    }
}

/* declaration -> type ('[' INT ']')? var_list ';' */
static void parse_declaration(Parser *p)
{
    /* Sauvegarder le type */
    const char *type_name = NULL;
    switch (p->current_token.type) {
        case TOK_TYPE_SAHIH:   type_name = "sahih"; break;
        case TOK_TYPE_3ADADI:  type_name = "3adadi"; break;
        case TOK_TYPE_HARF:    type_name = "harf"; break;
        case TOK_TYPE_KELMA:   type_name = "kelma"; break;
        case TOK_TYPE_BOOL:    type_name = "sa7_ghalat"; break;
        default: break;
    }
    
    if (p->current_type) free(p->current_type);
    p->current_type = strdup_safe(type_name);
    
    p->current_token = parser_next_token(p);
    
    /* Vérifier si c'est un tableau: type[size] */
    int array_size = 0;
    int is_array = 0;
    if (p->current_token.type == TOK_LBRACKET) {
        is_array = 1;
        p->current_token = parser_next_token(p);
        if (p->current_token.type == TOK_INT_LIT) {
            array_size = p->current_token.value.int_val;
            p->current_token = parser_next_token(p);
        } else {
            syntax_error(p, "taille du tableau (entier)");
        }
        expect(p, TOK_RBRACKET, "']'");
    }
    
    /* Liste de variables */
    do {
        if (p->current_token.type == TOK_ID) {
            char var_name[256];
            strcpy(var_name, p->current_token.lexeme);
            int var_line = p->current_token.line;
            int var_col = p->current_token.column;
            
            /* Vérifier si déjà déclarée */
            if (find_symbol(p->symbols, var_name)) {
                char buf[256];
                snprintf(buf, sizeof(buf), "Variable '%s' déjà déclarée", var_name);
                semantic_error(p, buf);
            } else {
                const char *cat = is_array ? "tableau" : "variable";
                insert_symbol(&p->symbols, var_name, p->current_type, cat, 
                            array_size, NULL, var_line, var_col);
            }
            
            p->current_token = parser_next_token(p);
            
            /* Initialisation optionnelle (pas pour les tableaux) */
            if (!is_array && p->current_token.type == TOK_ASSIGN) {
                p->current_token = parser_next_token(p);
                char *expr = parse_expression(p);
                if (expr) {
                    quad_assign(p->quads, var_name, expr);
                    free(expr);
                }
            }
        } else {
            syntax_error(p, "identifiant");
            break;
        }
    } while (match(p, TOK_COMMA));
    
    expect(p, TOK_SEMICOLON, "';'");
}

/* statements -> (statement)* */
static void parse_statements(Parser *p)
{
    while (p->current_token.type != TOK_RBRACE && 
           p->current_token.type != TOK_EOF &&
           p->current_token.type != TOK_WILA) {
        parse_statement(p);
    }
}

/* statement -> assignment | if_stmt | while_stmt | for_stmt | io_stmt */
static void parse_statement(Parser *p)
{
    switch (p->current_token.type) {
        case TOK_ID:
            parse_assignment(p);
            break;
        case TOK_ILA:
            parse_if_statement(p);
            break;
        case TOK_MAD:
            parse_while_statement(p);
            break;
        case TOK_MEN:
            parse_for_statement(p);
            break;
        case TOK_AQRA:
        case TOK_KTEB:
            parse_io_statement(p);
            break;
        default:
            syntax_error(p, "instruction");
            p->current_token = parser_next_token(p);
            break;
    }
}

/* assignment -> ID ('[' expr ']')? '=' expression ';' */
static void parse_assignment(Parser *p)
{
    char var_name[256];
    strcpy(var_name, p->current_token.lexeme);
    
    /* Vérifier si déclarée */
    if (!find_symbol(p->symbols, var_name)) {
        char buf[256];
        snprintf(buf, sizeof(buf), "Variable '%s' non déclarée", var_name);
        semantic_error(p, buf);
    }
    
    p->current_token = parser_next_token(p);
    
    /* Vérifier si c'est un accès tableau: id[index] */
    char *index_expr = NULL;
    if (p->current_token.type == TOK_LBRACKET) {
        p->current_token = parser_next_token(p);
        index_expr = parse_expression(p);
        expect(p, TOK_RBRACKET, "']'");
    }
    
    expect(p, TOK_ASSIGN, "'='");
    
    char *expr = parse_expression(p);
    if (expr) {
        if (index_expr) {
            /* Affectation tableau: var[index] = expr */
            quad_gen(p->quads, Q_ASSIGN_IDX, expr, index_expr, var_name);
            free(index_expr);
        } else {
            quad_assign(p->quads, var_name, expr);
        }
        free(expr);
    }
    
    expect(p, TOK_SEMICOLON, "';'");
}

/* if_stmt -> ILA '(' expression ')' '{' statements '}' (WILA '{' statements '}')? */
static void parse_if_statement(Parser *p)
{
    expect(p, TOK_ILA, "'ila'");
    expect(p, TOK_LPAREN, "'('");
    
    char *cond = parse_expression(p);
    int jmp_false = quad_jump_false(p->quads, cond);
    if (cond) free(cond);
    
    expect(p, TOK_RPAREN, "')'");
    expect(p, TOK_LBRACE, "'{'");
    parse_statements(p);
    expect(p, TOK_RBRACE, "'}'");
    
    if (p->current_token.type == TOK_WILA) {
        int jmp_end = quad_jump(p->quads);
        
        /* Patcher le saut du if */
        char label[32];
        snprintf(label, sizeof(label), "%d", quad_next_index(p->quads));
        quad_patch(p->quads, jmp_false, label);
        
        expect(p, TOK_WILA, "'wila'");
        expect(p, TOK_LBRACE, "'{'");
        parse_statements(p);
        expect(p, TOK_RBRACE, "'}'");
        
        /* Patcher le saut de fin */
        snprintf(label, sizeof(label), "%d", quad_next_index(p->quads));
        quad_patch(p->quads, jmp_end, label);
    } else {
        /* Patcher le saut du if */
        char label[32];
        snprintf(label, sizeof(label), "%d", quad_next_index(p->quads));
        quad_patch(p->quads, jmp_false, label);
    }
}

/* while_stmt -> MAD '(' expression ')' '{' statements '}' */
static void parse_while_statement(Parser *p)
{
    expect(p, TOK_MAD, "'mad'");
    
    int loop_start = quad_next_index(p->quads);
    
    expect(p, TOK_LPAREN, "'('");
    char *cond = parse_expression(p);
    int jmp_false = quad_jump_false(p->quads, cond);
    if (cond) free(cond);
    expect(p, TOK_RPAREN, "')'");
    
    expect(p, TOK_LBRACE, "'{'");
    parse_statements(p);
    expect(p, TOK_RBRACE, "'}'");
    
    /* Saut vers le début de la boucle */
    char label[32];
    snprintf(label, sizeof(label), "%d", loop_start);
    quad_gen(p->quads, Q_JUMP, NULL, NULL, label);
    
    /* Patcher le saut de sortie */
    snprintf(label, sizeof(label), "%d", quad_next_index(p->quads));
    quad_patch(p->quads, jmp_false, label);
}

/* for_stmt -> MEN '(' ID '=' expr ',' expr ',' expr ')' '{' statements '}' */
static void parse_for_statement(Parser *p)
{
    expect(p, TOK_MEN, "'men'");
    expect(p, TOK_LPAREN, "'('");
    
    /* Initialisation: id = expr_init */
    if (p->current_token.type != TOK_ID) {
        syntax_error(p, "identifiant pour la boucle");
        return;
    }
    
    char var_name[256];
    strcpy(var_name, p->current_token.lexeme);
    
    if (!find_symbol(p->symbols, var_name)) {
        char buf[256];
        snprintf(buf, sizeof(buf), "Variable '%s' non déclarée", var_name);
        semantic_error(p, buf);
    }
    
    p->current_token = parser_next_token(p);
    expect(p, TOK_ASSIGN, "'='");
    
    char *init_val = parse_expression(p);
    if (init_val) {
        quad_assign(p->quads, var_name, init_val);
        free(init_val);
    }
    
    expect(p, TOK_COMMA, "','");
    
    /* Étiquette de début de boucle */
    int loop_start = quad_next_index(p->quads);
    
    /* Condition: expr_end */
    char *end_val = parse_expression(p);
    char *cond_temp = quad_new_temp(p->quads);
    quad_gen(p->quads, Q_LE, var_name, end_val, cond_temp);
    if (end_val) free(end_val);
    
    int jmp_false = quad_jump_false(p->quads, cond_temp);
    free(cond_temp);
    
    expect(p, TOK_COMMA, "','");
    
    /* Pas: expr_step (on le stocke pour après le bloc) */
    char *step_val = parse_expression(p);
    
    expect(p, TOK_RPAREN, "')'");
    expect(p, TOK_LBRACE, "'{'");
    parse_statements(p);
    expect(p, TOK_RBRACE, "'}'");
    
    /* Incrément: var = var + step */
    if (step_val) {
        char *new_val = quad_arith(p->quads, Q_ADD, var_name, step_val);
        quad_assign(p->quads, var_name, new_val);
        free(new_val);
        free(step_val);
    }
    
    /* Saut vers le début de la boucle */
    char label[32];
    snprintf(label, sizeof(label), "%d", loop_start);
    quad_gen(p->quads, Q_JUMP, NULL, NULL, label);
    
    /* Patcher le saut de sortie */
    snprintf(label, sizeof(label), "%d", quad_next_index(p->quads));
    quad_patch(p->quads, jmp_false, label);
}

/* io_stmt -> AQRA '(' ID ')' ';' | KTEB '(' expression ')' ';' */
static void parse_io_statement(Parser *p)
{
    if (p->current_token.type == TOK_AQRA) {
        p->current_token = parser_next_token(p);
        expect(p, TOK_LPAREN, "'('");
        
        if (p->current_token.type == TOK_ID) {
            char var_name[256];
            strcpy(var_name, p->current_token.lexeme);
            
            if (!find_symbol(p->symbols, var_name)) {
                char buf[256];
                snprintf(buf, sizeof(buf), "Variable '%s' non déclarée", var_name);
                semantic_error(p, buf);
            }
            
            quad_read(p->quads, var_name);
            p->current_token = parser_next_token(p);
        } else {
            syntax_error(p, "identifiant");
        }
        
        expect(p, TOK_RPAREN, "')'");
        expect(p, TOK_SEMICOLON, "';'");
    }
    else if (p->current_token.type == TOK_KTEB) {
        p->current_token = parser_next_token(p);
        expect(p, TOK_LPAREN, "'('");
        
        char *expr = parse_expression(p);
        if (expr) {
            quad_write(p->quads, expr);
            free(expr);
        }
        
        expect(p, TOK_RPAREN, "')'");
        expect(p, TOK_SEMICOLON, "';'");
    }
}

/* expression -> term (('+' | '-' | comparison | logical) term)* */
static char *parse_expression(Parser *p)
{
    char *left = parse_term(p);
    
    while (p->current_token.type == TOK_PLUS ||
           p->current_token.type == TOK_MINUS ||
           p->current_token.type == TOK_LT ||
           p->current_token.type == TOK_GT ||
           p->current_token.type == TOK_LE ||
           p->current_token.type == TOK_GE ||
           p->current_token.type == TOK_EQ ||
           p->current_token.type == TOK_NE ||
           p->current_token.type == TOK_AND ||
           p->current_token.type == TOK_OR) {
        
        DzTokenType op = p->current_token.type;
        p->current_token = parser_next_token(p);
        
        char *right = parse_term(p);
        char *result = NULL;
        
        switch (op) {
            case TOK_PLUS:
                result = quad_arith(p->quads, Q_ADD, left, right);
                break;
            case TOK_MINUS:
                result = quad_arith(p->quads, Q_SUB, left, right);
                break;
            case TOK_LT:
                result = quad_compare(p->quads, Q_LT, left, right);
                break;
            case TOK_GT:
                result = quad_compare(p->quads, Q_GT, left, right);
                break;
            case TOK_LE:
                result = quad_compare(p->quads, Q_LE, left, right);
                break;
            case TOK_GE:
                result = quad_compare(p->quads, Q_GE, left, right);
                break;
            case TOK_EQ:
                result = quad_compare(p->quads, Q_EQ, left, right);
                break;
            case TOK_NE:
                result = quad_compare(p->quads, Q_NE, left, right);
                break;
            case TOK_AND:
                result = quad_logic(p->quads, Q_AND, left, right);
                break;
            case TOK_OR:
                result = quad_logic(p->quads, Q_OR, left, right);
                break;
            default:
                break;
        }
        
        free(left);
        free(right);
        left = result;
    }
    
    return left;
}

/* term -> factor (('*' | '/' | '%') factor)* */
static char *parse_term(Parser *p)
{
    char *left = parse_factor(p);
    
    while (p->current_token.type == TOK_MUL ||
           p->current_token.type == TOK_DIV ||
           p->current_token.type == TOK_MOD) {
        
        DzTokenType op = p->current_token.type;
        p->current_token = parser_next_token(p);
        
        char *right = parse_factor(p);
        char *result = NULL;
        
        switch (op) {
            case TOK_MUL:
                result = quad_arith(p->quads, Q_MUL, left, right);
                break;
            case TOK_DIV:
                result = quad_arith(p->quads, Q_DIV, left, right);
                break;
            case TOK_MOD:
                result = quad_arith(p->quads, Q_MOD, left, right);
                break;
            default:
                break;
        }
        
        free(left);
        free(right);
        left = result;
    }
    
    return left;
}

/* factor -> INT | REAL | STRING | CHAR | BOOL | ID ('[' expr ']')? | '(' expression ')' | '-' factor */
static char *parse_factor(Parser *p)
{
    char *result = NULL;
    
    switch (p->current_token.type) {
        case TOK_INT_LIT:
        case TOK_REAL_LIT:
            result = strdup_safe(p->current_token.lexeme);
            p->current_token = parser_next_token(p);
            break;
            
        case TOK_STRING_LIT:
        case TOK_CHAR_LIT:
        case TOK_BOOL_LIT:
            result = strdup_safe(p->current_token.lexeme);
            p->current_token = parser_next_token(p);
            break;
            
        case TOK_ID:
            {
                /* Vérifier si déclarée */
                char var_name[256];
                strcpy(var_name, p->current_token.lexeme);
                if (!find_symbol(p->symbols, var_name)) {
                    char buf[256];
                    snprintf(buf, sizeof(buf), "Variable '%s' non déclarée", var_name);
                    semantic_error(p, buf);
                }
                p->current_token = parser_next_token(p);
                
                /* Vérifier si c'est un accès tableau: id[index] */
                if (p->current_token.type == TOK_LBRACKET) {
                    p->current_token = parser_next_token(p);
                    char *index_expr = parse_expression(p);
                    expect(p, TOK_RBRACKET, "']'");
                    
                    /* Générer un load depuis le tableau */
                    result = quad_new_temp(p->quads);
                    quad_gen(p->quads, Q_LOAD_IDX, var_name, index_expr, result);
                    if (index_expr) free(index_expr);
                } else {
                    result = strdup_safe(var_name);
                }
            }
            break;
            
        case TOK_LPAREN:
            p->current_token = parser_next_token(p);
            result = parse_expression(p);
            expect(p, TOK_RPAREN, "')'");
            break;
            
        case TOK_MINUS:
            p->current_token = parser_next_token(p);
            {
                char *operand = parse_factor(p);
                result = quad_new_temp(p->quads);
                quad_gen(p->quads, Q_UMINUS, operand, NULL, result);
                free(operand);
            }
            break;
            
        case TOK_NOT:
            p->current_token = parser_next_token(p);
            {
                char *operand = parse_factor(p);
                result = quad_logic(p->quads, Q_NOT, operand, NULL);
                free(operand);
            }
            break;
            
        default:
            syntax_error(p, "expression");
            result = strdup_safe("0");
            break;
    }
    
    return result;
}

/* ========== Interface publique ========== */

Parser *parser_create(FILE *input)
{
    Parser *p = malloc(sizeof(Parser));
    if (!p) return NULL;
    
    p->input = input;
    p->line = 1;
    p->column = 0;
    p->symbols = NULL;
    p->quads = quad_init();
    p->error_count = 0;
    p->current_type = NULL;
    
    /* Initialiser le lexer */
    p->current_char = fgetc(input);
    p->column = 1;
    
    /* Lire le premier token */
    p->current_token = parser_next_token(p);
    
    return p;
}

void parser_destroy(Parser *p)
{
    if (!p) return;
    free_symbols(p->symbols);
    quad_free(p->quads);
    if (p->current_type) free(p->current_type);
    free(p);
}

int parser_parse(Parser *p)
{
    if (!p) return -1;
    
    parse_program(p);
    
    return p->error_count;
}

Symbol *parser_get_symbols(Parser *p)
{
    return p ? p->symbols : NULL;
}

QuadList *parser_get_quads(Parser *p)
{
    return p ? p->quads : NULL;
}

/* ========== Programme de test ========== */

#ifdef PARSER_MANUAL_MAIN

/* ===== Codes couleurs ANSI pour Windows/Linux ===== */
#ifdef _WIN32
#include <windows.h>
static void enable_colors(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    SetConsoleMode(hOut, dwMode | 0x0004); /* ENABLE_VIRTUAL_TERMINAL_PROCESSING */
}
#else
static void enable_colors(void) {}
#endif

/* Couleurs ANSI */
#define RESET       "\033[0m"
#define BOLD        "\033[1m"
#define DIM         "\033[2m"

/* Couleurs texte */
#define RED         "\033[31m"
#define GREEN       "\033[32m"
#define YELLOW      "\033[33m"
#define BLUE        "\033[34m"
#define MAGENTA     "\033[35m"
#define CYAN        "\033[36m"
#define WHITE       "\033[37m"

/* Couleurs vives */
#define BRED        "\033[91m"
#define BGREEN      "\033[92m"
#define BYELLOW     "\033[93m"
#define BBLUE       "\033[94m"
#define BMAGENTA    "\033[95m"
#define BCYAN       "\033[96m"
#define BWHITE      "\033[97m"

/* Fond */
#define BG_RED      "\033[41m"
#define BG_GREEN    "\033[42m"
#define BG_BLUE     "\033[44m"

static void print_banner(const char *title) {
    printf("\n" BOLD BCYAN "╔════════════════════════════════════════════════════════════╗\n");
    printf("║" BWHITE "  %-58s" BCYAN "║\n", title);
    printf("╚════════════════════════════════════════════════════════════╝" RESET "\n\n");
}

static void print_section(const char *title) {
    printf(BOLD BYELLOW "\n┌─────────────────────────────────────────────────────────────┐\n");
    printf("│  %s\n", title);
    printf("└─────────────────────────────────────────────────────────────┘" RESET "\n\n");
}

static void print_symbols_colored(Symbol *head) {
    printf(BOLD WHITE "  %-20s %-12s %-12s %-8s %-12s %-6s %-6s\n" RESET,
           "Nom", "Type", "Catégorie", "Taille", "Valeur", "Ligne", "Col");
    printf(DIM "  ────────────────────────────────────────────────────────────────────────────────\n" RESET);
    
    int count = 0;
    Symbol *s = head;
    while (s != NULL) {
        const char *cat_color = (strcmp(s->categorie, "tableau") == 0) ? BMAGENTA : BGREEN;
        const char *type_color;
        
        if (strcmp(s->type, "sahih") == 0) type_color = BCYAN;
        else if (strcmp(s->type, "3adadi") == 0) type_color = BYELLOW;
        else if (strcmp(s->type, "harf") == 0) type_color = BBLUE;
        else if (strcmp(s->type, "kelma") == 0) type_color = BMAGENTA;
        else if (strcmp(s->type, "sa7_ghalat") == 0) type_color = BRED;
        else type_color = WHITE;
        
        printf("  " BWHITE "%-20s" RESET " %s%-12s" RESET " %s%-12s" RESET " %-8d %-12s %-6d %-6d\n",
               s->name, type_color, s->type, cat_color, s->categorie, 
               s->taille, s->valeur ? s->valeur : "-", s->line, s->column);
        s = s->next;
        count++;
    }
    printf(DIM "\n  Total: %d symbole(s)\n" RESET, count);
}

static void print_quads_colored(QuadList *quads) {
    printf(BOLD WHITE "  %-6s %-12s %-14s %-14s %-14s\n" RESET,
           "Index", "Opérateur", "Arg1", "Arg2", "Résultat");
    printf(DIM "  ──────────────────────────────────────────────────────────────────\n" RESET);
    
    Quadruple *q = quads->head;
    while (q != NULL) {
        const char *op_color;
        const char *op_str = quad_op_name(q->op);
        
        /* Couleur selon le type d'opération */
        switch (q->op) {
            case Q_BEGIN_PROG: case Q_END_PROG:
                op_color = BOLD BGREEN; break;
            case Q_ADD: case Q_SUB: case Q_MUL: case Q_DIV: case Q_MOD: case Q_UMINUS:
                op_color = BCYAN; break;
            case Q_AND: case Q_OR: case Q_NOT:
                op_color = BMAGENTA; break;
            case Q_EQ: case Q_NE: case Q_LT: case Q_GT: case Q_LE: case Q_GE:
                op_color = BYELLOW; break;
            case Q_JUMP: case Q_JUMP_FALSE: case Q_JUMP_TRUE: case Q_LABEL:
                op_color = BRED; break;
            case Q_ASSIGN: case Q_ASSIGN_IDX: case Q_LOAD_IDX:
                op_color = BBLUE; break;
            case Q_READ: case Q_WRITE:
                op_color = BWHITE; break;
            default:
                op_color = WHITE; break;
        }
        
        printf("  " DIM "%4d:" RESET " %s%-12s" RESET " " WHITE "%-14s %-14s" RESET " " BGREEN "%-14s" RESET "\n",
               q->index, op_color, op_str,
               q->arg1 ? q->arg1 : "-",
               q->arg2 ? q->arg2 : "-",
               q->result ? q->result : "-");
        q = q->next;
    }
    
    printf(DIM "\n  Total: %d quadruplets, %d temporaires\n" RESET, 
           quads->count, quads->temp_count);
}

int main(int argc, char **argv)
{
    enable_colors();
    
    const char *path = (argc >= 2) ? argv[1] : "tests/test.dz";

    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, RED BOLD "✗ Erreur: " RESET RED "Impossible d'ouvrir le fichier: %s\n" RESET, path);
        return 1;
    }

    print_banner("DzLang Compiler - Analyseur Syntaxique Manuel");
    
    printf(CYAN "  📄 Fichier source: " BWHITE "%s\n" RESET, path);

    Parser *p = parser_create(f);
    if (!p) {
        fprintf(stderr, RED BOLD "✗ Erreur: " RESET RED "Échec de création du parser\n" RESET);
        fclose(f);
        return 1;
    }

    printf(CYAN "  🔍 Analyse en cours...\n" RESET);
    int errors = parser_parse(p);

    /* Affichage de la table des symboles */
    print_section("📋 TABLE DES SYMBOLES");
    print_symbols_colored(p->symbols);

    /* Affichage des quadruplets */
    print_section("⚙️  CODE INTERMÉDIAIRE (Quadruplets)");
    print_quads_colored(p->quads);

    /* Résumé final */
    printf("\n");
    if (errors == 0) {
        printf(BOLD BG_GREEN WHITE " ✓ SUCCÈS " RESET BGREEN " Analyse terminée sans erreur!\n" RESET);
    } else {
        printf(BOLD BG_RED WHITE " ✗ ÉCHEC " RESET BRED " %d erreur(s) détectée(s)\n" RESET, errors);
    }
    printf("\n");

    parser_destroy(p);
    fclose(f);

    return errors > 0 ? 1 : 0;
}

#endif /* PARSER_MANUAL_MAIN */
