/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "html-compat.h"
#include "dialog_state.h"
#include "gtkdialog.h"
#include "attributes.h"
#include "automaton.h"
#include "widgets.h"
#include "tag_attributes.h"
#include "widget_hscale.h"
#include <stdlib.h>
#include <stdio.h>

GtkWidget *widget_hscale_create(AttributeSet *Attr, tag_attr *attr, gint Type)
{
    /* <vscale> passe aussi par ici (automaton.c) : son type le dit, le rendu
     * la dresse. Jusqu'à la 2.8.0, elle sortait couchée. */
    WidgetNode *node = widget_node_new(Type == WIDGET_VSCALE ? WT_VSCALE : WT_HSCALE, NULL, "");
    node->state.scale.value = 0.0;
    node->state.scale.min   = 0.0;
    node->state.scale.max   = 100.0;
    node->state.scale.step  = 1.0;

    if (attr) {
        const char *v;
        if ((v = get_tag_attribute(attr, "min")))  node->state.scale.min  = g_ascii_strtod(v, NULL);
        if ((v = get_tag_attribute(attr, "max")))  node->state.scale.max  = g_ascii_strtod(v, NULL);
        if ((v = get_tag_attribute(attr, "step"))) node->state.scale.step = g_ascii_strtod(v, NULL);
        /* forme publique : range-min / range-max / range-step */
        if ((v = get_tag_attribute(attr, "range-min")))  node->state.scale.min  = g_ascii_strtod(v, NULL);
        if ((v = get_tag_attribute(attr, "range-max")))  node->state.scale.max  = g_ascii_strtod(v, NULL);
        if ((v = get_tag_attribute(attr, "range-step"))) node->state.scale.step = g_ascii_strtod(v, NULL);
        /* digits= : nombre de décimales de la valeur EXPORTÉE. L'étalon
         * l'honore (gtk_scale_get_digits) ; ce port l'ignorait, et rendait
         * l'entier tronqué quoi qu'on écrive. */
        if ((v = get_tag_attribute(attr, "digits"))) node->state.scale.digits = atoi(v);
    }
    if (Attr) {
        GList *el = NULL;
        gchar *def = attributeset_get_first(&el, Attr, ATTR_DEFAULT);
        if (def && *def) node->state.scale.value = g_ascii_strtod(def, NULL);
    }
    /* <input> : lu par widget_hscale_refresh(), que le cœur appelle juste
     * après la création — le lire aussi ici exécuterait la commande deux
     * fois. */
    widget_node_bind_variable(node, Attr, attr);

    return (GtkWidget *)node;
}

gchar *widget_hscale_envvar_construct(GtkWidget *w)
{
    WidgetNode *n = (WidgetNode *)w;
    if (!n) return g_strdup("0");
    /* Règle de l'étalon : « %.Nf » avec N = digits (0 par défaut, donc un
     * entier). Et g_ascii_formatd, pas snprintf : sous fr_FR « %.2f » de 2.5
     * écrit « 2,50 » et la valeur exportée dépendrait de la machine. */
    char buf[512], format[8];
    int d = n->state.scale.digits;
    if (d < 0 || d > 15) snprintf(format, sizeof(format), "%%f");
    else                 snprintf(format, sizeof(format), "%%.%df", d);
    return g_strdup(g_ascii_formatd(buf, sizeof buf, format, n->state.scale.value));
}
gchar *widget_hscale_envvar_all_construct(variable *var)
{
    if (!var || !var->Widget) return NULL;
    return widget_hscale_envvar_construct(var->Widget);
}
void widget_hscale_clear(variable *var)
{
    if (!var || !var->Widget) return;
    ((WidgetNode *)var->Widget)->state.scale.value = 0.0;
}
void widget_hscale_refresh(variable *var)
{
    if (!var || !var->Widget) return;
    /* <input> (commande ou fichier) : rejoué à chaque « refresh », comme
     * l'étalon gtk3sermo. Jusqu'au 2026-10-13 il n'était lu qu'à la création :
     * un <timer> qui rafraîchissait ce widget ne le changeait pas. */
    WidgetNode *n = (WidgetNode *)var->Widget;
    gchar *itext = widget_input_text(var->Attributes);
    if (itext) { n->state.scale.value = g_ascii_strtod(g_strchomp(itext), NULL); g_free(itext); }
}
void widget_hscale_fileselect(variable *var, const char *n, const char *v) {}
void widget_hscale_removeselected(variable *var) {}
void widget_hscale_save(variable *var) {}
