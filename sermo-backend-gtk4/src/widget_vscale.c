/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * widget_vscale.c — GtkScale vertical (GTK4)
 * sermo — haplo-dialog <devel@haplo-dialog.fr>
 * Licence : GPL-2.0-or-later
 *
 * <vscale> — curseur vertical. Même fonctionnement que <hscale>
 * mais avec GTK_ORIENTATION_VERTICAL.
 *
 * XML :
 *   <vscale range-min="0" range-max="100" range-step="1" range-value="50">
 *     <variable>MY_VSCALE</variable>
 *     <action signal="value-changed">echo $MY_VSCALE</action>
 *   </vscale>
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <gtk/gtk.h>
#include "config.h"
#include "gtkdialog.h"
#include "attributes.h"
#include "automaton.h"
#include "widgets.h"
#include "signals.h"
#include "tag_attributes.h"
#include "widget_vscale.h"
#include "sermo_input.h"

static void widget_vscale_input_by_command(variable *var, char *command);
static void widget_vscale_input_by_file(variable *var, char *filename);
static void widget_vscale_input_by_items(variable *var);

void widget_vscale_clear(variable *var)
{
    gtk_range_set_value(GTK_RANGE(var->Widget), 0.0);
}

GtkWidget *widget_vscale_create(AttributeSet *Attr, tag_attr *attr, gint Type)
{
    GtkWidget *widget;
    gdouble    range_min = 0, range_max = 100, range_step = 1, range_value = 0;
    gchar     *value;

    if (attr) {
        if (!(value = get_tag_attribute(attr, "range-min")))
             value = get_tag_attribute(attr, "scale-min");
        if (value) range_min = g_ascii_strtod(value, NULL);

        if (!(value = get_tag_attribute(attr, "range-max")))
             value = get_tag_attribute(attr, "scale-max");
        if (value) range_max = g_ascii_strtod(value, NULL);

        if (!(value = get_tag_attribute(attr, "range-step")))
             value = get_tag_attribute(attr, "scale-step");
        if (value) range_step = g_ascii_strtod(value, NULL);

        if (!(value = get_tag_attribute(attr, "range-value")))
             value = get_tag_attribute(attr, "scale-value");
        if (value) range_value = g_ascii_strtod(value, NULL);
    }

    widget = gtk_scale_new_with_range(GTK_ORIENTATION_VERTICAL,
                                      range_min, range_max, range_step);
    gtk_range_set_value(GTK_RANGE(widget), range_value);
    gtk_scale_set_draw_value(GTK_SCALE(widget), TRUE);
    gtk_widget_set_vexpand(widget, TRUE);

    return widget;
}

gchar *widget_vscale_envvar_all_construct(variable *var)
{
    return NULL;
}

gchar *widget_vscale_envvar_construct(GtkWidget *widget)
{
    /* Même règle que <hscale> sur l'étalon : la valeur est écrite avec le
     * nombre de décimales demandé par l'attribut digits= — et SANS que la
     * locale décide du séparateur (« 3,5 » sous fr_FR sinon). Ce port rendait
     * « %g », qui ignore digits. */
    gchar   tampon[512], format[8];
    gint    digits = gtk_scale_get_digits(GTK_SCALE(widget));
    gdouble value  = gtk_range_get_value(GTK_RANGE(widget));

    if (digits >= 0 && digits <= 15)
        g_snprintf(format, sizeof(format), "%%.%df", digits);
    else
        g_snprintf(format, sizeof(format), "%%f");
    return g_strdup(g_ascii_formatd(tampon, sizeof tampon, format, value));
}

void widget_vscale_fileselect(variable *var, const char *name, const char *value)
{
    g_warning("%s(): Fileselect not implemented.", __func__);
}

void widget_vscale_refresh(variable *var)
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
            widget_vscale_input_by_command(var, act + 8);
        if (strncasecmp(act, "file:", 5) == 0 && strlen(act) > 5) {
            if (!initialised)
                widget_file_monitor_try_create(var, act + 5);
            widget_vscale_input_by_file(var, act + 5);
        }
        act = attributeset_get_next(&element, var->Attributes, ATTR_INPUT);
    }

    if (attributeset_is_avail(var->Attributes, ATTR_ITEM))
        widget_vscale_input_by_items(var);

    if (!initialised) {
        if (attributeset_is_avail(var->Attributes, ATTR_DEFAULT)) {
            act = attributeset_get_first(&element, var->Attributes, ATTR_DEFAULT);
            if (act) gtk_range_set_value(GTK_RANGE(var->Widget), g_ascii_strtod(act, NULL));
        }
        if ((attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "false")) ||
            (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "disabled")) ||
            (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "no")) ||
            (attributeset_cmp_left(var->Attributes, ATTR_SENSITIVE, "0")))
            gtk_widget_set_sensitive(var->Widget, FALSE);

        g_signal_connect(G_OBJECT(var->Widget), "value-changed",
            G_CALLBACK(on_any_widget_changed_event), (gpointer)var->Attributes);
    }
}

void widget_vscale_removeselected(variable *var)
{
    g_warning("%s(): Not implemented.", __func__);
}

void widget_vscale_save(variable *var)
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
        /* Comme save: d'une <hscale>, que l'étalon gtk3 partage avec <vscale> :
         * la valeur seule, avec les décimales de digits= (0 à 16, « %f »
         * au-delà) et un point quelle que soit la langue. Ce port écrivait
         * « %g » suivi d'un saut de ligne, qui suit la langue et ignore digits. */
        gchar ecrit[512], format[8];
        gint  digits = gtk_scale_get_digits(GTK_SCALE(var->Widget));

        if (digits >= 0 && digits <= 16)
            g_snprintf(format, sizeof(format), "%%.%df", digits);
        else
            g_snprintf(format, sizeof(format), "%%f");
        fputs(g_ascii_formatd(ecrit, sizeof(ecrit), format,
            gtk_range_get_value(GTK_RANGE(var->Widget))), outfile);
        fclose(outfile);
    }
}

static void widget_vscale_input_by_command(variable *var, char *command)
{
    FILE  *infile;
    gchar  line[512];
    if ((infile = widget_opencommand(command))) {
        if (fgets(line, sizeof(line), infile))
            gtk_range_set_value(GTK_RANGE(var->Widget), g_ascii_strtod(line, NULL));
        fclose(infile);
    }
}

static void widget_vscale_input_by_file(variable *var, char *filename)
{
    FILE  *infile;
    gchar  line[512];
    if ((infile = sermo_fopen_input(filename))) {
        if (fgets(line, sizeof(line), infile))
            gtk_range_set_value(GTK_RANGE(var->Widget), g_ascii_strtod(line, NULL));
        fclose(infile);
    }
}

static void widget_vscale_input_by_items(variable *var)
{
    g_warning("%s(): <item> not implemented for vscale.", __func__);
}
