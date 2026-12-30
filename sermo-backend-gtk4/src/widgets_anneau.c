/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widgets_anneau.c — une boîte de jauges dessinée en anneau (gtk4).
 *
 * <hbox render="ring"> ou <vbox render="ring"> autour de plusieurs <levelbar> :
 * quand la bibliothèque de rendu est là, la boîte dessine UN anneau, une part
 * par jauge, à la place de ses barres. Le tracé est dans
 * sermo_metron_anneau.h, commun à gtk3 et gtk4.
 *
 * GTK4 n'a plus de signal « draw » : le dessin d'un widget se reprend en
 * surchargeant « snapshot » dans une classe dérivée. La boîte est donc une
 * SermoBoiteAnneau, une GtkBox à qui rien d'autre n'est changé : même
 * orientation, même espacement, mêmes enfants. Quand l'anneau ne peut pas être
 * tracé, elle laisse faire sa classe mère, et l'on voit les barres.
 *
 * Chaque jauge reste une GtkLevelBar, avec sa variable, son <input>, son
 * refresh et sa valeur.
 *
 * Un anneau qui mentirait n'est pas dessiné :
 *   - autre chose qu'une <levelbar> dans la boîte, aucune jauge, ou plus de douze ;
 *   - une jauge dont l'étendue ne part pas de zéro (sa part ne serait pas sa valeur) ;
 *   - un total nul.
 */
#include <gtk/gtk.h>
#include "widgets_anneau.h"
#include "sermo_metron_anneau.h"

struct _SermoBoiteAnneau { GtkBox parent_instance; };
G_DECLARE_FINAL_TYPE(SermoBoiteAnneau, sermo_boite_anneau, SERMO, BOITE_ANNEAU, GtkBox)
G_DEFINE_TYPE(SermoBoiteAnneau, sermo_boite_anneau, GTK_TYPE_BOX)

/* Les jauges de la boîte, dans l'ordre du XML. Rend leur nombre, ou 0 si la
 * boîte ne peut pas être un anneau. */
static guint anneau_jauges(GtkWidget *boite, GtkLevelBar *jauges[SERMO_METRON_PARTS_MAX])
{
    guint n = 0;

    for (GtkWidget *e = gtk_widget_get_first_child(boite); e; e = gtk_widget_get_next_sibling(e)) {
        if (!GTK_IS_LEVEL_BAR(e) || n == SERMO_METRON_PARTS_MAX
            || sermo_metron_borne_min(G_OBJECT(GTK_LEVEL_BAR(e)), gtk_level_bar_get_min_value(GTK_LEVEL_BAR(e))) != 0.0)
            return 0;
        jauges[n++] = GTK_LEVEL_BAR(e);
    }
    return n;
}

static void sermo_boite_anneau_snapshot(GtkWidget *boite, GtkSnapshot *snapshot)
{
    GtkLevelBar *jauges[SERMO_METRON_PARTS_MAX];
    double       parts[SERMO_METRON_PARTS_MAX], encre[4];
    GdkRGBA      couleur;
    guint        n, i;
    int          largeur = gtk_widget_get_width(boite), hauteur = gtk_widget_get_height(boite);

    if ((n = anneau_jauges(boite, jauges)) && largeur > 0 && hauteur > 0) {
        cairo_t *cr = gtk_snapshot_append_cairo(snapshot,
                          &GRAPHENE_RECT_INIT(0, 0, largeur, hauteur));
        gboolean trace;

        for (i = 0; i < n; i++)
            parts[i] = gtk_level_bar_get_value(jauges[i]);
        gtk_widget_get_color(boite, &couleur);
        encre[0] = couleur.red; encre[1] = couleur.green; encre[2] = couleur.blue; encre[3] = couleur.alpha;
        /* FALSE : rien n'a été tracé, le calque reste vide. */
        trace = sermo_metron_anneau_tracer(cr, gtk_widget_get_pango_context(boite),
                                           largeur, hauteur, parts, n, encre);
        cairo_destroy(cr);
        if (trace)
            return;
    }
    GTK_WIDGET_CLASS(sermo_boite_anneau_parent_class)->snapshot(boite, snapshot);
}

static void sermo_boite_anneau_class_init(SermoBoiteAnneauClass *classe)
{
    GTK_WIDGET_CLASS(classe)->snapshot = sermo_boite_anneau_snapshot;
}

static void sermo_boite_anneau_init(SermoBoiteAnneau *boite) {}

GtkWidget *widgets_anneau_boite(GtkOrientation orientation, int espacement)
{
    if (!sermo_metron()->anneau) {
        g_warning("render=\"ring\": no rendering library, drawing the ordinary bars.");
        return gtk_box_new(orientation, espacement);
    }
    return g_object_new(sermo_boite_anneau_get_type(),
                        "orientation", orientation, "spacing", espacement, NULL);
}

static void anneau_redessiner(GObject *jauge, GParamSpec *pspec, gpointer boite)
{
    gtk_widget_queue_draw(GTK_WIDGET(boite));
}

void widgets_anneau_installer(GtkWidget *boite)
{
    GtkLevelBar *jauges[SERMO_METRON_PARTS_MAX];
    guint        n, i;

    if (!SERMO_IS_BOITE_ANNEAU(boite))
        return;   /* pas de bibliothèque : déjà dit à la création */
    if (!(n = anneau_jauges(boite, jauges))) {
        g_warning("render=\"ring\": the box must hold 1 to %d <levelbar> whose range starts at 0, and nothing else; drawing it as usual.",
                  SERMO_METRON_PARTS_MAX);
        return;
    }
    for (i = 0; i < n; i++)
        g_signal_connect(jauges[i], "notify::value", G_CALLBACK(anneau_redessiner), boite);
    gtk_widget_set_size_request(boite, SERMO_METRON_ANNEAU_LARGEUR, SERMO_METRON_ANNEAU_HAUTEUR);
}
