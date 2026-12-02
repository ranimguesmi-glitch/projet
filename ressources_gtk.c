
#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>
#include <limits.h>
#include <errno.h>

#define F_RES "ressources.txt"

//   GESTION DES RESSOURCES

typedef struct Ressource{
    int id;
    char nom[50];
    int stock;
    struct Ressource *next;
}Ressource;

Ressource *tete = NULL;

///// pour eviter le meme id
int control_id(int id){
    for(Ressource *r = tete; r; r = r->next){
        if(r->id == id){
            return 0;
        }
    }
    return 1;
}

///// ajouter une ressource
int res_ajouter(int id, char nom[], int stock){
    if(control_id(id)==0){
        return 0;
    }
    Ressource *r = malloc(sizeof(Ressource));
    r->id = id;
    strcpy(r->nom, nom);
    r->stock = stock;
    r->next = NULL;

    if(tete == NULL || id < tete->id){        // liste vide, ou plus petit que le premier
        r->next = tete;                       // r passe au début
        tete = r;
    }
    else{
        Ressource *p = tete;
        while(p->next != NULL && p->next->id < id){   // on avance tant que le suivant est plus petit
            p = p->next;
        }
        r->next = p->next;                    // r pointe vers le suivant
        p->next = r;                          // le précédent pointe vers r
    }
    return 1;
}
//// enregistrer les ressources dans un fichier

void sauvegarder(void)
{
    FILE *f = fopen(F_RES, "w");
    if (!f){
        return;
    }
    for(Ressource *r = tete; r; r = r->next){
        fprintf(f, "%d|%s|%d\n", r->id, r->nom, r->stock);
    }
    fclose(f);
}
///// supprimer une ressources
int res_supprimer(int id)
{
    Ressource *prec = NULL, *cur = tete;
    while (cur && cur->id != id){ 
        prec = cur; 
        cur = cur->next;
    }
    if(cur==NULL){
        return 0;
    }
    if(prec!=NULL){
        prec->next = cur->next;
    }
    else{
        tete = cur->next;
    }
    free(cur);
    sauvegarder();
    return 1;
}

// to save data when we close the program

void charger(void)
{
    FILE *f = fopen(F_RES, "r");
    if(f==NULL){
        return;
    }
    int id, stock;
    char nom[50];
    while (fscanf(f, "%d|%49[^|]|%d\n", &id, nom, &stock) == 3){
        res_ajouter(id, nom, stock);
    }
    fclose(f);
}

////interface GTK


///declaration des pointeur 
GtkWidget *e_id, *e_nom, *e_stock, *label, *grille;
/// affiche le tableau (ID, Nom, Stock)
void afficher(void)
{
    gtk_container_foreach(GTK_CONTAINER(grille), (GtkCallback)gtk_widget_destroy, NULL); //supprimer les anciens widgets et en créer de nouveaux.
    char *titres[] = {"ID", "Nom", "Stock"};
    for(int i = 0; i < 3; i++){  //créer trois titres (labels) et de les placer dans une grille GTK.
        gtk_grid_attach(GTK_GRID(grille), gtk_label_new(titres[i]), i, 0, 1, 1);
    }
    int ligne = 1;
    for(Ressource *r = tete; r; r = r->next){
        char a[20], c[20];
        sprintf(a, "%d", r->id); //sprintf() permet de convertir un entier en chaîne de caractères.
        sprintf(c, "%d", r->stock);
        gtk_grid_attach(GTK_GRID(grille), gtk_label_new(a),      0, ligne, 1, 1); //On place l id dans la colonne 0
        gtk_grid_attach(GTK_GRID(grille), gtk_label_new(r->nom), 1, ligne, 1, 1);//On place le nom dans la colonne 1
        gtk_grid_attach(GTK_GRID(grille), gtk_label_new(c),      2, ligne, 1, 1);//On place le stock dans la colonne 2
        ligne++; //On incrémente ligne de 1 pour afficher la prochaine ressource sur la ligne suivante.
    }
    gtk_widget_show_all(grille); //afficher la grille et tous les widgets qu'elle contient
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

//récupérer les informations saisies dans un formulaire GTK, de vérifier leur validité et d'ajouter une nouvelle ressource dans la liste chaînée.
void on_ajouter(GtkWidget *w, gpointer d) 
{   // saisie de id nom et stock
    int id, stock;
    char *nom = (char *)gtk_entry_get_text(GTK_ENTRY(e_nom));
    // controle et affichage de msg d'error
    if(!lire_entier(gtk_entry_get_text(GTK_ENTRY(e_id)), &id) ||
       !lire_entier(gtk_entry_get_text(GTK_ENTRY(e_stock)), &stock)){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : ID et stock doivent etre des nombres entiers");
    }
    else if(id <= 0 || strlen(nom) == 0 || strlen(nom) >= 50 || stock < 0){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : donnees invalides");
    }
    else if(strchr(nom, '|')){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : le caractere | est interdit");
    }
    else if(res_ajouter(id, nom, stock) == 0){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : ID deja utilise");
    }
    else{
        sauvegarder(); //enregistrer les modification dans un fichier
        gtk_label_set_text(GTK_LABEL(label), "Ressource ajoutee");//Affiche « Ressource ajoutée ».
        gtk_entry_set_text(GTK_ENTRY(e_id), "");      // empties the ID field
        gtk_entry_set_text(GTK_ENTRY(e_nom), "");     // empties the name field
        gtk_entry_set_text(GTK_ENTRY(e_stock), "");   // empties the stock field
        afficher(); //affiche les ressources dans la grille GTK pour montrer la nouvelle ressource
    }
}

void on_supprimer(GtkWidget *w, gpointer d)
{
    int id;
    if(!lire_entier(gtk_entry_get_text(GTK_ENTRY(e_id)), &id)){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : l'ID doit etre un nombre entier");
    }
    else if(res_supprimer(id) == 0){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : ID introuvable");
    }
    else{
        gtk_label_set_text(GTK_LABEL(label), "Ressource supprimee");
        afficher();//actualise la grille pour afficher la liste sans la ressource supprimée
    }
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv); //initialise la bibliothèque GTK pour pouvoir créer l'interface graphique.
    charger();//récupère les ressources enregistrées dans le fichier et les charge dans la liste chaînée.

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);//Création de la fenêtre
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);//permet de fermer correctement le programme GTK lorsqu'on ferme la fenêtre.
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);//Crée une boîte verticale pour organiser les éléments graphiques.
    gtk_container_add(GTK_CONTAINER(win), box);//ajouter la boîte à l'intérieur de la fenêtre.
    //creation dun chanp de saisie  // Cette fonction permet d'afficher un texte indicatif dans un champ de saisie.
    e_id = gtk_entry_new();     gtk_entry_set_placeholder_text(GTK_ENTRY(e_id), "ID");
    e_nom = gtk_entry_new();    gtk_entry_set_placeholder_text(GTK_ENTRY(e_nom), "Nom");
    e_stock = gtk_entry_new();  gtk_entry_set_placeholder_text(GTK_ENTRY(e_stock), "Stock");
    //Création des boutons
    GtkWidget *b1 = gtk_button_new_with_label("Ajouter");
    GtkWidget *b2 = gtk_button_new_with_label("Supprimer (par ID)");
    //Association des actions aux boutons
    g_signal_connect(b1, "clicked", G_CALLBACK(on_ajouter), NULL);
    g_signal_connect(b2, "clicked", G_CALLBACK(on_supprimer), NULL);
    //Création de la grille et du label
    grille = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grille), 30);
    label = gtk_label_new("");
    //Ajouter les widgets dans la boîte
    gtk_container_add(GTK_CONTAINER(box), e_id);
    gtk_container_add(GTK_CONTAINER(box), e_nom);
    gtk_container_add(GTK_CONTAINER(box), e_stock);
    gtk_container_add(GTK_CONTAINER(box), b1);
    gtk_container_add(GTK_CONTAINER(box), b2);
    gtk_container_add(GTK_CONTAINER(box), grille);
    gtk_container_add(GTK_CONTAINER(box), label);

    afficher();
    gtk_widget_show_all(win);//Afficher la fenêtre
    gtk_main();//Lancer le programme
    return 0;
}