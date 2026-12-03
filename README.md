# Gestion des ressources (C + GTK3)

Application en langage C avec une interface graphique GTK3 pour gérer les ressources d'un système de distribution (module « Gestion des ressources »).

### Gestion des ressources:
Ajouter une ressource (ID, nom, stock)
Supprimer une ressource par son ID
Afficher toutes les ressources dans un tableau (ID, Nom, Stock)
Contrôle de l'ID : impossible d'ajouter deux ressources avec le même ID
Messages d'erreur affichés dans la fenêtre
Sauvegarde automatique dans un fichier "ressources.txt" et rechargement au démarrage
liste chaînée : gestion dynamique des ressources, facilitant leur ajout, leur suppression et leur parcours.


### Gestion des bénéficiaires:
Ajout d'un bénéficiaire(ID,nom,localisation)
gestion de la livraison(Activer ou désactiver l'option de livraison)
Suppression d'un bénéficiaire par son id
Contrôle de l'ID : impossible d'ajouter deux ressources avec le même ID
Afficher les bénéficiaires dans un tableau graphique GTK trier par ID
Enregistrer les informations dans le fichier beneficiaires.txt et rechargement au démarrage
Arbre binaire de recherche (ABR) : organisation et recherche des bénéficiaires par ID


### Prérequis:                                                                     
Compilateur gcc
Bibliothèque GTK3

### Exécution:                             
Windows :                             
./ressources.exe
./beneficiaires.exe

# Gestion d'aide : ressources, bénéficiaires, demandes, distribution et statistiques

Application de bureau écrite en **C** avec **GTK 3**. Elle permet de gérer des ressources (stock), des bénéficiaires, des demandes d'aide, l'annulation d'une demande, la distribution (retrait sur place ou livraison par un livreur) et d'afficher des statistiques sous forme de graphiques.

Toutes les données sont stockées dans des fichiers `.txt` (aucune base de données).

---

## Sommaire

1. [Contenu du projet](#1-contenu-du-projet)
2. [Installation et compilation (MSYS2 MinGW64)](#2-installation-et-compilation-msys2-mingw64)
3. [Fichiers de données](#3-fichiers-de-données)
4. [Utilisation pas à pas](#4-utilisation-pas-à-pas)
5. [Description des modules et des fonctions](#5-description-des-modules-et-des-fonctions)
6. [Règles de saisie](#6-règles-de-saisie)
7. [Limites connues](#7-limites-connues)

---

## 1. Contenu du projet

| Fichier | Rôle | Structure de données |
|---|---|---|
| `ressources_gtk.c` | Gestion des ressources et de leur stock | Liste chaînée triée par ID |
| `beneficiaires_gtk.c` | Gestion des bénéficiaires (avec ou sans livraison) | Arbre binaire de recherche |
| `demandes_gtk.c` | Enregistrement des demandes et contrôle du stock | File (premier arrivé, premier servi) |
| `annulation_gtk.c` | Annulation de la demande d'un bénéficiaire choisi (avant distribution) | Liste chaînée |
| `distribution_gtk.c` | Traitement des demandes confirmées : dépôt le plus proche et livreur | Listes chaînées |
| `statistiques_gtk.c` | Statistiques et graphiques en barres | Tableaux triés |
| `villes.txt`, `depots.txt`, `livreurs.txt` | Données de configuration à fournir | Fichiers texte |

Chaque fichier `.c` est un **programme indépendant** avec sa propre fenêtre. Les programmes communiquent entre eux uniquement par les fichiers `.txt`.

---

## 2. Installation et compilation (MSYS2 MinGW64)

### Prérequis

Dans un terminal **MSYS2 MinGW64** :

```bash
pacman -S mingw-w64-x86_64-gcc mingw-w64-x86_64-gtk3 mingw-w64-x86_64-pkg-config
```

### Compilation

Placez-vous dans le dossier du projet (par exemple `C:\Users\Moi\projet` devient `/c/Users/Moi/projet`) :

```bash
cd /c/chemin/vers/ton/projet

gcc ressources_gtk.c     -o ressources     $(pkg-config --cflags --libs gtk+-3.0)
gcc beneficiaires_gtk.c  -o beneficiaires  $(pkg-config --cflags --libs gtk+-3.0)
gcc demandes_gtk.c       -o demandes       $(pkg-config --cflags --libs gtk+-3.0)
gcc annulation_gtk.c     -o annulation     $(pkg-config --cflags --libs gtk+-3.0)
gcc distribution_gtk.c   -o distribution   $(pkg-config --cflags --libs gtk+-3.0)
gcc statistiques_gtk.c   -o stats          $(pkg-config --cflags --libs gtk+-3.0)
```

### Lancement

```bash
./ressources.exe
./beneficiaires.exe
./demandes.exe
./annulation.exe
./distribution.exe
./stats.exe
```

> **Important :** lancez toujours les programmes depuis **le même dossier**. Ils lisent et écrivent les fichiers `.txt` dans le dossier courant.
> Fermez un programme avant de le recompiler, sinon Windows refuse d'écraser le `.exe`.

---

## 3. Fichiers de données

### Fichiers à préparer par l'utilisateur

Ces fichiers sont de la **configuration** : ils doivent exister avant d'utiliser la distribution.

| Fichier | Format d'une ligne | Exemple |
|---|---|---|
| `villes.txt` | `ville` (une par ligne, classées du nord au sud) | `Tunis` |
| `depots.txt` | `id\|ville` | `1\|Tunis` |
| `livreurs.txt` | `id\|nom\|id_depot\|0` | `1\|Ali\|1\|0` |

- `villes.txt` contient les 24 villes de Tunisie (fourni avec le projet). Il alimente la liste déroulante des bénéficiaires.
- Dans `depots.txt`, la ville doit exister dans `villes.txt` (même orthographe, sans accent ; les majuscules n'ont pas d'importance).
- Dans `livreurs.txt`, `id_depot` est l'identifiant d'un dépôt de `depots.txt`. Le dernier nombre est un compteur de livraisons : laissez `0`, le programme le met à jour.
- Pas d'espace autour des `|`, pas de ligne vide au milieu, et **enregistrez le fichier** (Ctrl+S) avant de lancer le programme.

Exemple :

```
depots.txt          livreurs.txt
1|Tunis             1|Ali|1|0
2|Sfax              2|Sami|2|0
3|Gabes             3|Nour|3|0
```

### Fichiers créés automatiquement

| Fichier | Format | Écrit par |
|---|---|---|
| `ressources.txt` | `id\|nom\|stock` | ressources, demandes, annulation |
| `beneficiaires.txt` | `id\|nom\|livraison\|localisation` (`-` si pas de livraison) | beneficiaires |
| `demandes.txt` | `beneficiaire\|ressource\|quantite\|etat` (1 = confirmé, 0 = refusé, 2 = annulé) | demandes, annulation |
| `operations.txt` | `id_beneficiaire\|id_ressource\|quantite` (demandes confirmées en attente de traitement) | demandes, annulation, distribution |
| `distributions.txt` | `beneficiaire\|ressource\|quantite\|livraison\|depot\|livreur` | distribution |

---

## 4. Utilisation pas à pas

1. **Préparer** `villes.txt`, `depots.txt` et `livreurs.txt` (voir section 3).
2. **Ressources** : ajouter chaque ressource avec son ID, son nom et son stock.
3. **Bénéficiaires** : ajouter chaque bénéficiaire. Cocher « Livraison » pour activer la liste des villes et choisir la ville de livraison.
4. **Demandes** : saisir l'ID du bénéficiaire, l'ID de la ressource et la quantité.
   - Stock suffisant : la demande est **confirmée**, le stock diminue et l'opération est notée dans `operations.txt`.
   - Stock insuffisant : la demande est **refusée** et le stock ne change pas.
5. **Annulation** (facultatif, avant la distribution) : ouvrir `annulation`, choisir dans la liste déroulante la demande du bénéficiaire à annuler, puis cliquer sur **« Annuler la demande choisie »**.
   - La quantité est remise dans `ressources.txt`.
   - La demande passe à l'état « Annulé » dans `demandes.txt`.
   - L'opération est retirée de `operations.txt`, elle ne sera donc pas distribuée.
6. **Distribution** : cliquer sur **« Traiter les distributions confirmées »**.
   - Sans livraison : la distribution est enregistrée en « Retrait ».
   - Avec livraison : le dépôt le plus proche de la ville du bénéficiaire est trouvé, puis un livreur de ce dépôt est affecté.
7. **Statistiques** : ouvrir `stats` et cliquer sur **« Actualiser »** pour voir les graphiques.

> Si une distribution reste « en attente », vérifiez : le bénéficiaire existe toujours, sa ville est dans `villes.txt`, `depots.txt` et `livreurs.txt` sont enregistrés et corrects. Les opérations en attente sont conservées dans `operations.txt` et seront retraitées au prochain clic.

---

## 5. Description des modules et des fonctions

### 5.1 `ressources_gtk.c` : gestion des ressources

Liste chaînée de `Ressource` (`id`, `nom`, `stock`), **triée par ID**.

| Fonction | Description |
|---|---|
| `control_id(id)` | Vérifie qu'un ID n'est pas déjà utilisé. Retourne 1 s'il est libre, 0 sinon. |
| `res_ajouter(id, nom, stock)` | Crée une ressource et l'insère à sa place dans la liste triée. Retourne 0 si l'ID existe déjà. |
| `sauvegarder()` | Écrit toute la liste dans `ressources.txt`. |
| `res_supprimer(id)` | Retire la ressource de la liste, libère la mémoire et sauvegarde. Retourne 0 si l'ID est introuvable. |
| `charger()` | Lit `ressources.txt` au démarrage et reconstruit la liste. |
| `afficher()` | Vide puis reconstruit le tableau (ID, Nom, Stock) dans la fenêtre. |
| `on_ajouter()` | Bouton « Ajouter » : lit les champs, vérifie les données (ID > 0, nom de 1 à 49 caractères, stock ≥ 0), ajoute, sauvegarde et rafraîchit. |
| `on_supprimer()` | Bouton « Supprimer (par ID) » : supprime la ressource dont l'ID est saisi. |
| `main()` | Crée la fenêtre, charge les données et lance la boucle GTK. |

### 5.2 `beneficiaires_gtk.c` : gestion des bénéficiaires

Arbre binaire de recherche de `Beneficiaire` (`id`, `nom`, `livraison`, `localisation`) : ID plus petit à gauche, plus grand à droite.

| Fonction | Description |
|---|---|
| `ben_chercher(n, id)` | Cherche un ID dans l'arbre (récursif). Retourne le nœud ou `NULL`. |
| `ben_inserer(n, b)` | Insère un nœud dans l'arbre selon son ID. |
| `ben_ajouter(id, nom, livraison, loc)` | Vérifie que l'ID est libre, crée le nœud et l'insère. Retourne 0 si l'ID existe. |
| `ben_ecrire(n, f)` | Écrit un nœud puis ses sous-arbres dans le fichier. Une localisation vide est écrite `-`. |
| `sauvegarder()` | Écrit tout l'arbre dans `beneficiaires.txt`. |
| `charger()` | Lit `beneficiaires.txt` et reconstruit l'arbre. |
| `copier(b, a)` | Copie les champs d'un bénéficiaire dans un autre. |
| `recopier_sans(n, id)` | Recopie tout l'arbre dans `nouvel_arbre` sauf le nœud à supprimer. |
| `liberer(n)` | Libère toute la mémoire d'un arbre. |
| `ben_supprimer(id)` | Supprime un bénéficiaire (reconstruction de l'arbre sans lui), puis sauvegarde. |
| `cellule(texte, col, lig)` | Ajoute un label dans la grille d'affichage. |
| `remplir(n)` | Parcours gauche, nœud, droite : affiche les bénéficiaires **triés par ID**. |
| `afficher()` | Reconstruit le tableau (ID, Nom, Livraison, Localisation). |
| `on_livraison()` | Active la liste des villes quand « Livraison » est coché, la désactive et la vide sinon. |
| `charger_villes_combo()` | Remplit la liste déroulante avec les villes de `villes.txt`. Retourne le nombre de villes lues. |
| `on_ajouter()` | Vérifie les données (ID > 0, nom valide, pas de `\|`, ville choisie si livraison), ajoute et sauvegarde. |
| `on_supprimer()` | Supprime le bénéficiaire dont l'ID est saisi. |
| `main()` | Crée la fenêtre, charge les villes et les données, lance GTK. |

### 5.3 `demandes_gtk.c` : gestion des demandes

Les demandes sont stockées dans une **file** : la première demande enregistrée est la première affichée (FIFO).

| Fonction | Description |
|---|---|
| `liberer_res()` | Libère la liste des ressources chargée en mémoire. |
| `charger_res()` | Recharge **toujours** `ressources.txt`, pour avoir le stock actuel. |
| `sauvegarder_res()` | Écrit la liste des ressources dans `ressources.txt` (après diminution du stock). |
| `res_trouver(id)` | Retrouve une ressource par son ID. |
| `beneficiaire_nom(id, nom)` | Cherche le bénéficiaire dans `beneficiaires.txt` et copie son nom. Retourne 0 s'il n'existe pas. |
| `enfiler(...)` | Ajoute une demande à la fin de la file. |
| `defiler(out)` | Retire la demande la plus ancienne. Retourne 0 si la file est vide. |
| `vider_file()` | Vide toute la file. |
| `dem_sauvegarder()` | Écrit la file dans `demandes.txt`. |
| `dem_charger()` | Relit `demandes.txt` au démarrage. |
| `afficher()` | Affiche les demandes (bénéficiaire, commande, état : « Confirmé », « Refusé : stock insuffisant » ou « Annulé »). |
| `on_ajouter()` | Relit `demandes.txt`, puis valide la demande : bénéficiaire et ressource existants, stock suffisant ? Si oui, diminue le stock et écrit dans `operations.txt`. Sinon, la demande est refusée. |
| `on_supprimer_tout()` | Supprime toutes les demandes après confirmation. |
| `main()` | Crée la fenêtre et lance GTK. |

### 5.4 `annulation_gtk.c` : annulation d'une demande

Les opérations en attente de `operations.txt` sont rangées dans une **liste chaînée** (dans l'ordre du fichier). L'utilisateur choisit la demande à annuler, donc le bénéficiaire concerné : on peut supprimer un élément à n'importe quelle position, pas seulement le dernier.

| Fonction | Description |
|---|---|
| `liberer_res()`, `charger_res()`, `sauvegarder_res()`, `res_trouver(id)` | Gèrent la liste des ressources (stock actuel relu dans `ressources.txt`). |
| `beneficiaire_nom(id, nom)` | Retrouve le nom d'un bénéficiaire dans `beneficiaires.txt`. Retourne 0 s'il n'existe plus. |
| `liberer_liste()` | Libère toute la liste des opérations. |
| `ajouter_fin(b, r, q)` | Ajoute une opération à la fin de la liste. |
| `charger_liste()` | Relit `operations.txt` et reconstruit la liste. |
| `sauvegarder_liste()` | Réécrit `operations.txt` à partir de la liste. |
| `supprimer_position(pos, out)` | Retire l'opération située à la position choisie (l'élément précédent est relié au suivant). Retourne 0 si la position n'existe pas. |
| `marquer_demande_annulee(nomb, nomr, q)` | Passe la demande confirmée correspondante à l'état 2 (annulé) dans `demandes.txt`. |
| `afficher()` | Affiche les demandes en attente et remplit la liste déroulante de choix. |
| `on_annuler()` | Supprime l'opération choisie, remet le stock, marque la demande annulée et sauvegarde. |
| `on_actualiser()` | Bouton « Actualiser ». |
| `main()` | Crée la fenêtre et lance GTK. |

### 5.5 `distribution_gtk.c` : distribution et livraison

| Fonction | Description |
|---|---|
| `charger_villes()` | Lit `villes.txt` (une ville par ligne, du nord au sud). |
| `egal_ci(a, b)` | Compare deux textes sans tenir compte des majuscules. |
| `ville_rang(nom)` | Retourne la position de la ville dans `villes.txt`, ou -1 si elle est inconnue. |
| `charger_depots()` / `liberer_depots()` | Chargent (`depots.txt`) ou libèrent la liste des dépôts. Un dépôt dont la ville est inconnue est ignoré. |
| `depot_plus_proche(rang, ecart)` | Retourne le dépôt dont la ville est la plus proche (plus petit écart de position dans `villes.txt`). |
| `charger_livreurs()` / `liberer_livreurs()` | Chargent (`livreurs.txt`) ou libèrent la liste des livreurs. |
| `sauvegarder_livreurs()` | Réécrit `livreurs.txt` avec les compteurs de livraisons à jour. |
| `livreur_choisir(id_depot)` | Choisit le livreur du dépôt qui a le moins de livraisons. Si le dépôt n'a aucun livreur, prend n'importe lequel. |
| `ben_info(id, nom, livraison, loc)` | Lit un bénéficiaire dans `beneficiaires.txt` (nom, livraison oui/non, ville). |
| `res_nom(id, nom)` | Retrouve le nom d'une ressource dans `ressources.txt`. |
| `dist_ecrire(...)` | Ajoute une ligne à `distributions.txt`. |
| `traiter_une(b, r, q)` | Traite une opération : retrait sur place, ou recherche du dépôt et du livreur pour une livraison. Retourne 0 si elle doit rester en attente. |
| `traiter_tout(faits, attente)` | Lit `operations.txt`, traite chaque ligne et ne garde que celles qui restent en attente. |
| `cellule()`, `afficher()` | Construisent le tableau (Bénéficiaire, Commande, Mode, Dépôt, Livreur) à partir de `distributions.txt`. |
| `on_traiter()` | Bouton « Traiter les distributions confirmées » : lance `traiter_tout` et affiche un message de bilan. |
| `main()` | Crée la fenêtre et lance GTK. |

### 5.6 `statistiques_gtk.c` : statistiques et graphiques

Les statistiques sont calculées à partir de `distributions.txt` (distributions déjà traitées).

| Fonction | Description |
|---|---|
| `ajouter_stat(t, n, nom, qte)` | Ajoute une quantité au total d'une ressource ou d'un bénéficiaire (crée l'élément s'il n'existe pas). |
| `comparer(a, b)` | Fonction de comparaison pour trier par quantité décroissante (`qsort`). |
| `calculer()` | Relit `distributions.txt`, calcule les totaux par ressource et par bénéficiaire, trie, calcule la moyenne par bénéficiaire. |
| `dessiner_barres(...)` | Dessine un graphique en barres horizontales avec Cairo (top 5). Les barres au-dessus du seuil sont en orange. |
| `dessiner_res()` | Graphique des ressources les plus commandées (la première en orange). |
| `dessiner_ben()` | Graphique des quantités par bénéficiaire (orange = au-dessus de la moyenne). |
| `actualiser()` | Recalcule les statistiques, met à jour les textes et redessine les graphiques. |
| `on_actualiser()` | Bouton « Actualiser ». |
| `main()` | Crée la fenêtre avec les deux graphiques. |

---

## 6. Règles de saisie

- Les ID sont des **entiers strictement positifs** et **uniques** (ressources et bénéficiaires).
- Les noms contiennent entre 1 et 49 caractères. **N'utilisez jamais le caractère `|`** : il sert de séparateur dans les fichiers.
- Le stock et les quantités sont des entiers (le stock peut valoir 0, une quantité de demande doit être supérieure à 0).
- La ville de livraison se **choisit dans la liste** : elle est obligatoire quand « Livraison » est coché.

---

## 7. Limites connues

- **Distance approchée** : le « dépôt le plus proche » est déterminé par la position des villes dans `villes.txt` (classées du nord au sud), pas par une vraie distance en kilomètres.
- **Pas de gestion du temps** : la distribution n'enregistre ni heure de départ ni heure d'arrivée. Le livreur est choisi selon son nombre de livraisons.
- **Noms regroupés** : les statistiques regroupent les bénéficiaires et les ressources par nom, car `distributions.txt` stocke les noms et non les ID.
- **Module ressources** : il garde la liste en mémoire. Si vous le laissez ouvert pendant que le module demandes diminue le stock, une sauvegarde depuis la fenêtre ressources écrasera ces changements. Fermez-le et rouvrez-le avant de modifier les ressources.
- **Annulation** : seules les demandes pas encore distribuées peuvent être annulées (une opération traitée par la distribution quitte `operations.txt`). Cliquez sur « Actualiser » avant d'annuler si un autre module tourne en même temps.
- **Suppression d'un bénéficiaire** : les distributions déjà enregistrées gardent son nom ; une opération en attente d'un bénéficiaire supprimé n'est jamais traitée.