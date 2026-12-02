#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

#define F_BEN "beneficiaires.txt"

//GESTION DES BENEFICIAIRES 

typedef struct Beneficiaire{
    int id;
    char nom[50];
    int livraison;             // 0 = non, 1 = oui
    char localisation[100];    // adresse (seulement si livraison)
    struct Beneficiaire *gauche, *droite;
}Beneficiaire;

Beneficiaire *racine = NULL;

///// chercher un ID dans l'arbre
Beneficiaire *ben_chercher(Beneficiaire *n, int id){
    if(n == NULL){
        return NULL;
    }
    if(id == n->id){
        return n;
    }
    if(id < n->id){
        return ben_chercher(n->gauche, id);
    }
    return ben_chercher(n->droite, id);
}

///// insertion : ID plus petit a gauche, plus grand a droite
Beneficiaire *ben_inserer(Beneficiaire *n, Beneficiaire *b){
    if(n == NULL){
        return b;
    }
    if(b->id < n->id){
        n->gauche = ben_inserer(n->gauche, b);
    }
    else{
        n->droite = ben_inserer(n->droite, b);
    }
    return n;
}

///// ajouter avec controle de l'ID
int ben_ajouter(int id, char nom[], int livraison, char loc[]){
    if(ben_chercher(racine, id) != NULL){
        return 0;
    }
    Beneficiaire *b = malloc(sizeof(Beneficiaire));
    b->id = id;
    strcpy(b->nom, nom); //car nom est une chaine de caractere
    b->livraison = livraison;
    strcpy(b->localisation, loc);
    b->gauche = NULL;
    b->droite = NULL;
    racine = ben_inserer(racine, b);
    return 1;
}

//// fichier : id|nom|livraison|localisation  ("-" si pas de localisation)
void ben_ecrire(Beneficiaire *n, FILE *f){
    if(n == NULL){
        return;
    }
    char *texte;
    if(strlen(n->localisation) != 0){
        texte = n->localisation;
    }
    else{
        texte = "-";  
    }
    fprintf(f, "%d|%s|%d|%s\n", n->id, n->nom, n->livraison, texte);
    ben_ecrire(n->gauche, f);
    ben_ecrire(n->droite, f);
}

void sauvegarder(void){ //to save data after closing the program
    FILE *f = fopen(F_BEN, "w");
    if(f == NULL){
        return;
    }
    ben_ecrire(racine, f);
    fclose(f);
}

void charger(void){ //elle lit beneficiaires.txt au démarrage et reconstruit l'arbre
    FILE *f = fopen(F_BEN, "r");
    if(f == NULL){
        return;
    }
    char ligne[300], nom[50], loc[100];
    int id, livraison;
    while(fgets(ligne, sizeof(ligne), f)){//s'il n'y a plus de ligne : fgets retourne NULL
        if(sscanf(ligne, "%d|%49[^|]|%d|%99[^\n]", &id, nom, &livraison, loc) == 4){//retourne le nombre de variables lues
            if(strcmp(loc, "-") == 0){
                strcpy(loc, "");
            }
            ben_ajouter(id, nom, livraison, loc);
        }
    }
    fclose(f);
}
///suppression
void copier(Beneficiaire *b, Beneficiaire *a){//b est une copie de a
    b->id = a->id;
    strcpy(b->nom, a->nom);
    b->livraison = a->livraison;
    strcpy(b->localisation, a->localisation);
}

Beneficiaire *nouvel_arbre = NULL;

/// recopie tous les noeuds dans nouvel_arbre, sauf celui dont l'ID est id
void recopier_sans(Beneficiaire *n, int id){
    if(n == NULL) return;
    if(n->id != id){
        Beneficiaire *b = malloc(sizeof(Beneficiaire));
        copier(b, n);
        b->gauche = NULL;
        b->droite = NULL;
        nouvel_arbre = ben_inserer(nouvel_arbre, b);
    }
    recopier_sans(n->gauche, id);
    recopier_sans(n->droite, id);
}

/// libere toute la memoire d'un arbre
void liberer(Beneficiaire *n){
    if(n == NULL) return;
    liberer(n->gauche);
    liberer(n->droite);
    free(n);
}

int ben_supprimer(int id){
    if(ben_chercher(racine, id) == NULL){
        return 0;   // si l'id n'existe pas
    }
    nouvel_arbre = NULL;
    recopier_sans(racine, id);                       // on construit le nouvel arbre sans cet ID
    liberer(racine);                                 // on libere l'ancien arbre
    racine = nouvel_arbre;                           // le nouvel arbre devient l'arbre
    sauvegarder();//supprimer dans le fichier
    return 1;
}

//// ========== INTERFACE GTK ==========

GtkWidget *e_id, *e_nom, *chk_livraison, *e_loc, *label, *grille;
int ligne;

void cellule(char *texte, int col, int lig){
    gtk_grid_attach(GTK_GRID(grille), gtk_label_new(texte), col, lig, 1, 1);//Crée un widget de type Label qui affiche le texte reçu
}

/// parcours gauche, noeud, droite : affichage trie par ID
void remplir(Beneficiaire *n){
    if(n == NULL) return;
    remplir(n->gauche);
    char a[20];
    sprintf(a, "%d", n->id); //Conversion de l'ID en chaîne de caractères
    cellule(a, 0, ligne);
    cellule(n->nom, 1, ligne);
    cellule(n->livraison ? "Oui" : "Non", 2, ligne);
    cellule(n->livraison ? n->localisation : "-", 3, ligne);
    ligne++;
    remplir(n->droite);
}

void afficher(void){
    gtk_container_foreach(GTK_CONTAINER(grille), (GtkCallback)gtk_widget_destroy, NULL);
    char *titres[] = {"ID", "Nom", "Livraison", "Localisation"};
    for(int i = 0; i < 4; i++){
        cellule(titres[i], i, 0);
    }
    ligne = 1;
    remplir(racine);
    gtk_widget_show_all(grille);
}

/// le champ localisation n'est utilisable que si "Livraison" est coche
void on_livraison(GtkWidget *w, gpointer d){
    gboolean coche = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(chk_livraison));
    gtk_widget_set_sensitive(e_loc, coche);
    if(!coche){
        gtk_entry_set_text(GTK_ENTRY(e_loc), "");
    }
}

/* Convertit un texte en entier.
   Retourne 1 si TOUT le texte est un entier valide, 0 sinon (champ vide, "abc", "12abc", nombre trop grand).
   Contrairement a atoi(), qui renvoie 0 sans prevenir quand le texte n'est pas un nombre. */
int lire_entier(const char *texte, int *valeur){
    char *fin;
    errno = 0;
    long v = strtol(texte, &fin, 10);
    if(texte[0] == '\0' || *fin != '\0' || errno != 0 || v < INT_MIN || v > INT_MAX){
        return 0;
    }
    *valeur = (int)v;
    return 1;
}

void on_ajouter(GtkWidget *w, gpointer d){
    int id = 0;
    char *nom = (char *)gtk_entry_get_text(GTK_ENTRY(e_nom));
    char *loc = (char *)gtk_entry_get_text(GTK_ENTRY(e_loc));
    int livraison = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(chk_livraison)) ? 1 : 0;

    if(!lire_entier(gtk_entry_get_text(GTK_ENTRY(e_id)), &id)){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : l'ID doit etre un nombre entier");
    }
    else if(id <= 0 || strlen(nom) == 0 || strlen(nom) >= 50 || strlen(loc) >= 100){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : donnees invalides");
    }
    else if(strchr(nom, '|') || strchr(loc, '|')){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : le caractere | est interdit");
    }
    else if(livraison == 1 && strlen(loc) == 0){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : localisation obligatoire pour la livraison");
    }
    else if(ben_ajouter(id, nom, livraison, loc) == 0){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : ID deja utilise");
    }
    else{
        sauvegarder();
        gtk_label_set_text(GTK_LABEL(label), "Beneficiaire ajoute");
        gtk_entry_set_text(GTK_ENTRY(e_id), "");
        gtk_entry_set_text(GTK_ENTRY(e_nom), "");
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(chk_livraison), FALSE);   // vide aussi la localisation
        afficher();
    }
}

void on_supprimer(GtkWidget *w, gpointer d){
    int id = 0;
    if(!lire_entier(gtk_entry_get_text(GTK_ENTRY(e_id)), &id)){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : l'ID doit etre un nombre entier");
    }
    else if(ben_supprimer(id) == 0){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : ID introuvable");
    }
    else{
        gtk_label_set_text(GTK_LABEL(label), "Beneficiaire supprime");
        gtk_entry_set_text(GTK_ENTRY(e_id), "");
        afficher();
    }
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);
    charger();

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Gestion des beneficiaires");
    gtk_window_set_default_size(GTK_WINDOW(win), 600, 450);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);
    gtk_container_add(GTK_CONTAINER(win), box);

    e_id = gtk_entry_new();   gtk_entry_set_placeholder_text(GTK_ENTRY(e_id), "ID");
    e_nom = gtk_entry_new();  gtk_entry_set_placeholder_text(GTK_ENTRY(e_nom), "Nom");

    // livraison : case a cocher + localisation (desactivee tant que non cochee)
    chk_livraison = gtk_check_button_new_with_label("Livraison");
    g_signal_connect(chk_livraison, "toggled", G_CALLBACK(on_livraison), NULL);
    e_loc = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(e_loc), "Localisation (adresse de livraison)");
    gtk_widget_set_sensitive(e_loc, FALSE);

    GtkWidget *b1 = gtk_button_new_with_label("Ajouter");
    GtkWidget *b2 = gtk_button_new_with_label("Supprimer (par ID)");
    g_signal_connect(b1, "clicked", G_CALLBACK(on_ajouter), NULL);
    g_signal_connect(b2, "clicked", G_CALLBACK(on_supprimer), NULL);

    grille = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grille), 20);
    label = gtk_label_new("");

    gtk_container_add(GTK_CONTAINER(box), e_id);
    gtk_container_add(GTK_CONTAINER(box), e_nom);
    gtk_container_add(GTK_CONTAINER(box), chk_livraison);
    gtk_container_add(GTK_CONTAINER(box), e_loc);
    gtk_container_add(GTK_CONTAINER(box), b1);
    gtk_container_add(GTK_CONTAINER(box), b2);
    gtk_container_add(GTK_CONTAINER(box), grille);
    gtk_container_add(GTK_CONTAINER(box), label);

    afficher();
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}