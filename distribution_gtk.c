#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define F_OPS    "operations.txt"      // b|r|q   (ecrit par le module demandes)
#define F_BEN    "beneficiaires.txt"   // id|nom|livraison|localisation
#define F_RES    "ressources.txt"      // id|nom|stock
#define F_DEPOTS "depots.txt"          // id|ville
#define F_LIVR   "livreurs.txt"        // id|nom|id_depot|nb_livraisons (0 au debut)
#define F_DIST   "distributions.txt"   // historique des distributions traitees


/* =====================================================
   VILLES (fichier villes.txt)
   ===================================================== */

#define F_VILLES "villes.txt"          // une ville par ligne, rangee du nord au sud

char villes[100][50];
int nb_villes = 0;

void charger_villes(void){
    nb_villes = 0;
    FILE *f = fopen(F_VILLES, "r");
    if(f == NULL) return;
    char ligne[200], nom[50];
    while(nb_villes < 100 && fgets(ligne, sizeof(ligne), f)){
        if(sscanf(ligne, "%49[^|\r\n]", nom) == 1){
            strcpy(villes[nb_villes], nom);
            nb_villes++;
        }
    }
    fclose(f);
}

/// comparaison sans tenir compte des majuscules
int egal_ci(const char *a, const char *b){
    while(*a && *b){
        if(tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        a++;
        b++;
    }
    return *a == *b;
}

/// position (rang) de la ville dans villes.txt, ou -1 si elle n'existe pas
int ville_rang(const char *nom){
    for(int i = 0; i < nb_villes; i++){
        if(egal_ci(villes[i], nom)) return i;
    }
    return -1;
}

/* =====================================================
   DEPOTS
   ===================================================== */

typedef struct Depot{
    int id;
    char nom[50];            // ville du depot
    int rang;                // position de la ville dans villes.txt
    struct Depot *next;
}Depot;

Depot *tete_depots = NULL;

void liberer_depots(void){
    while(tete_depots){
        Depot *p = tete_depots;
        tete_depots = tete_depots->next;
        free(p);
    }
}

void charger_depots(void){
    liberer_depots();
    FILE *f = fopen(F_DEPOTS, "r");
    if(f == NULL) return;
    char ligne[200], nom[50];
    int id, rang;
    while(fgets(ligne, sizeof(ligne), f)){
        if(sscanf(ligne, "%d|%49[^|\r\n]", &id, nom) == 2 && (rang = ville_rang(nom)) >= 0){
            Depot *d = malloc(sizeof(Depot));
            d->id = id;
            strcpy(d->nom, nom);
            d->rang = rang;
            d->next = tete_depots;
            tete_depots = d;
        }
    }
    fclose(f);
}

/// depot dont la ville est la plus proche (en nombre de villes d'ecart) ; l'ecart est copie dans *ecart
Depot *depot_plus_proche(int rang, int *ecart){
    Depot *best = NULL;
    int emin = 0;
    for(Depot *d = tete_depots; d; d = d->next){
        int e = abs(rang - d->rang);
        if(best == NULL || e < emin){
            best = d;
            emin = e;
        }
    }
    if(best) *ecart = emin;
    return best;
}

/* =====================================================
   LIVREURS
   ===================================================== */

typedef struct Livreur{
    int id;
    char nom[50];
    int depot;
    long dispo;              // nombre de livraisons deja affectees a ce livreur
    struct Livreur *next;
}Livreur;

Livreur *tete_livreurs = NULL;

void liberer_livreurs(void){
    while(tete_livreurs){
        Livreur *p = tete_livreurs;
        tete_livreurs = tete_livreurs->next;
        free(p);
    }
}

void charger_livreurs(void){
    liberer_livreurs();
    FILE *f = fopen(F_LIVR, "r");
    if(f == NULL) return;
    char ligne[200], nom[50];
    int id, depot;
    long dispo;
    Livreur *dernier = NULL;
    while(fgets(ligne, sizeof(ligne), f)){
        if(sscanf(ligne, "%d|%49[^|]|%d|%ld", &id, nom, &depot, &dispo) == 4){
            Livreur *l = malloc(sizeof(Livreur));
            l->id = id;
            strcpy(l->nom, nom);
            l->depot = depot;
            l->dispo = dispo;
            l->next = NULL;
            if(dernier == NULL) tete_livreurs = l;
            else dernier->next = l;
            dernier = l;
        }
    }
    fclose(f);
}

void sauvegarder_livreurs(void){
    FILE *f = fopen(F_LIVR, "w");
    if(f == NULL) return;
    for(Livreur *l = tete_livreurs; l; l = l->next){
        fprintf(f, "%d|%s|%d|%ld\n", l->id, l->nom, l->depot, l->dispo);
    }
    fclose(f);
}

/// livreur du depot qui a le moins de livraisons ; si le depot n'a aucun livreur, on prend n'importe lequel
Livreur *livreur_choisir(int id_depot){
    Livreur *best = NULL;
    for(Livreur *l = tete_livreurs; l; l = l->next){
        if(l->depot == id_depot && (best == NULL || l->dispo < best->dispo)){
            best = l;
        }
    }
    if(best == NULL){
        for(Livreur *l = tete_livreurs; l; l = l->next){
            if(best == NULL || l->dispo < best->dispo) best = l;
        }
    }
    return best;
}

/* =====================================================
   LECTURE DES AUTRES FICHIERS
   ===================================================== */

/// retourne 1 si le beneficiaire existe ; remplit nom, livraison et localisation
int ben_info(int id, char nom[], int *livraison, char loc[]){
    FILE *f = fopen(F_BEN, "r");
    if(f == NULL) return 0;
    char ligne[500], n[50], l[100];
    int i, liv;
    while(fgets(ligne, sizeof(ligne), f)){
        if(sscanf(ligne, "%d|%49[^|]|%d|%99[^\n]", &i, n, &liv, l) == 4 && i == id){
            strcpy(nom, n);
            *livraison = liv;
            if(strcmp(l, "-") == 0) strcpy(loc, "");
            else strcpy(loc, l);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

int res_nom(int id, char nom[]){
    FILE *f = fopen(F_RES, "r");
    if(f == NULL) return 0;
    char ligne[200], n[50];
    int i, stock;
    while(fgets(ligne, sizeof(ligne), f)){
        if(sscanf(ligne, "%d|%49[^|]|%d", &i, n, &stock) == 3 && i == id){
            strcpy(nom, n);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

/* =====================================================
   TRAITEMENT DES DISTRIBUTIONS
   ===================================================== */

/// ajoute une ligne a distributions.txt
/// nom_ben|nom_res|qte|livraison|depot|livreur
void dist_ecrire(const char *ben, const char *res, int qte, int livraison,
                 const char *depot, const char *livreur){
    FILE *f = fopen(F_DIST, "a");
    if(f == NULL) return;
    fprintf(f, "%s|%s|%d|%d|%s|%s\n", ben, res, qte, livraison, depot, livreur);
    fclose(f);
}

/// traite une operation confirmee ; retourne 1 si terminee, 0 si elle doit rester en attente
int traiter_une(int b, int r, int q){
    char nomb[50], nomr[50], loc[100];
    int livraison;

    if(!ben_info(b, nomb, &livraison, loc)) return 0;
    if(!res_nom(r, nomr)) return 0;

    if(livraison == 0){                      // retrait sur place : rien a livrer
        dist_ecrire(nomb, nomr, q, 0, "-", "-");
        return 1;
    }

    int rang = ville_rang(loc), ecart;
    if(rang < 0) return 0;                               // ville inconnue
    Depot *d = depot_plus_proche(rang, &ecart);
    if(d == NULL) return 0;                              // aucun depot
    Livreur *l = livreur_choisir(d->id);
    if(l == NULL) return 0;                              // aucun livreur

    l->dispo++;                                          // une livraison de plus pour ce livreur
    dist_ecrire(nomb, nomr, q, 1, d->nom, l->nom);
    return 1;
}

/// lit operations.txt ; les operations traitees sont retirees, les autres restent en attente
void traiter_tout(int *faits, int *attente){
    *faits = 0;
    *attente = 0;
    charger_villes();
    charger_depots();
    charger_livreurs();

    FILE *f = fopen(F_OPS, "r");
    if(f == NULL) return;
    FILE *tmp = fopen("operations.tmp", "w");
    if(tmp == NULL){
        fclose(f);
        return;
    }
    char ligne[200];
    int b, r, q;
    while(fgets(ligne, sizeof(ligne), f)){
        if(sscanf(ligne, "%d|%d|%d", &b, &r, &q) != 3) continue;
        if(traiter_une(b, r, q)){
            (*faits)++;
        }
        else{
            fputs(ligne, tmp);
            (*attente)++;
        }
    }
    fclose(f);
    fclose(tmp);
    remove(F_OPS);
    rename("operations.tmp", F_OPS);

    sauvegarder_livreurs();
}

/* =====================================================
   INTERFACE GTK
   ===================================================== */

GtkWidget *label, *grille;

void cellule(const char *texte, int col, int lig){
    gtk_grid_attach(GTK_GRID(grille), gtk_label_new(texte), col, lig, 1, 1);
}

void afficher(void){
    gtk_container_foreach(GTK_CONTAINER(grille), (GtkCallback)gtk_widget_destroy, NULL);
    char *titres[] = {"Beneficiaire", "Commande", "Mode", "Depot", "Livreur"};
    for(int i = 0; i < 5; i++){
        cellule(titres[i], i, 0);
    }

    FILE *f = fopen(F_DIST, "r");
    if(f){
        char ligne[500], ben[50], res[50], depot[50], livreur[50], cmd[120];
        int qte, liv, lig = 1;
        while(fgets(ligne, sizeof(ligne), f)){
            if(sscanf(ligne, "%49[^|]|%49[^|]|%d|%d|%49[^|]|%49[^|\r\n]",
                      ben, res, &qte, &liv, depot, livreur) == 6){
                snprintf(cmd, sizeof(cmd), "%d x %s", qte, res);
                cellule(ben, 0, lig);
                cellule(cmd, 1, lig);
                cellule(liv ? "Livraison" : "Retrait", 2, lig);
                cellule(depot, 3, lig);
                cellule(livreur, 4, lig);
                lig++;
            }
        }
        fclose(f);
    }
    gtk_widget_show_all(grille);
}

void on_traiter(GtkWidget *w, gpointer d){
    int faits, attente;
    traiter_tout(&faits, &attente);
    char msg[200];
    if(faits == 0 && attente == 0){
        snprintf(msg, sizeof(msg), "Aucune distribution confirmee a traiter");
    }
    else if(attente == 0){
        snprintf(msg, sizeof(msg), "%d distribution(s) traitee(s)", faits);
    }
    else{
        snprintf(msg, sizeof(msg),
                 "%d traitee(s), %d en attente (beneficiaire, localisation, depot ou livreur introuvable)",
                 faits, attente);
    }
    gtk_label_set_text(GTK_LABEL(label), msg);
    afficher();
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Gestion des distributions");
    gtk_window_set_default_size(GTK_WINDOW(win), 800, 450);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);
    gtk_container_add(GTK_CONTAINER(win), box);

    GtkWidget *b1 = gtk_button_new_with_label("Traiter les distributions confirmees");
    g_signal_connect(b1, "clicked", G_CALLBACK(on_traiter), NULL);

    grille = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grille), 20);
    label = gtk_label_new("");

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_vexpand(scroll, TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), grille);

    gtk_box_pack_start(GTK_BOX(box), b1, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), label, FALSE, FALSE, 0);

    afficher();
    gtk_widget_show_all(win);
    gtk_main();

    liberer_depots();
    liberer_livreurs();
    return 0;
}