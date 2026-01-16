/**
 * @file lexer_manual.c
 * @brief Analyseur lexical manuel pour DzLang (sans Flex)
 * 
 * Implémentation manuelle d'un analyseur lexical en C
 * utilisant les automates finis déterministes (AFD).
 * 
 * Ce fichier implémente l'analyse lexicale pour un sous-ensemble
 * du langage DzLang, conformément au livrable du projet.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "symbolsTable.h"

/* ========== Définition des tokens ========== */

typedef enum {
    /* Fin de fichier et erreur */
    TOK_EOF = 0,
    TOK_ERROR = -1,

    /* Mots-clés */
    TOK_BARNAMEJ = 256,     /* barnamej */
    TOK_STRUCT,             /* struct */
    TOK_ILA,                /* ila (if) */
    TOK_WILA,               /* wila (else) */
    TOK_MEN,                /* men (for) */
    TOK_MAD,                /* mad (while) */
    TOK_AQRA,               /* aqra (read) */
    TOK_KTEB,               /* kteb (write) */

    /* Types */
    TOK_TYPE_SAHIH,         /* sahih (int) */
    TOK_TYPE_3ADADI,        /* 3adadi (float) */
    TOK_TYPE_HARF,          /* harf (char) */
    TOK_TYPE_KELMA,         /* kelma (string) */
    TOK_TYPE_BOOL,          /* sa7_ghalat (bool) */

    /* Littéraux */
    TOK_INT_LIT,            /* Entier: 123 */
    TOK_REAL_LIT,           /* Réel: 12.34 */
    TOK_STRING_LIT,         /* Chaîne: "hello" */
    TOK_CHAR_LIT,           /* Caractère: 'a' */
    TOK_BOOL_LIT,           /* Booléen: sa7, ghalat */

    /* Identifiant */
    TOK_ID,

    /* Opérateurs logiques */
    TOK_AND,                /* w */
    TOK_OR,                 /* wala */
    TOK_NOT,                /* machi */

    /* Opérateurs de comparaison */
    TOK_EQ,                 /* == */
    TOK_NE,                 /* != */
    TOK_LE,                 /* <= */
    TOK_GE,                 /* >= */
    TOK_LT,                 /* < */
    TOK_GT,                 /* > */

    /* Opérateurs arithmétiques */
    TOK_PLUS,               /* + */
    TOK_MINUS,              /* - */
    TOK_MUL,                /* * */
    TOK_DIV,                /* / */
    TOK_MOD,                /* % */

    /* Ponctuation */
    TOK_ASSIGN,             /* = */
    TOK_SEMICOLON,          /* ; */
    TOK_COMMA,              /* , */
    TOK_DOT,                /* . */
    TOK_LBRACE,             /* { */
    TOK_RBRACE,             /* } */
    TOK_LPAREN,             /* ( */
    TOK_RPAREN,             /* ) */
    TOK_LBRACKET,           /* [ */
    TOK_RBRACKET            /* ] */
} DzTokenType;

/* Structure d'un token */
typedef struct {
    DzTokenType type;
    char lexeme[256];       /* Le texte du token */
    int line;
    int column;
    union {
        int int_val;
        double real_val;
    } value;
} Token;

/* ========== État du lexer ========== */

typedef struct {
    FILE *input;            /* Fichier source */
    int current_char;       /* Caractère courant */
    int line;               /* Ligne courante */
    int column;             /* Colonne courante */
    int token_start_col;    /* Colonne du début du token */
    char buffer[1024];      /* Buffer pour les lexèmes */
    int buf_pos;            /* Position dans le buffer */
    Symbol *symbols;        /* Table des symboles */
    int error_count;        /* Nombre d'erreurs */
} Lexer;

/* ========== Fonctions utilitaires ========== */

static char *strdup_manual(const char *s)
{
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *d = malloc(n);
    if (d) memcpy(d, s, n);
    return d;
}

/* Initialise le lexer */
Lexer *lexer_create(FILE *input)
{
    Lexer *lex = malloc(sizeof(Lexer));
    if (!lex) return NULL;

    lex->input = input;
    lex->line = 1;
    lex->column = 0;
    lex->token_start_col = 1;
    lex->buf_pos = 0;
    lex->buffer[0] = '\0';
    lex->symbols = NULL;
    lex->error_count = 0;

    /* Lire le premier caractère */
    lex->current_char = fgetc(input);
    if (lex->current_char != EOF) {
        lex->column = 1;
    }

    return lex;
}

/* Libère le lexer */
void lexer_destroy(Lexer *lex)
{
    if (!lex) return;
    free_symbols(lex->symbols);
    free(lex);
}

/* Avance d'un caractère */
static void advance(Lexer *lex)
{
    if (lex->current_char == '\n') {
        lex->line++;
        lex->column = 0;
    }
    lex->current_char = fgetc(lex->input);
    lex->column++;
}

/* Regarde le prochain caractère sans avancer */
static int peek(Lexer *lex)
{
    int c = fgetc(lex->input);
    if (c != EOF) {
        ungetc(c, lex->input);
    }
    return c;
}

/* Ajoute un caractère au buffer */
static void buffer_add(Lexer *lex, int c)
{
    if (lex->buf_pos < (int)sizeof(lex->buffer) - 1) {
        lex->buffer[lex->buf_pos++] = (char)c;
        lex->buffer[lex->buf_pos] = '\0';
    }
}

/* Vide le buffer */
static void buffer_clear(Lexer *lex)
{
    lex->buf_pos = 0;
    lex->buffer[0] = '\0';
}

/* Signale une erreur lexicale */
static void lexer_error(Lexer *lex, const char *msg)
{
    fprintf(stderr, "File \"<input>\", line %d, character %d: Erreur lexicale: %s\n",
            lex->line, lex->token_start_col, msg);
    lex->error_count++;
}

/* ========== Automates pour la reconnaissance ========== */

/* États de l'automate pour les nombres */
typedef enum {
    NUM_START,
    NUM_INT,
    NUM_DOT,
    NUM_REAL,
    NUM_ACCEPT_INT,
    NUM_ACCEPT_REAL,
    NUM_ERROR
} NumState;

/* Automate pour reconnaître un nombre (entier ou réel) */
static Token scan_number(Lexer *lex)
{
    Token tok;
    tok.line = lex->line;
    tok.column = lex->token_start_col;
    buffer_clear(lex);

    NumState state = NUM_START;
    int has_dot = 0;

    while (1) {
        switch (state) {
            case NUM_START:
                if (isdigit(lex->current_char)) {
                    buffer_add(lex, lex->current_char);
                    advance(lex);
                    state = NUM_INT;
                } else {
                    state = NUM_ERROR;
                }
                break;

            case NUM_INT:
                if (isdigit(lex->current_char)) {
                    buffer_add(lex, lex->current_char);
                    advance(lex);
                } else if (lex->current_char == '.' && !has_dot) {
                    int next = peek(lex);
                    if (isdigit(next)) {
                        buffer_add(lex, lex->current_char);
                        advance(lex);
                        has_dot = 1;
                        state = NUM_DOT;
                    } else {
                        state = NUM_ACCEPT_INT;
                    }
                } else {
                    state = NUM_ACCEPT_INT;
                }
                break;

            case NUM_DOT:
                if (isdigit(lex->current_char)) {
                    buffer_add(lex, lex->current_char);
                    advance(lex);
                    state = NUM_REAL;
                } else {
                    state = NUM_ERROR;
                }
                break;

            case NUM_REAL:
                if (isdigit(lex->current_char)) {
                    buffer_add(lex, lex->current_char);
                    advance(lex);
                } else {
                    state = NUM_ACCEPT_REAL;
                }
                break;

            case NUM_ACCEPT_INT:
                tok.type = TOK_INT_LIT;
                strcpy(tok.lexeme, lex->buffer);
                tok.value.int_val = atoi(lex->buffer);
                return tok;

            case NUM_ACCEPT_REAL:
                tok.type = TOK_REAL_LIT;
                strcpy(tok.lexeme, lex->buffer);
                tok.value.real_val = atof(lex->buffer);
                return tok;

            case NUM_ERROR:
                tok.type = TOK_ERROR;
                strcpy(tok.lexeme, lex->buffer);
                lexer_error(lex, "Nombre invalide");
                return tok;
        }
    }
}

/* Table des mots-clés */
typedef struct {
    const char *keyword;
    DzTokenType type;
} Keyword;

static const Keyword keywords[] = {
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

/* Cherche si le lexème est un mot-clé */
static DzTokenType lookup_keyword(const char *lexeme)
{
    for (int i = 0; keywords[i].keyword != NULL; i++) {
        if (strcmp(lexeme, keywords[i].keyword) == 0) {
            return keywords[i].type;
        }
    }
    return TOK_ID;
}

/* Automate pour reconnaître un identifiant ou mot-clé */
static Token scan_identifier(Lexer *lex)
{
    Token tok;
    tok.line = lex->line;
    tok.column = lex->token_start_col;
    buffer_clear(lex);

    /* Premier caractère: lettre, _, ou chiffre (pour 3adadi) */
    while (isalnum(lex->current_char) || lex->current_char == '_') {
        buffer_add(lex, lex->current_char);
        advance(lex);
    }

    strcpy(tok.lexeme, lex->buffer);
    tok.type = lookup_keyword(lex->buffer);

    return tok;
}

/* Automate pour reconnaître une chaîne de caractères */
static Token scan_string(Lexer *lex)
{
    Token tok;
    tok.line = lex->line;
    tok.column = lex->token_start_col;
    buffer_clear(lex);

    buffer_add(lex, lex->current_char);  /* " */
    advance(lex);

    while (lex->current_char != EOF && lex->current_char != '"') {
        if (lex->current_char == '\n') {
            lexer_error(lex, "Chaîne non terminée");
            tok.type = TOK_ERROR;
            strcpy(tok.lexeme, lex->buffer);
            return tok;
        }
        if (lex->current_char == '\\') {
            buffer_add(lex, lex->current_char);
            advance(lex);
            if (lex->current_char != EOF) {
                buffer_add(lex, lex->current_char);
                advance(lex);
            }
        } else {
            buffer_add(lex, lex->current_char);
            advance(lex);
        }
    }

    if (lex->current_char == '"') {
        buffer_add(lex, lex->current_char);
        advance(lex);
        tok.type = TOK_STRING_LIT;
    } else {
        lexer_error(lex, "Chaîne non terminée (fin de fichier)");
        tok.type = TOK_ERROR;
    }

    strcpy(tok.lexeme, lex->buffer);
    return tok;
}

/* Automate pour reconnaître un caractère */
static Token scan_char(Lexer *lex)
{
    Token tok;
    tok.line = lex->line;
    tok.column = lex->token_start_col;
    buffer_clear(lex);

    buffer_add(lex, lex->current_char);  /* ' */
    advance(lex);

    if (lex->current_char == '\\') {
        /* Séquence d'échappement */
        buffer_add(lex, lex->current_char);
        advance(lex);
        if (lex->current_char != EOF && lex->current_char != '\n') {
            buffer_add(lex, lex->current_char);
            advance(lex);
        }
    } else if (lex->current_char != '\'' && lex->current_char != '\n' && lex->current_char != EOF) {
        buffer_add(lex, lex->current_char);
        advance(lex);
    }

    if (lex->current_char == '\'') {
        buffer_add(lex, lex->current_char);
        advance(lex);
        tok.type = TOK_CHAR_LIT;
    } else {
        lexer_error(lex, "Caractère non terminé");
        tok.type = TOK_ERROR;
    }

    strcpy(tok.lexeme, lex->buffer);
    return tok;
}

/* Ignore les espaces et les commentaires */
static void skip_whitespace_and_comments(Lexer *lex)
{
    while (1) {
        /* Ignorer les espaces */
        while (lex->current_char != EOF && 
               (lex->current_char == ' ' || lex->current_char == '\t' || 
                lex->current_char == '\r' || lex->current_char == '\n')) {
            advance(lex);
        }

        /* Vérifier les commentaires -- */
        if (lex->current_char == '-') {
            int next = peek(lex);
            if (next == '-') {
                /* Commentaire jusqu'à la fin de la ligne */
                while (lex->current_char != EOF && lex->current_char != '\n') {
                    advance(lex);
                }
                continue;  /* Recommencer pour ignorer les espaces après le commentaire */
            }
        }

        break;
    }
}

/* ========== Fonction principale de scanning ========== */

Token lexer_next_token(Lexer *lex)
{
    Token tok;
    
    skip_whitespace_and_comments(lex);

    lex->token_start_col = lex->column;
    tok.line = lex->line;
    tok.column = lex->column;
    tok.lexeme[0] = '\0';
    tok.value.int_val = 0;

    /* Fin de fichier */
    if (lex->current_char == EOF) {
        tok.type = TOK_EOF;
        strcpy(tok.lexeme, "EOF");
        return tok;
    }

    /* Nombres */
    if (isdigit(lex->current_char)) {
        return scan_number(lex);
    }

    /* Identifiants et mots-clés (commencent par lettre, _, ou 3 pour 3adadi) */
    if (isalpha(lex->current_char) || lex->current_char == '_' ||
        (lex->current_char == '3' && isalpha(peek(lex)))) {
        tok = scan_identifier(lex);
        
        /* Si c'est un identifiant (variable), l'ajouter à la table des symboles */
        if (tok.type == TOK_ID) {
            /* Note: L'insertion dans la table se fait au niveau du parser
               pour avoir le contexte de déclaration */
        }
        return tok;
    }

    /* Chaînes de caractères */
    if (lex->current_char == '"') {
        return scan_string(lex);
    }

    /* Caractères */
    if (lex->current_char == '\'') {
        return scan_char(lex);
    }

    /* Opérateurs et ponctuation */
    int c = lex->current_char;
    advance(lex);

    switch (c) {
        case '+':
            tok.type = TOK_PLUS;
            strcpy(tok.lexeme, "+");
            return tok;
        case '-':
            tok.type = TOK_MINUS;
            strcpy(tok.lexeme, "-");
            return tok;
        case '*':
            tok.type = TOK_MUL;
            strcpy(tok.lexeme, "*");
            return tok;
        case '/':
            tok.type = TOK_DIV;
            strcpy(tok.lexeme, "/");
            return tok;
        case '%':
            tok.type = TOK_MOD;
            strcpy(tok.lexeme, "%");
            return tok;

        case '=':
            if (lex->current_char == '=') {
                advance(lex);
                tok.type = TOK_EQ;
                strcpy(tok.lexeme, "==");
            } else {
                tok.type = TOK_ASSIGN;
                strcpy(tok.lexeme, "=");
            }
            return tok;

        case '!':
            if (lex->current_char == '=') {
                advance(lex);
                tok.type = TOK_NE;
                strcpy(tok.lexeme, "!=");
            } else {
                tok.type = TOK_ERROR;
                strcpy(tok.lexeme, "!");
                lexer_error(lex, "Caractère '!' inattendu (utilisez 'machi' pour la négation)");
            }
            return tok;

        case '<':
            if (lex->current_char == '=') {
                advance(lex);
                tok.type = TOK_LE;
                strcpy(tok.lexeme, "<=");
            } else {
                tok.type = TOK_LT;
                strcpy(tok.lexeme, "<");
            }
            return tok;

        case '>':
            if (lex->current_char == '=') {
                advance(lex);
                tok.type = TOK_GE;
                strcpy(tok.lexeme, ">=");
            } else {
                tok.type = TOK_GT;
                strcpy(tok.lexeme, ">");
            }
            return tok;

        case ';':
            tok.type = TOK_SEMICOLON;
            strcpy(tok.lexeme, ";");
            return tok;
        case ',':
            tok.type = TOK_COMMA;
            strcpy(tok.lexeme, ",");
            return tok;
        case '.':
            tok.type = TOK_DOT;
            strcpy(tok.lexeme, ".");
            return tok;
        case '{':
            tok.type = TOK_LBRACE;
            strcpy(tok.lexeme, "{");
            return tok;
        case '}':
            tok.type = TOK_RBRACE;
            strcpy(tok.lexeme, "}");
            return tok;
        case '(':
            tok.type = TOK_LPAREN;
            strcpy(tok.lexeme, "(");
            return tok;
        case ')':
            tok.type = TOK_RPAREN;
            strcpy(tok.lexeme, ")");
            return tok;
        case '[':
            tok.type = TOK_LBRACKET;
            strcpy(tok.lexeme, "[");
            return tok;
        case ']':
            tok.type = TOK_RBRACKET;
            strcpy(tok.lexeme, "]");
            return tok;

        default:
            tok.type = TOK_ERROR;
            tok.lexeme[0] = (char)c;
            tok.lexeme[1] = '\0';
            lexer_error(lex, "Caractère non reconnu");
            return tok;
    }
}

/* Retourne le nom du type de token */
const char *token_type_name(DzTokenType type)
{
    switch (type) {
        case TOK_EOF:           return "EOF";
        case TOK_ERROR:         return "ERROR";
        case TOK_BARNAMEJ:      return "BARNAMEJ";
        case TOK_STRUCT:        return "STRUCT";
        case TOK_ILA:           return "ILA";
        case TOK_WILA:          return "WILA";
        case TOK_MEN:           return "MEN";
        case TOK_MAD:           return "MAD";
        case TOK_AQRA:          return "AQRA";
        case TOK_KTEB:          return "KTEB";
        case TOK_TYPE_SAHIH:    return "TYPE_SAHIH";
        case TOK_TYPE_3ADADI:   return "TYPE_3ADADI";
        case TOK_TYPE_HARF:     return "TYPE_HARF";
        case TOK_TYPE_KELMA:    return "TYPE_KELMA";
        case TOK_TYPE_BOOL:     return "TYPE_BOOL";
        case TOK_INT_LIT:       return "INT_LIT";
        case TOK_REAL_LIT:      return "REAL_LIT";
        case TOK_STRING_LIT:    return "STRING_LIT";
        case TOK_CHAR_LIT:      return "CHAR_LIT";
        case TOK_BOOL_LIT:      return "BOOL_LIT";
        case TOK_ID:            return "ID";
        case TOK_AND:           return "AND";
        case TOK_OR:            return "OR";
        case TOK_NOT:           return "NOT";
        case TOK_EQ:            return "EQ";
        case TOK_NE:            return "NE";
        case TOK_LE:            return "LE";
        case TOK_GE:            return "GE";
        case TOK_LT:            return "LT";
        case TOK_GT:            return "GT";
        case TOK_PLUS:          return "PLUS";
        case TOK_MINUS:         return "MINUS";
        case TOK_MUL:           return "MUL";
        case TOK_DIV:           return "DIV";
        case TOK_MOD:           return "MOD";
        case TOK_ASSIGN:        return "ASSIGN";
        case TOK_SEMICOLON:     return "SEMICOLON";
        case TOK_COMMA:         return "COMMA";
        case TOK_DOT:           return "DOT";
        case TOK_LBRACE:        return "LBRACE";
        case TOK_RBRACE:        return "RBRACE";
        case TOK_LPAREN:        return "LPAREN";
        case TOK_RPAREN:        return "RPAREN";
        case TOK_LBRACKET:      return "LBRACKET";
        case TOK_RBRACKET:      return "RBRACKET";
        default:                return "UNKNOWN";
    }
}

/* Affiche un token */
void token_print(Token *tok, FILE *out)
{
    if (!out) out = stdout;
    fprintf(out, "%-4d:%-3d %-15s \"%s\"",
            tok->line, tok->column,
            token_type_name(tok->type),
            tok->lexeme);
    
    if (tok->type == TOK_INT_LIT) {
        fprintf(out, " (value: %d)", tok->value.int_val);
    } else if (tok->type == TOK_REAL_LIT) {
        fprintf(out, " (value: %g)", tok->value.real_val);
    }
    fprintf(out, "\n");
}

/* ========== Programme de test ========== */

#ifdef LEXER_MANUAL_MAIN

/* Couleurs ANSI */
#ifdef _WIN32
#include <windows.h>
static void enable_colors_lex(void) {
    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD dwMode = 0;
    GetConsoleMode(hOut, &dwMode);
    SetConsoleMode(hOut, dwMode | 0x0004);
}
#else
static void enable_colors_lex(void) {}
#endif

#define RST "\033[0m"
#define BLD "\033[1m"
#define DM  "\033[2m"
#define RD  "\033[91m"
#define GR  "\033[92m"
#define YL  "\033[93m"
#define BL  "\033[94m"
#define MG  "\033[95m"
#define CY  "\033[96m"
#define WH  "\033[97m"

static const char* get_token_color(DzTokenType type) {
    if (type == TOK_BARNAMEJ || type == TOK_STRUCT) return BLD MG;
    if (type >= TOK_ILA && type <= TOK_KTEB) return BLD CY;
    if (type >= TOK_TYPE_SAHIH && type <= TOK_TYPE_BOOL) return BLD GR;
    if (type >= TOK_INT_LIT && type <= TOK_BOOL_LIT) return YL;
    if (type == TOK_ID) return WH;
    if (type >= TOK_AND && type <= TOK_NOT) return MG;
    if (type >= TOK_EQ && type <= TOK_GT) return BL;
    if (type >= TOK_PLUS && type <= TOK_MOD) return CY;
    if (type == TOK_ERROR) return RD;
    return DM;
}

static void token_print_colored(Token *tok) {
    const char *color = get_token_color(tok->type);
    const char *type_name = token_type_name(tok->type);
    printf(DM "%3d:%-3d " RST "%s%-15s" RST " ", tok->line, tok->column, color, type_name);
    
    /* Afficher le lexème avec couleur appropriée */
    if (tok->type == TOK_STRING_LIT || tok->type == TOK_CHAR_LIT) {
        printf(YL "%s" RST, tok->lexeme);
    } else if (tok->type == TOK_INT_LIT || tok->type == TOK_REAL_LIT) {
        printf(MG "%s" RST, tok->lexeme);
    } else if (tok->type == TOK_ID) {
        printf(WH "%s" RST, tok->lexeme);
    } else {
        printf("%s%s" RST, color, tok->lexeme);
    }
    printf("\n");
}

int main(int argc, char **argv)
{
    enable_colors_lex();
    
    const char *path = (argc >= 2) ? argv[1] : "tests/test.dz";

    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, RD BLD "✗ Erreur: " RST RD "Impossible d'ouvrir: %s\n" RST, path);
        return 1;
    }

    Lexer *lex = lexer_create(f);
    if (!lex) {
        fprintf(stderr, RD BLD "✗ Erreur: " RST RD "Échec création lexer\n" RST);
        fclose(f);
        return 1;
    }

    printf("\n" BLD CY "╔════════════════════════════════════════════════════════════╗\n");
    printf("║" WH "  DzLang Compiler - Analyseur Lexical Manuel                " CY "║\n");
    printf("╚════════════════════════════════════════════════════════════╝" RST "\n\n");
    
    printf(CY "  📄 Fichier: " WH "%s\n\n" RST, path);
    
    printf(BLD WH "  %-8s %-15s %s\n" RST, "Position", "Type", "Lexème");
    printf(DM "  ─────────────────────────────────────────────────────\n" RST);

    Token tok;
    long token_count = 0;

    do {
        tok = lexer_next_token(lex);
        printf("  ");
        token_print_colored(&tok);
        token_count++;
    } while (tok.type != TOK_EOF && tok.type != TOK_ERROR);

    printf(DM "  ─────────────────────────────────────────────────────\n" RST);
    
    printf("\n");
    if (lex->error_count == 0) {
        printf(BLD "\033[42m" WH " ✓ SUCCÈS " RST GR " %ld tokens analysés sans erreur!\n" RST, token_count);
    } else {
        printf(BLD "\033[41m" WH " ✗ ÉCHEC " RST RD " %d erreur(s) détectée(s)\n" RST, lex->error_count);
    }
    printf("\n");

    lexer_destroy(lex);
    fclose(f);

    return lex->error_count > 0 ? 1 : 0;
}

#endif /* LEXER_MANUAL_MAIN */
