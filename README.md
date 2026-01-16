# 🇩🇿 DzLang Compiler

**Mini-Projet de Compilation - 2ème année SIL**

Un compilateur pour **DzLang**, un langage de programmation innovant intégrant le dialecte algérien (darija) dans sa syntaxe.

---

## 📁 Structure du Projet

```
Mini-Compiler/
├── src/
│   ├── analyse_lexicale.l    # Analyseur lexical (Flex)
│   ├── analyse_lexicale.h    # Header pour le lexer Flex
│   ├── lexer_manual.c        # Analyseur lexical manuel (AFD)
│   ├── lexer_test.c          # Programme de test du lexer Flex
│   ├── parser.y              # Analyseur syntaxique (Bison)
│   ├── parser_manual.c       # Analyseur syntaxique manuel (LL1)
│   ├── symbolsTable.c/h      # Table des symboles
│   ├── quadruples.c/h        # Génération de code intermédiaire
│   └── main.c                # Point d'entrée du compilateur
├── tests/
│   └── test.dz               # Fichier de test DzLang
├── langageDefinition.md      # Spécification du langage
├── projetCompile.md          # Cahier des charges
├── Makefile                  # Script de compilation
└── README.md                 # Ce fichier
```

---

## 🛠️ Compilation

### Prérequis
- GCC (compilateur C)
- Flex (générateur d'analyseur lexical)
- Bison (générateur d'analyseur syntaxique)

### Commandes Make

```bash
# Compiler tous les exécutables
make all

# Compiler uniquement le lexer Flex
make flex

# Compiler le lexer manuel
make manual-lexer

# Compiler le parser manuel
make manual-parser

# Compiler le compilateur complet (Flex + Bison)
make bison

# Nettoyer les fichiers générés
make clean

# Afficher l'aide
make help
```

---

## 🚀 Utilisation

### Analyseur Lexical (Flex)
```bash
./bin/lexer_test tests/test.dz
```

### Analyseur Lexical Manuel
```bash
./bin/lexer_manual tests/test.dz
```

### Analyseur Syntaxique Manuel
```bash
./bin/parser_manual tests/test.dz
```

### Compilateur Complet
```bash
./bin/dzlang tests/test.dz
./bin/dzlang -v program.dz    # Mode verbeux
```

---

## 📖 Syntaxe du Langage DzLang

### Structure du Programme
```dz
barnamej NomDuProgramme
{
    -- Déclarations
    -- Instructions
}
```

### Types de Données
| Type | Description | Exemple |
|------|-------------|---------|
| `sahih` | Entier | `sahih x;` |
| `3adadi` | Réel | `3adadi y;` |
| `harf` | Caractère | `harf c;` |
| `kelma` | Chaîne | `kelma nom;` |
| `sa7_ghalat` | Booléen | `sa7_ghalat ok;` |

### Instructions de Contrôle

#### Condition (ila/wila)
```dz
ila (condition) {
    -- si vrai
} wila {
    -- sinon
}
```

#### Boucle while (mad)
```dz
mad (condition) {
    -- tant que vrai
}
```

#### Boucle for (men)
```dz
men (i = 0, 10, 1) {
    -- de 0 à 10, pas de 1
}
```

### Entrée/Sortie
```dz
aqra(variable);      -- Lecture
kteb(expression);    -- Écriture
```

### Opérateurs
- **Logiques**: `w` (ET), `wala` (OU), `machi` (NON)
- **Arithmétiques**: `+`, `-`, `*`, `/`, `%`
- **Comparaison**: `==`, `!=`, `<`, `>`, `<=`, `>=`

---

## 📝 Exemple de Programme

```dz
barnamej CalculSomme
{
    sahih a, b, somme;
    
    kteb("Entrez deux nombres:");
    aqra(a);
    aqra(b);
    
    somme = a + b;
    
    ila (somme > 100) {
        kteb("Grande somme!");
    } wila {
        kteb("Petite somme");
    }
    
    kteb("Résultat:");
    kteb(somme);
}
```

---

## 📊 Phases du Compilateur

### 1. Analyse Lexicale
- **Flex**: Implémentation complète pour tout le langage
- **Manuelle**: Automates finis déterministes (AFD) pour un sous-ensemble

### 2. Analyse Syntaxique
- **Bison**: Grammaire LALR avec gestion des priorités
- **Manuelle**: Analyse descendante récursive (LL(1))

### 3. Analyse Sémantique
- Vérification des types
- Détection des variables non déclarées
- Détection des redéfinitions

### 4. Génération de Code Intermédiaire
- Format quadruplets: `(opérateur, arg1, arg2, résultat)`
- Exemple: `(ADD, a, b, t1)` pour `t1 = a + b`

---

## 📋 Livrables

| Composant | Fichier | Statut |
|-----------|---------|--------|
| Définition du langage | `langageDefinition.md` | ✅ |
| Lexer Flex | `analyse_lexicale.l` | ✅ |
| Lexer Manuel | `lexer_manual.c` | ✅ |
| Table des symboles | `symbolsTable.c/h` | ✅ |
| Parser Bison | `parser.y` | ✅ |
| Parser Manuel | `parser_manual.c` | ✅ |
| Quadruplets | `quadruples.c/h` | ✅ |

---

## 👥 Auteurs

Projet réalisé dans le cadre du module **Outils de Génie Logiciel (OGL)**  
2ème année SIL - USTHB

---

## 📄 Licence

Projet académique - Usage éducatif uniquement.
