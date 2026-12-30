/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 */
/*
 * widget_hbox.cpp — Conteneur horizontal Qt6 (QWidget + QHBoxLayout)
 * sermo — haplo-dialog <devel@haplo-dialog.fr>
 * Licence : GPL-2.0-or-later
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "qt6-compat.h"
#include "gtk3d.h"
#include "attributes.h"
#include "automaton.h"
#include "widgets.h"
#include "tag_attributes.h"
#include "stack.h"
#include "widget_hbox.h"
#include "widget_metron.h"

#include <QtWidgets/QWidget>
#include <QtWidgets/QHBoxLayout>

#include <stdlib.h>

GtkWidget *widget_hbox_create(AttributeSet *Attr, tag_attr *attr, gint Type)
{
    int spacing = 2;
    if (attr) {
        const char *v = get_tag_attribute(attr, "spacing");
        if (v) spacing = atoi(v);
    }

    /* Rangement des enfants (étirement, homogénéité, calage) : règles de
     * gtk3, communes aux deux boîtes — voir qt6_box_construire(), widgets.cpp. */
    /* render="ring" ou "shape" : la boîte sait alors se dessiner (widget_metron.h). */
    QWidget *box = sermo_boite_creer(attr);
    qt6_box_ranger(box, attr, true, spacing);
    sermo_boite_installer(box);

    return (GtkWidget *)box;
}

gchar *widget_hbox_envvar_construct(GtkWidget *widget) { return NULL; }
gchar *widget_hbox_envvar_all_construct(variable *var) { return NULL; }
void   widget_hbox_clear(variable *var) {}
void   widget_hbox_refresh(variable *var) { if (var && var->Widget) static_cast<QWidget *>(var->Widget)->update(); }
void   widget_hbox_fileselect(variable *var, const char *n, const char *v) {}
void   widget_hbox_removeselected(variable *var) {}
void   widget_hbox_save(variable *var) {}
