/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_levelbar.c:
 * Gtkdialog - A small utility for fast and easy GUI building.
 * Copyright (C) 2026  haplo-dialog <devel@haplo-dialog.fr>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
 *
 * GtkLevelBar — affichage non interactif d'un niveau (jauge).
 *
 * Syntaxe XML :
 *   <levelbar>
 *     <variable>MY_LEVEL</variable>
 *     <input>echo 0.7</input>          <!-- valeur courante -->
 *   </levelbar>
 *
 *   <levelbar range-min="0" range-max="100" mode="discrete"></levelbar>
 *
 * Attributs de tag :
 *   range-min="x"   — valeur minimale (défaut : 0.0)
 *   range-max="x"   — valeur maximale (défaut : 1.0)
 *   mode="continuous|discrete"  — mode d'affichage (défaut : continuous)
 *
 * Variable exportée :
 *   MY_LEVEL=<valeur courante>
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <math.h>
#include <gtk/gtk.h>
#include "config.h"
#include "gtk3d.h"
#include "attributes.h"
#include "automaton.h"
#include "widgets.h"
#include "signals.h"
#include "tag_attributes.h"
#include "sermo_input.h"
#include "sermo_metron.h"
#include "sermo_metron_courbe.h"

//#define DEBUG_CONTENT
//#define DEBUG_TRANSITS

static void widget_levelbar_input_by_command(variable *var, char *command);
static void widget_levelbar_input_by_file(variable *var, char *filename);
static void widget_levelbar_input_by_items(variable *var);

/***********************************************************************
 * render="gauge" : la jauge en arc, par libmetron-rendu si elle est là *
 ***********************************************************************/

/* <levelbar render="gauge"> demande un dessin en arc. Le widget RESTE une
 * GtkLevelBar : valeur, bornes, <input>, refresh et sortie des variables ne
 * changent pas d'une ligne. Seul le dessin est remplacé, et seulement si la
 * bibliothèque de rendu est là (sermo_metron.h). Sinon : la barre ordinaire. */

/* Signal « draw » de la GtkLevelBar en mode jauge. TRUE : le dessin est fait,
 * la barre ordinaire n'est pas tracée. FALSE : on la laisse se dessiner. */
static gboolean levelbar_jauge_draw(GtkWidget *widget, cairo_t *cr, gpointer data)
{
	SermoMetronJaugeDessiner dessiner = sermo_metron_jauge();
	GtkLevelBar     *barre = GTK_LEVEL_BAR(widget);
	SermoMetronJauge jauge;
	GdkRGBA          encre;
	PangoLayout     *texte;
	PangoFontDescription *police;
	gchar            tampon[G_ASCII_DTOSTR_BUF_SIZE];
	gint             largeur, hauteur, tl, th, etat;
	gdouble          cx, cy, rayon;

	if (!dessiner)
		return FALSE;
	largeur = gtk_widget_get_allocated_width(widget);
	hauteur = gtk_widget_get_allocated_height(widget);
	cx = largeur / 2.0;
	cy = hauteur / 2.0;
	rayon = MIN(largeur, hauteur) / 2.0 - 10.0;
	if (rayon < 16.0)
		return FALSE;   /* trop petit pour un arc lisible : la barre */

	jauge.valeur    = gtk_level_bar_get_value(barre);
	jauge.minimum   = sermo_metron_borne_min(G_OBJECT(barre), gtk_level_bar_get_min_value(barre));
	jauge.maximum   = sermo_metron_borne_max(G_OBJECT(barre), gtk_level_bar_get_max_value(barre));
	if (!sermo_metron_etendue_valide(jauge.minimum, jauge.maximum))
		return FALSE;   /* étendue qu'on ne peut pas dessiner : la barre */
	etat = sermo_metron_seuils_appliquer(G_OBJECT(widget), &jauge);
	jauge.lumineux  = TRUE;
	cairo_save(cr);
	if (!dessiner(cr, cx, cy, rayon, &jauge)) {
		cairo_restore(cr);
		return FALSE;   /* bornes refusées par la bibliothèque : la barre */
	}
	cairo_restore(cr);

	/* La valeur, écrite comme elle sort dans la variable. */
	texte = gtk_widget_create_pango_layout(widget,
		g_ascii_formatd(tampon, sizeof tampon, "%g", jauge.valeur));
	police = pango_font_description_new();
	pango_font_description_set_absolute_size(police, rayon * 0.42 * PANGO_SCALE);
	pango_font_description_set_weight(police, PANGO_WEIGHT_BOLD);
	pango_layout_set_font_description(texte, police);
	pango_font_description_free(police);
	pango_layout_get_pixel_size(texte, &tl, &th);
	gtk_style_context_get_color(gtk_widget_get_style_context(widget),
		gtk_widget_get_state_flags(widget), &encre);
	gdk_cairo_set_source_rgba(cr, &encre);
	cairo_move_to(cr, cx - tl / 2.0, cy - th / 2.0);
	pango_cairo_show_layout(cr, texte);
	g_object_unref(texte);
	sermo_metron_repere(cr, cx, cy + th / 2.0 + rayon * 0.06, rayon * 0.16, etat);
	return TRUE;
}

/***********************************************************************
 * render="trend" : la courbe des dernières valeurs                    *
 ***********************************************************************/

/* <levelbar render="trend"> : même principe que render="gauge". Le widget reste
 * une GtkLevelBar ; il garde en plus ses dernières valeurs, un point par
 * refresh (levelbar_courbe_point), et les dessine en courbe. Le tracé est dans
 * sermo_metron_courbe.h, commun à gtk3 et gtk4. */

/* Signal « draw » en mode courbe. FALSE : la barre ordinaire se dessine. */
static gboolean levelbar_courbe_draw(GtkWidget *widget, cairo_t *cr, gpointer data)
{
	GtkLevelBar  *barre = GTK_LEVEL_BAR(widget);
	const double *b = g_object_get_data(G_OBJECT(widget), SERMO_METRON_CLE_SEUIL_BAS);
	const double *h = g_object_get_data(G_OBJECT(widget), SERMO_METRON_CLE_SEUIL_HAUT);
	GdkRGBA       couleur;
	double        encre[4];

	gtk_style_context_get_color(gtk_widget_get_style_context(widget),
		gtk_widget_get_state_flags(widget), &couleur);
	encre[0] = couleur.red; encre[1] = couleur.green; encre[2] = couleur.blue; encre[3] = couleur.alpha;
	return sermo_metron_courbe_tracer(cr, gtk_widget_get_pango_context(widget),
		gtk_widget_get_allocated_width(widget), gtk_widget_get_allocated_height(widget),
		sermo_metron_courbe(G_OBJECT(widget)),
		sermo_metron_borne_min(G_OBJECT(barre), gtk_level_bar_get_min_value(barre)), sermo_metron_borne_max(G_OBJECT(barre), gtk_level_bar_get_max_value(barre)),
		b ? *b : NAN, h ? *h : NAN, encre);
}

/* Un refresh vient de passer : la valeur du moment devient un point de la
 * courbe, même si elle n'a pas changé — une valeur stable trace un plat. Sans
 * effet sur une jauge qui n'est pas en courbe. */
static void levelbar_courbe_point(GtkWidget *widget)
{
	SermoMetronCourbe *courbe = sermo_metron_courbe(G_OBJECT(widget));

	if (!courbe)
		return;
	sermo_metron_courbe_ajouter(courbe, gtk_level_bar_get_value(GTK_LEVEL_BAR(widget)));
	gtk_widget_queue_draw(widget);
}

/***********************************************************************
 * Clear                                                               *
 ***********************************************************************/

void widget_levelbar_clear(variable *var)
{
#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Entering.\n", __func__);
#endif
	gtk_level_bar_set_value(GTK_LEVEL_BAR(var->Widget), 0.0);
#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Exiting.\n", __func__);
#endif
}

/***********************************************************************
 * Create                                                              *
 ***********************************************************************/

GtkWidget *widget_levelbar_create(
	AttributeSet *Attr, tag_attr *attr, gint Type)
{
	GtkWidget  *widget;
	gchar      *value;
	gdouble     range_min = 0.0;
	gdouble     range_max = 1.0;

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Entering.\n", __func__);
#endif

	if (attr) {
		if ((value = get_tag_attribute(attr, "range-min")))
			range_min = g_ascii_strtod(value, NULL);
		if ((value = get_tag_attribute(attr, "range-max")))
			range_max = g_ascii_strtod(value, NULL);
	}

	widget = gtk_level_bar_new_for_interval(range_min, range_max);
	sermo_metron_bornes_poser(G_OBJECT(widget), range_min, range_max);

	if (attr) {
		if ((value = get_tag_attribute(attr, "mode"))) {
			if (g_ascii_strcasecmp(value, "discrete") == 0)
				gtk_level_bar_set_mode(GTK_LEVEL_BAR(widget),
					GTK_LEVEL_BAR_MODE_DISCRETE);
			else
				gtk_level_bar_set_mode(GTK_LEVEL_BAR(widget),
					GTK_LEVEL_BAR_MODE_CONTINUOUS);
		}
		if ((value = get_tag_attribute(attr, "render"))
		    && g_ascii_strcasecmp(value, "gauge") == 0) {
			if (sermo_metron_jauge()) {
				g_signal_connect(widget, "draw",
					G_CALLBACK(levelbar_jauge_draw), NULL);
				gtk_widget_set_size_request(widget, 140, 140);
				sermo_metron_seuils_poser(G_OBJECT(widget),
					sermo_metron_seuil_lire("threshold-low",
						get_tag_attribute(attr, "threshold-low")),
					sermo_metron_seuil_lire("threshold-high",
						get_tag_attribute(attr, "threshold-high")));
			} else {
				g_warning("render=\"gauge\": no rendering library, drawing the ordinary bar.");
			}
		}
		if (value && g_ascii_strcasecmp(value, "trend") == 0) {
			if (sermo_metron()->trait) {
				sermo_metron_courbe_poser(G_OBJECT(widget),
					sermo_metron_courbe_points_lire(
						get_tag_attribute(attr, "trend-points")));
				g_signal_connect(widget, "draw",
					G_CALLBACK(levelbar_courbe_draw), NULL);
				gtk_widget_set_size_request(widget,
					SERMO_METRON_COURBE_LARGEUR, SERMO_METRON_COURBE_HAUTEUR);
				sermo_metron_seuils_poser(G_OBJECT(widget),
					sermo_metron_seuil_lire("threshold-low",
						get_tag_attribute(attr, "threshold-low")),
					sermo_metron_seuil_lire("threshold-high",
						get_tag_attribute(attr, "threshold-high")));
			} else {
				g_warning("render=\"trend\": no rendering library, drawing the ordinary bar.");
			}
		}
	}

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Exiting.\n", __func__);
#endif
	return widget;
}

/***********************************************************************
 * Environment Variable All Construct                                  *
 ***********************************************************************/

gchar *widget_levelbar_envvar_all_construct(variable *var)
{
	/* Not connected by default */
	return g_strdup("");
}

/***********************************************************************
 * Environment Variable Construct                                      *
 ***********************************************************************/

gchar *widget_levelbar_envvar_construct(GtkWidget *widget)
{
	gdouble  value;

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Entering.\n", __func__);
#endif

	value = gtk_level_bar_get_value(GTK_LEVEL_BAR(widget));

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Exiting.\n", __func__);
#endif
	/* ⛔ g_strdup_printf suit la LOCALE : sous fr_FR, « %g » de 0.5 écrit
	 * « 0,5 ». La valeur exportée dépendait donc de la machine — mesuré le
	 * 2026-09-14 : LB="0,5" ici, LB="0.5" sous LC_ALL=C, même binaire, même
	 * script. C'est la règle de g_ascii_strtod appliquée à l'ÉCRITURE : un
	 * nombre qui traverse un script shell s'écrit avec un point. */
	{
		gchar tampon[G_ASCII_DTOSTR_BUF_SIZE];
		return g_strdup(g_ascii_formatd(tampon, sizeof tampon, "%g", value));
	}
}

/***********************************************************************
 * Fileselect                                                          *
 ***********************************************************************/

void widget_levelbar_fileselect(
	variable *var, const char *name, const char *value)
{
	g_warning("%s(): Fileselect not implemented for this widget.", __func__);
}

/***********************************************************************
 * Refresh                                                             *
 ***********************************************************************/

void widget_levelbar_refresh(variable *var)
{
	GList   *element;
	gchar   *act;
	gint     initialised = FALSE;

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Entering.\n", __func__);
#endif

	if (g_object_get_data(G_OBJECT(var->Widget), "_initialised") != NULL)
		initialised = GPOINTER_TO_INT(
			g_object_get_data(G_OBJECT(var->Widget), "_initialised"));

	/* <input> — la sortie de commande est la nouvelle valeur */
	act = attributeset_get_first(&element, var->Attributes, ATTR_INPUT);
	while (act) {
		if (input_is_shell_command(act))
			widget_levelbar_input_by_command(var, act + 8);
		if (strncasecmp(act, "file:", 5) == 0 && strlen(act) > 5) {
			if (!initialised)
				widget_file_monitor_try_create(var, act + 5);
			widget_levelbar_input_by_file(var, act + 5);
		}
		act = attributeset_get_next(&element, var->Attributes, ATTR_INPUT);
	}

	if (attributeset_is_avail(var->Attributes, ATTR_ITEM))
		widget_levelbar_input_by_items(var);

	if (!initialised) {
		if (attributeset_is_avail(var->Attributes, ATTR_LABEL))
			g_warning("%s(): <label> not implemented for this widget.", __func__);
		if (attributeset_is_avail(var->Attributes, ATTR_DEFAULT)) {
			gchar *def = attributeset_get_first(&element, var->Attributes, ATTR_DEFAULT);
			if (def)
				gtk_level_bar_set_value(GTK_LEVEL_BAR(var->Widget),
					g_ascii_strtod(def, NULL));
		}
		if ((attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "false")) ||
		    (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "disabled")) ||
		    (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "no")) ||
		    (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "0")))
			gtk_widget_set_sensitive(var->Widget, FALSE);
	}
	levelbar_courbe_point(var->Widget);

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Exiting.\n", __func__);
#endif
}

/***********************************************************************
 * Removeselected                                                      *
 ***********************************************************************/

void widget_levelbar_removeselected(variable *var)
{
	g_warning("%s(): Removeselected not implemented for this widget.", __func__);
}

/***********************************************************************
 * Save                                                                *
 ***********************************************************************/

void widget_levelbar_save(variable *var)
{
	g_warning("%s(): Save not implemented for this widget.", __func__);
}

/***********************************************************************
 * Input by Command                                                    *
 ***********************************************************************/

static void widget_levelbar_input_by_command(variable *var, char *command)
{
	FILE  *infile;
	gchar  line[64];
	gint   count;

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Entering.\n", __func__);
#endif

	if ((infile = widget_opencommand(command))) {
		if (fgets(line, sizeof(line), infile)) {
			line[sizeof(line) - 1] = 0;
			for (count = (gint)strlen(line) - 1; count >= 0; count--)
				if (line[count] == 13 || line[count] == 10) line[count] = 0;
			gtk_level_bar_set_value(GTK_LEVEL_BAR(var->Widget),
				g_ascii_strtod(line, NULL));
		}
		fclose(infile);
	} else {
		g_warning("%s(): Couldn't open '%s' for reading.", __func__, command);
	}

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Exiting.\n", __func__);
#endif
}

/***********************************************************************
 * Input by File                                                       *
 ***********************************************************************/

static void widget_levelbar_input_by_file(variable *var, char *filename)
{
	FILE  *infile;
	gchar  line[64];
	gint   count;

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Entering.\n", __func__);
#endif

	if ((infile = sermo_fopen_input(filename))) {
		if (fgets(line, sizeof(line), infile)) {
			line[sizeof(line) - 1] = 0;
			for (count = (gint)strlen(line) - 1; count >= 0; count--)
				if (line[count] == 13 || line[count] == 10) line[count] = 0;
			gtk_level_bar_set_value(GTK_LEVEL_BAR(var->Widget),
				g_ascii_strtod(line, NULL));
		}
		fclose(infile);
	} else {
		g_warning("%s(): Couldn't open '%s' for reading.", __func__, filename);
	}

#ifdef DEBUG_TRANSITS
	fprintf(stderr, "%s(): Exiting.\n", __func__);
#endif
}

/***********************************************************************
 * Input by Items                                                      *
 ***********************************************************************/

static void widget_levelbar_input_by_items(variable *var)
{
	g_warning("%s(): <item> not implemented for this widget.", __func__);
}
