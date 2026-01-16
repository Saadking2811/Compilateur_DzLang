%option noyywrap
%option yylineno
%option nounput
%option noinput

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbolsTable.h"

// Local strdup to set optional values on symbols
static char *lex_strdup(const char *s)
{
	if (!s)
		return NULL;
	size_t n = strlen(s) + 1;
	char *d = (char *)malloc(n);
	if (d)
		memcpy(d, s, n);
	return d;
}

int yycolumn = 1;


enum {
	T_BARNAMEJ = 256,
	T_STRUCT,
	T_ILA,
	T_WILA,
	T_MEN,
	T_MAD,
	T_AQRA,
	T_KTEB,

	T_TYPE,
	T_ID,
	T_INT,
	T_REAL,
	T_STRING,
	T_CHAR,
	T_BOOL,

	T_AND,
	T_OR,
	T_NOT,
	T_EQ,
	T_NE,
	T_GE,
	T_LE
};

static Symbol *g_symbols = NULL;


static const char *g_decl_type = NULL;
static int g_decl_active = 0;
static int g_array_mode = 0;
static int g_array_size = 0;

// For struct type definitions: after 'struct' the next ID is the struct name.
static int g_expect_struct_name = 0;

// Optional initializer inside declaration: sahih x = 10;
static Symbol *g_last_decl_symbol = NULL;
static int g_expect_init_value = 0;

static void advance_col(void)
{
	yycolumn += yyleng;
}

static void start_decl(const char *type)
{
	g_decl_type = type;
	g_decl_active = 1;
	g_array_mode = 0;
	g_array_size = 0;
}

static void finish_decl(void)
{
	g_decl_type = NULL;
	g_decl_active = 0;
	g_array_mode = 0;
	g_array_size = 0;
	g_last_decl_symbol = NULL;
	g_expect_init_value = 0;
}

static void maybe_insert_id(const char *id, int line, int col)
{
	if (!g_decl_active || !g_decl_type || !id)
		return;

	const char *categorie = g_array_mode ? "tableau" : "variable";
	int taille = g_array_mode ? g_array_size : 0;
	insert_symbol(&g_symbols, id, g_decl_type, categorie, taille, NULL, line, col);
	g_last_decl_symbol = find_symbol(g_symbols, id);

	g_array_mode = 0;
	g_array_size = 0;
	g_expect_init_value = 0;
}

static void maybe_set_last_value(const char *val)
{
	if (!g_expect_init_value)
		return;
	if (!g_last_decl_symbol)
		return;
	if (g_last_decl_symbol->valeur)
	{
		free(g_last_decl_symbol->valeur);
		g_last_decl_symbol->valeur = NULL;
	}
	g_last_decl_symbol->valeur = lex_strdup(val);
	g_expect_init_value = 0;
}

static void lex_error(const char *msg)
{
	fprintf(stderr,
			"File \"<input>\", line %d, character %d: %s (token: %s)\n",
			yylineno,
			yycolumn,
			msg,
			yytext);
}

Symbol *dz_get_symbols(void) { return g_symbols; }
void dz_print_symbols(FILE *out) { display_symbols(g_symbols, out); }
%}

DIGIT   [0-9]
IDCHAR  [A-Za-z_0-9]
ID      {IDCHAR}({IDCHAR})*
INT     {DIGIT}+
REAL    {DIGIT}+\.{DIGIT}+
WS      [ \t\r]+

%%

{WS}                    { advance_col(); }
\n                      { yycolumn = 1; }

"--"[^\n]*              { advance_col(); /* comment */ }

"barnamej"              { advance_col(); return T_BARNAMEJ; }
"struct"                { g_expect_struct_name = 1; advance_col(); return T_STRUCT; }
"ila"                   { advance_col(); return T_ILA; }
"wila"                  { advance_col(); return T_WILA; }
"men"                   { advance_col(); return T_MEN; }
"mad"                   { advance_col(); return T_MAD; }
"aqra"                  { advance_col(); return T_AQRA; }
"kteb"                  { advance_col(); return T_KTEB; }

"sahih"                 { start_decl("sahih"); advance_col(); return T_TYPE; }
"3adadi"                { start_decl("3adadi"); advance_col(); return T_TYPE; }
"harf"                  { start_decl("harf"); advance_col(); return T_TYPE; }
"kelma"                 { start_decl("kelma"); advance_col(); return T_TYPE; }
"sa7_ghalat"            { start_decl("sa7_ghalat"); advance_col(); return T_TYPE; }

"sa7"                   { advance_col(); return T_BOOL; }
"ghalat"                { advance_col(); return T_BOOL; }

"wala"                  { advance_col(); return T_OR; }
"w"                     { advance_col(); return T_AND; }
"machi"                 { advance_col(); return T_NOT; }

"=="                    { advance_col(); return T_EQ; }
"!="                    { advance_col(); return T_NE; }
">="                    { advance_col(); return T_GE; }
"<="                    { advance_col(); return T_LE; }

\"([^\"\\]|\\.)*\"      { advance_col(); return T_STRING; }
\'([^'\\]|\\.)*\'       { advance_col(); return T_CHAR; }

\"([^\"\\\n]|\\.)*\n    {
	lex_error("unterminated string literal");
	yycolumn = 1;
}

\'([^'\\\n]|\\.)*\n     {
	lex_error("unterminated char literal");
	yycolumn = 1;
}

{REAL}                   { advance_col(); return T_REAL; }

{INT}                    {
							if (g_decl_active && g_array_mode && g_array_size == 0)
								g_array_size = atoi(yytext);
						if (g_expect_init_value)
							maybe_set_last_value(yytext);
							advance_col();
							return T_INT;
						 }

{ID}                     {
							int line = yylineno;
							int col = yycolumn;

						if (g_expect_struct_name)
						{
							insert_symbol(&g_symbols, yytext, "struct", "structure", 0, NULL, line, col);
							g_expect_struct_name = 0;
							advance_col();
							return T_ID;
						}

						// If this identifier is a known struct type name, treat it as a type.
						if (!g_decl_active)
						{
							Symbol *s = find_symbol(g_symbols, yytext);
							if (s && s->categorie && strcmp(s->categorie, "structure") == 0)
							{
								start_decl(yytext);
								advance_col();
								return T_TYPE;
							}
						}

							advance_col();
							maybe_insert_id(yytext, line, col);
						if (g_expect_init_value)
							maybe_set_last_value(yytext);
							return T_ID;
						 }

"{"                      { advance_col(); return '{'; }
"}"                      { advance_col(); return '}'; }
"("                      { advance_col(); return '('; }
")"                      { advance_col(); return ')'; }
"["                      { g_array_mode = 1; g_array_size = 0; advance_col(); return '['; }
"]"                      { advance_col(); return ']'; }
";"                      { advance_col(); finish_decl(); return ';'; }
","                      { advance_col(); return ','; }
"."                      { advance_col(); return '.'; }
"="                      {
						if (g_decl_active && g_last_decl_symbol)
							g_expect_init_value = 1;
						advance_col();
						return '=';
					 }

"+"                      { advance_col(); return '+'; }
"-"                      { advance_col(); return '-'; }
"*"                      { advance_col(); return '*'; }
"/"                      { advance_col(); return '/'; }
"%"                      { advance_col(); return '%'; }

">"                      { advance_col(); return '>'; }
"<"                      { advance_col(); return '<'; }

.                        { lex_error("lexical error"); advance_col(); }

%%

