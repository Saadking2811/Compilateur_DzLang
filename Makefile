# Makefile pour le compilateur DzLang
# Mini-Projet de Compilation - 2SIL

CC = gcc
CFLAGS = -Wall -Wextra -g -I./src
LDFLAGS = -lfl

# Répertoires
SRC_DIR = src
BUILD_DIR = build
BIN_DIR = bin

# Fichiers sources
COMMON_SRCS = $(SRC_DIR)/symbolsTable.c $(SRC_DIR)/quadruples.c

# Cibles
.PHONY: all clean flex bison manual test

all: $(BIN_DIR)/lexer_test $(BIN_DIR)/lexer_manual $(BIN_DIR)/parser_manual

# Créer les répertoires
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BIN_DIR):
	@mkdir -p $(BIN_DIR)

# ===== Analyseur Lexical avec Flex =====
$(BUILD_DIR)/lex.yy.c: $(SRC_DIR)/analyse_lexicale.l | $(BUILD_DIR)
	flex -o $@ $<

$(BIN_DIR)/lexer_test: $(SRC_DIR)/lexer_test.c $(BUILD_DIR)/lex.yy.c $(COMMON_SRCS) | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# ===== Analyseur Lexical Manuel =====
$(BIN_DIR)/lexer_manual: $(SRC_DIR)/lexer_manual.c $(COMMON_SRCS) | $(BIN_DIR)
	$(CC) $(CFLAGS) -DLEXER_MANUAL_MAIN -o $@ $^

# ===== Analyseur Syntaxique Manuel =====
$(BIN_DIR)/parser_manual: $(SRC_DIR)/parser_manual.c $(COMMON_SRCS) | $(BIN_DIR)
	$(CC) $(CFLAGS) -DPARSER_MANUAL_MAIN -o $@ $^

# ===== Analyseur Syntaxique avec Bison =====
$(BUILD_DIR)/parser.tab.c $(BUILD_DIR)/parser.tab.h: $(SRC_DIR)/parser.y | $(BUILD_DIR)
	bison -d -o $(BUILD_DIR)/parser.tab.c $<

# Compilateur complet avec Flex + Bison
$(BIN_DIR)/dzlang: $(BUILD_DIR)/parser.tab.c $(BUILD_DIR)/lex.yy.c $(COMMON_SRCS) $(SRC_DIR)/main.c | $(BIN_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# ===== Raccourcis =====
flex: $(BIN_DIR)/lexer_test

manual-lexer: $(BIN_DIR)/lexer_manual

manual-parser: $(BIN_DIR)/parser_manual

bison: $(BIN_DIR)/dzlang

# ===== Tests =====
test: all
	@echo "=== Test du Lexer Flex ==="
	$(BIN_DIR)/lexer_test tests/test.dz
	@echo ""
	@echo "=== Test du Lexer Manuel ==="
	$(BIN_DIR)/lexer_manual tests/test.dz
	@echo ""
	@echo "=== Test du Parser Manuel ==="
	$(BIN_DIR)/parser_manual tests/test.dz

test-lexer: $(BIN_DIR)/lexer_test $(BIN_DIR)/lexer_manual
	@echo "=== Test Lexer Flex ==="
	$(BIN_DIR)/lexer_test tests/test.dz
	@echo ""
	@echo "=== Test Lexer Manuel ==="
	$(BIN_DIR)/lexer_manual tests/test.dz

test-parser: $(BIN_DIR)/parser_manual
	@echo "=== Test Parser Manuel ==="
	$(BIN_DIR)/parser_manual tests/test.dz

# ===== Nettoyage =====
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
	rm -f $(SRC_DIR)/lex.yy.c $(SRC_DIR)/parser.tab.c $(SRC_DIR)/parser.tab.h

# ===== Aide =====
help:
	@echo "Makefile pour le compilateur DzLang"
	@echo ""
	@echo "Cibles disponibles:"
	@echo "  all           - Compile tous les exécutables"
	@echo "  flex          - Compile le lexer avec Flex"
	@echo "  manual-lexer  - Compile le lexer manuel"
	@echo "  manual-parser - Compile le parser manuel"
	@echo "  bison         - Compile avec Flex+Bison (nécessite main.c)"
	@echo "  test          - Lance tous les tests"
	@echo "  test-lexer    - Teste les analyseurs lexicaux"
	@echo "  test-parser   - Teste l'analyseur syntaxique manuel"
	@echo "  clean         - Nettoie les fichiers générés"
	@echo "  help          - Affiche cette aide"
