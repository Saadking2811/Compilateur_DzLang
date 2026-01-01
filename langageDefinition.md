# Projet de Compilation — DzLang

**Thème :** Proposition du langage DzLang
**Extension de fichiers :** `.dz`

---

## 1. Introduction

Le langage **DzLang** est un langage de programmation innovant qui intègre le dialecte algérien (darija) dans sa syntaxe, offrant ainsi une approche culturellement adaptée à la programmation. Ce langage vise à rendre la programmation plus accessible aux développeurs algériens tout en respectant les standards techniques modernes.

Les fichiers sources utilisent l’extension **.dz** pour une identification claire du langage.

---

## 2. Structure générale du programme

### Extrait de code

```dz
barnamej NomDuProgramme
{

} -- kodha
```

- Le programme principal commence par le mot clé **`barnamej`** suivi par le nom du programme.
- Le code source du programme doit être écrit entre les accolades `{}`.
- Le nom du programme doit respecter les règles d’identification standard.

---

## 3. Les commentaires

### Extrait de code

```dz
-- hadhi ta3lika (ceci est un commentaire)
-- kol chay ba3d -- mayetqrash
```

- Les commentaires doivent commencer avec le caractère `--`.
- Tout ce qui suit `--` sur la même ligne est considéré comme commentaire.

---

## 4. Déclaration des variables

### 4.1 Variables simples

| Type         | Description                   | Signification                           |
| ------------ | ----------------------------- | --------------------------------------- |
| `sahih`      | Variable entière              | de _sahih_ = correct / entier           |
| `3adadi`     | Variable réelle               | de _3adad_ = nombre                     |
| `harf`       | Variable caractère            | de _harf_ = lettre                      |
| `kelma`      | Variable chaîne de caractères | de _kelma_ = mot                        |
| `sa7_ghalat` | Variable booléenne            | valeurs : `sa7` (vrai), `ghalat` (faux) |

#### Exemple

```dz
sahih x;        -- variable entière
3adadi y;       -- variable réelle
harf c;         -- variable caractère
kelma nom;      -- variable chaîne de caractères
sa7_ghalat ok;  -- variable booléenne {sa7, ghalat}
```

---

### 4.2 Variables structurées

#### Déclaration de structure

```dz
struct NomStructure {
    sahih 3omr;
    kelma ism;
    3adadi mo3adal;
}
```

#### Déclaration et accès

```dz
-- Déclaration de la variable
NomStructure taleb;

-- Accès aux attributs
taleb.3omr;
taleb.ism;
```

---

### 4.3 Les tableaux

#### Déclaration

```dz
sahih[10] arqam;   -- tableau de 10 entiers
kelma[5] asma2;    -- tableau de 5 chaînes
```

#### Accès aux éléments

```dz
arqam[0] = 15;
asma2[2] = "Ahmed";
```

- La taille du tableau doit être un entier positif.
- L’indexation commence à `0`.
- L’indice doit être compris entre `0` et `taille - 1`.

---

## 5. Instructions de base

### 5.1 Affectation

```dz
x = 10;
nom = "Saad";
resultat = a + b;
```

---

### 5.2 Structures conditionnelles

#### Structure if-else (`ila` - `wila`)

```dz
ila (condition) {
    -- kodha
} wila {
    -- kodha akhra
}
```

#### Exemple

```dz
ila (x > 5) {
    kteb("x kbir");
}
```

- `ila` : si
- `wila` : sinon (ou bien)
- La condition doit être une expression booléenne.
- Les blocs peuvent être imbriqués.

---

### 5.3 Les boucles

#### 5.3.1 Boucle for (`men`)

```dz
-- Boucle croissante
men (i = 0, 10, 1) {
    kteb(i);
}

-- Boucle décroissante
men (i = 10, 0, -1) {
    kteb(i);
}
```

- `men` : pour / depuis

---

#### 5.3.2 Boucle while (`mad`)

```dz
mad (condition) {
    -- kodha
}

-- Exemple
mad (i < 10) {
    kteb(i);
    i = i + 1;
}
```

- `mad` : tant que

---

### 5.4 Entrée / Sortie

```dz
-- Lecture
aqra(variable);

-- Écriture
kteb(expression);
kteb("marhaba bikom");
```

- `aqra` : lire
- `kteb` : écrire

---

## 6. Opérateurs

### 6.1 Opérateurs logiques

- `w` : ET logique (_wa_)
- `wala` : OU logique
- `machi` : NON logique

### 6.2 Opérateurs arithmétiques

- `+` : Addition (_zid_)
- `-` : Soustraction (_na9es_)
- `*` : Multiplication (_darb_)
- `/` : Division
- `%` : Modulo (_ba9i_)

### 6.3 Opérateurs de comparaison

- `==` : Égalité (_nafs_)
- `<` : Inférieur (_agher_)
- `>` : Supérieur (_akbar_)
- `>=` : Supérieur ou égal
- `<=` : Inférieur ou égal
- `!=` : Différent (_machi nafs_)

---

## 7. Priorités et règles d’associativité

### Ordre de priorité

1. Parenthèses `( )`
2. Négation logique `machi`
3. Multiplication, Division, Modulo `* / %`
4. Addition, Soustraction `+ -`
5. Opérateurs de comparaison `== != < > <= >=`
6. ET logique `w`
7. OU logique `wala`

### Associativité

- Associativité à gauche pour : `+`, `-`, `*`, `/`, `w`, `wala`.
- Les parenthèses peuvent être utilisées pour modifier l’ordre d’évaluation.

---

## 8. Exemples de programmes

### 8.1 Programme simple — Calcul de la somme

```dz
barnamej HisabJam3
{
    sahih a, b, jam3;

    kteb("odkhol raqam lowel: ");
    aqra(a);
    kteb("odkhol raqam thani: ");
    aqra(b);

    jam3 = a + b;
    kteb("jam3 houwa: ");
    kteb(jam3);
}
```

---

### 8.2 Programme avec boucles — Table de multiplication

```dz
barnamej JadwalDarb
{
    sahih raqam, i, natiija;

    kteb("odkhol raqam: ");
    aqra(raqam);

    men (i = 1, 10, 1) {
        natiija = raqam * i;
        kteb(raqam);
        kteb(" * ");
        kteb(i);
        kteb(" = ");
        kteb(natiija);
    }
}
```

---

## 9. Gestion d’erreurs — _Tassihel Akhta2_

Le compilateur **DzLang** génère des messages d’erreur au format suivant :

```
File "Test.dz", line 4, character 56: syntax error
```

### Types d’erreurs possibles (_El akhta2 momken tkoun_)

- **Erreurs lexicales** (_Akhta2 fi qira2at el kalimat_)
  Caractères non reconnus (_7orouf machi ma3roufin_).

- **Erreurs syntaxiques** (_Akhta2 fi tarkeeb_)
  Structure incorrecte (_bina machi sa7i7a_).

- **Erreurs sémantiques** (_Akhta2 fi el ma3na_)
  Types incompatibles, variables non déclarées (_anwa3 machi mutawafiqa, motaghayyirat machi mo3arrafa_).

---
