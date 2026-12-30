/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_levelbar.c — GtkLevelBar (GTK4-native)
 * sermo — haplo-dialog <devel@haplo-dialog.fr>
 * Licence : GPL-2.0-or-later
 *
 * GtkLevelBar affiche un niveau de remplissage (0.0–1.0 par défaut).
 * Différent de GtkProgressBar : supporte des paliers colorés (offsets).
 *
 * XML :
 *   <levelbar min="0" max="1" value="0.6" inverted="false">
 *     <variable>MY_LEVEL</variable>
 *   </levelbar>
 *
 * Variable exportée : valeur décimale entre min et max.
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <math.h>
#include <gtk/gtk.h>
#include "config.h"
#include "gtkdialog.h"
#include "attributes.h"
#include "automaton.h"
#include "widgets.h"
#include "signals.h"
#include "tag_attributes.h"
#include "widget_levelbar.h"
#include "sermo_input.h"
#include "sermo_metron.h"
#include "sermo_metron_courbe.h"

static void widget_levelbar_input_by_command(variable *var, char *command);
static void widget_levelbar_input_by_file(variable *var, char *filename);

/* ─── render="gauge" : la jauge en arc ──────────────────────────────────────
 * GTK4 n'a plus de signal « draw », et une GtkLevelBar ne se sous-classe pas :
 * son dessin ne se remplace pas. En mode jauge, le widget posé dans la fenêtre
 * est donc une GtkDrawingArea, et la GtkLevelBar reste le MODÈLE, hors de la
 * fenêtre : elle garde la valeur, les bornes et leur écrêtage, exactement comme
 * sur la barre ordinaire. Tout le fichier lit et écrit la valeur par
 * levelbar_modele(), qui rend la barre elle-même ou son modèle. */
#define LEVELBAR_CLE_MODELE "sermo-levelbar-modele"

static GtkLevelBar *levelbar_modele(GtkWidget *widget)
{
    if (GTK_IS_LEVEL_BAR(widget))
        return GTK_LEVEL_BAR(widget);
    return GTK_LEVEL_BAR(g_object_get_data(G_OBJECT(widget), LEVELBAR_CLE_MODELE));
}

static void levelbar_jauge_redessiner(GObject *modele, GParamSpec *pspec, gpointer zone)
{
    gtk_widget_queue_draw(GTK_WIDGET(zone));
}

static void levelbar_jauge_dessiner(GtkDrawingArea *zone, cairo_t *cr,
                                    int largeur, int hauteur, gpointer data)
{
    SermoMetronJaugeDessiner dessiner = sermo_metron_jauge();
    GtkWidget       *widget = GTK_WIDGET(zone);
    GtkLevelBar     *barre = levelbar_modele(widget);
    SermoMetronJauge jauge;
    GdkRGBA          encre;
    PangoLayout     *texte;
    PangoFontDescription *police;
    gchar            tampon[G_ASCII_DTOSTR_BUF_SIZE];
    gint             tl, th, etat;
    gdouble          cx = largeur / 2.0, cy = hauteur / 2.0;
    gdouble          rayon = MIN(largeur, hauteur) / 2.0 - 10.0;

    if (!dessiner || !barre || rayon < 16.0)
        return;
    jauge.valeur    = gtk_level_bar_get_value(barre);
    jauge.minimum   = sermo_metron_borne_min(G_OBJECT(barre), gtk_level_bar_get_min_value(barre));
    jauge.maximum   = sermo_metron_borne_max(G_OBJECT(barre), gtk_level_bar_get_max_value(barre));
    if (!sermo_metron_etendue_valide(jauge.minimum, jauge.maximum))
        return;         /* étendue qu'on ne peut pas dessiner : rien que le fond */
    etat = sermo_metron_seuils_appliquer(G_OBJECT(barre), &jauge);
    jauge.lumineux  = TRUE;
    cairo_save(cr);
    dessiner(cr, cx, cy, rayon, &jauge);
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
    gtk_widget_get_color(widget, &encre);
    gdk_cairo_set_source_rgba(cr, &encre);
    cairo_move_to(cr, cx - tl / 2.0, cy - th / 2.0);
    pango_cairo_show_layout(cr, texte);
    g_object_unref(texte);
    sermo_metron_repere(cr, cx, cy + th / 2.0 + rayon * 0.06, rayon * 0.16, etat);
}

/* ─── render="trend" : la courbe des dernières valeurs ──────────────────────
 * Même montage que la jauge en arc : une GtkDrawingArea dans la fenêtre, la
 * GtkLevelBar en modèle. Le modèle porte aussi les points de la courbe, un par
 * refresh (levelbar_courbe_point). Le tracé est dans sermo_metron_courbe.h,
 * commun à gtk3 et gtk4. */
static void levelbar_courbe_dessiner(GtkDrawingArea *zone, cairo_t *cr,
                                     int largeur, int hauteur, gpointer data)
{
    GtkWidget    *widget = GTK_WIDGET(zone);
    GtkLevelBar  *barre = levelbar_modele(widget);
    const double *b, *h;
    GdkRGBA       couleur;
    double        encre[4];

    if (!barre)
        return;
    b = g_object_get_data(G_OBJECT(barre), SERMO_METRON_CLE_SEUIL_BAS);
    h = g_object_get_data(G_OBJECT(barre), SERMO_METRON_CLE_SEUIL_HAUT);
    gtk_widget_get_color(widget, &couleur);
    encre[0] = couleur.red; encre[1] = couleur.green; encre[2] = couleur.blue; encre[3] = couleur.alpha;
    sermo_metron_courbe_tracer(cr, gtk_widget_get_pango_context(widget), largeur, hauteur,
        sermo_metron_courbe(G_OBJECT(barre)),
        sermo_metron_borne_min(G_OBJECT(barre), gtk_level_bar_get_min_value(barre)), sermo_metron_borne_max(G_OBJECT(barre), gtk_level_bar_get_max_value(barre)),
        b ? *b : NAN, h ? *h : NAN, encre);
}

/* Un refresh vient de passer : la valeur du moment devient un point de la
 * courbe, même si elle n'a pas changé. Sans effet hors du mode courbe. */
static void levelbar_courbe_point(GtkWidget *widget)
{
    GtkLevelBar       *barre = levelbar_modele(widget);
    SermoMetronCourbe *courbe = barre ? sermo_metron_courbe(G_OBJECT(barre)) : NULL;

    if (!courbe)
        return;
    sermo_metron_courbe_ajouter(courbe, gtk_level_bar_get_value(barre));
    gtk_widget_queue_draw(widget);
}

void widget_levelbar_clear(variable *var)
{
    gtk_level_bar_set_value(levelbar_modele(var->Widget), 0.0);
}

GtkWidget *widget_levelbar_create(AttributeSet *Attr, tag_attr *attr, gint Type)
{
    GtkWidget *widget;
    gdouble    min = 0.0, max = 1.0, value = 0.0;
    gboolean   inverted = FALSE;
    gchar     *v = NULL;   /* lu plus bas même sans attribut : <levelbar></levelbar> */

    if (attr) {
        /* range-min / range-max, comme l'étalon gtk3sermo ; min / max restent
         * acceptés (anciens noms du port gtk4). */
        if ((v = get_tag_attribute(attr, "range-min")) || (v = get_tag_attribute(attr, "min")))
            min = g_ascii_strtod(v, NULL);
        if ((v = get_tag_attribute(attr, "range-max")) || (v = get_tag_attribute(attr, "max")))
            max = g_ascii_strtod(v, NULL);
        if ((v = get_tag_attribute(attr, "value"))) value = g_ascii_strtod(v, NULL);
        if ((v = get_tag_attribute(attr, "inverted")) &&
            (strcasecmp(v, "true") == 0 || strcmp(v, "1") == 0))
            inverted = TRUE;
    }

    widget = gtk_level_bar_new_for_interval(min, max);
    sermo_metron_bornes_poser(G_OBJECT(widget), min, max);
    gtk_level_bar_set_value(GTK_LEVEL_BAR(widget), value);
    gtk_level_bar_set_inverted(GTK_LEVEL_BAR(widget), inverted);
    if (attr && (v = get_tag_attribute(attr, "mode")) && g_ascii_strcasecmp(v, "discrete") == 0)
        gtk_level_bar_set_mode(GTK_LEVEL_BAR(widget), GTK_LEVEL_BAR_MODE_DISCRETE);

    /* Paliers standard GTK4 */
    gtk_level_bar_add_offset_value(GTK_LEVEL_BAR(widget),
                                   GTK_LEVEL_BAR_OFFSET_LOW,   0.25 * (max - min) + min);
    gtk_level_bar_add_offset_value(GTK_LEVEL_BAR(widget),
                                   GTK_LEVEL_BAR_OFFSET_HIGH,  0.75 * (max - min) + min);
    gtk_level_bar_add_offset_value(GTK_LEVEL_BAR(widget),
                                   GTK_LEVEL_BAR_OFFSET_FULL,  max);

    if (attr && (v = get_tag_attribute(attr, "render")) && g_ascii_strcasecmp(v, "gauge") == 0) {
        if (sermo_metron_jauge()) {
            GtkWidget *zone = gtk_drawing_area_new();

            /* La zone possède le modèle ; il disparaît avec elle. */
            g_object_set_data_full(G_OBJECT(zone), LEVELBAR_CLE_MODELE,
                                   g_object_ref_sink(widget), g_object_unref);
            gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(zone), 140);
            gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(zone), 140);
            gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(zone),
                                           levelbar_jauge_dessiner, NULL, NULL);
            g_signal_connect(widget, "notify::value",
                             G_CALLBACK(levelbar_jauge_redessiner), zone);
            sermo_metron_seuils_poser(G_OBJECT(widget),
                sermo_metron_seuil_lire("threshold-low", get_tag_attribute(attr, "threshold-low")),
                sermo_metron_seuil_lire("threshold-high", get_tag_attribute(attr, "threshold-high")));
            return zone;
        }
        g_warning("render=\"gauge\": no rendering library, drawing the ordinary bar.");
    }
    if (v && g_ascii_strcasecmp(v, "trend") == 0) {
        if (sermo_metron()->trait) {
            GtkWidget *zone = gtk_drawing_area_new();

            /* La zone possède le modèle ; il disparaît avec elle. */
            g_object_set_data_full(G_OBJECT(zone), LEVELBAR_CLE_MODELE,
                                   g_object_ref_sink(widget), g_object_unref);
            gtk_drawing_area_set_content_width(GTK_DRAWING_AREA(zone), SERMO_METRON_COURBE_LARGEUR);
            gtk_drawing_area_set_content_height(GTK_DRAWING_AREA(zone), SERMO_METRON_COURBE_HAUTEUR);
            gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(zone),
                                           levelbar_courbe_dessiner, NULL, NULL);
            sermo_metron_courbe_poser(G_OBJECT(widget),
                sermo_metron_courbe_points_lire(get_tag_attribute(attr, "trend-points")));
            sermo_metron_seuils_poser(G_OBJECT(widget),
                sermo_metron_seuil_lire("threshold-low", get_tag_attribute(attr, "threshold-low")),
                sermo_metron_seuil_lire("threshold-high", get_tag_attribute(attr, "threshold-high")));
            return zone;
        }
        g_warning("render=\"trend\": no rendering library, drawing the ordinary bar.");
    }
    return widget;
}

gchar *widget_levelbar_envvar_all_construct(variable *var) { return NULL; }

gchar *widget_levelbar_envvar_construct(GtkWidget *widget)
{
    /* ⛔ g_strdup_printf suit la LOCALE : sous fr_FR, « %g » de 0.5 écrit
     * « 0,5 ». La valeur exportée dépendait de la machine. g_ascii_formatd
     * est la règle de g_ascii_strtod appliquée à l'ÉCRITURE. */
    gchar tampon[G_ASCII_DTOSTR_BUF_SIZE];
    return g_strdup(g_ascii_formatd(tampon, sizeof tampon, "%g",
                                    gtk_level_bar_get_value(levelbar_modele(widget))));
}

void widget_levelbar_fileselect(variable *var, const char *name, const char *value)
{
    g_warning("%s(): Not implemented.", __func__);
}

void widget_levelbar_refresh(variable *var)
{
    GList  *element;
    gchar  *act;
    gint    initialised = FALSE;

    if (g_object_get_data(G_OBJECT(var->Widget), "_initialised") != NULL)
        initialised = GPOINTER_TO_INT(
            g_object_get_data(G_OBJECT(var->Widget), "_initialised"));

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

    if (!initialised) {
        if (attributeset_is_avail(var->Attributes, ATTR_DEFAULT)) {
            act = attributeset_get_first(&element, var->Attributes, ATTR_DEFAULT);
            if (act) gtk_level_bar_set_value(levelbar_modele(var->Widget), g_ascii_strtod(act, NULL));
        }
        if ((attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "false")) ||
            (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "disabled")) ||
            (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "no")) ||
            (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "0")))
            gtk_widget_set_sensitive(var->Widget, FALSE);
    }
    levelbar_courbe_point(var->Widget);
}

void widget_levelbar_removeselected(variable *var) {}

void widget_levelbar_save(variable *var)
{
    FILE  *outfile;
    GList *element;
    gchar *act, *filename = NULL;

    act = attributeset_get_first(&element, var->Attributes, ATTR_OUTPUT);
    while (act) {
        if (strncasecmp(act, "file:", 5) == 0 && strlen(act) > 5) {
            filename = act + 5; break;
        }
        act = attributeset_get_next(&element, var->Attributes, ATTR_OUTPUT);
    }
    if (filename && (outfile = sermo_fopen_output(filename))) {
        /* g_ascii_formatd et non fprintf : sous fr_FR, « %g » de 0.5 écrivait
         * « 0,5 », que <input file> relisait « 0 » (g_ascii_strtod s'arrête à
         * la virgule). Le format du fichier ne change pas. */
        gchar ecrit[64];

        fputs(g_ascii_formatd(ecrit, sizeof(ecrit), "%g",
            gtk_level_bar_get_value(levelbar_modele(var->Widget))), outfile);
        fputc('\n', outfile);
        fclose(outfile);
    }
}

static void widget_levelbar_input_by_command(variable *var, char *command)
{
    FILE *infile;
    gchar line[256];
    if ((infile = widget_opencommand(command))) {
        if (fgets(line, sizeof(line), infile))
            gtk_level_bar_set_value(levelbar_modele(var->Widget), g_ascii_strtod(line, NULL));
        fclose(infile);
    }
}

static void widget_levelbar_input_by_file(variable *var, char *filename)
{
    FILE *infile;
    gchar line[256];
    if ((infile = sermo_fopen_input(filename))) {
        if (fgets(line, sizeof(line), infile))
            gtk_level_bar_set_value(levelbar_modele(var->Widget), g_ascii_strtod(line, NULL));
        fclose(infile);
    }
}
