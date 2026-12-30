/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * automaton.c: An automaton executing the program, creating widgets. 
 * Gtkdialog - A small utility for fast and easy GUI building.
 * Copyright (C) 2003-2007  László Pere <pipas@linux.pte.hu>
 * Copyright (C) 2011-2012  Thunor <thunorsif@hotmail.com>
 * Copyright (C) 2026  haplo-dialog <devel@haplo-dialog.fr> (GTK3 port, security)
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

/*
**
** $Id: automaton.c,v 1.3 2004/11/25 18:26:48 pipas Exp pipas $
** $Log: automaton.c,v $
** Revision 1.3  2004/11/25 18:26:48  pipas
** Menu seems to be much more better, and the actions are just the same.
**
** Revision 1.2  2004/11/18 16:45:52  root
**   The button now can have a pixmap and a label simultaneously.
**
** Revision 1.1  2004/11/16 20:45:22  root
** Initial revision
**
*/

#include <gtk/gtk.h>

#include <time.h>
#include "safe_exec.h"
#include "config.h"
#include "gtk3d.h"
#include "widgets.h"
#include "automaton.h"
#include "stringman.h"
#include "attributes.h"
#include "widgets.h"
#include "widget_button.h"
#include "widget_checkbox.h"
#include "widget_colorbutton.h"
#include "widget_combobox.h"
#include "widget_comboboxtext.h"
#include "widget_edit.h"
#include "widget_entry.h"
#include "widget_eventbox.h"
#include "widget_expander.h"
#include "widget_switch.h"
#include "widget_filechooser.h"
#include "widget_calendar.h"
#include "widget_linkbutton.h"
#include "widget_searchentry.h"
#include "widget_infobar.h"
#include "widget_spinner.h"
#include "widget_levelbar.h"
#include "widget_drawingarea.h"
#include "widget_image.h"
#include "widget_pulse.h"
#include "widget_password.h"
#include "widget_aspectframe.h"
#include "widget_vseparator.h"
#include "widget_vscale.h"
#include "widget_fontbutton.h"
#include "widget_frame.h"
#include "widget_grid.h"
#include "widget_paned.h"
#include "widget_toolbar.h"
#include "widget_flowbox.h"
#include "widget_overlay.h"
#include "widget_revealer.h"
#include "widget_stackpages.h"
#include "widget_wizard.h"
#include "widget_menubutton.h"
#include "widget_hbox.h"
#include "widget_hscale.h"
#include "widget_hseparator.h"
#include "widget_list.h"
#include "widget_menubar.h"
#include "widget_menuitem.h"
#include "widget_notebook.h"
#include "widget_pixmap.h"
#include "widget_progressbar.h"
#include "widget_radiobutton.h"
#include "widget_spinbutton.h"
#include "widget_statusbar.h"
#include "widget_table.h"
#include "widget_terminal.h"
#include "widget_text.h"
#include "widget_timer.h"
#include "widget_tree.h"
#include "widget_vbox.h"
#include "widget_window.h"
#include "signals.h"
#include "tag_attributes.h"

#undef DEBUG
#undef WARNING
#include "macros.h"

#if HAVE_VTE
#include <vte/vte.h>
#endif

#ifdef GDK_WINDOWING_X11
#include <gtk/gtkx.h>
#endif

#undef TOOLTIPS

extern gboolean option_no_warning;

instruction *program = NULL;
int instruction_counter = 0;		/* The first available memory cell */
size_t memory_counter = 0;			/* The size of program memory */

/* This records the last window widget created */
GtkWidget *window = NULL;

/*
 * Static function definitions.
 */
/* Variable créée par le dernier instruction_execute_push() (NULL : aucune). */
static variable *variable_poussee = NULL;

static int 
instruction_execute_push(token Token, 
		AttributeSet *Attr, 
		tag_attr *tag_attributes);

void print_command(instruction command)
{
    token Token;
    char *Argument;
    int Instr_Code;
    int Widget_Type;
    int Attribute_Number;
    static AttributeSet *Attr = NULL;

    Token = command.command;
    Argument = command.argument;

    Instr_Code = Token & COMMAND;
    Widget_Type = Token & WIDGET_TYPE;
    Attribute_Number = Token & ATTRIBUTE;

    switch (Instr_Code) {
    case PUSH:
	printf("push");
	switch (Widget_Type) {
		case WIDGET_CANCELBUTTON:
			printf("(new cancelbutton())");
			break;
		case WIDGET_HELPBUTTON:
			printf("(new helpbutton())");
			break;
		case WIDGET_NOBUTTON:
			printf("(new nobutton())");
			break;
		case WIDGET_OKBUTTON:
			printf("(new okbutton())");
			break;
		case WIDGET_YESBUTTON:
			printf("(new yesbutton())");
			break;
		case WIDGET_BUTTON:
			printf("(new button())");
			break;
		case WIDGET_CHECKBOX:
			printf("(new checkbox())");
			break;
		case WIDGET_COLORBUTTON:
			printf("(new colorbutton())");
			break;
		case WIDGET_COMBOBOX:
			printf("(new combobox())");
			break;
		case WIDGET_COMBOBOXENTRY:
			printf("(new comboboxentry())");
			break;
		case WIDGET_COMBOBOXTEXT:
			printf("(new comboboxtext())");
			break;
		case WIDGET_EDIT:
			printf("(new edit)");
			break;
		case WIDGET_ENTRY:
			printf("(new entry())");
			break;
		case WIDGET_EVENTBOX:
			printf("(new eventbox())");
			break;
		case WIDGET_EXPANDER:
			printf("(new expander())");
			break;
		case WIDGET_GRID:
			printf("(new grid())");
			break;
		case WIDGET_PANED:
			printf("(new paned())");
			break;
		case WIDGET_TOOLBAR:
			printf("(new toolbar())");
			break;
		case WIDGET_FLOWBOX:
			printf("(new flowbox())");
			break;
		case WIDGET_OVERLAY:
			printf("(new overlay())");
			break;
		case WIDGET_REVEALER:
			printf("(new revealer())");
			break;
		case WIDGET_STACK_PAGES:
			printf("(new stack())");
			break;
		case WIDGET_WIZARD:
			printf("(new wizard())");
			break;
		case WIDGET_MENUBUTTON:
			printf("(new menubutton())");
			break;
		case WIDGET_SWITCH:
			printf("(new switch())");
			break;
		case WIDGET_FILECHOOSER:
			printf("(new filechooser())");
			break;
		case WIDGET_CALENDAR:
			printf("(new calendar())");
			break;
		case WIDGET_LINKBUTTON:
			printf("(new linkbutton())");
			break;
		case WIDGET_SEARCHENTRY:
			printf("(new searchentry())");
			break;
		case WIDGET_INFOBAR:
			printf("(new infobar())");
			break;
		case WIDGET_SPINNER:
			printf("(new spinner())");
			break;
		case WIDGET_LEVELBAR:
			printf("(new levelbar())");
			break;
		case WIDGET_DRAWINGAREA:
			printf("(new drawingarea())");
			break;
		case WIDGET_IMAGE:
			printf("(new image())");
			break;
		case WIDGET_PULSE:
			printf("(new pulse())");
			break;
		case WIDGET_PASSWORD:
			printf("(new password())");
			break;
		case WIDGET_ASPECTFRAME:
			printf("(new aspectframe())");
			break;
		case WIDGET_FONTBUTTON:
			printf("(new fontbutton())");
			break;
		case WIDGET_FRAME:
			printf("(new frame(pop()))");
			break;
		case WIDGET_HBOX:
			printf("(new hbox(pop()))");
			break;
		case WIDGET_HSCALE:
			printf("(new hscale())");
			break;
		case WIDGET_HSEPARATOR:
			printf("(new hseparator())");
			break;
		case WIDGET_LIST:
			printf("(new list())");
			break;
		case WIDGET_MENU:
			printf("(new menu(pop()))");
			break;
		case WIDGET_MENUBAR:
			printf("(new menubar(pop()))");
			break;
		case WIDGET_MENUITEM:
			printf("(new menuitem())");
			break;
		case WIDGET_MENUITEMSEPARATOR:
			printf("(new menuitemseparator())");
			break;
		case WIDGET_NOTEBOOK:
			printf("(new notebook(pop()))");
			break;
		case WIDGET_PIXMAP:
			printf("(new pixmap())");
			break;
		case WIDGET_PROGRESSBAR:
			printf("(new progressbar())");
			break;
		case WIDGET_RADIOBUTTON:
			printf("(new radiobutton())");
			break;
		case WIDGET_SPINBUTTON:
			printf("(new spinbutton())");
			break;
		case WIDGET_STATUSBAR:
			printf("(new statusbar())");
			break;
		case WIDGET_TABLE:
			printf("(new table())");
			break;
		case WIDGET_TERMINAL:
			printf("(new terminal())");
			break;
		case WIDGET_TEXT:
			printf("(new text())");
			break;
		case WIDGET_TIMER:
			printf("(new timer())");
			break;
		case WIDGET_TOGGLEBUTTON:
			printf("(new togglebutton())");
			break;
/* GTK3: always available - removed version guard */
		case WIDGET_TREE:
			printf("(new tree())");
			break;
		case WIDGET_VBOX:
			printf("(new vbox(pop()))");
			break;
		case WIDGET_VSCALE:
			printf("(new vscale())");
			break;
		case WIDGET_VSEPARATOR:
			printf("(new vseparator())");
			break;
		case WIDGET_WINDOW:
			printf("(new window(pop()))");
			break;


	case WIDGET_SCROLLEDW:
	    printf("(new scrolledwindow(pop()))");
	    break;
	case WIDGET_GVIM:
	    printf("(new gvim())");
	    break;
	case WIDGET_CHOOSER:
	    printf("(new chooser())");
	    break;
	default:
	    printf("(Unknown Widget: %d)", Widget_Type);
	}
	break;
    case IMASSG:
        printf("%s := pop()", Argument);
	break;
    case IMPUSH:
	printf("push");
	switch (Widget_Type) {
	case VARIABLE_NAME:
	    printf("(variable '%s')", Argument);
	    break;
	case CONST_NUMBER:
	    printf("(number '%s')", Argument);
	    break;
	case OP_ADD:
	    printf("(pop() + pop())");
	    break;
	case OP_SUBST:
	    printf("(pop() - pop())");
	    break;
	case OP_MULT:
	    printf("(pop() * pop())");
	    break;
	case OP_DIV:
	    printf("(pop() / pop())");
	    break;
	case REL_EQ:
	    printf("(pop() = pop())");
	    break;
	case REL_NE:
	    printf("(pop() != pop())");
	    break;

	default:
	    printf("(Unknown Parameter: %d)", Widget_Type);
	}
	break;
    case SUM:
	printf("push(pop() + pop())");
	break;
    case SHOW:
	printf("show");
	break;
    case SET:
	printf("%s := '%s'", attribute_name(Attribute_Number), Argument);
	break;
    case IFNGOTO:
	printf("if not pop() goto %d", command.ival);
	break;
    case GOTO:
	printf("goto %d", command.ival);
	break;
    default:
	printf(" %s(): unknown instruction: '%d' ", __func__, Instr_Code);
    }

    printf("\n");
    fflush(stdout);
}

void
print_program()
{
	gint pc;
	instruction command;
	
	for (pc = 0; pc < instruction_counter; ++pc) {
		command = program[pc];
		g_print("%5d  ", pc);
		print_command(command);
	}
}

/*
** This function will run the program in memory.
*/
void run_program()
{
	static int        is_launched = 0;
	int               pc, q;
	stackelement      s;
	variable         *var;
	gchar            *progname;

	PIP_DEBUG("Program starting.");

	window_id++;	/* Generate a new unique window id */

	/*
	 * This is the main loop which creates the widgets, runs the program.
	 */
	for (pc = 0; pc < instruction_counter; ++pc) {
		instruction_execute(program[pc]);
	}

	PIP_DEBUG("Program ended.");

	/*
	 * When we executed the program, there is only one widget in
	 * the stack which is a window.
	 */
	s = pop();

	/* T11 fix — Part 2: seed the process environment with each widget's
	 * declared <default> value BEFORE showing any widget.  The show
	 * signal triggers <input> commands via variables_refresh(); without
	 * this pre-seed, those commands find the environment empty and cannot
	 * reference sibling widgets' default values.
	 *
	 * g_setenv is called with overwrite=FALSE so that any value already
	 * placed there by a parent shell is preserved. */
	variables_seed_defaults();

	//gtk_widget_show_all(s.widgets[0]);	Redundant: done manually.
	widget_show_all();

	PIP_DEBUG("Window: %p.", s.widgets[0]);

	//
	// Now, all of the widgets are realized, so we can initialize
	// them as needed.
	//
	variables_initialize_all();

	/* Thunor: This verifies that later launched windows contain a variable
	 * that matches the exported shell variable which is a requirement.
	 * I can't enforce it since there will be applications out there that
	 * might break, but I can dump a warning to the terminal */
	if (is_launched++) {

		progname = get_program_name();
		var = variables_get_by_name(progname);

#ifdef DEBUG
		fprintf(stderr, "%s(): program_name=%s variable->Name=%s\n",
			__func__, progname, var->Name);
#endif
		if (var == NULL || var->Name[0] == '\0') {
			g_warning("The recently launched window \"%s\" is missing \
an equivalently named variable directive <variable>%s</variable> which \
is a requirement of the launch action.", progname, progname);
		}

	}

	instruction_counter = 0;
	reset_program_source();

#ifdef DEBUG
	fprintf(stderr, "%s(): Calling gtk_main()\n", __func__);
#endif

	gtk_main();
}

void print_token(token Token)
{
	int Instr_Code;
	int Widget_Type;
	int Attribute_Number;
	Instr_Code = Token & COMMAND;
	Widget_Type = Token & WIDGET_TYPE;
	Attribute_Number = Token & ATTRIBUTE;

	switch (Instr_Code) {
		case PUSH:
			printf("push");
			break;
		case SUM:
			printf("push(pop() + pop())");
			goto finalize;
		case SET:
			printf("SET %s", 
					attribute_name(Attribute_Number));
			goto finalize;
		default:
			printf(" %s(): unknown instruction: '%d' ", __func__, Instr_Code);
	}

	switch (Widget_Type) {
		case WIDGET_CANCELBUTTON:
			printf("(CANCELBUTTON)");
			break;
		case WIDGET_HELPBUTTON:
			printf("(HELPBUTTON)");
			break;
		case WIDGET_NOBUTTON:
			printf("(NOBUTTON)");
			break;
		case WIDGET_OKBUTTON:
			printf("(OKBUTTON)");
			break;
		case WIDGET_YESBUTTON:
			printf("(YESBUTTON)");
			break;
		case WIDGET_BUTTON:
			printf("(BUTTON)");
			break;
		case WIDGET_CHECKBOX:
			printf("(CHECKBOX)");
			break;
		case WIDGET_COLORBUTTON:
			printf("(COLORBUTTON)");
			break;
		case WIDGET_COMBOBOX:
			printf("(COMBOBOX)");
			break;
		case WIDGET_COMBOBOXENTRY:
			printf("(COMBOBOXENTRY)");
			break;
		case WIDGET_COMBOBOXTEXT:
			printf("(COMBOBOXTEXT)");
			break;
		case WIDGET_EDIT:
			printf("(EDIT)");
			break;
		case WIDGET_ENTRY:
			printf("(ENTRY)");
			break;
		case WIDGET_EVENTBOX:
			printf("(EVENTBOX)");
			break;
		case WIDGET_EXPANDER:
			printf("(EXPANDER)");
			break;
		case WIDGET_GRID:
			printf("(GRID)");
			break;
		case WIDGET_PANED:
			printf("(PANED)");
			break;
		case WIDGET_TOOLBAR:
			printf("(TOOLBAR)");
			break;
		case WIDGET_FLOWBOX:
			printf("(FLOWBOX)");
			break;
		case WIDGET_OVERLAY:
			printf("(OVERLAY)");
			break;
		case WIDGET_REVEALER:
			printf("(REVEALER)");
			break;
		case WIDGET_STACK_PAGES:
			printf("(STACK)");
			break;
		case WIDGET_WIZARD:
			printf("(WIZARD)");
			break;
		case WIDGET_MENUBUTTON:
			printf("(MENUBUTTON)");
			break;
		case WIDGET_SWITCH:
			printf("(SWITCH)");
			break;
		case WIDGET_FILECHOOSER:
			printf("(FILECHOOSER)");
			break;
		case WIDGET_CALENDAR:
			printf("(CALENDAR)");
			break;
		case WIDGET_LINKBUTTON:
			printf("(LINKBUTTON)");
			break;
		case WIDGET_SEARCHENTRY:
			printf("(SEARCHENTRY)");
			break;
		case WIDGET_INFOBAR:
			printf("(INFOBAR)");
			break;
		case WIDGET_SPINNER:
			printf("(SPINNER)");
			break;
		case WIDGET_LEVELBAR:
			printf("(LEVELBAR)");
			break;
		case WIDGET_DRAWINGAREA:
			printf("(DRAWINGAREA)");
			break;
		case WIDGET_IMAGE:
			printf("(IMAGE)");
			break;
		case WIDGET_PULSE:
			printf("(PULSE)");
			break;
		case WIDGET_PASSWORD:
			printf("(PASSWORD)");
			break;
		case WIDGET_ASPECTFRAME:
			printf("(ASPECTFRAME)");
			break;
		case WIDGET_FONTBUTTON:
			printf("(FONTBUTTON)");
			break;
		case WIDGET_FRAME:
			printf("(FRAME)");
			break;
		case WIDGET_HBOX:
			printf("(HBOX)");
			break;
		case WIDGET_HSCALE:
			printf("(HSCALE)");
			break;
		case WIDGET_HSEPARATOR:
			printf("(HSEPARATOR)");
			break;
		case WIDGET_LIST:
			printf("(LIST)");
			break;
		case WIDGET_MENU:
			printf("(MENU)");
			break;
		case WIDGET_MENUBAR:
			printf("(MENUBAR)");
			break;
		case WIDGET_MENUITEM:
			printf("(MENUITEM)");
			break;
		case WIDGET_MENUITEMSEPARATOR:
			printf("(MENUITEMSEPARATOR)");
			break;
		case WIDGET_NOTEBOOK:
			printf("(NOTEBOOK)");
			break;
		case WIDGET_PIXMAP:
			printf("(PIXMAP)");
			break;
		case WIDGET_PROGRESSBAR:
			printf("(PROGRESSBAR)");
			break;
		case WIDGET_RADIOBUTTON:
			printf("(RADIOBUTTON)");
			break;
		case WIDGET_SPINBUTTON:
			printf("(SPINBUTTON)");
			break;
		case WIDGET_STATUSBAR:
			printf("(STATUSBAR)");
			break;
		case WIDGET_TABLE:
			printf("(TABLE)");
			break;
		case WIDGET_TERMINAL:
			printf("(TERMINAL)");
			break;
		case WIDGET_TEXT:
			printf("(TEXT)");
			break;
		case WIDGET_TIMER:
			printf("(TIMER)");
			break;
		case WIDGET_TOGGLEBUTTON:
			printf("(TOGGLEBUTTON)");
			break;
/* GTK3: always available - removed version guard */
		case WIDGET_TREE:
			printf("(TREE)");
			break;
		case WIDGET_VBOX:
			printf("(VBOX)");
			break;
		case WIDGET_VSCALE:
			printf("(VSCALE)");
			break;
		case WIDGET_VSEPARATOR:
			printf("(VSEPARATOR)");
			break;
		case WIDGET_WINDOW:
			printf("(WINDOW)");
			break;


	case WIDGET_SCROLLEDW:
		printf("(SCROLLEDW)");
		break;
	case WIDGET_GVIM:
		printf("(GVIM)");
		break;
	case WIDGET_CHOOSER:
		printf("(CHOOSER)");
		break;
	default:
		printf("Unknown Widget (%d)", Widget_Type);
	}
	
finalize:
	printf("\n");
	fflush(stdout);
}


int 
instruction_execute(instruction command)
{
	GList *element;
	token Token;
	char *Argument;
	int Instr_Code;
	int Widget_Type;
	int Attribute_Number;
	static AttributeSet *Attr = NULL;

	Token = command.command;
	Argument = command.argument;

	Instr_Code = Token & COMMAND;
	Widget_Type = Token & WIDGET_TYPE;
	Attribute_Number = Token & ATTRIBUTE;


	PIP_DEBUG("Executing token %08x with argument '%s'.", Token, Argument);
	PIP_DEBUG("   inst:%08x, widgt:%08x, argn:%08x\n",
		Instr_Code, Widget_Type, Attribute_Number);
#ifdef DEBUG
	print_token(Token);
#endif
	
	//print_command(command);
	
	if (Attr == NULL)
		Attr = attributeset_new();

	switch (Instr_Code) {
	case PUSH:
		/* These instructions will push widgets into the stack, some
		 ** of them will remove elements from it.
		 */
		variable_poussee = NULL;
		instruction_execute_push(Token, Attr, command.tag_attributes);
		/* Le premier refresh vise la variable créée pour CE widget. Par le
		 * nom du XML, le widget d'une seconde fenêtre aux noms déjà pris
		 * (rangé sous NOM__W<id>) n'était jamais initialisé : c'est celui de
		 * la première fenêtre qui était rafraîchi une seconde fois — ni
		 * <default>, ni <input>, ni signaux pour le nouveau (jusqu'à la
		 * 3.3.0, mesuré sur gtk3 et gtk4 : NOM__W2="" pour un champ dont le
		 * défaut est « deux »). */
		variables_refresh(variable_poussee
			? variable_poussee->Name
			: attributeset_get_first(&element, Attr, ATTR_VARIABLE));
		Attr = NULL;
		break;
	case SET:
		/* 
		 ** SET instructions stores strings in the attributes.
		 */
		attributeset_insert_with_tagattrs(Attr, 
				    Attribute_Number, 
				    Argument,
				    command.tag_attributes);
		break;
	case SUM:
		/*
		 ** This instruction will add the to uppermost stack element and
		 ** push the result to the stack, so the upper element will 
		 ** contain all the widgets.
		 */
		/* Les deux pop() en DEUX instructions : dans _sum(pop(), pop()), l'ordre
		 * d'évaluation des arguments n'est pas fixé par le C (gcc : de droite à
		 * gauche, clang : de gauche à droite) et clang rangeait les widgets frères
		 * à l'envers. Le haut de pile est le dernier widget lu, il va à la fin. */
		{
			stackelement suivants = pop();
			stackelement premiers = pop();
			push(_sum(premiers, suivants));
		}
		break;
	/*
	 * The imperative instructions.
	 */
	case IMASSG:
		{
		/* Imperative assignment: pop value from stack and set as env var. */
		stackelement s;
		s = pop();
		g_message("  -> %s := '%s'", Argument, s.cval);
		sermo_exporter_variable(Argument, s.cval, TRUE);
		}
		break;
	case IMPUSH:
		switch (Widget_Type) {
			case VARIABLE_NAME:
				{
				printf("(variable '%s')", Argument);
			    	}
			    break;
			case CONST_NUMBER:
			    printf("(number '%s')", Argument);
			    break;
			case OP_ADD:
			    printf("(pop() + pop())");
			    break;
			case OP_SUBST:
			    printf("(pop() - pop())");
			    break;
			case OP_MULT:
			    printf("(pop() * pop())");
			    break;
			case OP_DIV:
			    printf("(pop() / pop())");
			    break;
			case REL_EQ:
			    printf("(pop() = pop())");
			    break;
			case REL_NE:
			    printf("(pop() != pop())");
			    break;
			default:
			    printf("(Unknown Parameter: %d)", Widget_Type);
			}
		break;
	case SHOW:
		show_without_pop(window);
		break;
	case IFNGOTO:
		g_warning("Not implemented");
		break;
	case GOTO:
		g_warning("Not implemented");
		break;
	default:
		if (!option_no_warning)
			g_warning("%s(): Unknown instruction.", __func__);
	}

	PIP_DEBUG("Instruction executed.");
	return 0;
}

/* Met le widget dans un GtkViewport, lui-même dans la fenêtre de défilement.
 * gtk_scrolled_window_add_with_viewport() est dépréciée depuis GTK 3.8, mais
 * gtk_container_add(), qu'elle conseille, n'est pas équivalente : elle ne met
 * pas de viewport autour d'un enfant défilable (le GtkTreeView des <list>).
 * On refait donc ce qu'elle faisait (comparé propriété par propriété sous
 * GTK 3.24.52, viewport à ombre GTK_SHADOW_IN dans les deux cas). Les ports
 * sans GTK gardent l'appel de leur en-tête. */
static void sermo_ajoute_avec_viewport(GtkWidget *scrolledwindow, GtkWidget *widget)
{
#ifdef QT6_COMPAT_H
	gtk_scrolled_window_add_with_viewport(GTK_SCROLLED_WINDOW(scrolledwindow), widget);
#else
	GtkAdjustment *hadj = gtk_scrolled_window_get_hadjustment(GTK_SCROLLED_WINDOW(scrolledwindow));
	GtkAdjustment *vadj = gtk_scrolled_window_get_vadjustment(GTK_SCROLLED_WINDOW(scrolledwindow));
	GtkWidget *viewport = gtk_viewport_new(hadj, vadj);

	gtk_container_set_focus_hadjustment(GTK_CONTAINER(viewport), hadj);
	gtk_container_set_focus_vadjustment(GTK_CONTAINER(viewport), vadj);
	gtk_container_add(GTK_CONTAINER(scrolledwindow), viewport);
	gtk_widget_show(viewport);
	gtk_container_add(GTK_CONTAINER(viewport), widget);
#endif
}

/***********************************************************************
 * Put in the Scrolled Window                                          *
 ***********************************************************************/
/* Places the widget into a scrolled window */

static GtkWidget *put_in_the_scrolled_window(GtkWidget *widget,
	AttributeSet *Attr, tag_attr *attr, gint Type)
{
	GList            *element;
	GtkWidget        *parent;
	GtkWidget        *scrolledwindow;
	gchar            *value;
	gint              width = -1;
	gint              height = -1;
	gint              hscrollbar_policy = GTK_POLICY_AUTOMATIC;
	gint              vscrollbar_policy = GTK_POLICY_AUTOMATIC;
	gint              xpad;
	gint              ypad;
	glong             char_height;
	glong             char_width;
#if HAVE_VTE
#if 0 //#if VTE_CHECK_VERSION(0,26,0)
	GtkBorder         inner_border;
#endif
#endif

	g_assert(widget != NULL);

	/* Create the scrolled window */
	scrolledwindow = gtk_scrolled_window_new(NULL, NULL);

	/* Set the scrollbar policy for the scrollbars */
	/* Get scrollbar policy from custom tag attributes */
	if (attr) {
		if ((value = get_tag_attribute(attr, "hscrollbar-policy")))
			hscrollbar_policy = atoi(value);
		if ((value = get_tag_attribute(attr, "vscrollbar-policy")))
			vscrollbar_policy = atoi(value);
	}
	gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolledwindow), 
		hscrollbar_policy, vscrollbar_policy);

	/* Get dimensions from directives */
	if (attributeset_is_avail(Attr, ATTR_WIDTH))
		width = atoi(attributeset_get_first(&element, Attr, ATTR_WIDTH));
	if (attributeset_is_avail(Attr, ATTR_HEIGHT))
		height = atoi(attributeset_get_first(&element, Attr, ATTR_HEIGHT));

	/* Set scrolled window size */
	switch (Type) {
		case WIDGET_HBOX:
		case WIDGET_VBOX:
			/* Get dimensions from custom tag attributes */
			if (attr) {
				if ((value = get_tag_attribute(attr, "width")))
					width = atoi(value);
				if ((value = get_tag_attribute(attr, "height")))
					height = atoi(value);
			}
			/* Set some defaults */
			if (width == -1) width = 200;
			if (height == -1) height = 100;
			/* Set the size */
			gtk_widget_set_size_request(scrolledwindow, width, height);
			/* Pack the widget */
			sermo_ajoute_avec_viewport(scrolledwindow, widget);
			break;
		case WIDGET_TERMINAL:
#if HAVE_VTE
			/* VTE is telling me that vte_terminal_get_padding() has been
			 * deprecated since 0.26 and that I should get 'inner-border'
			 * but GLib is telling me that 'VteTerminal' has no property
			 * named 'inner-border' so I have to go with the deprecated
			 * vte_terminal_get_padding() */
			/* vte_terminal_get_padding() removed in VTE 0.36; padding is
			 * handled internally since then — assume zero padding. */
			xpad = 0;
			ypad = 0;
			char_width = vte_terminal_get_char_width(VTE_TERMINAL(widget));
			char_height = vte_terminal_get_char_height(VTE_TERMINAL(widget));
#ifdef DEBUG_CONTENT
			fprintf(stderr, "%s(): xpad=%i ypad=%i char_width=%li char_height=%li\n",
				__func__, xpad, ypad, char_width, char_height);
#endif
			if (width != -1) width = width * char_width + xpad;
			if (height != -1) height = height * char_height + ypad;
			/* Set some defaults */
			if (width == -1) width = 80 * char_width + xpad;
			if (height == -1) height = 25 * char_height + ypad;
			/* Set the size */
			gtk_widget_set_size_request(scrolledwindow, width, height);
			/* Pack the widget */
			gtk_container_add(GTK_CONTAINER(scrolledwindow), widget);
			break;
#endif
		default:
			/* Set some defaults */
			if (width == -1) width = 200;
			if (height == -1) height = 100;
			/* Set the size */
			gtk_widget_set_size_request(scrolledwindow, width, height);
			/* Pack the widget */
			if (Type == WIDGET_LIST || Type == WIDGET_TERMINAL) {
				sermo_ajoute_avec_viewport(scrolledwindow, widget);
			} else {
				gtk_container_add(GTK_CONTAINER(scrolledwindow), widget);
			}
			break;
	}

	/* The default shadow-type for the scrolledwindow is GTK_SHADOW_NONE
	 * but for the viewport it's GTK_SHADOW_IN which should be modifiable */
	/* Get shadow-type */
	if (attr) {
		if ((value = get_tag_attribute(attr, "shadow-type"))) {
			parent = gtk_widget_get_parent(widget);
			if (GTK_IS_VIEWPORT(parent)) {
				gtk_viewport_set_shadow_type(GTK_VIEWPORT(parent), atoi(value));
			}
		}
	}

/* Redundant
	if (attributeset_is_avail(Attr, ATTR_HEIGHT) && 
			attributeset_is_avail(Attr, ATTR_WIDTH)) {
		gtk_widget_set_size_request(scrolledwindow, 
			atoi(attributeset_get_first(&element, Attr, ATTR_WIDTH)),
			atoi(attributeset_get_first(&element, Attr, ATTR_HEIGHT)));
	} else if (attributeset_is_avail(Attr, ATTR_HEIGHT)) {
		gtk_widget_set_size_request(scrolledwindow, 
			-1,
			atoi(attributeset_get_first(&element, Attr, ATTR_HEIGHT)));
	} else if (attributeset_is_avail(Attr, ATTR_WIDTH)) {
		gtk_widget_set_size_request(scrolledwindow, 
			atoi(attributeset_get_first(&element, Attr, ATTR_WIDTH)),
			-1);
	} else if (GTK_IS_HBOX(widget) || GTK_IS_VBOX(widget)) {
		/$ These widgets before 0.8.1 didn't support directives so these
		 * values had to come from custom tag atributes which application
		 * developers will still be using $/
		if (attr) {
			if (value = get_tag_attribute(attr, "width"))
				width = atoi(value);
			if (value = get_tag_attribute(attr, "height"))
				height = atoi(value);
		}
		gtk_widget_set_size_request(scrolledwindow, width, height);
	} else {
		gtk_widget_set_size_request(scrolledwindow, SW_DEFAULT_WIDTH, SW_DEFAULT_HEIGHT);
	}

	/$ Packing the widget, possibly with a viewport $/
	if (GTK_IS_LIST(widget) || GTK_IS_HBOX(widget) || GTK_IS_VBOX(widget)) {
		gtk_scrolled_window_add_with_viewport(GTK_SCROLLED_WINDOW(scrolledwindow), 
			widget);
	} else {
		gtk_container_add(GTK_CONTAINER(scrolledwindow), widget);
	}
*/

	return scrolledwindow;
}

/* Branchée par g_signal_connect : sans objet dans les variantes où cet appel
 * est une macro vide. */
static __attribute__((unused))
gboolean widget_moved(GtkWidget *widget,
                      GdkEvent *event,
                      gpointer user_data){
	GtkRequisition size;
	GtkWindow *window = user_data;
	GdkEventType type;
	GdkEventConfigure  *configure;
	
	type = event->type;
	
	if (type == 2)
		return FALSE;
#if 0
	fprintf(stderr, "%s(): event->type: %d mask %x.\n", __func__, 
			type,
			gtk_widget_get_events(widget)
			);
#endif	
  	if (type == GDK_EXPOSE ){
		return FALSE;
	}
	
	if (type == GDK_CONFIGURE){
		configure = (GdkEventConfigure *)event;
#if 0
		printf("   ->x = %d y = %d dx = %d dy = %d\n", 
				configure->x,
				configure->y,
				configure->width,
				configure->height);
#endif
		//gtk_widget_set_size_request(window, 
		//		configure->width -20,
		//		configure->height);
		gtk_window_move(GTK_WINDOW(window), configure->x, configure->y);
	}
	
	fflush(stderr);

	return FALSE;
}

/*
 * create_gvim — EXPERIMENTAL / UNTESTED (R9)
 *
 * Embeds a gvim instance into a GtkSocket/GtkWindow popup.
 * This function is intentionally kept for GtkSocket embedding support
 * but has never been formally tested. It must NOT be removed because
 * WIDGET_GVIM is part of the automaton dispatch table.
 *
 * Known issues:
 *   - gtk_widget_set_extension_events() was removed in GTK3 (already fixed).
 *   - The commented-out configure-event handler was never wired up properly.
 *   - No test coverage exists for this code path.
 *
 * To enable testing, compile with --enable-debug and set the GVIM_SOCKET
 * environment variable to the target socket ID.
 *
 * TODO (v0.9.1): add a formal test in tests/ and remove this warning
 * once the widget behaves correctly end-to-end.
 */
static GtkWidget *
create_gvim(AttributeSet * Attr)
{
	GtkWidget *Window = gtk_window_new(GTK_WINDOW_POPUP);
	GtkWidget *socket = gtk_socket_new();
	GtkWidget *fake = gtk_drawing_area_new();
	gtk_widget_set_events(fake, GDK_ALL_EVENTS_MASK);
	/* gtk_widget_set_extension_events() removed in GTK3 — no replacement needed */
	char socket_id[32];

	//gtk_window_set_transient_for(Window, window);
	gtk_widget_set_size_request(Window, 350, 150);
	gtk_widget_set_size_request(fake, 350, 150);
	
	gtk_container_add (GTK_CONTAINER (Window), socket);
	gtk_widget_show (socket);
	gtk_widget_show (Window);
	gtk_widget_realize (socket);
	g_snprintf(socket_id, sizeof(socket_id), "%lu", (unsigned long) gtk_socket_get_id (GTK_SOCKET(socket)));
	attributeset_set_if_unset(Attr, ATTR_SOCKET, socket_id); 
	//
	// 
	//
	//gtk_widget_add_events(fake, GDK_ALL_EVENTS_MASK);
	//g_signal_connect(G_OBJECT(fake), "configure-event",
	//		 widget_moved, Window);
	g_signal_connect(G_OBJECT(window), "configure-event",
			 (GCallback)widget_moved, Window);
	//g_signal_connect(G_OBJECT(window), "event",
	//		 widget_moved, Window);
	return fake;
}

#ifndef QT6_COMPAT_H	/* ports sans GTK : <chooser> passe par widget_filechooser_create() */
/* GTK3: always available - removed version guard */
/* GtkFileChooserWidget choisit de lui-même la première entrée du dossier
 * une fois celui-ci chargé : la variable rendait ce fichier sans que personne
 * n'ait rien choisi (/usr/share/accountsservice pour <default>/usr/share,
 * mesuré le 2026-11-15). Un choix ne compte que s'il vient d'un geste : il y
 * a alors un événement en cours. */
static void chooser_selection_changee(GtkFileChooser *chooser, gpointer data)
{
	GdkEvent *ev = gtk_get_current_event();

	(void)data;
	if (ev) {
		g_object_set_data(G_OBJECT(chooser), "sermo-choisi", GINT_TO_POINTER(1));
		gdk_event_free(ev);
	}
}

static GtkWidget *
create_chooser(AttributeSet *Attr)
{
	GList     *element;
	GtkWidget *chooser;
	char      *act;
	char      *tagattr_value;

	PIP_DEBUG("");
/*
	GTK_FILE_CHOOSER_ACTION_OPEN	
	Indicates open mode. The file chooser will only let the user
	pick an existing file.

	GTK_FILE_CHOOSER_ACTION_SAVE	
	Indicates save mode. The file chooser will let the user pick
	an existing file, or type in a new filename.

	GTK_FILE_CHOOSER_ACTION_SELECT_FOLDER	
	Indicates an Open mode for selecting folders. The
	file chooser will let the user pick an existing folder.

	GTK_FILE_CHOOSER_ACTION_CREATE_FOLDER	
	Indicates a mode for creating a new folder. The file
	chooser will let the user name an existing or new folder.
*/
	chooser = gtk_file_chooser_widget_new(GTK_FILE_CHOOSER_ACTION_OPEN); 
	if (attributeset_is_avail(Attr, ATTR_HEIGHT) &&
	    attributeset_is_avail(Attr, ATTR_WIDTH))
		gtk_widget_set_size_request(chooser, 
				atoi(attributeset_get_first(&element, Attr, ATTR_WIDTH)),
				atoi(attributeset_get_first(&element, Attr, ATTR_HEIGHT)));
	
	if (attributeset_is_avail(Attr, ATTR_DEFAULT)) {
		gtk_file_chooser_set_current_folder((GtkFileChooser *)chooser, 
				attributeset_get_first(&element, Attr, ATTR_DEFAULT));
		/* gardé pour l'export : tant que rien n'est choisi, la variable
		 * rend <default> (voir widget_get_text_value, WIDGET_CHOOSER) */
		g_object_set_data_full(G_OBJECT(chooser), "sermo-defaut",
			g_strdup(attributeset_get_first(&element, Attr, ATTR_DEFAULT)), g_free);
	}
	g_signal_connect(G_OBJECT(chooser), "selection-changed",
		G_CALLBACK(chooser_selection_changee), NULL);
	
	act = attributeset_get_first(&element, Attr, ATTR_ACTION);
	while (act != NULL) {
		tagattr_value = attributeset_get_this_tagattr(&element, Attr,
			ATTR_ACTION, "when");
		if (tagattr_value == NULL)
			tagattr_value = "file-activated";
		
		/* gtk_signal_connect/GTK_SIGNAL_FUNC removed in GTK3 */
		g_signal_connect(G_OBJECT(chooser),
				   tagattr_value,
				   G_CALLBACK(button_pressed), (gpointer) act);
		act = attributeset_get_next(&element, Attr, ATTR_ACTION);
	}

	//gtk_file_chooser_set_preview_widget_active(chooser, TRUE);
	return chooser;
}
#endif /* !QT6_COMPAT_H */

#ifdef QT6_COMPAT_H
/* « false », « no », « 0 » (et « disabled », dépréciée), comme GTK et les
 * widgets de l'étalon (attributeset_cmp_left(…, ATTR_SENSITIVE, …)). */
static int valeur_fausse(const char *v)
{
	return v && (g_ascii_strcasecmp(v, "false") == 0 || g_ascii_strcasecmp(v, "no") == 0 ||
	             strcmp(v, "0") == 0 || g_ascii_strcasecmp(v, "disabled") == 0);
}

/* sensitive="false" (attribut de balise) ou <sensitive>false</sensitive>. */
static int widget_insensible_a_la_creation(AttributeSet *Attr, tag_attr *tags)
{
	GList *el = NULL;
	if (tags && valeur_fausse(get_tag_attribute(tags, "sensitive")))
		return 1;
	return Attr && attributeset_is_avail(Attr, ATTR_SENSITIVE)
	       && valeur_fausse(attributeset_get_first(&el, Attr, ATTR_SENSITIVE));
}

/* <calendar day="3" month="1" year="2025"> — sur gtk3 et gtk4 ce sont des
 * propriétés de GtkCalendar, posées après le <default> (month compte de 0 :
 * 1 = février). Les ports sans GTK les ignoraient : le calendrier s'ouvrait
 * à la date du jour (mesuré le 2026-11-15, sept ports). Ils lisent tous
 * <default> : la date demandée y est rangée, AAAA-MM-JJ, avant la création.
 * Chaque attribut ne compte que s'il laisse une date qui existe (règle de
 * gtk4 ; gtk3 rend alors des dates fausses, 2025-02-31). */
/* Entier d'un attribut de <calendar>, borné : atoi() est indéfini hors de
 * int, et « month + 1 » débordait pour 2147483647. strtol sature. */
static int calendrier_entier(const char *s)
{
	long v = strtol(s, NULL, 10);

	return v < -99999 ? -99999 : v > 99999 ? 99999 : (int)v;
}

static int date_existe(int a, int m, int j)
{
	static const int jours[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	int max;

	if (a < 1 || a > 9999 || m < 1 || m > 12 || j < 1)
		return 0;
	max = jours[m - 1];
	if (m == 2 && ((a % 4 == 0 && a % 100 != 0) || a % 400 == 0))
		max = 29;
	return j <= max;
}

static void calendrier_attributs_vers_defaut(AttributeSet *Attr, tag_attr *tags)
{
	GList *el = NULL;
	const char *sa, *sm, *sj;
	char *def, texte[16];
	int a = 0, m = 0, j = 0, v;

	if (!Attr || !tags)
		return;
	sa = get_tag_attribute(tags, "year");
	sm = get_tag_attribute(tags, "month");
	sj = get_tag_attribute(tags, "day");
	if (!sa && !sm && !sj)
		return;
	def = attributeset_get_first(&el, Attr, ATTR_DEFAULT);
	if (!def || sscanf(def, "%d-%d-%d", &a, &m, &j) != 3 || !date_existe(a, m, j)) {
		time_t t = time(NULL);
		struct tm *tm = localtime(&t);
		a = tm->tm_year + 1900; m = tm->tm_mon + 1; j = tm->tm_mday;
	}
	/* Les attributs donnés ENSEMBLE d'abord : s'ils font une date qui existe,
	 * c'est elle. Appliqués un à un depuis la date de départ, ils dépendaient
	 * du jour : sans <default>, on part d'aujourd'hui, et un 29, 30 ou 31,
	 * day="3" month="1" year="2025" rendait décembre — « février » était
	 * refusé parce que le 29 février 2025 n'existe pas, avant même que le jour
	 * soit lu (vu le 2026-12-29 : le cas 91 passait le 28 et plus le 29). À
	 * défaut seulement, un à un : chacun ne compte que s'il laisse une date
	 * qui existe. */
	{
		int ea = sa ? calendrier_entier(sa) : a;
		int em = sm ? calendrier_entier(sm) + 1 : m;
		int ej = sj ? calendrier_entier(sj) : j;

		if (date_existe(ea, em, ej)) {
			a = ea; m = em; j = ej;
		} else {
			if (sa && (v = calendrier_entier(sa), date_existe(v, m, j)))
				a = v;
			if (sm && (v = calendrier_entier(sm) + 1, date_existe(a, v, j)))
				m = v;
			if (sj && (v = calendrier_entier(sj), date_existe(a, m, v)))
				j = v;
		}
	}
	g_snprintf(texte, sizeof(texte), "%04d-%02d-%02d", a, m, j);
	if (el && el->data) {
		/* l'ancien texte appartient à l'analyseur : il n'est pas libéré ici */
		((Attribute *)el->data)->text = g_strdup(texte);
	} else
		attributeset_insert(Attr, ATTR_DEFAULT, texte);
}
#endif

static gint 
instruction_execute_push(
		token          Token, 
		AttributeSet  *Attr,
		tag_attr      *tag_attributes)
{
	GList            *accel_group = NULL;
	GList            *element;
	GtkWidget        *scrolled_window = NULL;
	GtkWidget        *Widget = NULL;
	gchar            *value;
	gint              Widget_Type, n, border_width;
	gint              original_expand, original_fill;
	gint              space_expand, space_fill;
	variable         *var;

	PIP_DEBUG("token: %d", Token);
	
	Widget_Type = Token & WIDGET_TYPE;

	switch (Widget_Type) {
		case WIDGET_CANCELBUTTON:
		case WIDGET_HELPBUTTON:
		case WIDGET_NOBUTTON:
		case WIDGET_OKBUTTON:
		case WIDGET_YESBUTTON:
		case WIDGET_TOGGLEBUTTON:
		case WIDGET_BUTTON:
			Widget = widget_button_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_CHECKBOX:
			Widget = widget_checkbox_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_COLORBUTTON:
			Widget = widget_colorbutton_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_COMBOBOX:
			Widget = widget_combobox_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_COMBOBOXENTRY:
		case WIDGET_COMBOBOXTEXT:
			Widget = widget_comboboxtext_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_EDIT:
			Widget = widget_edit_create(Attr, tag_attributes, Widget_Type);
			scrolled_window = put_in_the_scrolled_window(Widget, Attr,
				tag_attributes, Widget_Type);
			push_widget(scrolled_window, WIDGET_SCROLLEDW);
			break;
		case WIDGET_ENTRY:
			Widget = widget_entry_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_EVENTBOX:
			Widget = widget_eventbox_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			/* Creating this widget closes any open group */
			lastradiowidget = NULL;
			break;
		case WIDGET_EXPANDER:
			Widget = widget_expander_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			/* Creating this widget closes any open group */
			lastradiowidget = NULL;
			break;
		case WIDGET_SWITCH:
			Widget = widget_switch_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_FILECHOOSER:
			Widget = widget_filechooser_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_CALENDAR:
#ifdef QT6_COMPAT_H
			calendrier_attributs_vers_defaut(Attr, tag_attributes);
#endif
			Widget = widget_calendar_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_LINKBUTTON:
			Widget = widget_linkbutton_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_SEARCHENTRY:
			Widget = widget_searchentry_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_INFOBAR:
			Widget = widget_infobar_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_SPINNER:
			Widget = widget_spinner_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_LEVELBAR:
			Widget = widget_levelbar_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_DRAWINGAREA:
			Widget = widget_drawingarea_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_IMAGE:
			Widget = widget_image_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_PULSE:
			Widget = widget_pulse_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_PASSWORD:
			Widget = widget_password_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_ASPECTFRAME:
			Widget = widget_aspectframe_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_FONTBUTTON:
			Widget = widget_fontbutton_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_FRAME:
			Widget = widget_frame_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			/* Creating this widget closes any open group */
			lastradiowidget = NULL;
			break;
		case WIDGET_GRID:
			Widget = widget_grid_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			/* Conteneur : il ferme le groupe de boutons radio ouvert, comme
			 * frame et les boîtes — sinon un <radiobutton> placé APRÈS la
			 * grille rejoindrait le groupe d'un radio placé DEDANS. */
			lastradiowidget = NULL;
			break;
		case WIDGET_PANED:
			Widget = widget_paned_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			lastradiowidget = NULL;
			break;
		case WIDGET_TOOLBAR:
			Widget = widget_toolbar_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			lastradiowidget = NULL;
			break;
		/* ⚠️ Ces trois cas MANQUAIENT au cœur neutre : les tags avaient un
		 * jeton dans le lexer et une implémentation sur le SEUL
		 * port gtk4. Sur les six autres, le tag s'analysait et ne produisait
		 * RIEN — sans message. La 2.6.0 les porte partout. */
		case WIDGET_FLOWBOX:
			Widget = widget_flowbox_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			lastradiowidget = NULL;
			break;
		case WIDGET_OVERLAY:
			Widget = widget_overlay_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			lastradiowidget = NULL;
			break;
		case WIDGET_REVEALER:
			Widget = widget_revealer_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			lastradiowidget = NULL;
			break;
		case WIDGET_STACK_PAGES:
			Widget = widget_stackpages_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			lastradiowidget = NULL;
			break;
		case WIDGET_WIZARD:
			Widget = widget_wizard_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			lastradiowidget = NULL;
			break;
		case WIDGET_MENUBUTTON:
			Widget = widget_menubutton_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_HBOX:
			Widget = widget_hbox_create(Attr, tag_attributes, Widget_Type);
			/* Thunor: If the custom attribute "scrollable" is true
			 * then place the hbox inside a GtkScrolledWindow */
			if (tag_attributes &&
				(value = get_tag_attribute(tag_attributes, "scrollable")) &&
				((strcasecmp(value, "true") == 0) ||
				(strcasecmp(value, "yes") == 0) || (atoi(value) == 1))) {
				scrolled_window = put_in_the_scrolled_window(Widget, Attr,
					tag_attributes, Widget_Type);
				push_widget(scrolled_window, WIDGET_SCROLLEDW);
			} else {
				push_widget(Widget, Widget_Type);
			}
			/* Creating this widget closes any open group */
			lastradiowidget = NULL;
			break;
		case WIDGET_HSCALE:
		case WIDGET_VSCALE:
			Widget = widget_hscale_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_HSEPARATOR:
		case WIDGET_VSEPARATOR:
			Widget = widget_hseparator_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_LIST:
			Widget = widget_list_create(Attr, tag_attributes, Widget_Type);
			scrolled_window = put_in_the_scrolled_window(Widget, Attr,
				tag_attributes, Widget_Type);
			push_widget(scrolled_window, WIDGET_SCROLLEDW);		
			break;
		case WIDGET_MENU:
			Widget = widget_menu_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			/* Creating this widget closes any open group */
			lastradiowidget = NULL;
			break;
		case WIDGET_MENUBAR:
			Widget = widget_menubar_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			/* Creating this widget closes any open group */
			lastradiowidget = NULL;
			break;
		case WIDGET_MENUITEMSEPARATOR:
		case WIDGET_MENUITEM:
			Widget = widget_menuitem_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			/* Creating a non radiobutton menuitem widget closes any open group */
			if (!(GTK_IS_RADIO_MENU_ITEM(Widget))) lastradiowidget = NULL;
			break;
		case WIDGET_NOTEBOOK:
			Widget = widget_notebook_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			/* Creating this widget closes any open group */
			lastradiowidget = NULL;
			break;
		case WIDGET_PIXMAP:
			Widget = widget_pixmap_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_PROGRESSBAR:
			Widget = widget_progressbar_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_RADIOBUTTON:
			Widget = widget_radiobutton_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_SPINBUTTON:
			Widget = widget_spinbutton_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_STATUSBAR:
			Widget = widget_statusbar_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_TABLE:
			Widget = widget_table_create(Attr, tag_attributes, Widget_Type);
			scrolled_window = put_in_the_scrolled_window(Widget, Attr,
				tag_attributes, Widget_Type);
			push_widget(scrolled_window, WIDGET_SCROLLEDW);		
			break;
		case WIDGET_TERMINAL:
			Widget = widget_terminal_create(Attr, tag_attributes, Widget_Type);
			scrolled_window = put_in_the_scrolled_window(Widget, Attr,
				tag_attributes, Widget_Type);
			push_widget(scrolled_window, WIDGET_SCROLLEDW);
			break;
		case WIDGET_TEXT:
			/* Un <text> sans <label> affiche « text », comme gtkdialog (et
			 * gtk3sermo, qui le posait seul) : les ports neutres le posent
			 * ici. Une commande <input> le remplace ; refusée, il reste. */
			attributeset_set_if_unset(Attr, ATTR_LABEL, "text");
			Widget = widget_text_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
		case WIDGET_TIMER:
			Widget = widget_timer_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;
/* GTK3: always available - removed version guard */
		case WIDGET_TREE:
			Widget = widget_tree_create(Attr, tag_attributes, Widget_Type);
			scrolled_window = put_in_the_scrolled_window(Widget, Attr,
				tag_attributes, Widget_Type);
			push_widget(scrolled_window, WIDGET_SCROLLEDW);
			break;
		case WIDGET_VBOX:
			Widget = widget_vbox_create(Attr, tag_attributes, Widget_Type);
			/* Thunor: If the custom attribute "scrollable" is true
			 * then place the vbox inside a GtkScrolledWindow */
			if (tag_attributes &&
				(value = get_tag_attribute(tag_attributes, "scrollable")) &&
				((strcasecmp(value, "true") == 0) ||
				(strcasecmp(value, "yes") == 0) || (atoi(value) == 1))) {
				scrolled_window = put_in_the_scrolled_window(Widget, Attr,
					tag_attributes, Widget_Type);
				push_widget(scrolled_window, WIDGET_SCROLLEDW);
			} else {
				push_widget(Widget, Widget_Type);
			}
			/* Creating this widget closes any open group */
			lastradiowidget = NULL;
			break;
		case WIDGET_WINDOW:
			Widget = window = widget_window_create(Attr, tag_attributes, Widget_Type);
			push_widget(Widget, Widget_Type);
			break;



	case WIDGET_CHOOSER:
		/* Thunor: This widget is incredibly lacking in comparison to
		 * the fileselect action function and really needs a newer
		 * alternative (is anyone actually using this?) */
#ifdef QT6_COMPAT_H
		/* Ports sans GTK (qt6, fltk1, efl1, sdl3, ncurses) : pas de
		 * sélecteur embarqué. create_chooser() rendait NULL et
		 * variables_new_with_widget() avortait (« ASSERT FAILED:
		 * widget != NULL », code 134, mesuré le 2026-09-17 sur les
		 * cinq). La référence promet « dégradé ou ignoré » : <chooser>
		 * devient le <filechooser> du port, un bouton qui ouvre le
		 * dialogue du toolkit. Le type suit, pour que la variable
		 * exporte le fichier choisi (l'export d'un CHOOSER rend "").
		 * <default> y est la valeur de départ, exportée tant que rien
		 * n'est choisi. Cas de comportement 53. */
		Widget_Type = WIDGET_FILECHOOSER;
		Widget = widget_filechooser_create(Attr, tag_attributes, Widget_Type);
#else
/* GTK3: always available - removed version guard */
		Widget = create_chooser(Attr);
#endif
		push_widget(Widget, Widget_Type);
		break;
		
	case WIDGET_GVIM:
		/* EXPERIMENTAL — see create_gvim() comment above (R9) */
		Widget = create_gvim(Attr);
		push_widget(Widget, Widget_Type);
		break;
		
	default:
		if (!option_no_warning)
		g_warning("%s(): Unknown widget type.", __func__);
	}
	
	PIP_DEBUG("Widget created: %p", Widget);
	
	/*
	 ** Now we create a new variable or refresh the old one for this
	 ** new widget.
	 */
	variable_poussee = variables_new_with_widget(Attr, tag_attributes,
		Widget, Widget_Type);

	/* Les attributs vont à la variable de ce widget (variables_new_with_widget
	 * les y a déjà rangés). Par le nom du XML, ceux d'une seconde fenêtre
	 * homonyme écrasaient ceux de la première. */
	if (variable_poussee == NULL)
		variables_set_attributes(attributeset_get_first(&element, Attr,
			ATTR_VARIABLE), Attr);

#ifdef QT6_COMPAT_H
	/* Ports sans GTK : grisé dès la création. GTK le fait de lui-même
	 * (propriété « sensitive » posée au realize, directive <sensitive> lue
	 * par chaque widget) ; ces ports ignoraient les deux écritures et le
	 * widget restait actif (cas de comportement 70). Même porte que
	 * disable: — sermo_be_widget_set_sensitive() du port. */
	if (Widget && widget_insensible_a_la_creation(Attr, tag_attributes))
		gtk_widget_set_sensitive(Widget, FALSE);
#endif

	/* Thunor: At this point Widget and possibly scrolled_window will
	 * be non-NULL and they require registering in a list (actually two)
	 * for later hiding or showing in run_program() */
	widget_visibility_list_add(Widget, tag_attributes);
	widget_visibility_list_add(scrolled_window, tag_attributes);

	/*
	 * This is where we set the properties and connect signals 
	 * for the widget.
	 */
	//widget_set_tag_attributes(Widget, tag_attributes);
	g_signal_connect(G_OBJECT(Widget), "realize",
		G_CALLBACK(on_any_widget_realized), (gpointer)tag_attributes);

	/* Thunor: This is in addition to the widget specific signals that
	 * are generally connected within each widget's refresh function at
	 * start-up. */
	widget_connect_signals(Widget, Attr);

	PIP_DEBUG("Variable created.");

	return 0;
}


/* The next few functions operates on stack
   Miert nem kapja meg az adatokat parameterben es foglalkozik
   a veremmel a hivo?
 */
/* a : les widgets déjà lus, b : ceux qui suivent. (L'ancien #ifdef __arm__,
 * qui échangeait a et b, compensait l'ordre d'évaluation de _sum(pop(), pop())
 * d'un compilateur ARM ; l'appel le fixe désormais lui-même.) */
stackelement _sum(stackelement a, stackelement b)
{
	int n;
	/* Guard: widgets[]/widgettypes[] are fixed-size (MAXWIDGETS). Refuse to
	 * write past them when a single container holds too many direct children,
	 * which would otherwise corrupt the by-value stackelement (CWE-787). */
	if (a.nwidgets + b.nwidgets > MAXWIDGETS)
		g_error("%s(): too many sibling widgets in one container (max %d)",
			__func__, MAXWIDGETS);
	/* Let's copy the widgets from b to a */
	for (n = 0; n < b.nwidgets; ++n) {
		a.widgets[a.nwidgets + n] = b.widgets[n];
		a.widgettypes[a.nwidgets + n] = b.widgettypes[n];
	}
	a.nwidgets += b.nwidgets;
	return a;
}

void _more_memory_needed(void)
{
	void *memory = NULL;

	if (program == NULL) {
		memory_counter = 128;
		memory = g_malloc(memory_counter * sizeof(instruction));  /* was: malloc() — g_malloc() aborts on OOM */
	} else {
		memory_counter *= 2;
		memory =
		    realloc(program, memory_counter * sizeof(instruction));
	}

	if (memory == NULL) {
		g_debug( "%s: not enought memory.", __func__);
		exit(EXIT_FAILURE);
	}
#ifdef DEBUG
	fprintf(stderr, "%s: Memory allocated: %d.\n",
		__func__, memory_counter);
#endif

	program = memory;
}

void 
instruction_new(instruction new)
{
	PIP_DEBUG("instruction_counter=%d, memory_counter=%d", 
			instruction_counter, memory_counter);
	
	if ((size_t)instruction_counter == memory_counter)
		_more_memory_needed();

	program[instruction_counter++] = new;
}

gint
instruction_get_pc(void)
{
	return instruction_counter - 1;
}

void
instruction_set_jump(gint from, gint where)
{
	if (from < 0 || (size_t)from >= memory_counter)
		g_error("Jump from a nonexistent instruction memory location.");
	program[from].ival = where;
}

/* 
** Functions to store a token in the memory 
*/
int token_store(token command)
{
	instruction inst = {0};

	inst.command = command;
	inst.argument = NULL;
	inst.tag_attributes = NULL;
	
	instruction_new(inst);
	return TRUE;
}

int 
token_store_attr(token command, 
		tag_attr *attributes)
{
	gint             count;
	gint             index;
	instruction      inst = {0};

	/* Thunor: I've added this to convert underscores within tag
	 * attributes to hyphens so that we can deal exclusively in
	 * hyphenated strings throughout the remainder of this program */
	for (count = 0; count < attributes->n; count++) {
#ifdef DEBUG
		fprintf(stderr, "%s: Before: pairs[%i].name=%s  pairs[%i].value=%s\n",
			__func__, count, attributes->pairs[count].name,
			count, attributes->pairs[count].value);
#endif
		index = 0;
		while (attributes->pairs[count].name[index]) {
			if (attributes->pairs[count].name[index] == '_') {
				attributes->pairs[count].name[index] = '-';
			}
			index++;
		}
#ifdef DEBUG
		fprintf(stderr, "%s:  After: pairs[%i].name=%s  pairs[%i].value=%s\n",
			__func__, count, attributes->pairs[count].name,
			count, attributes->pairs[count].value);
#endif
	}

	inst.command = command;
	inst.argument = NULL;
	inst.tag_attributes = attributes;
	instruction_new(inst);

	return TRUE;
}

#if 0
gboolean
token_store_with_tag_attributes(
		token command,
		GList *attr)
{
	instruction inst = {0};

	inst.command = command;
	inst.argument = NULL;
	inst.tag_attributes = NULL;
	instruction_new(inst);

	return TRUE;
}
#endif

int 
token_store_with_argument_attr(
		token command, 
		const char *argument, 
		tag_attr *attributes)
{
	instruction       inst = {0};
	gint              sub_attribute;
	gint              count, index;

	PIP_DEBUG("Start argument='%s' attributes: %p", argument, attributes);

	/* Thunor: I've added this to convert underscores to hyphens within
	 * signal names declared by the user so that we can deal exclusively
	 * in hyphenated strings throughout the remainder of this program */
	for (count = 0; count < attributes->n; count++) {
		if (g_ascii_strcasecmp(attributes->pairs[count].name, "signal") == 0) {
#ifdef DEBUG
			fprintf(stderr, "%s: Before: pairs[%i].name=%s  pairs[%i].value=%s\n",
				__func__, count, attributes->pairs[count].name,
				count, attributes->pairs[count].value);
#endif
			index = 0;
			while (attributes->pairs[count].value[index]) {
				if (attributes->pairs[count].value[index] == '_')
					attributes->pairs[count].value[index] = '-';
				index++;
			}
#ifdef DEBUG
			fprintf(stderr, "%s:  After: pairs[%i].name=%s  pairs[%i].value=%s\n",
				__func__, count, attributes->pairs[count].name,
				count, attributes->pairs[count].value);
#endif
		}
	}

	inst.tag_attributes = attributes;

	if (argument == NULL)
		argument = "";

	sub_attribute = (command & SUB_ATTRIBUTE) >> 24;
	inst.argument = NULL;
	switch (sub_attribute) {
	case 0:
		/*
		 ** No sub_attribute, it is just a normal text.
		 */
		inst.argument = g_strdup(argument);
		break;
	case 1:
		/*
		 ** The text argument is a shell command.
		 */
		g_free(inst.argument); inst.argument = g_strdup_printf("Command:%s", argument);
		break;
	case 2:
		/* 
		 ** The text argument is a file name.
		 */
		g_free(inst.argument); inst.argument = g_strdup_printf("File:%s", argument);
		break;
	case 3:
		/* 
		 ** The text argument is a widget name which must be
		 ** cleared.
		 */
		g_free(inst.argument); inst.argument = g_strdup_printf("Clear:%s", argument);
		break;
	case 4:
		/*
		**
		*/
		g_free(inst.argument); inst.argument = g_strdup_printf("Append:%s", argument);
		break;
	case 10:
		/* 
		 ** The text argument is widget name which must be filled with
		 ** a file name from a file selection dialog.
		 */
		g_free(inst.argument); inst.argument = g_strdup_printf("Fileselect:%s", argument);
		break;
	case 11:
		/* 
		 ** The text argument is widget name and we have to remove the
		 ** selected element from it.
		 */
		g_free(inst.argument); inst.argument = g_strdup_printf("Removeselected:%s", argument);
		break;
	case 12:
		/* 
		 ** The text argument is widget name and we have to remove the
		 ** selected element from it.
		 */
		g_free(inst.argument); inst.argument = g_strdup_printf("Refresh:%s", argument);
		break;
	case 13:
		/* 
		 ** The text argument is widget name and we have to
		 ** remove the selected element from it.
		 **  
		 */
		g_free(inst.argument); inst.argument = g_strdup_printf("Launch:%s", argument);
		break;
	default:
		g_warning( "%s(): Warning: Unknown sub-attribute %d",
			__func__, sub_attribute);
		fflush(stderr);
		inst.argument = g_strdup(argument);
		break;
	}
	inst.command = command;
	instruction_new(inst);
	return (0);
	
}

int token_store_with_argument(
		token command, 
		const char *argument)
{
	/* new_tag_attributeset() g_strdup()s both arguments internally, so pass
	 * them directly — the previous strdup()s were leaked (never freed). */
	tag_attr *attributes = new_tag_attributeset("text", (char *)argument);
	
	return token_store_with_argument_attr(
			command, 
			argument,
			attributes);
}
