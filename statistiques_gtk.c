#include <gtk/gtk.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define F_DIST "distributions.txt"   // beneficiaire|ressource|qte|livraison|depot|livreur|depart|arrivee
#define MAX_STATS 500                  // nombre maximum d'elements differents
#define TOP 5                    // nombre de barres affichees par graphe

//   STATISTIQUES (a partir de distributions.txt : distributions deja traitees)

typedef struct{
    char nom[50];
    int total;               // quantite totale demandee
    int nb;                  // nombre de demandes
}Stat;

Stat stat_res[MAX_STATS], stat_ben[MAX_STATS];
int n_res = 0, n_ben = 0;
double moyenne_ben = 0;

/// ajoute qte au total de "nom" (cree l'element s'il n'existe pas encore)
void ajouter_stat(Stat t[], int *n, const char *nom, int qte){
    for(int i = 0; i < *n; i++){
        if(strcmp(t[i].nom, nom) == 0){
            t[i].total += qte;
            t[i].nb++;
            return;
        }
    }
    if(*n >= MAX_STATS) return;
    strcpy(t[*n].nom, nom);
    t[*n].total = qte;
    t[*n].nb = 1;
    (*n)++;
}

/// tri decroissant par quantite totale
int comparer(const void *a, const void *b){
    const Stat *x = a, *y = b;
    return y->total - x->total;
}

/// relit distributions.txt et recalcule toutes les statistiques
void calculer(void){
    n_res = 0;
    n_ben = 0;
    moyenne_ben = 0;
    FILE *f = fopen(F_DIST, "r");
    if(f == NULL) return;
    char ligne[500], b[50], r[50];
    int q;
    while(fgets(ligne, sizeof(ligne), f)){
        if(sscanf(ligne, "%49[^|]|%49[^|]|%d", b, r, &q) == 3){
            ajouter_stat(stat_res, &n_res, r, q);
            ajouter_stat(stat_ben, &n_ben, b, q);
        }
    }
    fclose(f);
    qsort(stat_res, n_res, sizeof(Stat), comparer);
    qsort(stat_ben, n_ben, sizeof(Stat), comparer);

    if(n_ben > 0){
        long somme = 0;
        for(int i = 0; i < n_ben; i++) somme += stat_ben[i].total;
        moyenne_ben = (double)somme / n_ben;
    }
}

//   GRAPHES (barres horizontales dessinees avec Cairo)

/// les barres dont le total est >= seuil sont dessinees en orange
void dessiner_barres(GtkWidget *w, cairo_t *cr, Stat t[], int n, const char *titre, double seuil){
    int W = gtk_widget_get_allocated_width(w);
    int H = gtk_widget_get_allocated_height(w);

    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_paint(cr);

    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 13);
    cairo_move_to(cr, 10, 20);
    cairo_show_text(cr, titre);

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 12);

    if(n == 0){
        cairo_move_to(cr, 10, 50);
        cairo_show_text(cr, "Aucune distribution traitee");
        return;
    }

    int k = (n < TOP) ? n : TOP;
    int max = t[0].total;
    if(max <= 0) max = 1;

    int gauche = 140, droite = 60, haut = 35;
    int hl = (H - haut - 10) / k;           // hauteur d'une ligne
    if(hl > 40) hl = 40;
    if(hl < 14) hl = 14;

    for(int i = 0; i < k; i++){
        int y = haut + i * hl;

        char nom[20];                        // nom raccourci pour ne pas deborder
        strncpy(nom, t[i].nom, 16);
        nom[16] = '\0';
        cairo_set_source_rgb(cr, 0, 0, 0);
        cairo_move_to(cr, 10, y + hl * 0.65);
        cairo_show_text(cr, nom);

        double bw = (double)(W - gauche - droite) * t[i].total / max;
        if(t[i].total >= seuil) cairo_set_source_rgb(cr, 0.95, 0.55, 0.10);   // orange
        else                    cairo_set_source_rgb(cr, 0.20, 0.45, 0.80);   // bleu
        cairo_rectangle(cr, gauche, y + 3, bw, hl - 8);
        cairo_fill(cr);

        char valeur[20];
        sprintf(valeur, "%d", t[i].total);
        cairo_set_source_rgb(cr, 0, 0, 0);
        cairo_move_to(cr, gauche + bw + 6, y + hl * 0.65);
        cairo_show_text(cr, valeur);
    }
}

gboolean dessiner_res(GtkWidget *w, cairo_t *cr, gpointer d){
    double seuil = (n_res > 0) ? stat_res[0].total : 0;    // seule la plus commandee en orange
    dessiner_barres(w, cr, stat_res, n_res, "Ressources les plus commandees (quantite totale)", seuil);
    return FALSE;
}

gboolean dessiner_ben(GtkWidget *w, cairo_t *cr, gpointer d){
    dessiner_barres(w, cr, stat_ben, n_ben,
                    "Beneficiaires : quantites demandees (orange = au-dessus de la moyenne)", moyenne_ben);
    return FALSE;
}

//   INTERFACE GTK

GtkWidget *label_res, *label_ben, *zone_res, *zone_ben;

void actualiser(void){
    calculer();
    char msg[200];

    if(n_res == 0){
        snprintf(msg, sizeof(msg), "Aucune distribution traitee");
    }
    else{
        snprintf(msg, sizeof(msg), "Ressource la plus commandee : %s (%d unites en %d commande(s))",
                 stat_res[0].nom, stat_res[0].total, stat_res[0].nb);
    }
    gtk_label_set_text(GTK_LABEL(label_res), msg);

    if(n_ben == 0){
        snprintf(msg, sizeof(msg), "Aucune distribution traitee");
    }
    else{
        snprintf(msg, sizeof(msg), "Plus gros demandeur : %s (%d unites) - moyenne par beneficiaire : %.1f",
                 stat_ben[0].nom, stat_ben[0].total, moyenne_ben);
    }
    gtk_label_set_text(GTK_LABEL(label_ben), msg);

    gtk_widget_queue_draw(zone_res);
    gtk_widget_queue_draw(zone_ben);
}

void on_actualiser(GtkWidget *w, gpointer d){
    actualiser();
}

int main(int argc, char **argv)
{
    gtk_init(&argc, &argv);

    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "Statistiques");
    gtk_window_set_default_size(GTK_WINDOW(win), 650, 600);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(box), 10);
    gtk_container_add(GTK_CONTAINER(win), box);

    GtkWidget *b1 = gtk_button_new_with_label("Actualiser");
    g_signal_connect(b1, "clicked", G_CALLBACK(on_actualiser), NULL);

    label_res = gtk_label_new("");
    label_ben = gtk_label_new("");
    gtk_label_set_xalign(GTK_LABEL(label_res), 0);
    gtk_label_set_xalign(GTK_LABEL(label_ben), 0);

    zone_res = gtk_drawing_area_new();
    zone_ben = gtk_drawing_area_new();
    gtk_widget_set_size_request(zone_res, -1, 200);
    gtk_widget_set_size_request(zone_ben, -1, 200);
    gtk_widget_set_vexpand(zone_res, TRUE);
    gtk_widget_set_vexpand(zone_ben, TRUE);
    g_signal_connect(zone_res, "draw", G_CALLBACK(dessiner_res), NULL);
    g_signal_connect(zone_ben, "draw", G_CALLBACK(dessiner_ben), NULL);

    gtk_box_pack_start(GTK_BOX(box), b1, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), label_res, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), zone_res, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), label_ben, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), zone_ben, TRUE, TRUE, 0);

    actualiser();
    gtk_widget_show_all(win);
    gtk_main();
    return 0;
}