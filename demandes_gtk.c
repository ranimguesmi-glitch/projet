#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

#define F_RES "ressources.txt"
#define F_BEN "beneficiaires.txt"
#define F_DEM "demandes.txt"
#define F_OPS "operations.txt"

/* =====================================================
   RESSOURCES (fichier ressources.txt)
   ===================================================== */

typedef struct Ressource{
    int id;
    char nom[50];
    int stock;
    struct Ressource *next;
}Ressource;

Ressource *tete_res = NULL;

void liberer_res(void){
    while(tete_res){
        Ressource *p = tete_res;
        tete_res = tete_res->next;
        free(p);
    }
}

/// recharge TOUJOURS la liste depuis le fichier (pour avoir le stock actuel)
void charger_res(void){
    liberer_res();
    FILE *f = fopen(F_RES, "r");
    if(f == NULL) return;
    int id, stock;
    char nom[50];
    Ressource *dernier = NULL;
    while(fscanf(f, "%d|%49[^|]|%d\n", &id, nom, &stock) == 3){
        Ressource *r = malloc(sizeof(Ressource));
        r->id = id;
        strcpy(r->nom, nom);
        r->stock = stock;
        r->next = NULL;
        if(dernier == NULL) tete_res = r;
        else dernier->next = r;
        dernier = r;
    }
    fclose(f);
}

void sauvegarder_res(void){
    FILE *f = fopen(F_RES, "w");
    if(f == NULL) return;
    for(Ressource *r = tete_res; r; r = r->next){
        fprintf(f, "%d|%s|%d\n", r->id, r->nom, r->stock);
    }
    fclose(f);
}

Ressource *res_trouver(int id){
    for(Ressource *r = tete_res; r; r = r->next){
        if(r->id == id) return r;
    }
    return NULL;
}

/* =====================================================
   BENEFICIAIRES (fichier beneficiaires.txt)
   ===================================================== */

/// retourne 1 si le beneficiaire existe (et copie son nom), sinon 0
int beneficiaire_nom(int id, char nom[]){
    FILE *f = fopen(F_BEN, "r");
    if(f == NULL) return 0;
    int i;
    char n[50], ligne[500];
    while(fgets(ligne, sizeof(ligne), f)){
        // on lit seulement l'ID et le nom (les autres champs sont ignores)
        if(sscanf(ligne, "%d|%49[^|\n]", &i, n) == 2 && i == id){
            strcpy(nom, n);
            fclose(f);
            return 1;
        }
    }
    fclose(f);
    return 0;
}

/* =====================================================
   GESTION DES DEMANDES : FILE (premier arrive, premier servi)
   ===================================================== */

typedef struct Demande{
    char beneficiaire[50];
    char res[50];
    int qte;
    int etat;              // 1 = confirme, 0 = refuse (stock insuffisant), 2 = annule
    struct Demande *next;
}Demande;

typedef struct File{
    Demande *tete;         // la plus ancienne demande (sortie de la file)
    Demande *queue;        // la plus recente demande (entree de la file)
}File;

File file = {NULL, NULL};

/// enfiler : ajoute une demande a la fin de la file
void enfiler(const char *beneficiaire, const char *res, int qte, int etat){
    Demande *d = malloc(sizeof(Demande));
    strncpy(d->beneficiaire, beneficiaire, 49); d->beneficiaire[49] = '\0';
    strncpy(d->res,          res,          49); d->res[49]          = '\0';
    d->qte = qte;
    d->etat = etat;
    d->next = NULL;
    if(file.queue == NULL){
        file.tete = d;                 // file vide : la demande est aussi la premiere
    }
    else{
        file.queue->next = d;
    }
    file.queue = d;
}

/// defiler : retire la plus ancienne demande et la copie dans *out
/// retourne 0 si la file est vide
int defiler(Demande *out){
    if(file.tete == NULL){
        return 0;
    }
    Demande *d = file.tete;
    *out = *d;
    file.tete = d->next;
    if(file.tete == NULL){
        file.queue = NULL;             // la file est devenue vide
    }
    free(d);
    return 1;
}

/// vide toute la file
void vider_file(void){
    Demande x;
    while(defiler(&x));
}

void dem_sauvegarder(void){
    FILE *f = fopen(F_DEM, "w");
    if(f == NULL) return;
    for(Demande *d = file.tete; d; d = d->next){
        fprintf(f, "%s|%s|%d|%d\n", d->beneficiaire, d->res, d->qte, d->etat);
    }
    fclose(f);
}

void dem_charger(void){
    FILE *f = fopen(F_DEM, "r");
    if(f == NULL) return;
    char b[50], r[50];
    int q, e;
    while(fscanf(f, "%49[^|]|%49[^|]|%d|%d\n", b, r, &q, &e) == 4){
        enfiler(b, r, q, e);
    }
    fclose(f);
}

/* =====================================================
   INTERFACE GTK
   ===================================================== */

GtkWidget *win, *e_ben, *e_res, *e_qte, *label, *grille;

void afficher(void){
    gtk_container_foreach(GTK_CONTAINER(grille), (GtkCallback)gtk_widget_destroy, NULL);
    char *titres[] = {"Beneficiaire", "Commande", "Etat"};
    for(int i = 0; i < 3; i++){
        gtk_grid_attach(GTK_GRID(grille), gtk_label_new(titres[i]), i, 0, 1, 1);
    }
    int ligne = 1;
    char cmd[120];

    for(Demande *d = file.tete; d; d = d->next){
        sprintf(cmd, "%d x %s", d->qte, d->res);
        const char *etat = (d->etat == 1) ? "Confirme" : (d->etat == 2) ? "Annule" : "Refuse : stock insuffisant";
        gtk_grid_attach(GTK_GRID(grille), gtk_label_new(d->beneficiaire), 0, ligne, 1, 1);
        gtk_grid_attach(GTK_GRID(grille), gtk_label_new(cmd),             1, ligne, 1, 1);
        gtk_grid_attach(GTK_GRID(grille), gtk_label_new(etat),            2, ligne, 1, 1);
        ligne++;
    }
    gtk_widget_show_all(grille);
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

/// ajoute la demande ET la traite directement
void on_ajouter(GtkWidget *w, gpointer d){
    int b = 0, r = 0, q = 0;
    char nomb[50];

    if(!lire_entier(gtk_entry_get_text(GTK_ENTRY(e_ben)), &b) ||
       !lire_entier(gtk_entry_get_text(GTK_ENTRY(e_res)), &r) ||
       !lire_entier(gtk_entry_get_text(GTK_ENTRY(e_qte)), &q)){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : les 3 champs doivent etre des nombres entiers");
        return;
    }

    if(b <= 0 || r <= 0 || q <= 0){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : donnees invalides");
        return;
    }
    if(beneficiaire_nom(b, nomb) == 0){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : beneficiaire introuvable");
        return;
    }
    charger_res();                          // stock ACTUEL lu dans le fichier
    Ressource *res = res_trouver(r);
    if(res == NULL){
        gtk_label_set_text(GTK_LABEL(label), "Erreur : ressource introuvable");
        return;
    }

    if(res->stock < q){                     // DEPASSEMENT DE STOCK : on refuse
        enfiler(nomb, res->nom, q, 0);
        gtk_label_set_text(GTK_LABEL(label), "Refuse : stock insuffisant");
    }
    else{
        res->stock -= q;                    // on retire la quantite du stock
        sauvegarder_res();
        enfiler(nomb, res->nom, q, 1);
        gtk_label_set_text(GTK_LABEL(label), "Confirme");

        // on note la commande a la fin de operations.txt (lue par le module distribution)
        FILE *f = fopen(F_OPS, "a");
        if(f){
            fprintf(f, "%d|%d|%d\n", b, r, q);
            fclose(f);
        }
    }
    dem_sauvegarder();

    gtk_entry_set_text(GTK_ENTRY(e_ben), "");
    gtk_entry_set_text(GTK_ENTRY(e_res), "");
    gtk_entry_set_text(GTK_ENTRY(e_qte), "");
    afficher();
}

/// supprime toutes les demandes affichees (avec confirmation)
void on_supprimer_tout(GtkWidget *w, gpointer d){
    if(file.tete == NULL){
        gtk_label_set_text(GTK_LABEL(label), "Aucune demande a supprimer");
        return;
    }
    GtkWidget *dlg = gtk_message_dialog_new(GTK_WINDOW(win), GTK_DIALOG_MODAL,
                         GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
                         "Supprimer toutes les demandes affichees ?");
    int reponse = gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    if(reponse != GTK_RESPONSE_YES){
        return;
    }
    vider_file();                           // la file est vide
    dem_sauvegarder();                      // le fichier devient vide aussi
    gtk_label_set_text(GTK_LABEL(label), "Toutes les demandes ont ete supprimees");
    afficher();
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);
    dem_charger();

    win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Gestion des demandes");
    gtk_window_set_default_size(GTK_WINDOW(win), 450, 400);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(win), box);

    e_ben = gtk_entry_new();  gtk_entry_set_placeholder_text(GTK_ENTRY(e_ben), "ID beneficiaire");
    e_res = gtk_entry_new();  gtk_entry_set_placeholder_text(GTK_ENTRY(e_res), "ID ressource");
    e_qte = gtk_entry_new();  gtk_entry_set_placeholder_text(GTK_ENTRY(e_qte), "Quantite");

    GtkWidget *b1 = gtk_button_new_with_label("Ajouter");
    GtkWidget *b2 = gtk_button_new_with_label("Supprimer toutes les demandes");
    g_signal_connect(b1, "clicked", G_CALLBACK(on_ajouter), NULL);
    g_signal_connect(b2, "clicked", G_CALLBACK(on_supprimer_tout), NULL);

    grille = gtk_grid_new();
    gtk_grid_set_column_spacing(GTK_GRID(grille), 30);
    label = gtk_label_new("");

    gtk_container_add(GTK_CONTAINER(box), e_ben);
    gtk_container_add(GTK_CONTAINER(box), e_res);
    gtk_container_add(GTK_CONTAINER(box), e_qte);
    gtk_container_add(GTK_CONTAINER(box), b1);
    gtk_container_add(GTK_CONTAINER(box), b2);
    gtk_container_add(GTK_CONTAINER(box), grille);
    gtk_container_add(GTK_CONTAINER(box), label);

    afficher();
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}