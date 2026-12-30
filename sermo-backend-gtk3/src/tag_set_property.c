/* tag_set_property.c — bridge attributs→widgets, version GObject (backend gtk3). */
/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * tag_attributes.c:
 * Gtkdialog - A small utility for fast and easy GUI building.
 * Copyright (C) 2003-2007  László Pere <pipas@linux.pte.hu>
 * Copyright (C) 2012       Thunor <thunorsif@hotmail.com>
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
 */

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <string.h>
#include "gtk3d.h"
#include "attributes.h"
#include "tag_attributes.h"

typedef struct property {
	gchar *name;
	GType type;
} property;

extern gboolean option_no_warning;

/***********************************************************************
 *                                                                     *
 ***********************************************************************/
static gboolean try_set_property(GtkWidget *widget, namevalue  *nameval)
{
	GParamSpec       *paramspec;
	gint              n = 0;

	g_assert(nameval != NULL && GTK_IS_WIDGET(widget));

#ifdef DEBUG
	g_message("%s(): Start on '%s' = '%s'", __func__, 
			nameval->name, nameval->value);
#endif

	/* Thunor: The visible property should not be modified here */
	if (strcmp(nameval->name, "visible") == 0) {
#ifdef DEBUG
		fprintf(stderr, "%s(): not applying visible property\n", __func__);
#endif
		return FALSE;
	}

	/*
	 * If the widget -- or its parents -- has not got this property
	 * we set this as data.
	 */
	paramspec = g_object_class_find_property(G_OBJECT_GET_CLASS(widget), 
			nameval->name);
	if (paramspec == NULL){
		g_object_set_data(G_OBJECT(widget), nameval->name, 
				g_strdup(nameval->value)); 
		return FALSE;
	}
	
	/* Bug fix: operator precedence — !x & y evaluates (!x) & y, not !(x & y).
	 * Without the parentheses, the writable check was always wrong on non-zero flags. */
	if (!(paramspec->flags & G_PARAM_WRITABLE)) {
		if (!option_no_warning)
			g_warning("%s(): Property '%s' is not writable.",
				__func__, nameval->name);
		return FALSE;
	}
	
	/* Propriete ENUMEREE (tab-pos, image-position, relief…) : la valeur est
	 * un NOM ("top", "left") — la branche par defaut la passait a atoi(),
	 * donc 0 : tab-pos="top" donnait des onglets a GAUCHE. Resolution par
	 * surnom, puis nom, puis nombre. */
	if (G_TYPE_IS_ENUM(paramspec->value_type)) {
		GEnumClass *ec = G_PARAM_SPEC_ENUM(paramspec)->enum_class;
		GEnumValue *ev = g_enum_get_value_by_nick(ec, nameval->value);
		if (!ev) ev = g_enum_get_value_by_name(ec, nameval->value);
		gint iv = ev ? ev->value : atoi(nameval->value);
		g_object_set(G_OBJECT(widget), nameval->name, iv, NULL);
		return TRUE;
	}

	switch (paramspec->value_type) {
		case G_TYPE_BOOLEAN:
			g_object_set(G_OBJECT(widget),
					nameval->name,
					!strcasecmp(nameval->value, "true"),
						NULL);
			break;

		case G_TYPE_INT:
			g_object_set(G_OBJECT(widget),
					nameval->name,
					atoi(nameval->value),
					NULL);
			break;
		case G_TYPE_FLOAT:
			g_object_set(G_OBJECT(widget),
					nameval->name,
					(gfloat)g_ascii_strtod(nameval->value, NULL),
					NULL);
			break;
		case G_TYPE_DOUBLE:
			g_object_set(G_OBJECT(widget),
					nameval->name,
					g_strtod(nameval->value, NULL),
					NULL);
			break;
		case G_TYPE_UINT:
			/* Thunor: Coding the spinbutton widget unearthed this rather
			 * nasty bug. nameval->value is supposed to be converted to
			 * a guint. I wonder how many things this has affected! Up until
			 * now I've found "border_width" to have always been about 50
			 * and now I understand why ;) I think that this entire function
			 * might benefit from a review so I'll mark it temp temp
			 * 
			 * [UPDATE] 2012-09-10
			 * No further problems have been discovered */
			g_object_set(G_OBJECT(widget),
				nameval->name,
				/* g_utf8_get_char(nameval->value),	Redundant: Bug */
				strtoul(nameval->value, NULL, 0),
				NULL);
			break;
		case G_TYPE_INVALID:
			if (!option_no_warning)
				g_warning("%s(): Unhandled G_TYPE_INVALID", __func__);
			break;
		case G_TYPE_NONE:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_NONE", __func__);
			break;
		case G_TYPE_INTERFACE:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_INTERFACE", __func__);
			break;
		case G_TYPE_CHAR:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_CHAR", __func__);
			break;
		case G_TYPE_UCHAR:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_UCHAR", __func__);
			break;
		case G_TYPE_LONG:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_LONG", __func__);
			break;
		case G_TYPE_ULONG:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_ULONG", __func__);
			break;
		case G_TYPE_INT64:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_INT64", __func__);
			break;
		case G_TYPE_UINT64:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_UINT64", __func__);
			break;
		case G_TYPE_ENUM:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_ENUM", __func__);
			break;
		case G_TYPE_FLAGS:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_FLAGS", __func__);
			break;
			
		case G_TYPE_STRING:
			g_object_set(G_OBJECT(widget),
				nameval->name, nameval->value,
				NULL);
			break;

		case G_TYPE_POINTER:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_POINTER", __func__);
			break;
		case G_TYPE_BOXED:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_BOXED", __func__);
			break;
		case G_TYPE_PARAM:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_PARAM", __func__);
			break;
		case G_TYPE_OBJECT:
			if (!option_no_warning)
			g_warning("%s(): Unhandled G_TYPE_OBJECT", __func__);
			break;
		default:
			/*
			 * In case of an unknown property type...
			 */
			#ifdef DEBUG	
			g_warning("%s: Unknown attribute type for '%s': %d",
					__func__, nameval->name, 
					(paramspec->value_type));
			#endif
			/* Thunor: I don't know why unknown Gtk properties are copied
			 * as widget data because they still exist as tag attributes */
			g_object_set(G_OBJECT(widget),
					nameval->name,
					atoi(nameval->value),
					NULL);
			return FALSE;
	}
	
	return TRUE;
}

/***********************************************************************
 *                                                                     *
 ***********************************************************************/

/* Entier d'un attribut de <calendar>, borné : atoi() est indéfini hors de
 * int, et « month + 1 » débordait pour 2147483647. strtol sature. */
static int calendrier_entier(const char *s)
{
	long v = strtol(s, NULL, 10);

	return v < -99999 ? -99999 : v > 99999 ? 99999 : (int)v;
}

/* <calendar day= month= year=> : la date est posée d'un seul geste, et un
 * attribut qui ne laisse pas une date existante est ignoré. GtkCalendar 3
 * accepte tout : day="31" month="1" rendait 2025-02-31, day="0" rendait
 * 2025-03-00 (mesuré le 2026-11-15). Même règle que gtk4 et que les ports
 * sans GTK ; « month » compte de 0. */
static gboolean calendrier_poser_attributs(GtkWidget *widget, tag_attr *attr)
{
	const gchar *sa = NULL, *sm = NULL, *sj = NULL;
	guint ua = 0, um = 0, uj = 0;
	gint a, m, j, v, q;

	for (q = 0; q < attr->n; ++q) {
		if (strcmp(attr->pairs[q].name, "year") == 0)  sa = attr->pairs[q].value;
		if (strcmp(attr->pairs[q].name, "month") == 0) sm = attr->pairs[q].value;
		if (strcmp(attr->pairs[q].name, "day") == 0)   sj = attr->pairs[q].value;
	}
	if (!sa && !sm && !sj)
		return FALSE;
	gtk_calendar_get_date(GTK_CALENDAR(widget), &ua, &um, &uj);
	a = (gint)ua; m = (gint)um + 1; j = (gint)uj;
	/* Les attributs donnés ENSEMBLE d'abord : s'ils font une date qui existe,
	 * c'est elle. Appliqués un à un depuis la date de départ, ils dépendaient
	 * du jour : sans <default>, on part d'aujourd'hui, et un 29, 30 ou 31,
	 * day="3" month="1" year="2025" rendait décembre — « février » était
	 * refusé parce que le 29 février 2025 n'existe pas, avant même que le jour
	 * soit lu (vu le 2026-12-29 : le cas 91 passait le 28 et plus le 29). À
	 * défaut seulement, un à un : chacun ne compte que s'il laisse une date
	 * qui existe. */
	{
		gint ea = sa ? calendrier_entier(sa) : a;
		gint em = sm ? calendrier_entier(sm) + 1 : m;
		gint ej = sj ? calendrier_entier(sj) : j;

		if (ea >= 1 && ea <= 9999 && em >= 1 && em <= 12 && ej >= 1 && ej <= 31
		    && g_date_valid_dmy(ej, em, ea)) {
			a = ea; m = em; j = ej;
		} else {
			if (sa && (v = calendrier_entier(sa)) >= 1 && v <= 9999 && g_date_valid_dmy(j, m, v))
				a = v;
			if (sm && (v = calendrier_entier(sm) + 1) >= 1 && v <= 12 && g_date_valid_dmy(j, v, a))
				m = v;
			if (sj && (v = calendrier_entier(sj)) >= 1 && v <= 31 && g_date_valid_dmy(v, m, a))
				j = v;
		}
	}
	gtk_calendar_select_day(GTK_CALENDAR(widget), 1);
	gtk_calendar_select_month(GTK_CALENDAR(widget), (guint)(m - 1), (guint)a);
	gtk_calendar_select_day(GTK_CALENDAR(widget), (guint)j);
	return TRUE;
}

gint widget_set_tag_attributes(GtkWidget *widget, tag_attr *attr)
{
	gboolean	success;
	gint 		q;
	gint 		retval = 0;

	g_assert(GTK_IS_WIDGET(widget));
#ifdef DEBUG
	g_message("%s(): Start on attr = %p.", __func__, attr);
#endif
	if (attr == NULL)
		return -1;
	
	gboolean	calendrier = GTK_IS_CALENDAR(widget)
				&& calendrier_poser_attributs(widget, attr);

	for (q = 0; q < attr->n; ++q) {
		/* Thunor: killed tag attributes have null names */
		if (attr->pairs[q].name[0] != 0) {
			if (calendrier && (strcmp(attr->pairs[q].name, "year") == 0 ||
			                   strcmp(attr->pairs[q].name, "month") == 0 ||
			                   strcmp(attr->pairs[q].name, "day") == 0)) {
				++retval;
				continue;
			}
			/* use-markup d'un <text> : déjà posé à la création, et seulement
			 * si le texte s'analyse en balisage (widget_text.c). Le reposer
			 * ici forçait le balisage sur un texte simple (avertissement GTK). */
			if (GTK_IS_LABEL(widget) && strcmp(attr->pairs[q].name, "use-markup") == 0)
				continue;
			success = try_set_property(widget, attr->pairs + q);
			if (success) ++retval;
		}
	}
	
	return retval;
}
