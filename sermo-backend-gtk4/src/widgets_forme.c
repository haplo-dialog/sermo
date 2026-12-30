/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widgets_forme.c — une boîte de jauges dessinée en forme libre (gtk4).
 *
 * <hbox render="shape"> ou <vbox render="shape"> autour de 3 à 12 <levelbar> :
 * quand la bibliothèque de rendu est là, la boîte dessine UNE forme, un axe
 * par jauge, à la place de ses barres. Le tracé est dans
 * sermo_metron_forme.h, commun à gtk3 et gtk4.
 *
 * Même montage que l'anneau (widgets_anneau.c) : la boîte est une
 * SermoBoiteForme, une GtkBox dont seul « snapshot » est surchargé. Quand la
 * forme ne peut pas être tracée, elle laisse faire sa classe mère, et l'on
 * voit les barres. Chaque jauge reste une GtkLevelBar, avec sa variable, son
 * <input>, son refresh et sa valeur.
 */
#include <gtk/gtk.h>
#include "widgets_forme.h"
#include "sermo_metron_forme.h"

struct _SermoBoiteForme { GtkBox parent_instance; };
G_DECLARE_FINAL_TYPE(SermoBoiteForme, sermo_boite_forme, SERMO, BOITE_FORME, GtkBox)
G_DEFINE_TYPE(SermoBoiteForme, sermo_boite_forme, GTK_TYPE_BOX)

/* Les jauges de la boîte, dans l'ordre du XML. Rend leur nombre, ou 0 si la
 * boîte ne peut pas être une forme. */
static guint forme_jauges(GtkWidget *boite, GtkLevelBar *jauges[SERMO_METRON_FORME_AXES_MAX])
{
    guint n = 0;

    for (GtkWidget *e = gtk_widget_get_first_child(boite); e; e = gtk_widget_get_next_sibling(e)) {
        if (!GTK_IS_LEVEL_BAR(e) || n == SERMO_METRON_FORME_AXES_MAX
            || !(sermo_metron_borne_max(G_OBJECT(GTK_LEVEL_BAR(e)), gtk_level_bar_get_max_value(GTK_LEVEL_BAR(e)))
                 > sermo_metron_borne_min(G_OBJECT(GTK_LEVEL_BAR(e)), gtk_level_bar_get_min_value(GTK_LEVEL_BAR(e)))))
            return 0;
        jauges[n++] = GTK_LEVEL_BAR(e);
    }
    return n >= SERMO_METRON_FORME_AXES_MIN ? n : 0;
}

static void sermo_boite_forme_snapshot(GtkWidget *boite, GtkSnapshot *snapshot)
{
    GtkLevelBar *jauges[SERMO_METRON_FORME_AXES_MAX];
    double       valeurs[SERMO_METRON_FORME_AXES_MAX], rayons[SERMO_METRON_FORME_AXES_MAX], encre[4];
    GdkRGBA      couleur;
    guint        n, i;
    int          largeur = gtk_widget_get_width(boite), hauteur = gtk_widget_get_height(boite);

    if ((n = forme_jauges(boite, jauges)) && largeur > 0 && hauteur > 0) {
        cairo_t *cr = gtk_snapshot_append_cairo(snapshot,
                          &GRAPHENE_RECT_INIT(0, 0, largeur, hauteur));
        gboolean trace;
        SermoMetronFormeMemoire *memoire;

        for (i = 0; i < n; i++) {
            valeurs[i] = gtk_level_bar_get_value(jauges[i]);
            rayons[i]  = sermo_metron_forme_rayon(valeurs[i],
                sermo_metron_borne_min(G_OBJECT(jauges[i]), gtk_level_bar_get_min_value(jauges[i])), sermo_metron_borne_max(G_OBJECT(jauges[i]), gtk_level_bar_get_max_value(jauges[i])));
        }
        gtk_widget_get_color(boite, &couleur);
        encre[0] = couleur.red; encre[1] = couleur.green; encre[2] = couleur.blue; encre[3] = couleur.alpha;
        /* FALSE : rien n'a été tracé, le calque reste vide. */
        /* Le relevé du moment entre dans la mémoire s'il diffère du dernier. */
        if ((memoire = sermo_metron_forme_memoire(G_OBJECT(boite)))) {
            sermo_metron_forme_memoire_relever(memoire, rayons, n);
            trace = sermo_metron_forme_tracer(cr, gtk_widget_get_pango_context(boite),
                        largeur, hauteur, memoire->rayons, memoire->tranches, n,
                        memoire->echos, valeurs, encre);
        } else {
            trace = sermo_metron_forme_tracer(cr, gtk_widget_get_pango_context(boite),
                        largeur, hauteur, rayons, 1, n, 0, valeurs, encre);
        }
        cairo_destroy(cr);
        if (trace)
            return;
    }
    GTK_WIDGET_CLASS(sermo_boite_forme_parent_class)->snapshot(boite, snapshot);
}

static void sermo_boite_forme_class_init(SermoBoiteFormeClass *classe)
{
    GTK_WIDGET_CLASS(classe)->snapshot = sermo_boite_forme_snapshot;
}

static void sermo_boite_forme_init(SermoBoiteForme *boite) {}

GtkWidget *widgets_forme_boite(GtkOrientation orientation, int espacement)
{
    if (!sermo_metron_forme_fonctions(NULL, NULL)) {
        g_warning("render=\"shape\": no rendering library, drawing the ordinary bars.");
        return gtk_box_new(orientation, espacement);
    }
    return g_object_new(sermo_boite_forme_get_type(),
                        "orientation", orientation, "spacing", espacement, NULL);
}

static void forme_redessiner(GObject *jauge, GParamSpec *pspec, gpointer boite)
{
    gtk_widget_queue_draw(GTK_WIDGET(boite));
}

void widgets_forme_installer(GtkWidget *boite, const char *echos)
{
    GtkLevelBar *jauges[SERMO_METRON_FORME_AXES_MAX];
    guint        n, i;

    if (!SERMO_IS_BOITE_FORME(boite))
        return;   /* pas de bibliothèque : déjà dit à la création */
    if (!(n = forme_jauges(boite, jauges))) {
        g_warning("render=\"shape\": the box must hold %u to %u <levelbar> and nothing else; drawing it as usual.",
                  SERMO_METRON_FORME_AXES_MIN, SERMO_METRON_FORME_AXES_MAX);
        return;
    }
    for (i = 0; i < n; i++)
        g_signal_connect(jauges[i], "notify::value", G_CALLBACK(forme_redessiner), boite);
    gtk_widget_set_size_request(boite, SERMO_METRON_FORME_LARGEUR, SERMO_METRON_FORME_HAUTEUR);
    sermo_metron_forme_memoire_poser(G_OBJECT(boite), sermo_metron_forme_echos_lire(echos));
}
