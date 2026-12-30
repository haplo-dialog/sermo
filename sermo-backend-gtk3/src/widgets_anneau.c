/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widgets_anneau.c — une boîte de jauges dessinée en anneau (gtk3).
 *
 * <hbox render="ring"> ou <vbox render="ring"> autour de plusieurs <levelbar> :
 * quand la bibliothèque de rendu est là, la boîte dessine UN anneau, une part
 * par jauge, à la place de ses barres. Le tracé est dans
 * sermo_metron_anneau.h, commun à gtk3 et gtk4.
 *
 * Rien d'autre ne change. Chaque jauge reste une GtkLevelBar, avec sa
 * variable, son <input>, son refresh et sa valeur ; la boîte reste une GtkBox
 * et garde ses enfants. Seul le signal « draw » de la boîte est repris.
 *
 * Un anneau qui mentirait n'est pas dessiné, et la boîte montre ses barres :
 *   - autre chose qu'une <levelbar> dans la boîte, aucune jauge, ou plus de douze ;
 *   - une jauge dont l'étendue ne part pas de zéro (sa part ne serait pas sa valeur) ;
 *   - un total nul.
 */
#include <gtk/gtk.h>
#include "widgets_anneau.h"
#include "sermo_metron_anneau.h"

/* Les jauges de la boîte, dans l'ordre du XML. Rend leur nombre, ou 0 si la
 * boîte ne peut pas être un anneau. */
static guint anneau_jauges(GtkWidget *boite, GtkLevelBar *jauges[SERMO_METRON_PARTS_MAX])
{
	GList *enfants = gtk_container_get_children(GTK_CONTAINER(boite));
	guint  n = 0;

	for (GList *e = enfants; e; e = e->next) {
		if (!GTK_IS_LEVEL_BAR(e->data) || n == SERMO_METRON_PARTS_MAX
		    || sermo_metron_borne_min(G_OBJECT(GTK_LEVEL_BAR(e->data)), gtk_level_bar_get_min_value(GTK_LEVEL_BAR(e->data))) != 0.0) {
			n = 0;
			break;
		}
		jauges[n++] = GTK_LEVEL_BAR(e->data);
	}
	g_list_free(enfants);
	return n;
}

/* Signal « draw » de la boîte. TRUE : l'anneau est tracé, les barres ne le sont
 * pas. FALSE : la boîte se dessine comme d'habitude. */
static gboolean anneau_draw(GtkWidget *boite, cairo_t *cr, gpointer data)
{
	GtkLevelBar *jauges[SERMO_METRON_PARTS_MAX];
	double       parts[SERMO_METRON_PARTS_MAX], encre[4];
	GdkRGBA      couleur;
	guint        n, i;

	if (!(n = anneau_jauges(boite, jauges)))
		return FALSE;
	for (i = 0; i < n; i++)
		parts[i] = gtk_level_bar_get_value(jauges[i]);
	gtk_style_context_get_color(gtk_widget_get_style_context(boite),
		gtk_widget_get_state_flags(boite), &couleur);
	encre[0] = couleur.red; encre[1] = couleur.green; encre[2] = couleur.blue; encre[3] = couleur.alpha;
	return sermo_metron_anneau_tracer(cr, gtk_widget_get_pango_context(boite),
		gtk_widget_get_allocated_width(boite), gtk_widget_get_allocated_height(boite),
		parts, n, encre);
}

static void anneau_redessiner(GObject *jauge, GParamSpec *pspec, gpointer boite)
{
	gtk_widget_queue_draw(GTK_WIDGET(boite));
}

void widgets_anneau_installer(GtkWidget *boite)
{
	GtkLevelBar *jauges[SERMO_METRON_PARTS_MAX];
	guint        n, i;

	if (!sermo_metron()->anneau) {
		g_warning("render=\"ring\": no rendering library, drawing the ordinary bars.");
		return;
	}
	if (!(n = anneau_jauges(boite, jauges))) {
		g_warning("render=\"ring\": the box must hold 1 to %d <levelbar> whose range starts at 0, and nothing else; drawing it as usual.",
			SERMO_METRON_PARTS_MAX);
		return;
	}
	for (i = 0; i < n; i++)
		g_signal_connect(jauges[i], "notify::value", G_CALLBACK(anneau_redessiner), boite);
	g_signal_connect(boite, "draw", G_CALLBACK(anneau_draw), NULL);
	gtk_widget_set_size_request(boite, SERMO_METRON_ANNEAU_LARGEUR, SERMO_METRON_ANNEAU_HAUTEUR);
}
