# Mini Projet de Compilation

---

## Objectif du Projet

Le but de ce projet est d’implémenter un **mini-compilateur** réalisant les différentes phases de la compilation, à savoir :

- l’analyse lexicale,
- l’analyse syntaxique et sémantique.

Le projet inclut également :

- la gestion de la table des symboles,
- le traitement des erreurs,
- la génération de code intermédiaire.

Il est demandé de définir un **langage propre (personnalisé)** sur lequel portera l’ensemble du projet.

---

## Spécifications du Langage

La définition du langage doit comporter au minimum les aspects suivants :

- Structure générale du programme.
- Gestion des commentaires.
- Déclaration des variables simples et structurées (incluant les tableaux).
- Définition des types (appellation, plage de valeurs, etc.).
- Instructions de base :

  - affectation,
  - conditions,
  - boucles,
  - entrée / sortie.

- Opérateurs :

  - logiques,
  - arithmétiques,
  - de comparaison.

- Règles de priorités et d’associativité.

---

## Étapes de Réalisation

### 1. Analyse Lexicale

L’objectif est d’associer chaque mot du code source à sa **catégorie lexicale**.

Deux approches sont demandées :

- **Implémentation manuelle (en C)**
  Implémenter les transformations (expressions régulières vers automates finis déterministes) pour un sous-ensemble des instructions du langage.

- **Implémentation à l’aide d’un outil (FLEX)**
  Définir les entités lexicales à l’aide d’expressions régulières et générer automatiquement l’analyseur lexical pour l’ensemble du langage.

---

### 2. Analyse Syntaxique

Cette phase consiste à transformer la grammaire du langage en **tables d’analyse** afin de générer un **arbre syntaxique**.

Deux implémentations sont requises :

- **Implémentation manuelle (en C)**
  Sélectionner une méthode d’analyse (descendante ou ascendante) et générer les tables d’analyse pour un sous-ensemble de la grammaire.

- **Implémentation à l’aide d’un outil (BISON)**
  Généraliser l’analyseur syntaxique à l’ensemble de la grammaire en utilisant BISON (analyseur ascendant LALR).
  La gestion des règles de priorité et d’associativité est obligatoire pour résoudre les conflits.

---

### 3. Analyse Sémantique

Les routines sémantiques doivent être associées aux règles de production dans le fichier **BISON**.

Cette phase doit permettre :

- la vérification de la cohérence sémantique du programme,
- l’affichage des erreurs sémantiques telles que :

  - types incompatibles,
  - variables non déclarées,
  - redéfinitions interdites.

---

### 4. Génération de Code Intermédiaire

Le code source doit être transformé en **instructions élémentaires** proches du code objet.

- La génération du code intermédiaire doit être basée sur le format des **quadruplets**.

---

## Contraintes Techniques

### Table des Symboles (TDS)

- La table des symboles doit être créée lors de l’analyse lexicale.
- Elle doit être mise à jour tout au long des différentes phases de compilation.
- Elle doit regrouper :

  - les variables simples,
  - les structures,
  - les tableaux,
  - les constantes,
    avec toutes les informations nécessaires (type, portée, valeur, etc.).

- Des procédures de **recherche** et **d’insertion** doivent être implémentées.

---

### Gestion des Erreurs

- Les erreurs lexicales et syntaxiques doivent être signalées de manière précise.
- Chaque message d’erreur doit indiquer :

  - la nature de l’erreur,
  - sa localisation exacte dans le code source.

Le format imposé pour l’affichage des erreurs est le suivant :

```
File "Test", line 4, character 56: syntax error
```

---

## Projet Académique — Compilation
