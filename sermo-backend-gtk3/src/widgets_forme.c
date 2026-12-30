/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widgets_forme.c — une boîte de jauges dessinée en forme libre (gtk3).
 *
 * <hbox render="shape"> ou <vbox render="shape"> autour de 3 à 12 <levelbar> :
 * quand la bibliothèque de rendu est là, la boîte dessine UNE forme, un axe
 * par jauge, à la place de ses barres. Le tracé est dans
 * sermo_metron_forme.h, commun à gtk3 et gtk4.
 *
 * Rien d'autre ne change. Chaque jauge reste une GtkLevelBar, avec sa
 * variable, son <input>, son refresh et sa valeur ; la boîte reste une GtkBox
 * et garde ses enfants. Seul le signal « draw » de la boîte est repris.
 *
 * La forme n'est pas dessinée, et la boîte montre ses barres, quand elle
 * contient autre chose qu'une <levelbar>, moins de trois jauges ou plus de
 * douze, ou une jauge dont les bornes ne font pas une étendue.
 */
#include <gtk/gtk.h>
#include "widgets_forme.h"
#include "sermo_metron_forme.h"

/* Les jauges de la boîte, dans l'ordre du XML. Rend leur nombre, ou 0 si la
 * boîte ne peut pas être une forme. */
static guint forme_jauges(GtkWidget *boite, GtkLevelBar *jauges[SERMO_METRON_FORME_AXES_MAX])
{
	GList *enfants = gtk_container_get_children(GTK_CONTAINER(boite));
	guint  n = 0;

	for (GList *e = enfants; e; e = e->next) {
		if (!GTK_IS_LEVEL_BAR(e->data) || n == SERMO_METRON_FORME_AXES_MAX
		    || !(sermo_metron_borne_max(G_OBJECT(GTK_LEVEL_BAR(e->data)), gtk_level_bar_get_max_value(GTK_LEVEL_BAR(e->data)))
		         > sermo_metron_borne_min(G_OBJECT(GTK_LEVEL_BAR(e->data)), gtk_level_bar_get_min_value(GTK_LEVEL_BAR(e->data))))) {
			n = 0;
			break;
		}
		jauges[n++] = GTK_LEVEL_BAR(e->data);
	}
	g_list_free(enfants);
	return n >= SERMO_METRON_FORME_AXES_MIN ? n : 0;
}

/* Signal « draw » de la boîte. TRUE : la forme est tracée, les barres ne le
 * sont pas. FALSE : la boîte se dessine comme d'habitude. */
static gboolean forme_draw(GtkWidget *boite, cairo_t *cr, gpointer data)
{
	GtkLevelBar *jauges[SERMO_METRON_FORME_AXES_MAX];
	double       valeurs[SERMO_METRON_FORME_AXES_MAX], rayons[SERMO_METRON_FORME_AXES_MAX], encre[4];
	GdkRGBA      couleur;
	guint        n, i;
	SermoMetronFormeMemoire *memoire;

	if (!(n = forme_jauges(boite, jauges)))
		return FALSE;
	for (i = 0; i < n; i++) {
		valeurs[i] = gtk_level_bar_get_value(jauges[i]);
		rayons[i]  = sermo_metron_forme_rayon(valeurs[i],
			sermo_metron_borne_min(G_OBJECT(jauges[i]), gtk_level_bar_get_min_value(jauges[i])), sermo_metron_borne_max(G_OBJECT(jauges[i]), gtk_level_bar_get_max_value(jauges[i])));
	}
	gtk_style_context_get_color(gtk_widget_get_style_context(boite),
		gtk_widget_get_state_flags(boite), &couleur);
	encre[0] = couleur.red; encre[1] = couleur.green; encre[2] = couleur.blue; encre[3] = couleur.alpha;
	/* Le relevé du moment entre dans la mémoire s'il diffère du dernier. */
	if ((memoire = sermo_metron_forme_memoire(G_OBJECT(boite)))) {
		sermo_metron_forme_memoire_relever(memoire, rayons, n);
		return sermo_metron_forme_tracer(cr, gtk_widget_get_pango_context(boite),
			gtk_widget_get_allocated_width(boite), gtk_widget_get_allocated_height(boite),
			memoire->rayons, memoire->tranches, n, memoire->echos, valeurs, encre);
	}
	return sermo_metron_forme_tracer(cr, gtk_widget_get_pango_context(boite),
		gtk_widget_get_allocated_width(boite), gtk_widget_get_allocated_height(boite),
		rayons, 1, n, 0, valeurs, encre);
}

static void forme_redessiner(GObject *jauge, GParamSpec *pspec, gpointer boite)
{
	gtk_widget_queue_draw(GTK_WIDGET(boite));
}

void widgets_forme_installer(GtkWidget *boite, const char *echos)
{
	GtkLevelBar *jauges[SERMO_METRON_FORME_AXES_MAX];
	guint        n, i;

	if (!sermo_metron_forme_fonctions(NULL, NULL)) {
		g_warning("render=\"shape\": no rendering library, drawing the ordinary bars.");
		return;
	}
	if (!(n = forme_jauges(boite, jauges))) {
		g_warning("render=\"shape\": the box must hold %u to %u <levelbar> and nothing else; drawing it as usual.",
			SERMO_METRON_FORME_AXES_MIN, SERMO_METRON_FORME_AXES_MAX);
		return;
	}
	for (i = 0; i < n; i++)
		g_signal_connect(jauges[i], "notify::value", G_CALLBACK(forme_redessiner), boite);
	g_signal_connect(boite, "draw", G_CALLBACK(forme_draw), NULL);
	sermo_metron_forme_memoire_poser(G_OBJECT(boite), sermo_metron_forme_echos_lire(echos));
	gtk_widget_set_size_request(boite, SERMO_METRON_FORME_LARGEUR, SERMO_METRON_FORME_HAUTEUR);
}
