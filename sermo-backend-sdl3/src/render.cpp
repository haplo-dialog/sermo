/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * Copyright (C) 2026 S. Cage
 * haplo-dialog <devel@haplo-dialog.fr>
 */
/* render.cpp — Boucle de rendu ImGui pour sdl3sermo
 *
 * sermo
 * Licence : GPL-2.0-or-later
 *
 * Ce fichier est le cœur du port SDL3/ImGui :
 *   - Initialise SDL3 + OpenGL 3.3 + ImGui
 *   - Applique le thème Catppuccin Mocha
 *   - Parcourt l'arbre WidgetNode[] à chaque frame
 *   - Câble chaque WT_* vers son appel ImGui natif
 *   - Exporte les variables d'environnement pour --do
 *
 * PARADIGME :
 *   Le parser XML (C) construit dialog_tree[] à l'init.
 *   render_loop() (C++) parcourt cet arbre à chaque frame.
 *   Les valeurs persistantes sont dans WidgetNode.state.
 *   Les exports env se font via set_widget_env_var().
 *
 * Compilation :
 *   g++ -std=c++17 render.cpp ... -lSDL3 -lGL -limgui
 */

#include <SDL3/SDL_dialog.h>
#include <SDL3/SDL_misc.h>
#include "widget_metron.h"
#include "sermo_rendus_client.h"   /* le dessin commun, pris dans le module à la demande */
#include "render.h"

/* ImGui + SDL3 backend headers — à adapter selon votre layout ImGui */
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_opengl3.h"

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengl.h>
#include "image_load.h"
#include "sermo_icon_theme.h"
#include "sermo_icone.h"

#include <cstdio>
#include <cstring>
#include <cmath>
#include <cfloat>
#include <ctime>
#include <cstdlib>
#include <string>
#include <vector>

extern "C" {
#include "dialog_state.h"
#include "variables.h"
#include "actions.h"
#include "attributes.h"
#include "sermo_progress.h"
#include "jouer_actions.h"
/* machinerie de sortie (actions.c), jamais declaree en en-tete */
void action_exitprogram(GtkWidget *widget, char *string);
/* --render-png FILE : chemin du PNG a produire (option globale, gtkdialog.c). */
extern char *option_render_png;
}

/* Joue les actions d'un nœud : toutes, chacune avec sa fonction, quand le
 * créateur a gardé le jeu d'attributs ; sinon l'unique commande du nœud. */
static void declencher(WidgetNode *n, const char *signal1, const char *signal2)
{
    if (!n) return;
    if (n->actions_attr)
        jouer_actions((GtkWidget *)n, (AttributeSet *)n->actions_attr, signal1, signal2);
    else if (n->action && *n->action)
        execute_action((GtkWidget *)n, n->action, NULL);
}

/* <list> : joue ses actions (signal « selection-changed » de l'étalon). Seule
 * une vraie <list> garde son jeu d'actions ; un <tree> (WT_LIST aussi) non. */
static void liste_selection_changee(WidgetNode *n)
{
    if (n && n->type == WT_LIST && n->actions_attr)
        declencher(n, "selection-changed", "row-selected");
}

/* La sélection posée au chargement est jouée une fois, l'arbre entier
 * construit : les variables que l'action vise existent alors. */
static void listes_chargees(WidgetNode *n)
{
    if (!n) return;
    if (n->type == WT_LIST && n->state.list.selected_index >= 0)
        liste_selection_changee(n);
    for (int i = 0; i < n->child_count; i++) listes_chargees(n->children[i]);
}

#include <png.h>

/* ═══════════════════════════════════════════════════════════════════════════
 *  Ecriture PNG (rendu offscreen deterministe --render-png)
 *  Ecrit un buffer RGBA (origine bas-gauche, convention OpenGL) en PNG apres
 *  retournement vertical. Renvoie true si le fichier est ecrit.
 * ═══════════════════════════════════════════════════════════════════════════ */
static bool sermo_write_png_rgba_flipped(const char *path, int w, int h,
                                         const unsigned char *rgba)
{
    if (!path || !*path || w <= 0 || h <= 0 || !rgba) return false;

    FILE *fp = fopen(path, "wb");
    if (!fp) { fprintf(stderr, "render-png: fopen %s: %s\n", path, SDL_GetError()); return false; }

    png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png) { fclose(fp); return false; }
    png_infop info = png_create_info_struct(png);
    if (!info) { png_destroy_write_struct(&png, NULL); fclose(fp); return false; }

    if (setjmp(png_jmpbuf(png))) {
        png_destroy_write_struct(&png, &info);
        fclose(fp);
        return false;
    }

    png_init_io(png, fp);
    png_set_IHDR(png, info, (png_uint_32)w, (png_uint_32)h, 8,
                 PNG_COLOR_TYPE_RGBA, PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT, PNG_FILTER_TYPE_DEFAULT);
    png_write_info(png, info);

    /* glReadPixels renvoie les lignes du bas vers le haut : on retourne. */
    std::vector<png_bytep> rows((size_t)h);
    const size_t stride = (size_t)w * 4u;
    for (int y = 0; y < h; ++y)
        rows[(size_t)y] = (png_bytep)(rgba + (size_t)(h - 1 - y) * stride);

    png_write_image(png, rows.data());
    png_write_end(png, NULL);
    png_destroy_write_struct(&png, &info);
    fclose(fp);
    return true;
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Thème Catppuccin Mocha
 * ═══════════════════════════════════════════════════════════════════════════ */

/* Hauteur de contenu mesuree pendant le rendu de WT_WINDOW : sert a
 * dimensionner la fenetre SDL au CONTENU (parite etalon — les bancs
 * cliquent « en bas de fenetre »). 0 = pas encore mesuree. */
static float g_need_h = 0.0f;

/* Veille de la boucle principale. Le rendu est en mode immédiat : jusqu'à la
 * 3.3.0 la boucle redessinait tout 60 fois par seconde, qu'il se passe quelque
 * chose ou non (13 % d'un cœur au repos, 50 % avec de grandes listes, mesuré).
 * Désormais, sans évènement récent, elle attend le prochain évènement — au plus
 * g_veille_ms, que chaque widget vivant raccourcit pendant son rendu : 16 ms
 * pour ce qui s'anime ou relève un tube, l'échéance pour une minuterie. Le
 * plafond de 250 ms sert tout le reste (infobulles, relectures) 4 fois par
 * seconde. */
#define VEILLE_MAX_MS 250
static int g_veille_ms = VEILLE_MAX_MS;
static inline void veille_au_plus(int ms)
{
    if (ms < 16) ms = 16;
    if (ms < g_veille_ms) g_veille_ms = ms;
}
/* Fenetre SDL courante : le selecteur de fichier natif veut une fenetre mere
 * (sans elle, le dialogue s'ouvre detache et peut passer derriere). */
static SDL_Window *g_sdl_window = nullptr;

/* Une minuterie : échéance et tic. Servie par le rendu de sa fenêtre, ou par
 * minuteries_seules() quand sa fenêtre n'est pas celle du dessus. */
static void declencher(WidgetNode *n, const char *signal1, const char *signal2);
static void minuterie_servir(WidgetNode *node)
{
    double now = SDL_GetTicks() / 1000.0;
    double interval = 1.0;
    if (node->label && *node->label)
        interval = atoi(node->label) / 1000.0;   /* label = ms entieres */
    if (interval <= 0) interval = 1.0;
    if (node->state.scale.value <= 0.0) {
        node->state.scale.value = now + interval;
    } else if (now >= node->state.scale.value) {
        node->state.scale.value = now + interval;
        /* TOUTES les actions du timer, chacune avec sa fonction — sauf
         * après disable: (l'étalon n'émet « tick » que si le widget est
         * sensible). */
        if (node->sensitive)
            declencher(node, "tick", NULL);
    }
    /* se réveiller à l'échéance, pas avant */
    veille_au_plus((int)((node->state.scale.value - SDL_GetTicks() / 1000.0) * 1000.0) + 1);
}

/* Fenêtres ouvertes mais recouvertes (launch:) : rien à dessiner, mais leurs
 * minuteries continuent, comme sur l'étalon où toutes les fenêtres vivent. */
static void minuteries_seules(WidgetNode *n)
{
    if (!n) return;
    if (n->type == WT_TIMER) minuterie_servir(n);
    for (int i = 0; i < n->child_count; i++) minuteries_seules(n->children[i]);
}
/* vrai pendant le rendu des enfants d'un hbox : les boutons pleine
 * largeur y ecraseraient leurs voisins */
static bool g_in_hbox = false;

/* ── Rangement des boîtes (parité gtk3 : homogeneous, space-expand/fill,
 *    rangée calée par la fin) ──────────────────────────────────────────────
 * ImGui ne distribue pas l'espace : la boîte le fait elle-même, d'après la
 * taille NATURELLE de chaque enfant (nat_w/nat_h, mesurée au rendu précédent
 * — même patron que les autres mesures de ce fichier). Avant de rendre un
 * enfant, la boîte peut lui imposer une taille (g_fill_w/g_fill_h, 0 = sa
 * taille naturelle) ; render_widget la prend à l'entrée, et seuls les types
 * qui savent s'étirer s'en servent. Une barre, un curseur, un champ gardent
 * leur hauteur propre. */
static float g_fill_w = 0.0f, g_fill_h = 0.0f;
/* Largeur qu'une rangee OFFRE a l'enfant en cours (0 = pas de rangee) : un
 * texte, ou une colonne dans la rangee, y replie ses lignes au lieu du bord
 * de la fenetre. Sans elle, un texte pose a droite (rangee calee par la fin)
 * se repliait mot par mot, et sa largeur mesuree restait a un mot. */
static float g_wrap_w = 0.0f;

/* Le type donne-t-il lui-même sa taille naturelle (au lieu d'être mesuré) ?
 * Ce sont les types qui s'étirent : mesurés étirés, ils renverraient la
 * place reçue, et la mise en page ne rétrécirait plus jamais. */
static bool sait_s_etirer(const WidgetNode *n)
{
    switch (n->type) {
    case WT_BUTTON: case WT_TOGGLEBUTTON: case WT_EDIT: case WT_FRAME:
    case WT_VBOX: case WT_HBOX: case WT_LIST:
        return true;
    case WT_ENTRY: case WT_PASSWORD:
        return !(n->label && n->label[0]);   /* libellé à part : mesuré */
    default:
        return false;
    }
}
/* en hauteur : pas les champs (ils gardent leur hauteur) */
static bool s_etire_en_hauteur(const WidgetNode *n)
{
    return sait_s_etirer(n) && n->type != WT_ENTRY && n->type != WT_PASSWORD;
}
/* un libellé, une image : centrés dans la place reçue (comme gtk) */
static bool se_centre(const WidgetNode *n)
{
    return n->type == WT_TEXT || n->type == WT_PIXMAP || n->type == WT_IMAGE_W;
}

static void render_widget(WidgetNode *node);

/* Rend un enfant et rend sa taille naturelle : celle qu'il annonce s'il sait
 * s'étirer, sinon celle mesurée (groupe ImGui autour de lui). */
static ImVec2 rendre_mesure(WidgetNode *ch)
{
    if (sait_s_etirer(ch)) {
        render_widget(ch);
        return ImVec2(ch->nat_w, ch->nat_h);
    }
    ImGui::BeginGroup();
    render_widget(ch);
    ImGui::EndGroup();
    ImVec2 s = ImGui::GetItemRectSize();
    ch->nat_w = s.x;
    ch->nat_h = s.y;
    return s;
}

/* Enfant étiré d'un type qui ne sait pas le faire lui-même (notebook,
 * paned, table…) : une fenêtre fille de la taille reçue, qu'il remplit
 * s'il prend la place disponible. h = 0 : hauteur au contenu. */
static ImVec2 rendre_dans_case(WidgetNode *ch, const char *id, int i, float w, float h)
{
    char wid[300];
    snprintf(wid, sizeof(wid), "%s##case%d", id, i);
    /* sa taille naturelle reste celle mesuree hors case : mesure dedans, il
     * rendrait la case, et la fenetre ne se dimensionnerait plus au contenu */
    ImVec2 nat(ch->nat_w, ch->nat_h);
    if (ImGui::BeginChild(wid, ImVec2(w > 0.0f ? w : 0.0f, h), ImGuiChildFlags_None))
        (void)rendre_mesure(ch);
    ImGui::EndChild();
    ch->nat_w = nat.x;
    ch->nat_h = nat.y;
    return nat;
}

/* Colonne, parite gtk3 (widget_vbox.c, et la boite verticale qu'un <frame>
 * met autour de ses enfants) : la place en trop (la hauteur recue moins la
 * somme des tailles naturelles) va, a parts egales, aux enfants extensibles
 * (pk_expand) ; etire sans space-fill, un enfant est centre dans sa part. En
 * largeur, les conteneurs et les boutons prennent celle de la colonne (wv ;
 * fill_w s'il est donne). dans_rangee : la colonne est dans une rangee, a sa
 * largeur naturelle — libelles et images y sont centres, comme gtk.
 * Rend la taille naturelle de la colonne. */
static ImVec2 colonne(WidgetNode *node, const char *id, float fill_w, float fill_h,
                      bool dans_rangee, float wv)
{
    const float sp = ImGui::GetStyle().ItemSpacing.y;
    const float x0 = ImGui::GetCursorPosX();
    const float Wv = fill_w > 0.0f ? fill_w : wv;
    int n = 0, n_exp = 0;
    float somme = 0.0f;
    for (int i = 0; i < node->child_count; i++) {
        WidgetNode *ch = node->children[i];
        if (!ch->visible) continue;
        n++;
        somme += ch->nat_h;
        if (ch->pk_expand) n_exp++;
    }
    if (n > 1) somme += sp * (float)(n - 1);
    const float trop = fill_h > 0.0f ? fill_h - somme : 0.0f;
    float nw = 0.0f, nh = 0.0f;
    int k = 0;
    for (int i = 0; i < node->child_count; i++) {
        WidgetNode *ch = node->children[i];
        if (!ch->visible) { render_widget(ch); continue; }   /* minuteur */
        const bool etire = ch->pk_expand && n_exp > 0 && trop > 0.5f;
        const float part = ch->nat_h + (etire ? trop / (float)n_exp : 0.0f);
        const float y = ImGui::GetCursorPosY();
        const bool croise = ch->type == WT_BUTTON || ch->type == WT_EDIT ||
                            ch->type == WT_FRAME || ch->type == WT_VBOX ||
                            ch->type == WT_HBOX;
        if (Wv > 0.0f && croise) g_fill_w = Wv;
        bool en_case = false;
        if (etire) {
            if (ch->pk_fill) {
                if (s_etire_en_hauteur(ch)) g_fill_h = part;
                else if (!sait_s_etirer(ch) && !se_centre(ch) && ch->nat_h > 0.0f)
                    en_case = true;   /* notebook, paned… : une case */
            } else {
                ImGui::SetCursorPosY(y + (part - ch->nat_h) * 0.5f);
            }
        }
        if (dans_rangee && se_centre(ch) && Wv > ch->nat_w + 0.5f)
            ImGui::SetCursorPosX(x0 + (Wv - ch->nat_w) * 0.5f);
        ImVec2 m = en_case ? rendre_dans_case(ch, id, i, Wv, part) : rendre_mesure(ch);
        if (etire && ImGui::GetCursorPosY() < y + part + sp) {
            /* la part entiere est occupee, meme par un enfant plus petit */
            ImGui::SetCursorPos(ImVec2(x0, y));
            ImGui::Dummy(ImVec2(0.0f, part));
        }
        if (m.x > nw) nw = m.x;
        nh += m.y;
        k++;
    }
    if (k > 1) nh += sp * (float)(k - 1);
    return ImVec2(nw, nh);
}

/* Vrai si l'arbre contient une barre de menus (pour poser le flag MenuBar
 * sur la fenetre ImGui — sinon BeginMenuBar echoue et le menu n'apparait pas). */
static bool tree_has_menubar(WidgetNode *n)
{
    if (!n) return false;
    if (n->type == WT_MENUBAR) return true;
    for (int i = 0; i < n->child_count; i++)
        if (tree_has_menubar(n->children[i])) return true;
    return false;
}

/* Charge (une fois) l'icone d'un noeud en texture GL. ~0u marque l'echec. */
static bool node_icon_texture(WidgetNode *node)
{
    if (!node->icon_path) return false;
    if (node->icon_tex == ~0u) return false;
    if (node->icon_tex) return true;
    int w = 0, h = 0;
    unsigned char *rgba = sermo_image_load_rgba(node->icon_path, node->icon_px, &w, &h);
    if (!rgba) { node->icon_tex = ~0u; return false; }
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    free(rgba);
    node->icon_tex = tex;
    node->state.image.w = w; node->state.image.h = h;
    return true;
}

/* ─── Rendus render="gauge", "trend", "ring", "shape" (widget_metron.h) ───── */

/* Nombre de cadres (<frame>) ouverts autour de ce qui se dessine. Un cadre a
 * son propre fond : une image posée dedans doit le prendre, sinon elle y
 * laisse un carré de la couleur de la fenêtre (vu le 2026-12-27). */
static int g_metron_cadres = 0;

/* Fond et encre du thème en cours, de 0 à 1 : le fond du cadre quand on est
 * dans un cadre (posé sur celui de la fenêtre s'il est translucide). */
static void metron_couleurs(double fond[3], double encre[3])
{
    ImVec4 f = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
    if (g_metron_cadres > 0) {
        const ImVec4 c = ImGui::GetStyleColorVec4(ImGuiCol_ChildBg);
        f.x = c.x * c.w + f.x * (1.0f - c.w);
        f.y = c.y * c.w + f.y * (1.0f - c.w);
        f.z = c.z * c.w + f.z * (1.0f - c.w);
    }
    const ImVec4 e = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    fond[0] = f.x; fond[1] = f.y; fond[2] = f.z;
    encre[0] = e.x; encre[1] = e.y; encre[2] = e.z;
}

/* Envoie le tampon rouge-vert-bleu en texture (celle du nœud, créée au besoin),
 * puis le libère. */
static void metron_texture(SdlMetron *m, unsigned char *rvb, int l, int h)
{
    GLuint tex = m->texture;
    if (!tex) glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);      /* lignes de 3 octets par pixel, sans bourrage */
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, l, h, 0, GL_RGB, GL_UNSIGNED_BYTE, rvb);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    sermo_metron_image_liberer(rvb);
    m->texture = tex;
}

/* Le dessin est-il encore celui de ces valeurs et de cette taille ? Sinon les
 * retient, pour la prochaine fois. */
static bool metron_a_jour(SdlMetron *m, const double *valeurs, int n, int l, int h)
{
    bool pareil = m->fait && m->l == l && m->h == h && m->n_vus == n && m->serie_vue == m->serie;
    for (int i = 0; pareil && i < n; i++)
        pareil = m->vus[i] == valeurs[i];
    if (pareil) return true;
    m->fait = 1; m->l = l; m->h = h; m->n_vus = n; m->serie_vue = m->serie;
    for (int i = 0; i < n; i++) m->vus[i] = valeurs[i];
    return false;
}

/* Jauge en arc ou courbe. Vrai : l'image est posée. Faux : la barre ordinaire. */
static bool metron_niveau(WidgetNode *node, ImVec2 sz)
{
    SdlMetron *m = (SdlMetron *)node->metron;
    if (!m) return false;
    int l = sz.x > 0 ? (int)sz.x : m->place_l;
    const int h = sz.y > 0 ? (int)sz.y : m->place_h;
    /* Jamais plus large que la place offerte (la courbe sortait coupée à
     * droite), et au milieu de cette place (la jauge était collée à gauche) —
     * vu le 2026-12-27 sur les images du site. */
    const float place = ImGui::GetContentRegionAvail().x;
    if (sz.x <= 0 && place >= 32.0f && (float)l > place) l = (int)place;
    const double v = node->state.levelbar.value;
    if (!metron_a_jour(m, &v, 1, l, h)) {
        double fond[3], encre[3];
        metron_couleurs(fond, encre);
        unsigned char *rvb = m->rendu == SDL_METRON_ARC
            ? sermo_metron_image_jauge(l, h, v, node->state.levelbar.min, node->state.levelbar.max,
                                       m->bas, m->haut, fond, encre)
            : sermo_metron_image_courbe(l, h, m->courbe, node->state.levelbar.min,
                                        node->state.levelbar.max, m->bas, m->haut, fond, encre);
        m->echec = rvb == NULL;
        if (rvb) metron_texture(m, rvb, l, h);
    }
    if (m->echec) return false;
    if (place > (float)l) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (place - (float)l) * 0.5f);
    ImGui::Image((ImTextureID)(uintptr_t)m->texture, ImVec2((float)l, (float)h));
    node->nat_w = (float)l; node->nat_h = (float)h;
    return true;
}

/* Anneau ou forme libre d'une boîte de jauges. Vrai : l'image est posée, les
 * enfants ne sont pas rendus. Faux : la boîte se rend comme d'habitude — pas
 * de rendu demandé, autre chose qu'une <levelbar>, trop de jauges ; pour
 * l'anneau une étendue qui ne part pas de zéro, pour la forme moins de trois
 * jauges ou des bornes qui ne font pas une étendue ; ou dessin refusé. */
static bool metron_boite(WidgetNode *node)
{
    SdlMetron *m = (SdlMetron *)node->metron;
    if (!m) return false;
    const bool forme = m->rendu == SDL_METRON_FORME;
    double valeurs[SDL_METRON_JAUGES_MAX], mins[SDL_METRON_JAUGES_MAX], maxs[SDL_METRON_JAUGES_MAX];
    int n = 0;
    for (int i = 0; i < node->child_count; i++) {
        const WidgetNode *ch = node->children[i];
        if (ch->type != WT_LEVELBAR || n == SDL_METRON_JAUGES_MAX) return false;
        if (forme ? !(ch->state.levelbar.max > ch->state.levelbar.min) : ch->state.levelbar.min != 0.0)
            return false;
        valeurs[n] = ch->state.levelbar.value;
        mins[n] = ch->state.levelbar.min; maxs[n] = ch->state.levelbar.max;
        n++;
    }
    if (n < (forme ? 3 : 1)) return false;
    const int l = m->place_l, h = m->place_h;
    if (!metron_a_jour(m, valeurs, n, l, h)) {
        double fond[3], encre[3];
        metron_couleurs(fond, encre);
        unsigned char *rvb = forme
            ? sermo_metron_image_forme(l, h, m->memoire, valeurs, mins, maxs, (unsigned)n, fond, encre)
            : sermo_metron_image_anneau(l, h, valeurs, (unsigned)n, fond, encre);
        m->echec = rvb == NULL;
        if (rvb) metron_texture(m, rvb, l, h);
    }
    if (m->echec) return false;
    ImGui::Image((ImTextureID)(uintptr_t)m->texture, ImVec2((float)l, (float)h));
    node->nat_w = (float)l; node->nat_h = (float)h;
    return true;
}

/* Applique Catppuccin — Mocha (sombre) ou Latte (clair). Les deux variantes
 * remplissent EXACTEMENT le meme jeu de roles ci-dessous ; seules les 16
 * constantes de palette changent. */
static void apply_catppuccin(bool dark)
{
    ImGuiStyle &s = ImGui::GetStyle();
    ImVec4 *c     = s.Colors;

    ImVec4 base, mantle, surface0, surface1, surface2, overlay0, text, subtext1,
           blue, lavender, green, yellow, red, peach, mauve, teal;
    if (dark) {           /* Catppuccin Mocha */
        base    = {0.118f, 0.118f, 0.180f, 1.0f}; /* #1e1e2e */
        mantle  = {0.094f, 0.094f, 0.145f, 1.0f}; /* #181825 */
        surface0= {0.192f, 0.196f, 0.267f, 1.0f}; /* #313244 */
        surface1= {0.235f, 0.239f, 0.314f, 1.0f}; /* #3c3e50 */
        surface2= {0.278f, 0.282f, 0.361f, 1.0f}; /* #474869 */
        overlay0= {0.373f, 0.376f, 0.451f, 1.0f}; /* #5f6075 */
        text    = {0.804f, 0.839f, 0.957f, 1.0f}; /* #cdd6f4 */
        subtext1= {0.671f, 0.694f, 0.800f, 1.0f}; /* #abb3cd */
        blue    = {0.537f, 0.706f, 0.980f, 1.0f}; /* #89b4fa */
        lavender= {0.702f, 0.741f, 0.988f, 1.0f}; /* #b4befe */
        green   = {0.651f, 0.890f, 0.631f, 1.0f}; /* #a6e3a1 */
        yellow  = {0.976f, 0.886f, 0.686f, 1.0f}; /* #f9e2af */
        red     = {0.953f, 0.545f, 0.659f, 1.0f}; /* #f38ba8 */
        peach   = {0.980f, 0.702f, 0.529f, 1.0f}; /* #fab387 */
        mauve   = {0.796f, 0.651f, 0.969f, 1.0f}; /* #cba6f7 */
        teal    = {0.565f, 0.882f, 0.859f, 1.0f}; /* #94e2d5 */
    } else {              /* Catppuccin Latte (clair) */
        base    = {0.937f, 0.945f, 0.961f, 1.0f}; /* #eff1f5 */
        mantle  = {0.902f, 0.914f, 0.937f, 1.0f}; /* #e6e9ef */
        surface0= {0.800f, 0.816f, 0.855f, 1.0f}; /* #ccd0da */
        surface1= {0.737f, 0.753f, 0.800f, 1.0f}; /* #bcc0cc */
        surface2= {0.675f, 0.690f, 0.745f, 1.0f}; /* #acb0be */
        overlay0= {0.612f, 0.627f, 0.690f, 1.0f}; /* #9ca0b0 */
        text    = {0.298f, 0.310f, 0.412f, 1.0f}; /* #4c4f69 */
        subtext1= {0.361f, 0.373f, 0.467f, 1.0f}; /* #5c5f77 */
        blue    = {0.118f, 0.400f, 0.961f, 1.0f}; /* #1e66f5 */
        lavender= {0.447f, 0.529f, 0.992f, 1.0f}; /* #7287fd */
        green   = {0.251f, 0.627f, 0.169f, 1.0f}; /* #40a02b */
        yellow  = {0.875f, 0.557f, 0.114f, 1.0f}; /* #df8e1d */
        red     = {0.824f, 0.059f, 0.224f, 1.0f}; /* #d20f39 */
        peach   = {0.996f, 0.392f, 0.043f, 1.0f}; /* #fe640b */
        mauve   = {0.533f, 0.224f, 0.937f, 1.0f}; /* #8839ef */
        teal    = {0.090f, 0.573f, 0.600f, 1.0f}; /* #179299 */
    }

    c[ImGuiCol_Text]                  = text;
    c[ImGuiCol_TextDisabled]          = subtext1;
    c[ImGuiCol_WindowBg]              = base;
    c[ImGuiCol_ChildBg]               = mantle;
    c[ImGuiCol_PopupBg]               = mantle;
    c[ImGuiCol_Border]                = surface2;
    c[ImGuiCol_BorderShadow]          = {0, 0, 0, 0};
    c[ImGuiCol_FrameBg]               = surface0;
    c[ImGuiCol_FrameBgHovered]        = surface1;
    c[ImGuiCol_FrameBgActive]         = surface2;
    c[ImGuiCol_TitleBg]               = mantle;
    c[ImGuiCol_TitleBgActive]         = surface0;
    c[ImGuiCol_TitleBgCollapsed]      = mantle;
    c[ImGuiCol_MenuBarBg]             = mantle;
    c[ImGuiCol_ScrollbarBg]           = mantle;
    c[ImGuiCol_ScrollbarGrab]         = surface1;
    c[ImGuiCol_ScrollbarGrabHovered]  = surface2;
    c[ImGuiCol_ScrollbarGrabActive]   = overlay0;
    c[ImGuiCol_CheckMark]             = blue;
    c[ImGuiCol_SliderGrab]            = blue;
    c[ImGuiCol_SliderGrabActive]      = lavender;
    c[ImGuiCol_Button]                = surface0;
    c[ImGuiCol_ButtonHovered]         = surface1;
    c[ImGuiCol_ButtonActive]          = surface2;
    c[ImGuiCol_Header]                = surface0;
    c[ImGuiCol_HeaderHovered]         = surface1;
    c[ImGuiCol_HeaderActive]          = surface2;
    c[ImGuiCol_Separator]             = surface2;
    c[ImGuiCol_SeparatorHovered]      = blue;
    c[ImGuiCol_SeparatorActive]       = lavender;
    c[ImGuiCol_ResizeGrip]            = surface2;
    c[ImGuiCol_ResizeGripHovered]     = blue;
    c[ImGuiCol_ResizeGripActive]      = lavender;
    c[ImGuiCol_Tab]                   = surface0;
    c[ImGuiCol_TabHovered]            = surface1;
    c[ImGuiCol_TabActive]             = blue;
    c[ImGuiCol_TabUnfocused]          = surface0;
    c[ImGuiCol_TabUnfocusedActive]    = surface1;
    c[ImGuiCol_PlotLines]             = teal;
    c[ImGuiCol_PlotLinesHovered]      = green;
    c[ImGuiCol_PlotHistogram]         = blue;
    c[ImGuiCol_PlotHistogramHovered]  = lavender;
    c[ImGuiCol_TextSelectedBg]        = {blue.x, blue.y, blue.z, 0.35f};
    c[ImGuiCol_DragDropTarget]        = yellow;
    c[ImGuiCol_NavHighlight]          = blue;
    c[ImGuiCol_NavWindowingHighlight] = {1, 1, 1, 0.7f};
    c[ImGuiCol_NavWindowingDimBg]     = {0, 0, 0, 0.2f};
    c[ImGuiCol_ModalWindowDimBg]      = {0, 0, 0, 0.35f};

    s.WindowRounding    = 8.0f;
    s.ChildRounding     = 6.0f;
    s.FrameRounding     = 4.0f;
    s.PopupRounding     = 6.0f;
    s.ScrollbarRounding = 4.0f;
    s.GrabRounding      = 4.0f;
    s.TabRounding       = 4.0f;
    s.WindowBorderSize  = 1.0f;
    s.FrameBorderSize   = 0.0f;
    s.ItemSpacing       = {8, 6};
    s.WindowPadding     = {10, 10};
    s.FramePadding      = {6, 4};

    (void)red; (void)peach; (void)mauve; (void)green; (void)yellow;
    (void)teal; (void)lavender;
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Helpers — export variables env pour --do
 * ═══════════════════════════════════════════════════════════════════════════ */

static void set_widget_env_var(const char *var_name, const char *value)
{
    if (!var_name || !value) return;
    setenv(var_name, value, 1);
}

static void export_bool(const char *var, bool val)
{
    set_widget_env_var(var, val ? "true" : "false");
}

/* Widgets à bascule (case à cocher, bouton radio, bouton à bascule,
 * interrupteur) : leurs actions jouent à chaque changement d'état, « if true »/
 * « if false » compris. */
static void bascule_jouer(WidgetNode *n, int actif)
{
    if (n->var_name) export_bool(n->var_name, actif);   /* pour --do et les commandes */
    if (n->actions_attr && n->type == WT_SWITCH)
        jouer_actions_interrupteur((GtkWidget *)n, (AttributeSet *)n->actions_attr, actif);
    else if (n->actions_attr)
        jouer_actions_bascule((GtkWidget *)n, (AttributeSet *)n->actions_attr, actif);
    else if (n->action && *n->action)
        execute_action((GtkWidget *)n, n->action, NULL);
}

/* Pour widget_radiobutton.c : le bouton radio qu'un autre remplace au départ
 * (son <default> ou son <input>) joue ses actions « décoché », comme chez
 * l'étalon, où elles sont déjà branchées. */
extern "C" void sermo_be_bascule_jouer(void *w, int actif)
{
    if (w) bascule_jouer((WidgetNode *)w, actif);
}

/* Bascule comme un clic de l'étalon. Un bouton radio choisi le reste ; en
 * choisir un décoche ses frères de la même boîte (le groupe du cœur), qui
 * jouent leurs actions « décoché » d'abord, comme GTK. */
static void basculer(WidgetNode *n)
{
    if (n->type == WT_RADIOBUTTON) {
        if (n->state.toggle.active) return;
        n->state.toggle.active = TRUE;
        if (n->parent)
            for (int i = 0; i < n->parent->child_count; i++) {
                WidgetNode *f = n->parent->children[i];
                if (f == n || f->type != WT_RADIOBUTTON || !f->state.toggle.active) continue;
                f->state.toggle.active = FALSE;
                bascule_jouer(f, FALSE);
            }
        bascule_jouer(n, TRUE);
        return;
    }
    n->state.toggle.active = !n->state.toggle.active;
    bascule_jouer(n, n->state.toggle.active);
}

/* Crochet du contrat : « activate:NOM » bascule les widgets à bascule (le shim
 * fait de gtk_widget_activate() un FALSE). La prochaine image suit l'état. */
extern "C" int sermo_be_widget_activate(void *w)
{
    WidgetNode *n = (WidgetNode *)w;
    if (!n) return 0;
    switch (n->type) {
    case WT_CHECKBOX: case WT_RADIOBUTTON: case WT_TOGGLEBUTTON: case WT_SWITCH:
        basculer(n);
        return 1;
    default:
        return 0;
    }
}

/* Crochet du contrat : « activate:NOM » sur un <button> — ce que fait un clic :
 * ses actions jouent ; un bouton nu ferme le dialogue (EXIT = valeur de
 * famille, sinon le libellé). Le cœur ne l'appelle que pour un bouton. */
extern "C" int sermo_be_button_click(void *w)
{
    WidgetNode *n = (WidgetNode *)w;
    if (!n || n->type != WT_BUTTON) return 0;
    if (n->var_name && strcmp(n->var_name, "__fontbutton__") == 0) return 0;
    if (n->action && *n->action)
        declencher(n, "clicked", NULL);   /* exit:… peut sortir ici */
    else
        action_exitprogram((GtkWidget *)n,
            (char *)(n->tooltip ? n->tooltip
                     : (n->label && n->label[0] ? n->label : "OK")));
    return 1;
}

/* Crochet du contrat : l'état d'un widget pour condition="active_is_…/
 * sensitive_is_…/visible_is_…(NOM)" (le shim ne sait rien des nœuds).
 * quoi : 0 = actif, 1 = sensible, 2 = visible ; -1 = je ne sais pas. */
extern "C" int sermo_be_widget_etat(void *w, int quoi)
{
    WidgetNode *n = (WidgetNode *)w;
    if (!n) return -1;
    switch (quoi) {
    case 0:
        switch (n->type) {
        case WT_CHECKBOX: case WT_RADIOBUTTON: case WT_TOGGLEBUTTON: case WT_SWITCH:
            return n->state.toggle.active ? 1 : 0;
        case WT_EXPANDER:
            return n->state.expander.open ? 1 : 0;
        default:
            return -1;
        }
    case 1: return n->sensitive ? 1 : 0;
    case 2: return n->visible ? 1 : 0;
    default: return -1;
    }
}

/* La valeur d'une jauge ou d'une barre de progression, comme le port l'écrit
 * en sortie : g_ascii_formatd, pour que la langue ne décide pas du séparateur
 * décimal (« %.6g » par snprintf écrivait « 0,5 » sous fr_FR). */
static void export_float(const char *var, double val)
{
    char buf[64];
    set_widget_env_var(var, g_ascii_formatd(buf, sizeof buf, "%g", val));
}

/* La valeur d'une échelle : « %.Nf » avec N = digits, la règle de l'étalon et
 * celle de widget_hscale_envvar_construct. Jusqu'à la 3.4.0 elle passait ici
 * par un float et « %.6g » : digits= était ignoré et un grand nombre arrondi. */
static void export_echelle(WidgetNode *node)
{
    char buf[512], format[8];
    int d = node->state.scale.digits;
    if (d < 0 || d > 15) snprintf(format, sizeof(format), "%%f");
    else                 snprintf(format, sizeof(format), "%%.%df", d);
    set_widget_env_var(node->var_name, g_ascii_formatd(buf, sizeof buf, format, node->state.scale.value));
}

/* Les bornes et le format passés au curseur d'ImGui, qui travaille ici en
 * double. Avec des float, une étendue au-delà de 3,4e38 (range-max="1e70")
 * arrêtait le programme sur une assertion d'ImGui (mesuré le 2026-12-28) ;
 * en double, ImGui refuse encore au-delà de la moitié du plus grand double :
 * les bornes d'affichage sont donc tenues en deçà. La valeur, elle, n'est pas
 * touchée tant que l'utilisateur ne déplace pas le curseur. */
static void echelle_bornes(const WidgetNode *node, double *mn, double *mx, char *format, size_t taille)
{
    const double limite = 1.0e300;
    *mn = node->state.scale.min; *mx = node->state.scale.max;
    if (!(*mn >= -limite)) *mn = -limite;    /* aussi pour « pas un nombre » */
    if (!(*mx <=  limite)) *mx =  limite;
    if (!(*mx >= *mn)) *mx = *mn;
    int d = node->state.scale.digits;
    if (d < 0 || d > 15) d = 0;
    snprintf(format, taille, "%%.%df", d);
}

static void export_int(const char *var, int val)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", val);
    set_widget_env_var(var, buf);
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  Rendu d'un seul WidgetNode — appelé récursivement
 * ═══════════════════════════════════════════════════════════════════════════ */

static void render_widget(WidgetNode *node);

/* Rappel du selecteur de fichier natif SDL3. `filelist` est NULL en cas
 * d'erreur, et vide si l'utilisateur a renonce : dans les deux cas on ne
 * touche pas a la valeur courante. */
static void SDLCALL filechooser_retour(void *userdata, const char * const *filelist, int filter)
{
    (void) filter;
    WidgetNode *n = (WidgetNode *) userdata;
    if (!n || !filelist || !filelist[0]) return;
    snprintf(n->state.entry.buf, sizeof(n->state.entry.buf), "%s", filelist[0]);
}

/* ─── Helpers couleur pour infobar / levelbar ─────────────────────────────── */

static ImVec4 infobar_color(const char *message_type)
{
    /* message_type est une chaîne ("info"/"warning"/"error"/…) ; on la mappe
     * vers un niveau 0=info, 1=warning, 2=error, 3=autre. */
    int level = !message_type                       ? 3 :
                !strcmp(message_type, "info")        ? 0 :
                !strcmp(message_type, "warning")     ? 1 :
                !strcmp(message_type, "error")       ? 2 : 3;
    switch (level) {
    case 0:  return {0.537f, 0.706f, 0.980f, 1.0f}; /* blue  info    */
    case 1:  return {0.976f, 0.886f, 0.686f, 1.0f}; /* yellow warning */
    case 2:  return {0.953f, 0.545f, 0.659f, 1.0f}; /* red  error   */
    default: return {0.804f, 0.839f, 0.957f, 1.0f}; /* text other   */
    }
}

static ImVec4 levelbar_color(float frac)
{
    if (frac < 0.33f) return {0.651f, 0.890f, 0.631f, 1.0f}; /* green  low  */
    if (frac < 0.66f) return {0.976f, 0.886f, 0.686f, 1.0f}; /* yellow mid  */
    return                    {0.953f, 0.545f, 0.659f, 1.0f}; /* red    high */
}

/* ─── Rendu récursif ─────────────────────────────────────────────────────── */

static void render_widget(WidgetNode *node)
{
    /* taille imposée par la boîte parente : pour CE noeud seulement */
    const float fill_w = g_fill_w, fill_h = g_fill_h;
    g_fill_w = g_fill_h = 0.0f;
    if (!node) return;
    /* WT_TIMER n'a rien à dessiner et est conventionnellement marqué
     * visible="false" dans le XML : sa cadence (case WT_TIMER plus bas)
     * doit continuer même caché, sinon un timer invisible ne se déclenche
     * plus jamais (masqué par ce garde-fou avant même d'être atteint). */
    /* Une barre relève sa commande à chaque image, même cachée : l'étalon
     * lit son tube dans un fil qui ne regarde pas la visibilité. */
    if (node->type == WT_PROGRESSBAR && node->lecture &&
        !sermo_progress_poll((sermo_progress *)node->lecture))
        node->lecture = NULL;   /* rendue par le cœur */
    if (!node->visible && node->type != WT_TIMER) return;
    /* Ce qui vit sans évènement garde la cadence d'origine. */
    switch (node->type) {
    case WT_PROGRESSBAR: case WT_SPINNER: case WT_PULSE:
    case WT_TERMINAL_W:  case WT_DRAWINGAREA:
        veille_au_plus(16);
        break;
    default: break;
    }

    /* Grisé. L'état est relevé UNE fois : une action jouée pendant le rendu
     * de ce nœud peut le changer (« disable: » de soi-même, d'un bouton ou
     * d'une minuterie), et EndDisabled() partait alors sans son
     * BeginDisabled() — ImGui écrivait son diagnostic sur la SORTIE STANDARD,
     * au milieu des variables. */
    const bool grise = !node->sensitive;
    if (grise) {
        ImGui::BeginDisabled(true);
    }

    /* Taille personnalisée */
    ImVec2 sz = {
        node->width  > 0 ? (float)node->width  : 0.0f,
        node->height > 0 ? (float)node->height : 0.0f
    };

    /* Identifiant ImGui unique : nom du widget ou "##idx" */
    char id[256];
    if (node->var_name && node->var_name[0])
        snprintf(id, sizeof(id), "##%s", node->var_name);
    else
        snprintf(id, sizeof(id), "##node%p", (void *)node);

    char label[512];
    snprintf(label, sizeof(label), "%s%s",
             node->label ? node->label : "",
             id);

    switch (node->type) {

    /* ── WINDOW ──────────────────────────────────────────────────────────── */
    case WT_WINDOW: {
        /* La fenetre X11 (SDL) EST le dialogue : la fenetre ImGui la
         * remplit sans decoration — l'ancienne fenetre ImGui flottante
         * decoree dans un SDL 800x600 mettait les widgets hors de portee
         * des bancs (clic « bas de fenetre » dans le vide). */
        ImGuiWindowFlags wf = ImGuiWindowFlags_NoDecoration |
                              ImGuiWindowFlags_NoMove;
        if (node->state.toggle.active || tree_has_menubar(node))
            wf |= ImGuiWindowFlags_MenuBar;
        ImGui::SetNextWindowPos({0.0f, 0.0f});
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        bool open = true;
        if (ImGui::Begin(node->label ? node->label : "sdl3sermo", &open, wf)) {
            /* L'enfant unique de la fenetre (la boite racine) la remplit,
             * comme dans gtk : c'est lui qui distribue la place en trop a
             * ses enfants extensibles. */
            int n_place = 0;
            for (int i = 0; i < node->child_count; i++) {
                WidgetNode *ch = node->children[i];
                if (ch->visible && ch->type != WT_MENUBAR && ch->type != WT_TIMER) n_place++;
            }
            const float sp = ImGui::GetStyle().ItemSpacing.y;
            const float y0 = ImGui::GetCursorPosY();
            float nat = 0.0f;
            for (int i = 0; i < node->child_count; i++) {
                WidgetNode *ch = node->children[i];
                bool place = ch->visible && ch->type != WT_MENUBAR && ch->type != WT_TIMER;
                if (place && n_place == 1 &&
                    (ch->type == WT_VBOX || ch->type == WT_HBOX || ch->type == WT_FRAME)) {
                    ImVec2 av = ImGui::GetContentRegionAvail();
                    g_fill_w = av.x;
                    g_fill_h = av.y;
                }
                float ya = ImGui::GetCursorPosY();
                if (place) {
                    ImVec2 m = rendre_mesure(ch);
                    nat += m.y + sp;
                } else {
                    render_widget(ch);
                    nat += ImGui::GetCursorPosY() - ya;
                }
            }
            /* contenu : hauteur NATURELLE (pas la place recue : la fenetre
             * se dimensionne au contenu) + marge basse */
            g_need_h = y0 + nat + ImGui::GetStyle().WindowPadding.y;
        }
        ImGui::End();
        if (!open) SDL_Event ev; /* signal fermeture */
        break;
    }

    /* ── BUTTON ──────────────────────────────────────────────────────────── */
    case WT_BUTTON: {
        /* Taille naturelle : libelle (+ icone) + marges du cadre. */
        const ImGuiStyle &st = ImGui::GetStyle();
        const char *vis = node->label ? node->label : "";
        ImVec2 ts = ImGui::CalcTextSize(vis, NULL, true);
        bool has_icon = node->icon_path && node_icon_texture(node);
        float ipx = has_icon ? (float)node->icon_px : 0.0f;
        float gap = st.ItemInnerSpacing.x;
        bool vertical = has_icon && (node->icon_pos == 2 || node->icon_pos == 3);
        ImVec2 grp = ts;   /* le groupe icone + libelle */
        if (has_icon) {
            if (vertical) grp = ImVec2(fmaxf(ipx, ts.x), ipx + gap + ts.y);
            else          grp = ImVec2(ipx + gap + ts.x, fmaxf(ipx, ts.y));
        }
        node->nat_w = grp.x + st.FramePadding.x * 2.0f;
        node->nat_h = grp.y + st.FramePadding.y * 2.0f;
        /* pleine largeur par defaut, sauf dans un hbox (voisins en ligne) ;
         * la boite parente peut imposer une taille (etirement) */
        ImVec2 bsz;
        bsz.x = sz.x > 0 ? sz.x : fill_w > 0 ? fill_w
              : (g_in_hbox ? node->nat_w : -FLT_MIN);
        bsz.y = sz.y > 0 ? sz.y : fill_h > 0 ? fill_h : node->nat_h;
        bool clicked;
        if (has_icon) {
            /* ImGui n'a pas de bouton image+texte : bouton sans texte, puis
             * le GROUPE icone + libelle dessine CENTRE dans le bouton (comme
             * qt6 et lvgl ; image-position place l'icone autour du texte). */
            clicked = ImGui::Button(id, bsz);
            ImVec2 bmin = ImGui::GetItemRectMin(), bmax = ImGui::GetItemRectMax();
            ImVec2 o(bmin.x + ((bmax.x - bmin.x) - grp.x) * 0.5f,
                     bmin.y + ((bmax.y - bmin.y) - grp.y) * 0.5f);
            ImVec2 ip, tp;
            switch (node->icon_pos) {
            case 1:  /* droite */
                tp = ImVec2(o.x, o.y + (grp.y - ts.y) * 0.5f);
                ip = ImVec2(o.x + ts.x + gap, o.y + (grp.y - ipx) * 0.5f);
                break;
            case 2:  /* haut */
                ip = ImVec2(o.x + (grp.x - ipx) * 0.5f, o.y);
                tp = ImVec2(o.x + (grp.x - ts.x) * 0.5f, o.y + ipx + gap);
                break;
            case 3:  /* bas */
                tp = ImVec2(o.x + (grp.x - ts.x) * 0.5f, o.y);
                ip = ImVec2(o.x + (grp.x - ipx) * 0.5f, o.y + ts.y + gap);
                break;
            default: /* gauche */
                ip = ImVec2(o.x, o.y + (grp.y - ipx) * 0.5f);
                tp = ImVec2(o.x + ipx + gap, o.y + (grp.y - ts.y) * 0.5f);
                break;
            }
            ImDrawList *dl = ImGui::GetWindowDrawList();
            dl->AddImage((ImTextureID)(uintptr_t)node->icon_tex,
                         ip, ImVec2(ip.x + ipx, ip.y + ipx));
            const char *fin = strstr(vis, "##");   /* ce qui suit ## ne s'affiche pas */
            dl->AddText(tp, ImGui::GetColorU32(ImGuiCol_Text), vis, fin);
        } else {
            clicked = ImGui::Button(label, bsz);
        }
        if (clicked) {
            if (node->action && *node->action) {
                /* La fonction vient du prefixe (exit:, refresh:...) ou de
                 * l'attribut function= de la balise ; le SIGNAL, lui, n'est
                 * jamais un type ("clicked" passe en type n'executait rien). */
                declencher(node, "clicked", NULL);
            } else if (!(node->var_name && strcmp(node->var_name, "__fontbutton__") == 0)) {
                /* ⛔ <fontbutton> est construit comme un bouton (widget_fontbutton.c)
                 * portant la marque __fontbutton__ : sans ce test, un clic dessus
                 * FERMAIT le dialogue, EXIT = le nom de la police. Trouvé par
                 * garde_clic_widgets le jour où elle a su voir la fenêtre sdl3. */
                /* gtkdialog : un bouton nu ferme le dialogue — variables +
                 * EXIT = valeur de famille (tooltip) sinon le label DU NOEUD
                 * (le label ImGui porte un suffixe ##id : pas pour EXIT). */
                action_exitprogram((GtkWidget *)node,
                    (char *)(node->tooltip ? node->tooltip
                           : (node->label && node->label[0] ? node->label
                                                            : "OK")));
            }
        }
        break;
    }

    /* ── CHECKBOX ────────────────────────────────────────────────────────── */
    case WT_CHECKBOX: {
        bool checked = node->state.toggle.active;
        if (ImGui::Checkbox(label, &checked) && checked != (bool)node->state.toggle.active)
            basculer(node);   /* exit:… peut sortir ici */
        break;
    }

    /* ── RADIOBUTTON ─────────────────────────────────────────────────────── */
    case WT_RADIOBUTTON: {
        /* Le groupe : les boutons radio de la même boîte (basculer()). Chacun
         * a sa variable, "true" pour le choisi, comme l'étalon. */
        bool selected = node->state.toggle.active;
        if (ImGui::RadioButton(label, selected) && !selected)
            basculer(node);   /* exit:… peut sortir ici */
        break;
    }

    /* ── ENTRY ───────────────────────────────────────────────────────────── */
    case WT_ENTRY: {
        /* etire par sa rangee (space-expand) : la largeur recue */
        node->nat_w = sz.x > 0 ? sz.x : 200.0f;
        node->nat_h = ImGui::GetFrameHeight();
        ImGui::PushItemWidth(sz.x > 0 ? sz.x : fill_w > 0 ? fill_w : 200.0f);
        if (node->label && node->label[0]) {
            ImGui::LabelText("##lbl", "%s", node->label);
            ImGui::SameLine();
        }
        if (ImGui::InputText(id, node->state.entry.buf,
                             sizeof(node->state.entry.buf))) {
            if (node->var_name)
                set_widget_env_var(node->var_name, node->state.entry.buf);
        }
        ImGui::PopItemWidth();
        break;
    }

    /* ── PASSWORD ────────────────────────────────────────────────────────── */
    case WT_PASSWORD: {
        node->nat_w = sz.x > 0 ? sz.x : 200.0f;
        node->nat_h = ImGui::GetFrameHeight();
        ImGui::PushItemWidth(sz.x > 0 ? sz.x : fill_w > 0 ? fill_w : 200.0f);
        if (node->label && node->label[0]) {
            ImGui::LabelText("##lbl", "%s", node->label);
            ImGui::SameLine();
        }
        if (ImGui::InputText(id, node->state.entry.buf,
                             sizeof(node->state.entry.buf),
                             ImGuiInputTextFlags_Password)) {
            if (node->var_name)
                set_widget_env_var(node->var_name, node->state.entry.buf);
        }
        ImGui::PopItemWidth();
        break;
    }

    /* ── EDIT (multiline) ────────────────────────────────────────────────── */
    case WT_EDIT: {
        /* pleine largeur ; etiree par sa boite (space-expand/fill, ou le
         * defaut de gtk : une zone de texte s'etire), la place recue. */
        node->nat_w = sz.x > 0 ? sz.x : 200.0f;
        node->nat_h = sz.y > 0 ? sz.y : 120.0f;
        ImVec2 msz = {
            fill_w > 0 ? fill_w : (sz.x > 0 ? sz.x : -FLT_MIN),
            fill_h > 0 ? fill_h : node->nat_h
        };
        /* le contenu vit dans state.text (tas), pas dans entry.buf : lui
         * garantir une capacite d'edition avant de le confier a ImGui */
        {
            int need = node->state.text.len + 1;
            if (need < 8192) need = 8192;
            if (node->state.text.cap < need) {
                char *nb = (char *)realloc(node->state.text.content, need);
                if (nb) {
                    if (!node->state.text.content) nb[0] = '\0';
                    node->state.text.content = nb;
                    node->state.text.cap = need;
                }
            }
        }
        int pushed = 0;
        if (node->bg_rgba) { unsigned v = node->bg_rgba; ImGui::PushStyleColor(ImGuiCol_FrameBg,
            IM_COL32((v >> 16) & 0xff, (v >> 8) & 0xff, v & 0xff, 255)); pushed++; }
        if (node->fg_rgba) { unsigned v = node->fg_rgba; ImGui::PushStyleColor(ImGuiCol_Text,
            IM_COL32((v >> 16) & 0xff, (v >> 8) & 0xff, v & 0xff, 255)); pushed++; }
        if (node->state.text.content &&
            ImGui::InputTextMultiline(id, node->state.text.content,
                                      node->state.text.cap, msz)) {
            node->state.text.len = (int)strlen(node->state.text.content);
            if (node->var_name)
                set_widget_env_var(node->var_name, node->state.text.content);
        }
        if (pushed) ImGui::PopStyleColor(pushed);
        break;
    }

    /* ── TEXT ────────────────────────────────────────────────────────────── */
    case WT_TEXT: {
        /* ce que <input>/<default> ont posé, sinon le <label> ; sans le saut
         * de ligne final de la commande (l'horloge de l'exemple restait vide) */
        const char *t = node->label ? node->label : "";
        if (node->state.text.content && node->state.text.content[0]) t = node->state.text.content;
        int l = (int)strlen(t);
        while (l > 0 && (t[l - 1] == '\n' || t[l - 1] == '\r')) l--;
        /* dans une rangee : repli a la largeur qu'elle offre */
        bool repli = g_in_hbox && g_wrap_w > 0.0f;
        if (repli) ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + g_wrap_w);
        ImGui::TextWrapped("%.*s", l, t);
        if (repli) ImGui::PopTextWrapPos();
        break;
    }

    /* ── SEARCHENTRY ─────────────────────────────────────────────────────── */
    case WT_SEARCHENTRY: {
        ImGui::PushItemWidth(sz.x > 0 ? sz.x : 200.0f);
        char search_id[280];
        snprintf(search_id, sizeof(search_id), "%s%s",
                 node->label ? node->label : "Rechercher...", id);
        if (ImGui::InputText(search_id, node->state.list.filter,
                             sizeof(node->state.list.filter))) {
            if (node->var_name)
                set_widget_env_var(node->var_name, node->state.list.filter);
        }
        ImGui::PopItemWidth();
        /* Icône loupe */
        /* pas de glyphe loupe : DejaVu n'a pas l'emoji (rendait « � ») */
        break;
    }

    /* ── SWITCH ──────────────────────────────────────────────────────────── */
    case WT_SWITCH: {
        /* ImGui n'a pas de widget Switch natif — on simule avec un bouton coloré */
        bool on = node->state.toggle.active;
        ImVec4 col_on  = {0.537f, 0.706f, 0.980f, 1.0f}; /* blue  */
        ImVec4 col_off = {0.192f, 0.196f, 0.267f, 1.0f}; /* surface0 */
        ImGui::PushStyleColor(ImGuiCol_Button,        on ? col_on : col_off);
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, on ? col_on : col_off);
        ImGui::PushStyleColor(ImGuiCol_ButtonActive,  on ? col_off : col_on);
        char sw_label[512];
        snprintf(sw_label, sizeof(sw_label), "%s  %s%s",
                 node->label ? node->label : "",
                 on ? "●" : "○", id);
        if (ImGui::Button(sw_label, {sz.x > 0 ? sz.x : 80.0f, 24.0f}))
            basculer(node);   /* exit:… peut sortir ici */
        ImGui::PopStyleColor(3);
        break;
    }

    /* ── COMBOBOX ────────────────────────────────────────────────────────── */
    case WT_COMBOBOX: {
        ImGui::PushItemWidth(sz.x > 0 ? sz.x : 150.0f);
        const char *preview = (node->state.list.selected_index >= 0 &&
                               node->state.list.selected_index < node->state.list.item_count)
                              ? node->state.list.items[node->state.list.selected_index]
                              /* texte libre d'un <comboboxentry> (<default> hors liste) */
                              : node->state.list.filter[0] ? node->state.list.filter : "—";
        if (ImGui::BeginCombo(id, preview)) {
            for (int i = 0; i < node->state.list.item_count; i++) {
                bool sel = (i == node->state.list.selected_index);
                if (ImGui::Selectable(node->state.list.items[i], sel)) {
                    bool change = (node->state.list.selected_index != i);
                    node->state.list.selected_index = i;
                    if (node->var_name)
                        set_widget_env_var(node->var_name,
                                          node->state.list.items[i]);
                    /* choisir un autre élément joue les <action> de la liste
                     * (signal « changed » de l'étalon) ; muettes jusqu'à la 3.3.0 */
                    if (change && node->actions_attr) declencher(node, "changed", NULL);
                }
                if (sel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::PopItemWidth();
        break;
    }

    /* ── LIST ────────────────────────────────────────────────────────────── */
    case WT_LIST: {
        node->nat_w = sz.x > 0 ? sz.x : 200.0f;
        node->nat_h = sz.y > 0 ? sz.y : 120.0f;
        ImVec2 lsz = {fill_w > 0 ? fill_w : node->nat_w, fill_h > 0 ? fill_h : node->nat_h};
        /* <tree> (un WT_LIST du cœur) : colonnes « a|b|c » dans une table,
         * sous les en-têtes du <label>. Jusqu'à la 2.8.0, la ligne brute. */
        int nc = 1;
        for (int i = 0; i < node->state.list.item_count; i++) {
            int k = 1;
            for (const char *c = node->state.list.items[i]; c && *c; c++) if (*c == '|') k++;
            if (k > nc) nc = k;
        }
        if (nc > 1 && nc <= 64) {
            if (ImGui::BeginTable(id, nc, ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY
                                          | ImGuiTableFlags_BordersOuter, lsz)) {
                if (node->label && strchr(node->label, '|')) {
                    gchar **h = g_strsplit(node->label, "|", nc);
                    for (int j = 0; j < nc; j++)
                        ImGui::TableSetupColumn(j < (int)g_strv_length(h) ? h[j] : "");
                    g_strfreev(h);
                    ImGui::TableHeadersRow();
                }
                for (int i = 0; i < node->state.list.item_count; i++) {
                    gchar **c = g_strsplit(node->state.list.items[i], "|", nc);
                    int lc = (int)g_strv_length(c);
                    ImGui::TableNextRow();
                    for (int j = 0; j < nc; j++) {
                        ImGui::TableSetColumnIndex(j);
                        const char *v = j < lc ? c[j] : "";
                        if (j == 0) {
                            char sid[300];
                            snprintf(sid, sizeof sid, "%s##l%d", v, i);
                            bool sel = (i == node->state.list.selected_index);
                            if (ImGui::Selectable(sid, sel, ImGuiSelectableFlags_SpanAllColumns)) {
                                bool change = (node->state.list.selected_index != i);
                                node->state.list.selected_index = i;
                                if (node->var_name) set_widget_env_var(node->var_name, v);
                                if (change) liste_selection_changee(node);
                            }
                        } else {
                            ImGui::TextUnformatted(v);
                        }
                    }
                    g_strfreev(c);
                }
                ImGui::EndTable();
            }
            break;
        }
        if (ImGui::BeginListBox(id, lsz)) {
            for (int i = 0; i < node->state.list.item_count; i++) {
                bool sel = (i == node->state.list.selected_index);
                if (ImGui::Selectable(node->state.list.items[i], sel)) {
                    bool change = (node->state.list.selected_index != i);
                    node->state.list.selected_index = i;
                    if (node->var_name)
                        set_widget_env_var(node->var_name,
                                          node->state.list.items[i]);
                    if (change) liste_selection_changee(node);
                }
            }
            ImGui::EndListBox();
        }
        break;
    }

    /* ── PROGRESSBAR ─────────────────────────────────────────────────────── */
    case WT_PROGRESSBAR: {
        float frac = (float)node->state.scale.value;
        if (frac > 1.0f) frac = 1.0f;
        if (frac < 0.0f) frac = 0.0f;
        /* Le texte de la barre (son <label>, puis chaque ligne non numérique
         * de sa commande), comme l'étalon ; à défaut, le pourcentage. */
        char overlay[32];
        snprintf(overlay, sizeof(overlay), "%.0f%%", frac * 100.0f);
        ImGui::ProgressBar(frac, {sz.x > 0 ? sz.x : -1.0f, sz.y > 0 ? sz.y : 0},
                           (node->label && *node->label) ? node->label : overlay);
        break;
    }

    /* ── HSCALE ──────────────────────────────────────────────────────────── */
    case WT_HSCALE: {
        ImGui::PushItemWidth(sz.x > 0 ? sz.x : 200.0f);
        double v = node->state.scale.value, mn, mx;
        char fmt[8];
        echelle_bornes(node, &mn, &mx, fmt, sizeof fmt);
        if (ImGui::SliderScalar(label, ImGuiDataType_Double, &v, &mn, &mx, fmt)) {
            node->state.scale.value = v;
            if (node->var_name) export_echelle(node);
        }
        ImGui::PopItemWidth();
        break;
    }

    /* ── VSCALE ──────────────────────────────────────────────────────────── */
    case WT_VSCALE: {
        double v = node->state.scale.value, mn, mx;
        char fmt[8];
        echelle_bornes(node, &mn, &mx, fmt, sizeof fmt);
        float h = sz.y > 0 ? sz.y : 150.0f;
        if (ImGui::VSliderScalar(label, {20.0f, h}, ImGuiDataType_Double, &v, &mn, &mx, fmt)) {
            node->state.scale.value = v;
            if (node->var_name) export_echelle(node);
        }
        break;
    }

    /* ── SPINBUTTON ──────────────────────────────────────────────────────── */
    case WT_SPINBUTTON: {
        ImGui::PushItemWidth(sz.x > 0 ? sz.x : 100.0f);
        int v = (int)node->state.scale.value;
        if (ImGui::InputInt(label, &v)) {
            node->state.scale.value = (double)v;
            if (node->var_name) export_int(node->var_name, v);
        }
        ImGui::PopItemWidth();
        break;
    }

    /* ── LEVELBAR ────────────────────────────────────────────────────────── */
    case WT_LEVELBAR: {
        if (metron_niveau(node, sz)) break;      /* render="gauge" ou "trend" */
        float mn   = node->state.levelbar.min;
        float mx   = node->state.levelbar.max;
        float val  = node->state.levelbar.value;
        float frac = (mx > mn) ? (val - mn) / (mx - mn) : 0.0f;
        frac = frac < 0.0f ? 0.0f : (frac > 1.0f ? 1.0f : frac);

        ImVec4 col = levelbar_color(frac);
        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, col);
        char ov[32]; snprintf(ov, sizeof(ov), "%.1f", (double)val);
        ImGui::ProgressBar(frac, {sz.x > 0 ? sz.x : -1.0f, sz.y > 0 ? sz.y : 16.0f}, ov);
        ImGui::PopStyleColor();
        break;
    }

    /* ── INFOBAR ─────────────────────────────────────────────────────────── */
    case WT_INFOBAR: {
        if (!node->state.infobar.revealed) break;
        const char *mt = node->state.infobar.message_type;
        ImVec4 col = infobar_color(mt);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, {col.x, col.y, col.z, 0.15f});
        ImGui::BeginChild(id, {sz.x > 0 ? sz.x : -1.0f, sz.y > 0 ? sz.y : 36.0f},
                          ImGuiChildFlags_None);
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 6.0f);
        const char *icon = !strcmp(mt, "info")    ? "ℹ" :
                           !strcmp(mt, "warning") ? "⚠" : "✗";
        ImGui::TextColored(col, "  %s  %s", icon,
                           node->label ? node->label : "");
        ImGui::EndChild();
        ImGui::PopStyleColor();
        break;
    }

    /* ── CALENDAR ────────────────────────────────────────────────────────── */
    case WT_CALENDAR: {
        ImGui::Text("%s", node->label ? node->label : "Date :");
        ImGui::SameLine();
        ImGui::PushItemWidth(60.0f);
        ImGui::InputInt("##day",   &node->state.calendar.day,   0, 0);
        ImGui::SameLine(); ImGui::Text("/");
        ImGui::SameLine();
        ImGui::InputInt("##month", &node->state.calendar.month, 0, 0);
        ImGui::SameLine(); ImGui::Text("/");
        ImGui::SameLine();
        ImGui::PushItemWidth(80.0f);
        ImGui::InputInt("##year",  &node->state.calendar.year,  0, 0);
        ImGui::PopItemWidth(); ImGui::PopItemWidth();

        /* Clamp valeurs */
        if (node->state.calendar.day   <  1)  node->state.calendar.day   = 1;
        if (node->state.calendar.day   > 31)  node->state.calendar.day   = 31;
        if (node->state.calendar.month <  1)  node->state.calendar.month = 1;
        if (node->state.calendar.month > 12)  node->state.calendar.month = 12;

        /* Export ISO 8601 */
        if (node->var_name) {
            char iso[12];
            snprintf(iso, sizeof(iso), "%04d-%02d-%02d",
                     node->state.calendar.year,
                     node->state.calendar.month,
                     node->state.calendar.day);
            set_widget_env_var(node->var_name, iso);
        }
        break;
    }

    /* ── COLORBUTTON ─────────────────────────────────────────────────────── */
    case WT_COLORBUTTON: {
        float col[3] = {
            node->state.color.r,
            node->state.color.g,
            node->state.color.b
        };
        /* pastille compacte (aperçu couleur, sélecteur au clic) — pas les
         * trois champs RGB : parité avec la « swatch » gtk3/qt6 */
        if (ImGui::ColorEdit3(label, col, ImGuiColorEditFlags_NoInputs)) {
            node->state.color.r = col[0];
            node->state.color.g = col[1];
            node->state.color.b = col[2];
            /* Export #RRGGBB */
            snprintf(node->state.color.hex, sizeof(node->state.color.hex),
                     "#%02X%02X%02X",
                     (int)(col[0] * 255.0f),
                     (int)(col[1] * 255.0f),
                     (int)(col[2] * 255.0f));
            if (node->var_name)
                set_widget_env_var(node->var_name, node->state.color.hex);
        }
        break;
    }

    /* ── FONTBUTTON ──────────────────────────────────────────────────────── */
    case WT_FONTBUTTON: {
        /* ImGui n'a pas de sélecteur de police natif — on affiche le nom actuel */
        ImGui::Text("Police : %s",
                    node->state.entry.buf[0] ? node->state.entry.buf : "Sans Serif");
        ImGui::SameLine();
        if (ImGui::SmallButton("Choisir...")) {
            /* TODO: ouvrir un popup liste de polices système */
        }
        break;
    }

    /* ── SPINNER (busy indicator) ────────────────────────────────────────── */
    case WT_SPINNER: {
        /* Animation d'arc tournant via DrawList */
        ImVec2 pos  = ImGui::GetCursorScreenPos();
        float  r    = sz.x > 0 ? sz.x * 0.5f : 14.0f;
        float  t    = (float)ImGui::GetTime();
        float  spd  = node->state.spinner.speed > 0.0f
                      ? node->state.spinner.speed : 2.0f;
        node->state.spinner.angle = t * spd;

        ImDrawList *dl = ImGui::GetWindowDrawList();
        ImVec2 center  = {pos.x + r + 2.0f, pos.y + r + 2.0f};
        const int N    = 32;
        float a0       = node->state.spinner.angle;
        float arc      = 1.8f; /* longueur de l'arc en radians */

        for (int i = 0; i < N; i++) {
            float a1 = a0 + (float)i / (float)N * arc;
            float a2 = a0 + (float)(i + 1) / (float)N * arc;
            float alpha = (float)(i + 1) / (float)N;
            ImU32 col = IM_COL32(
                (int)(0.537f * 255),
                (int)(0.706f * 255),
                (int)(0.980f * 255),
                (int)(alpha * 255)
            );
            ImVec2 p1 = {center.x + cosf(a1) * r, center.y + sinf(a1) * r};
            ImVec2 p2 = {center.x + cosf(a2) * r, center.y + sinf(a2) * r};
            dl->AddLine(p1, p2, col, 3.0f);
        }
        ImGui::Dummy({(r + 4.0f) * 2.0f, (r + 4.0f) * 2.0f});
        if (node->label && node->label[0]) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", node->label);
        }
        break;
    }

    /* ── DRAWINGAREA ─────────────────────────────────────────────────────── */
    case WT_DRAWINGAREA: {
        float w = node->state.drawing.width  > 0 ? (float)node->state.drawing.width  : 200.0f;
        float h = node->state.drawing.height > 0 ? (float)node->state.drawing.height : 150.0f;
        ImVec2 p0 = ImGui::GetCursorScreenPos();
        ImDrawList *dl = ImGui::GetWindowDrawList();

        /* Fond */
        ImU32 bg = IM_COL32(
            (int)(node->state.drawing.bg_color[0] * 255),
            (int)(node->state.drawing.bg_color[1] * 255),
            (int)(node->state.drawing.bg_color[2] * 255), 255);
        dl->AddRectFilled(p0, {p0.x + w, p0.y + h}, bg, 4.0f);
        dl->AddRect(p0, {p0.x + w, p0.y + h},
                    IM_COL32(69, 71, 90, 255), 4.0f); /* surface2 border */

        /* Zone cliquable pour futur canvas interactif */
        ImGui::InvisibleButton(id, {w, h});
        if (ImGui::IsItemHovered()) {
            ImVec2 mp = ImGui::GetMousePos();
            if (node->var_name) {
                char coords[32];
                snprintf(coords, sizeof(coords), "%.0f,%.0f",
                         (double)(mp.x - p0.x), (double)(mp.y - p0.y));
                set_widget_env_var(node->var_name, coords);
            }
        }
        break;
    }

    /* ── ASPECTFRAME ─────────────────────────────────────────────────────── */
    case WT_ASPECTFRAME: {
        float ratio = node->state.aspect.ratio > 0.0f
                      ? node->state.aspect.ratio : 1.0f;
        float avail_w = ImGui::GetContentRegionAvail().x;
        if (sz.x > 0) avail_w = sz.x;
        float child_h = avail_w / ratio;
        if (sz.y > 0) child_h = sz.y;

        if (ImGui::BeginChild(id, {avail_w, child_h}, ImGuiChildFlags_Borders)) {
            for (int i = 0; i < node->child_count; i++)
                render_widget(node->children[i]);
        }
        ImGui::EndChild();
        break;
    }

    /* ── NOTEBOOK (tabs) ─────────────────────────────────────────────────── */
    case WT_NOTEBOOK: {
        if (node->state.notebook.side) {
            /* tab-pos="left" : colonne de selecteurs + contenu a droite. Les
             * selecteurs lisent current_tab : la page posee par <input> s'y
             * voit sans autre demande (2026-10-13). */
            node->state.notebook.demande = 0;
            float colw = 90.0f;
            for (int i = 0; i < node->child_count; i++) {
                const char *l = (node->state.notebook.tab_labels && i < node->state.notebook.tab_count)
                                ? node->state.notebook.tab_labels[i] : NULL;
                if (l) { float w = ImGui::CalcTextSize(l).x + 24.0f; if (w > colw) colw = w; }
            }
            char cid[300]; snprintf(cid, sizeof(cid), "%s##tabs", id);
            if (ImGui::BeginChild(cid, ImVec2(colw, 0), ImGuiChildFlags_Borders)) {
                for (int i = 0; i < node->child_count; i++) {
                    char tl_buf[32];
                    const char *tab_label = (node->state.notebook.tab_labels && i < node->state.notebook.tab_count)
                                            ? node->state.notebook.tab_labels[i] : NULL;
                    if (!tab_label) { snprintf(tl_buf, sizeof(tl_buf), "Onglet %d", i + 1); tab_label = tl_buf; }
                    if (ImGui::Selectable(tab_label, node->state.notebook.current_tab == i))
                        node->state.notebook.current_tab = i;
                }
            }
            ImGui::EndChild();
            ImGui::SameLine();
            snprintf(cid, sizeof(cid), "%s##page", id);
            if (ImGui::BeginChild(cid, ImVec2(0, 0), ImGuiChildFlags_Borders)) {
                int cur = node->state.notebook.current_tab;
                if (cur >= 0 && cur < node->child_count) {
                    WidgetNode *tab = node->children[cur];
                    for (int j = 0; j < tab->child_count; j++) render_widget(tab->children[j]);
                }
            }
            ImGui::EndChild();
            break;
        }
        if (ImGui::BeginTabBar(id)) {
            /* Page posee par <input> (widget_notebook_refresh, +1 ; 0 : aucune).
             * La barre ImGui garde son propre choix : SetSelected le lui fait
             * prendre, mais seulement a l'image suivante. Tant que la demande
             * court, l'onglet encore montre ne doit donc pas ecraser
             * current_tab ; elle s'eteint quand la page demandee est montree.
             * Hors demande, l'onglet montre (clic) devient current_tab, que
             * l'export rend. Jusqu'au 2026-10-13 la barre ignorait current_tab
             * et un clic ne le changeait pas. */
            const int demande = node->state.notebook.demande;
            for (int i = 0; i < node->child_count; i++) {
                WidgetNode *tab = node->children[i];
                char tl_buf[32];
                const char *tab_label = NULL;
                ImGuiTabItemFlags tf = (demande == i + 1) ? ImGuiTabItemFlags_SetSelected
                                                          : ImGuiTabItemFlags_None;
                /* libelles d'onglets : tab-labels="A|B|C" du notebook */
                if (node->state.notebook.tab_labels &&
                    i < node->state.notebook.tab_count)
                    tab_label = node->state.notebook.tab_labels[i];
                if (!tab_label && tab && tab->label && tab->label[0])
                    tab_label = tab->label;
                if (!tab_label) {
                    snprintf(tl_buf, sizeof(tl_buf), "Onglet %d", i + 1);
                    tab_label = tl_buf;
                }
                if (ImGui::BeginTabItem(tab_label, NULL, tf)) {
                    if (demande == 0)
                        node->state.notebook.current_tab = i;
                    else if (demande == i + 1)
                        node->state.notebook.demande = 0;
                    for (int j = 0; j < tab->child_count; j++)
                        render_widget(tab->children[j]);
                    ImGui::EndTabItem();
                }
            }
            ImGui::EndTabBar();
        }
        break;
    }

    /* ── HBOX / VBOX / FRAME / EXPANDER ─────────────────────────────────── */
    /* ── EVENTBOX ────────────────────────────────────────────────────────
     * Conteneur qui capte le clic. Le stub PERDAIT ses enfants (il ne
     * depilait pas la pile) ; ici le groupe entoure vraiment son contenu. */
    case WT_EVENTBOX: {
        bool prev = g_in_hbox;
        g_in_hbox = false;
        ImGui::BeginGroup();
        for (int i = 0; i < node->child_count; i++)
            render_widget(node->children[i]);
        ImGui::EndGroup();
        g_in_hbox = prev;
        if (node->action && node->action[0] &&
            ImGui::IsItemClicked(ImGuiMouseButton_Left))
            declencher(node, "button-press-event", NULL);
        break;
    }

    /* ── LINKBUTTON ──────────────────────────────────────────────────────
     * SDL_OpenURL passe la main au navigateur du systeme : ni fork, ni shell,
     * ni dependance supplementaire. L'URI n'est jamais interpretee. */
    case WT_LINKBUTTON: {
        const char *uri = node->state.entry.buf;
        const char *lbl = (node->label && node->label[0]) ? node->label : uri;
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.36f, 0.61f, 0.85f, 1.0f));
        bool clic = ImGui::Button(lbl[0] ? lbl : "lien");
        ImGui::PopStyleColor();
        if (uri[0] && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", uri);
        if (clic && uri[0]) SDL_OpenURL(uri);
        break;
    }

    /* ── PULSE ───────────────────────────────────────────────────────────
     * Une fraction NEGATIVE demande a ImGui sa barre indeterminee native. */
    case WT_PULSE: {
        ImGui::ProgressBar(-1.0f * (float)ImGui::GetTime(),
                           {sz.x > 0 ? sz.x : -1.0f, sz.y > 0 ? sz.y : 0},
                           (node->label && node->label[0]) ? node->label : "");
        break;
    }

    /* ── FILECHOOSER ─────────────────────────────────────────────────────
     * Le VRAI selecteur du systeme, fourni par SDL3 (portail XDG sous
     * Wayland). Le rappel s'execute pendant le pompage d'evenements, sur ce
     * meme thread : ecrire dans le noeud y est sur. */
    case WT_FILECHOOSER: {
        if (node->label && node->label[0]) { ImGui::TextUnformatted(node->label); ImGui::SameLine(); }
        ImGui::PushItemWidth(sz.x > 0 ? sz.x : 260.0f);
        ImGui::InputText(id, node->state.entry.buf, sizeof(node->state.entry.buf));
        ImGui::PopItemWidth();
        ImGui::SameLine();
        if (ImGui::Button("Parcourir…")) {
            const char *mode = node->tooltip ? node->tooltip : "open";
            const char *depart = node->state.entry.buf[0] ? node->state.entry.buf : NULL;
            if (!strcasecmp(mode, "select-folder"))
                SDL_ShowOpenFolderDialog(filechooser_retour, node, g_sdl_window, depart, false);
            else if (!strcasecmp(mode, "save"))
                SDL_ShowSaveFileDialog(filechooser_retour, node, g_sdl_window, NULL, 0, depart);
            else
                SDL_ShowOpenFileDialog(filechooser_retour, node, g_sdl_window, NULL, 0, depart, false);
        }
        break;
    }

    /* ── PANED ───────────────────────────────────────────────────────────
     * ImGui n'a pas de séparateur ajustable : on le fabrique. Deux zones
     * (BeginChild) et, entre les deux, un InvisibleButton large de quelques
     * pixels qui se traîne — c'est la recette habituelle en immediate mode.
     * La position vit dans le noeud, donc elle survit d'une frame a l'autre. */
    case WT_PANED: {
        if (node->child_count < 1) break;
        ImVec2 dispo = ImGui::GetContentRegionAvail();
        const float POIGNEE = 6.0f;
        bool vert = node->state.paned.vertical;
        float etendue = vert ? (dispo.y > 40 ? dispo.y : 200.0f)
                             : (dispo.x > 40 ? dispo.x : 400.0f);
        float part = node->state.paned.pixels > 0
                   ? (float) node->state.paned.pixels
                   : (float) (etendue * node->state.paned.fraction);
        if (part < 20.0f) part = 20.0f;
        if (part > etendue - 20.0f) part = etendue - 20.0f;

        char id1[32], id2[32], idp[32];
        snprintf(id1, sizeof(id1), "##pg%p", (void *) node);
        snprintf(id2, sizeof(id2), "##pd%p", (void *) node);
        snprintf(idp, sizeof(idp), "##pp%p", (void *) node);

        ImVec2 t1 = vert ? ImVec2(0, part) : ImVec2(part, 0);
        if (ImGui::BeginChild(id1, t1, ImGuiChildFlags_None)) {
            bool prev = g_in_hbox; g_in_hbox = false;
            render_widget(node->children[0]);
            g_in_hbox = prev;
        }
        ImGui::EndChild();

        if (!vert) ImGui::SameLine();
        ImGui::InvisibleButton(idp, vert ? ImVec2(dispo.x, POIGNEE)
                                         : ImVec2(POIGNEE, dispo.y > 40 ? dispo.y : 200.0f));
        if (ImGui::IsItemHovered())
            ImGui::SetMouseCursor(vert ? ImGuiMouseCursor_ResizeNS : ImGuiMouseCursor_ResizeEW);
        if (node->state.paned.resizable && ImGui::IsItemActive()) {
            float delta = vert ? ImGui::GetIO().MouseDelta.y : ImGui::GetIO().MouseDelta.x;
            part += delta;
            if (part < 20.0f) part = 20.0f;
            if (part > etendue - 20.0f) part = etendue - 20.0f;
            node->state.paned.pixels = (int) part;   /* la poignée retient sa place */
        }
        if (!vert) ImGui::SameLine();

        if (node->child_count > 1) {
            ImVec2 t2 = vert ? ImVec2(0, 0) : ImVec2(0, 0);
            if (ImGui::BeginChild(id2, t2, ImGuiChildFlags_None)) {
                bool prev = g_in_hbox; g_in_hbox = false;
                render_widget(node->children[1]);
                g_in_hbox = prev;
            }
            ImGui::EndChild();
        }
        break;
    }

    /* ── MENUBUTTON ──────────────────────────────────────────────────────
     * BeginPopup d'ImGui : le bouton ouvre, le popup se ferme tout seul au
     * choix. Le libellé retenu vit dans le noeud. */
    case WT_MENUBUTTON: {
        char idb[40], idp[40];
        snprintf(idb, sizeof(idb), "%s##mb%p",
                 (node->label && node->label[0]) ? node->label : "Menu", (void *) node);
        snprintf(idp, sizeof(idp), "##mbp%p", (void *) node);
        if (ImGui::Button(idb)) ImGui::OpenPopup(idp);
        if (ImGui::BeginPopup(idp)) {
            for (int i = 0; i < node->child_count; i++) {
                WidgetNode *it = node->children[i];
                const char *l = it->label ? it->label : "";
                if (l[0] && ImGui::Selectable(l)) {
                    snprintf(node->state.entry.buf, sizeof(node->state.entry.buf), "%s", l);
                    if (it->action && it->action[0])
                        declencher(it, "activate", NULL);
                }
            }
            ImGui::EndPopup();
        }
        if (node->state.entry.buf[0]) {
            ImGui::SameLine();
            ImGui::TextUnformatted(node->state.entry.buf);
        }
        break;
    }

    /* ── WIZARD ──────────────────────────────────────────────────────────
     * L'etape courante, puis les trois boutons. L'index vit dans le noeud,
     * donc la navigation survit d'une frame a l'autre. */
    case WT_WIZARD: {
        int cur = node->state.notebook.current_tab;
        if (cur < 0 || cur >= node->child_count) cur = 0;
        if (node->child_count > 0) render_widget(node->children[cur]);
        ImGui::Separator();
        char idp[40], ids[40], idf[40];
        snprintf(idp, sizeof(idp), "Precedent##wz%p", (void *) node);
        snprintf(ids, sizeof(ids), "Suivant##wz%p", (void *) node);
        snprintf(idf, sizeof(idf), "Terminer##wz%p", (void *) node);
        if (ImGui::Button(idp) && cur > 0) node->state.notebook.current_tab = cur - 1;
        ImGui::SameLine();
        if (ImGui::Button(ids) && cur < node->child_count - 1)
            node->state.notebook.current_tab = cur + 1;
        ImGui::SameLine();
        if (ImGui::Button(idf) && node->actions_attr)
            declencher(node, NULL, NULL);
        ImGui::SameLine();
        ImGui::Text("etape %d/%d", cur + 1, node->child_count);
        break;
    }

    /* ── STACK ───────────────────────────────────────────────────────────
     * Une seule page rendue. Avec switcher, une rangée de boutons au-dessus ;
     * l'index vit dans le noeud, donc il survit d'une frame a l'autre. */
    case WT_STACK: {
        int cur = node->state.notebook.current_tab;
        if (cur < 0 || cur >= node->child_count) cur = 0;
        if (node->state.notebook.side) {
            for (int i = 0; i < node->child_count; i++) {
                char t[16];
                snprintf(t, sizeof(t), "%d##pg%p%d", i + 1, (void *) node, i);
                if (i > 0) ImGui::SameLine();
                if (i == cur) ImGui::PushStyleColor(ImGuiCol_Button,
                                                    ImGui::GetStyle().Colors[ImGuiCol_ButtonActive]);
                if (ImGui::Button(t)) node->state.notebook.current_tab = i;
                if (i == cur) ImGui::PopStyleColor();
            }
            ImGui::Separator();
            cur = node->state.notebook.current_tab;
            if (cur < 0 || cur >= node->child_count) cur = 0;
        }
        if (node->child_count > 0) render_widget(node->children[cur]);
        break;
    }

    /* ── FLOWBOX ─────────────────────────────────────────────────────────
     * Même table qu'un <grid>, le nombre de colonnes venant de
     * max-children-per-line. */
    case WT_FLOWBOX: {
        int nc = node->state.grid.columns > 0 ? node->state.grid.columns : 1;
        char tid[32];
        snprintf(tid, sizeof(tid), "##fb%p", (void *) node);
        if (ImGui::BeginTable(tid, nc, ImGuiTableFlags_SizingStretchProp)) {
            bool prev = g_in_hbox;
            g_in_hbox = false;
            for (int i = 0; i < node->child_count; i++) {
                ImGui::TableNextColumn();
                render_widget(node->children[i]);
            }
            g_in_hbox = prev;
            ImGui::EndTable();
        }
        break;
    }

    /* ── OVERLAY ─────────────────────────────────────────────────────────
     * ImGui dessine dans l'ordre : en REPLAÇANT le curseur au point de départ
     * avant chaque couche, les enfants se superposent vraiment. */
    case WT_OVERLAY: {
        ImVec2 depart = ImGui::GetCursorPos();
        ImVec2 apres  = depart;
        for (int i = 0; i < node->child_count; i++) {
            ImGui::SetCursorPos(depart);
            render_widget(node->children[i]);
            ImVec2 fin = ImGui::GetCursorPos();
            if (fin.y > apres.y) apres = fin;
        }
        ImGui::SetCursorPos(apres);   /* la suite reprend sous la pile */
        /* ⚠️ Deplacer le curseur ne suffit pas : ImGui ne fait grandir la
         * fenetre que sur un ITEM soumis. Sans ce Dummy, il affiche a chaque
         * image « Code uses SetCursorPos() to extend window/parent
         * boundaries » — bandeau rouge a l'ecran ET texte sur la SORTIE
         * STANDARD, celle-la meme ou sermo ecrit VAR="valeur". Mesure avec
         * deux <button> dans un <overlay>. */
        ImGui::Dummy(ImVec2(0.0f, 0.0f));
        break;
    }

    /* ── REVEALER ────────────────────────────────────────────────────────
     * Montré ou pas : ImGui n'anime pas l'apparition. */
    case WT_REVEALER:
        if (node->state.toggle.active && node->child_count > 0)
            render_widget(node->children[0]);
        break;

    /* ── TOOLBAR ─────────────────────────────────────────────────────────
     * Une rangée d'actions, suivie d'un separateur : en immediate-mode, c'est
     * ce qui marque la barre sans peindre un cadre a la main. */
    case WT_TOOLBAR: {
        bool vertical = (node->state.grid.columns == 1);
        bool prev = g_in_hbox;
        g_in_hbox = !vertical;
        for (int i = 0; i < node->child_count; i++) {
            if (!vertical && i > 0) ImGui::SameLine(0.0f, (float) node->state.grid.col_spacing);
            render_widget(node->children[i]);
        }
        g_in_hbox = prev;
        ImGui::Separator();
        break;
    }

    /* ── GRID ────────────────────────────────────────────────────────────
     * ImGui::BeginTable donne exactement le modele voulu : N colonnes, les
     * cellules s'alignent d'une rangee a l'autre. TableNextColumn() avance
     * en flot et passe a la ligne tout seul en fin de rangee. */
    case WT_GRID: {
        int nc = node->state.grid.columns > 0 ? node->state.grid.columns : 1;
        char tid[32];
        snprintf(tid, sizeof(tid), "##grid%p", (void *)node);
        ImGuiTableFlags flags = ImGuiTableFlags_SizingStretchProp;
        if (!node->state.grid.homogeneous) flags = ImGuiTableFlags_SizingFixedFit;
        if (ImGui::BeginTable(tid, nc, flags)) {
            bool prev = g_in_hbox;
            g_in_hbox = false;      /* chaque cellule est une colonne a elle */
            for (int i = 0; i < node->child_count; i++) {
                ImGui::TableNextColumn();
                render_widget(node->children[i]);
            }
            g_in_hbox = prev;
            ImGui::EndTable();
        }
        break;
    }

    case WT_HBOX: {
        if (metron_boite(node)) break;           /* render="ring" ou "shape" */
        /* Rangee, parite gtk3 (widget_hbox.c). Les enfants y sont ranges par
         * la FIN (pack_end) : sans enfant extensible, la rangee est calee A
         * DROITE, cote a cote. La place en trop va, a parts egales, aux
         * enfants extensibles (pk_expand, calcule a la creation) ; un enfant
         * etire sans space-fill est CENTRE dans sa part. homogeneous : cases
         * egales sur toute la longueur, l'enfant qui ne remplit pas la sienne
         * y est centre. En hauteur, la rangee a celle de son plus haut enfant
         * (ou la place recue) : boutons et cadres la remplissent, libelles et
         * images y sont centres, les champs gardent leur hauteur. */
        bool prev = g_in_hbox;
        g_in_hbox = true;
        const float sp = ImGui::GetStyle().ItemSpacing.x;
        const ImVec2 p0 = ImGui::GetCursorPos();
        const float W = fill_w > 0.0f ? fill_w
                      : (prev ? node->nat_w : ImGui::GetContentRegionAvail().x);
        const float H = fill_h > 0.0f ? fill_h : node->nat_h;
        int n = 0, n_exp = 0;
        float somme = 0.0f, max_w = 0.0f;
        for (int i = 0; i < node->child_count; i++) {
            WidgetNode *ch = node->children[i];
            if (!ch->visible) continue;
            n++;
            somme += ch->nat_w;
            if (ch->pk_expand) n_exp++;
        }
        if (n > 1) somme += sp * (float)(n - 1);
        const float trop = W - somme;
        const bool homog = node->homogeneous && n > 0;
        const float case_w = homog ? (W - sp * (float)(n - 1)) / (float)n : 0.0f;
        float x = p0.x;
        if (!homog && n_exp == 0 && trop > 0.0f) x += trop;   /* calee a droite */
        const float wrap_avant = g_wrap_w;
        ImGui::BeginGroup();
        float nat_w = 0.0f, nat_h = 0.0f;
        int k = 0;
        for (int i = 0; i < node->child_count; i++) {
            WidgetNode *ch = node->children[i];
            if (!ch->visible) { render_widget(ch); continue; }   /* minuteur */
            const float part = homog ? case_w
                : ch->nat_w + ((n_exp > 0 && trop > 0.0f && ch->pk_expand)
                               ? trop / (float)n_exp : 0.0f);
            float dx = 0.0f, dy = 0.0f;
            const bool remplit = ch->pk_fill && sait_s_etirer(ch) &&
                                 (homog || part > ch->nat_w + 0.5f);
            if (remplit) g_fill_w = part;
            else if (part > ch->nat_w + 0.5f) dx = (part - ch->nat_w) * 0.5f;
            const bool en_case = ch->type == WT_NOTEBOOK && ch->pk_fill &&
                                 part > ch->nat_w + 0.5f && H > 0.0f && ch->nat_h > 0.0f;
            if (en_case) dx = 0.0f;
            if (H > ch->nat_h + 0.5f) {
                if (s_etire_en_hauteur(ch)) g_fill_h = H;
                else if (se_centre(ch)) dy = (H - ch->nat_h) * 0.5f;
            }
            /* largeur offerte : toute la rangee moins ce que prennent les autres */
            float offre = W - (somme - ch->nat_w);
            g_wrap_w = offre > part ? offre : part;
            if (g_wrap_w < 1.0f) g_wrap_w = 1.0f;
            ImGui::SetCursorPos(ImVec2(x + dx, p0.y + dy));
            ImVec2 m = en_case ? rendre_dans_case(ch, id, i, part, H) : rendre_mesure(ch);
            g_wrap_w = wrap_avant;
            nat_w += m.x;
            if (m.x > max_w) max_w = m.x;
            if (m.y > nat_h) nat_h = m.y;
            k++;
            x += part + sp;
        }
        if (homog) nat_w = max_w * (float)k;
        if (k > 1) nat_w += sp * (float)(k - 1);
        node->nat_w = nat_w;
        node->nat_h = nat_h;
        /* la rangee occupe sa hauteur (la place recue si elle est etiree) */
        ImGui::SetCursorPos(p0);
        ImGui::Dummy(ImVec2(0.0f, H > 0.0f ? H : 0.0f));
        ImGui::EndGroup();
        g_in_hbox = prev;
        break;
    }
    case WT_VBOX: {
        if (metron_boite(node)) break;           /* render="ring" ou "shape" */
        /* une vbox DANS un hbox : ses enfants s'empilent (sinon g_in_hbox
         * restait vrai et la colonne entiere partait sur une seule ligne) */
        bool prev = g_in_hbox;
        g_in_hbox = false;
        const float sp = ImGui::GetStyle().ItemSpacing.y;
        if (prev) ImGui::BeginGroup();
        const float x0 = ImGui::GetCursorPosX();
        const float wrap_avant = g_wrap_w;
        g_wrap_w = 0.0f;
        if (node->scroller) {
            /* fenetre defilante du coeur : passe-plat, l'etirement recu va
             * a l'enfant (zone de texte, liste) ; un enfant qui ne sait pas
             * s'etirer (arbre, table) remplit une case de la hauteur recue. */
            float nw = 0.0f, nh = 0.0f;
            int k = 0;
            for (int i = 0; i < node->child_count; i++) {
                WidgetNode *ch = node->children[i];
                if (!ch->visible) { render_widget(ch); continue; }
                ImVec2 m;
                if (sait_s_etirer(ch)) {
                    g_fill_w = fill_w;
                    g_fill_h = s_etire_en_hauteur(ch) ? fill_h : 0.0f;
                    m = rendre_mesure(ch);
                } else if (fill_h > 0.0f && ch->nat_h > 0.0f) {
                    m = rendre_dans_case(ch, id, i, fill_w, fill_h);
                } else {
                    m = rendre_mesure(ch);
                }
                if (m.x > nw) nw = m.x;
                nh += m.y;
                k++;
            }
            if (k > 1) nh += sp * (float)(k - 1);
            node->nat_w = nw;
            node->nat_h = nh;
        } else {
            /* colonne dans une rangee : ses textes se replient a la largeur
             * que la rangee lui offre (ou qu'elle lui donne) */
            const bool repli = prev && (fill_w > 0.0f || wrap_avant > 0.0f);
            if (repli) ImGui::PushTextWrapPos(x0 + (fill_w > 0.0f ? fill_w : wrap_avant));
            ImVec2 nat = colonne(node, id, fill_w, fill_h, prev,
                                 prev ? node->nat_w : ImGui::GetContentRegionAvail().x);
            node->nat_w = nat.x;
            node->nat_h = nat.y;
            if (repli) ImGui::PopTextWrapPos();
        }
        g_wrap_w = wrap_avant;
        if (prev) ImGui::EndGroup();
        g_in_hbox = prev;
        break;
    }
    case WT_FRAME: {
        /* AutoResizeY : hauteur = contenu. Sans lui, BeginChild taille 0
         * prenait TOUT le reste de la fenetre — les widgets suivants
         * (2e frame, boutons) etaient rendus hors champ. */
        /* dans un hbox : largeur au contenu aussi, sinon le 1er frame
         * prend toute la ligne et le 2e disparait */
        ImGuiChildFlags cf = ImGuiChildFlags_Borders;
        ImVec2 fsz = sz;
        /* etire par sa boite (un cadre s'etire par defaut, comme dans gtk) :
         * la place recue, en largeur dans une rangee, en hauteur dans une
         * colonne ; sinon au contenu. */
        if (fill_w > 0.0f) fsz.x = fill_w;
        else if (g_in_hbox) cf |= ImGuiChildFlags_AutoResizeX;
        if (fill_h > 0.0f) fsz.y = fill_h;
        else cf |= ImGuiChildFlags_AutoResizeY;
        const float wrap_avant = g_wrap_w;
        if (!(cf & ImGuiChildFlags_AutoResizeX)) g_wrap_w = 0.0f;   /* la fenetre fille replie */
        g_metron_cadres++;
        if (ImGui::BeginChild(id, fsz, cf)) {
            const ImGuiStyle &st = ImGui::GetStyle();
            float nw = 0.0f;
            if (node->label && node->label[0]) {
                ImGui::SeparatorText(node->label);
                nw = ImGui::CalcTextSize(node->label, NULL, true).x +
                     st.SeparatorTextPadding.x * 2.0f;
            }
            const float y0 = ImGui::GetCursorPosY();
            const ImVec2 av = ImGui::GetContentRegionAvail();
            /* l'etalon range les enfants d'un cadre dans une boite verticale
             * (regles de colonne, rangement calcule a la creation) qui le
             * remplit : etire, le cadre passe sa place a ses enfants. Au
             * contenu (dans une rangee), la largeur est la naturelle. */
            const bool au_contenu = (cf & ImGuiChildFlags_AutoResizeX) != 0;
            const float wv = au_contenu ? node->nat_w - st.WindowPadding.x * 2.0f : av.x;
            ImVec2 nat = colonne(node, id, au_contenu ? 0.0f : av.x,
                                 fill_h > 0.0f ? av.y : 0.0f, g_in_hbox, wv);
            if (nat.x > nw) nw = nat.x;
            const float nh = nat.y;
            node->nat_w = nw + st.WindowPadding.x * 2.0f;
            node->nat_h = y0 + nh + st.WindowPadding.y;
        }
        ImGui::EndChild();
        g_metron_cadres--;
        g_wrap_w = wrap_avant;
        break;
    }
    case WT_EXPANDER: {
        /* expanded="true" : ouvert au départ, comme l'étalon. CollapsingHeader
         * démarrait toujours replié (vu sur la capture du site, 2026-10-10).
         * ImGuiCond_Always (et non plus Once, 2026-10-13) : l'<input> peut
         * changer state.expander.open après la première image
         * (widget_expander_refresh) ; un clic reste pris, ImGui bascule après
         * avoir posé l'état, et la ligne suivante le recopie. */
        ImGui::SetNextItemOpen(node->state.expander.open, ImGuiCond_Always);
        bool ouvert = ImGui::CollapsingHeader(label);
        node->state.expander.open = ouvert;
        if (ouvert) {
            for (int i = 0; i < node->child_count; i++)
                render_widget(node->children[i]);
        }
        break;
    }

    /* ── SEPARATOR ───────────────────────────────────────────────────────── */
    case WT_SEPARATOR: {
        if (g_in_hbox) {
            /* dans une rangee : un trait VERTICAL, de la hauteur d'une ligne.
             * Separator() trace jusqu'au bord de la fenetre : mesure, il
             * prenait toute la rangee et poussait ses voisins hors champ. */
            float h = ImGui::GetFrameHeight();
            ImVec2 p = ImGui::GetCursorScreenPos();
            ImGui::Dummy(ImVec2(1.0f, h));
            ImGui::GetWindowDrawList()->AddLine(p, ImVec2(p.x, p.y + h),
                                                ImGui::GetColorU32(ImGuiCol_Separator));
        } else {
            ImGui::Separator();
        }
        break;
    }

    /* ── STATUSBAR ───────────────────────────────────────────────────────── */
    case WT_STATUSBAR: {
        ImGui::SetCursorPosY(ImGui::GetWindowHeight() - 28.0f);
        ImGui::Separator();
        ImGui::Text("  %s", node->state.entry.buf[0]
                             ? node->state.entry.buf
                             : (node->label ? node->label : ""));
        break;
    }

    /* ── TIMER ───────────────────────────────────────────────────────────── */
    case WT_TIMER: {
        /* Timer REEL, cadence par la frame (jamais cable : « SDL3_TODO »).
         * label = intervalle en secondes ; state.scale.value = prochaine
         * echeance (horloge SDL en secondes). L'action passe par le
         * repartiteur du coeur (exit:, refresh:, commande...). */
        minuterie_servir(node);
        break;
    }

    /* ── TOGGLEBUTTON ────────────────────────────────────────────────────── */
    case WT_TOGGLEBUTTON: {
        bool on = node->state.toggle.active;
        if (on) {
            ImVec4 active_col = {0.537f, 0.706f, 0.980f, 1.0f};
            ImGui::PushStyleColor(ImGuiCol_Button,       active_col);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,active_col);
        }
        {
            const ImGuiStyle &st = ImGui::GetStyle();
            ImVec2 ts = ImGui::CalcTextSize(label, NULL, true);
            node->nat_w = ts.x + st.FramePadding.x * 2.0f;
            node->nat_h = ts.y + st.FramePadding.y * 2.0f;
        }
        ImVec2 tsz(sz.x > 0 ? sz.x : fill_w, sz.y > 0 ? sz.y : fill_h);
        if (ImGui::Button(label, tsz))
            basculer(node);   /* exit:… peut sortir ici */
        if (on) ImGui::PopStyleColor(2);
        break;
    }

    /* ── PIXMAP / IMAGE ──────────────────────────────────────────────────── */
    case WT_PIXMAP:
    case WT_IMAGE_W: {
        if (node->icon_path) {
            /* icone de theme (ou fichier) resolue a la creation */
            if (node_icon_texture(node))
                ImGui::Image((ImTextureID)(uintptr_t)node->icon_tex,
                             ImVec2((float)node->state.image.w, (float)node->state.image.h));
            else
                ImGui::Dummy(ImVec2((float)node->icon_px, (float)node->icon_px));
            break;
        }
        if (!node->icon_path && node->type == WT_IMAGE_W) {
            /* icone introuvable : place vide de la taille demandee */
            ImGui::Dummy(ImVec2((float)(node->icon_px > 0 ? node->icon_px : 16),
                                (float)(node->icon_px > 0 ? node->icon_px : 16)));
            break;
        }
        if (node->state.image.texture) {
            float iw = sz.x > 0 ? sz.x : (float)node->state.image.w;
            float ih = sz.y > 0 ? sz.y : (float)node->state.image.h;
            ImGui::Image((ImTextureID)(uintptr_t)node->state.image.texture,
                         {iw, ih});
        } else {
            ImGui::TextDisabled("[image: %s]",
                                node->label ? node->label : "?");
        }
        break;
    }

    /* ── TABLE ───────────────────────────────────────────────────────────── */
    case WT_TABLE: {
        int ncols = node->state.table.cols > 0 ? node->state.table.cols : 1;
        ImGuiTableFlags tf = ImGuiTableFlags_Borders |
                             ImGuiTableFlags_RowBg   |
                             ImGuiTableFlags_ScrollY |
                             ImGuiTableFlags_Resizable;
        float th = sz.y > 0 ? sz.y : 0.0f;
        if (ImGui::BeginTable(id, ncols, tf, {0, th})) {
            /* En-têtes. Une table sans <label> n'en a pas (headers vaut
             * NULL) : le déréférencer faisait planter sdl3sermo sur tout
             * dialogue à table sans en-têtes (SIGSEGV, 2.7.0 et avant). */
            for (int c = 0; c < ncols; c++) {
                const char *hdr = (c < node->state.table.cols &&
                                   node->state.table.headers &&
                                   node->state.table.headers[c])
                                  ? node->state.table.headers[c] : "";
                ImGui::TableSetupColumn(hdr);
            }
            ImGui::TableHeadersRow();
            /* Lignes */
            for (int r = 0; r < node->state.table.rows; r++) {
                ImGui::TableNextRow();
                for (int c = 0; c < ncols; c++) {
                    ImGui::TableSetColumnIndex(c);
                    const char *cell = node->state.table.cells
                                       ? node->state.table.cells[r * ncols + c]
                                       : NULL;
                    ImGui::TextUnformatted(cell ? cell : "");
                }
            }
            ImGui::EndTable();
        }
        break;
    }

    /* ── MENUBAR ─────────────────────────────────────────────────────────── */
    case WT_MENUBAR: {
        /* Géré au niveau WINDOW — ici on parcourt les sous-menus */
        if (ImGui::BeginMenuBar()) {
            for (int i = 0; i < node->child_count; i++)
                render_widget(node->children[i]);
            ImGui::EndMenuBar();
        }
        break;
    }
    case WT_MENUITEM: {
        const char *ml = node->label ? node->label : "Menu";
        if (node->child_count > 0) {
            /* Sous-menu */
            if (ImGui::BeginMenu(ml)) {
                for (int i = 0; i < node->child_count; i++)
                    render_widget(node->children[i]);
                ImGui::EndMenu();
            }
        } else {
            /* Item simple : icône de thème à gauche (comme gtk3/qt6) */
            if (node->icon_path && node_icon_texture(node)) {
                ImGui::Image((ImTextureID)(uintptr_t)node->icon_tex,
                             ImVec2((float)node->icon_px, (float)node->icon_px));
                ImGui::SameLine();
            }
            if (ImGui::MenuItem(ml)) {
                if (node->action)
                    declencher(node, "activate", NULL);
            }
        }
        break;
    }

    /* ── TREE ────────────────────────────────────────────────────────────── */
    case WT_TREE: {
        if (ImGui::TreeNode(label)) {
            for (int i = 0; i < node->child_count; i++)
                render_widget(node->children[i]);
            ImGui::TreePop();
        }
        break;
    }

    /* ── TERMINAL ────────────────────────────────────────────────────────── */
    case WT_TERMINAL_W: {
        ImVec2 tsz = {sz.x > 0 ? sz.x : -1.0f, sz.y > 0 ? sz.y : 200.0f};
        ImGui::PushStyleColor(ImGuiCol_ChildBg, {0.094f, 0.094f, 0.145f, 1.0f});
        if (ImGui::BeginChild(id, tsz, ImGuiChildFlags_Borders)) {
            ImGui::PushFont(ImGui::GetIO().Fonts->Fonts.Size > 1
                            ? ImGui::GetIO().Fonts->Fonts[1]   /* mono font */
                            : ImGui::GetIO().Fonts->Fonts[0]);
            TerminalState *ts = &node->state.terminal;
            int count = ts->count;
            for (int i = 0; i < count; i++) {
                int idx = (ts->head - count + i + TERMINAL_SCROLLBACK)
                          % TERMINAL_SCROLLBACK;
                ImGui::TextUnformatted(ts->lines[idx]);
            }
            /* Auto-scroll vers le bas */
            if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
                ImGui::SetScrollHereY(1.0f);
            ImGui::PopFont();
        }
        ImGui::EndChild();
        ImGui::PopStyleColor();
        break;
    }

    default:
        /* type inconnu : ne RIEN dessiner (l'ancien diagnostic polluait
         * la fenetre — visible sur toutes les captures a <image>) */
        break;
    }

    if (grise)
        ImGui::EndDisabled();
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  render_export_all_from_tree() — Export final avant quitter
 *
 *  En mode immediate-mode, les widgets n'exportent leur valeur que lors
 *  d'une interaction utilisateur. Pour garantir que --do reçoit l'état
 *  complet (y compris les widgets jamais touchés), on exporte tout l'arbre
 *  une dernière fois avant le cleanup.
 *
 *  Pour chaque nœud avec var_name : on re-exporte l'état courant de
 *  node->state selon le type de widget.
 * ═══════════════════════════════════════════════════════════════════════════ */

static void render_export_node(WidgetNode *node)
{
    if (!node) return;

    if (node->var_name && node->var_name[0]) {
        switch (node->type) {

        case WT_CHECKBOX:
        case WT_TOGGLEBUTTON:
        case WT_SWITCH:
            export_bool(node->var_name, node->state.toggle.active);
            break;

        case WT_ENTRY:
        case WT_EDIT:
        case WT_PASSWORD:
            set_widget_env_var(node->var_name,
                node->state.entry.buf[0] ? node->state.entry.buf : "");
            break;

        case WT_SEARCHENTRY:
            set_widget_env_var(node->var_name,
                node->state.list.filter[0] ? node->state.list.filter : "");
            break;

        case WT_HSCALE:
        case WT_VSCALE:
            export_echelle(node);
            break;

        case WT_LEVELBAR:
            export_float(node->var_name, node->state.levelbar.value);
            break;

        case WT_SPINBUTTON:
            export_int(node->var_name, node->state.spin.value);
            break;

        case WT_PROGRESSBAR:
            export_float(node->var_name, node->state.scale.value);
            break;

        case WT_RADIOBUTTON:
            export_bool(node->var_name, node->state.toggle.active);
            break;

        case WT_COMBOBOX: {
            /* Label de l'item sélectionné, lu depuis state.list. */
            int si = node->state.list.selected_index;
            set_widget_env_var(node->var_name,
                (si >= 0 && si < node->state.list.item_count &&
                 node->state.list.items && node->state.list.items[si])
                ? node->state.list.items[si] : "");
            break;
        }

        case WT_CALENDAR: {
            /* Format ISO 8601 (YYYY-MM-DD) reconstruit depuis state.calendar. */
            char iso[12];
            snprintf(iso, sizeof(iso), "%04d-%02d-%02d",
                     node->state.calendar.year,
                     node->state.calendar.month,
                     node->state.calendar.day);
            set_widget_env_var(node->var_name, iso);
            break;
        }

        default:
            /* Widgets sans valeur exportable (boutons, labels, conteneurs) */
            break;
        }
    }

    /* Récursion sur les enfants */
    for (int i = 0; i < node->child_count; i++)
        render_export_node(node->children[i]);
}

static void render_export_all_from_tree(WidgetNode *root)
{
    render_export_node(root);
    /* Déclencher aussi variables_export_all() du core pour les variables
     * gérées par le parser (actions, --do, signaux) */
    variables_export_all();
}

/* ═══════════════════════════════════════════════════════════════════════════
 *  render_loop() — Initialisation SDL3 + ImGui + boucle principale
 * ═══════════════════════════════════════════════════════════════════════════ */

#if defined(__has_include)
#  if __has_include(<X11/Xlib.h>)
#    define SERMO_HAVE_X11 1
#  endif
#endif
#ifdef SERMO_HAVE_X11
#include <X11/Xlib.h>
#include <X11/Xatom.h>
static void sermo_x11_set_utf8_title(SDL_Window *w, const char *title)
{
    SDL_PropertiesID props = SDL_GetWindowProperties(w);
    Display *dpy = (Display *)SDL_GetPointerProperty(props,
        SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL);
    Uint64 xw = (Uint64)SDL_GetNumberProperty(props,
        SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    if (!dpy || !xw) return;
    Atom net_name = XInternAtom(dpy, "_NET_WM_NAME", False);
    Atom utf8     = XInternAtom(dpy, "UTF8_STRING", False);
    XChangeProperty(dpy, (Window)xw, net_name, utf8, 8, PropModeReplace,
        (const unsigned char *)title, (int)SDL_strlen(title));
    XFlush(dpy);
}
#else
static void sermo_x11_set_utf8_title(SDL_Window *, const char *) {}
#endif

/* ─── Pile de fenêtres (launch: / closewindow:) ─────────────────────────────
 * Ce port n'a qu'UNE fenêtre native et un contexte ImGui. Une fenêtre lancée
 * par launch: prend la place de la précédente à l'écran ; closewindow: rend la
 * place à celle d'en dessous. Les minuteries de toutes les fenêtres ouvertes
 * tournent. La pile est tenue par sermo_backend_sdl3sermo.c. */
extern "C" {
WidgetNode *sdl3_fenetre_dessus(void);
WidgetNode *sdl3_fenetre(int i);
int         sdl3_fenetres_nb(void);
}
static WidgetNode *g_dessus = nullptr;      /* fenêtre servie à l'image précédente */
static int  g_frames = 0, g_resized = 0;    /* auto-dimension de la fenêtre servie */
static bool g_image_ouverte = false;        /* entre NewFrame() et la fin du rendu */

static void boucle_principale(SDL_Window *window)
{
    bool running = true;
    /* Images à pleine cadence après un évènement : ImGui met quelques images
     * à se stabiliser (mise en page, survol, fenêtres surgissantes). */
    int actives = 30;
    while (running) {
        SDL_Event ev;
        bool vu = false;
        const bool saisie = ImGui::GetIO().WantTextInput;   /* curseur clignotant */
        auto traiter = [&](const SDL_Event &e) {
            ImGui_ImplSDL3_ProcessEvent(&e);
            if (e.type == SDL_EVENT_QUIT)
                running = false;
            if (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED &&
                e.window.windowID == SDL_GetWindowID(window))
                running = false;
            vu = true;
        };
        if (actives <= 0 && !saisie && SDL_WaitEventTimeout(&ev, g_veille_ms))
            traiter(ev);
        while (SDL_PollEvent(&ev))
            traiter(ev);
        if (vu) actives = 10;
        else if (actives > 0) actives--;
        g_veille_ms = VEILLE_MAX_MS;   /* refixée par le rendu qui suit */

        /* Nouvelle frame */
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        /* La fenêtre servie est celle du DESSUS de la pile (la dernière
         * lancée encore ouverte). Elle change quand launch: en ouvre une ou
         * que closewindow: ferme celle du dessus : titre, taille et
         * auto-dimension repartent alors pour la nouvelle. */
        WidgetNode *root = sdl3_fenetre_dessus();
        if (!root) { ImGui::EndFrame(); break; }   /* toutes fermées */
        if (root != g_dessus) {
            g_dessus = root;
            g_frames = 0; g_resized = 0;
            const char *t = (root->label && *root->label) ? root->label : "sdl3sermo";
            SDL_SetWindowTitle(window, t);
            sermo_x11_set_utf8_title(window, t);
            int cur_w, cur_h;
            SDL_GetWindowSize(window, &cur_w, &cur_h);
            SDL_SetWindowSize(window, root->width > 0 ? root->width : cur_w,
                                      root->height > 0 ? root->height : cur_h);
            actives = 30;
        }
        /* Les minuteries des fenêtres recouvertes continuent. */
        for (int f = 0; f < sdl3_fenetres_nb(); f++)
            if (sdl3_fenetre(f) != root) minuteries_seules(sdl3_fenetre(f));

        /* Rendu de l'arbre de widgets */
        g_image_ouverte = true;
        render_widget(root);
        g_image_ouverte = false;

        /* Auto-dimension au contenu : hauteur mesuree pendant le rendu,
         * appliquee une fois que la mise en page est stable. */
        {
            g_frames++;
            if (!g_resized && g_frames >= 3 && g_need_h > 20.0f) {
                int cur_w, cur_h;
                SDL_GetWindowSize(window, &cur_w, &cur_h);
                /* sans hauteur demandee : au contenu ; avec : la hauteur
                 * demandee est un MINIMUM (GTK agrandit si le contenu
                 * deborde — le pied de page etait coupe) */
                if (root->height <= 0 || (int)g_need_h > cur_h) {
                    SDL_SetWindowSize(window,
                                      root->width > 0 ? root->width : cur_w,
                                      (int)g_need_h);
                }
                g_resized = 1;
            }
        }

        /* Rendu OpenGL */
        ImGui::Render();
        int fw, fh;
        SDL_GetWindowSizeInPixels(window, &fw, &fh);
        glViewport(0, 0, fw, fh);
        glClearColor(0.118f, 0.118f, 0.180f, 1.0f); /* base Mocha */
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        SDL_GL_SwapWindow(window);
        /* ~60 Hz tant qu'il se passe quelque chose (la vsync est coupée) ;
         * au repos, l'attente se fait en tête de boucle. */
        if (actives > 0 || saisie) SDL_Delay(16);
    }
}

/* launch: — le cœur rappelle sermo_be_run_loop() depuis une action, donc AU
 * MILIEU d'une image (le rendu du widget cliqué est sur la pile). L'image en
 * cours est abandonnée proprement — ImGui referme lui-même ce qui était
 * ouvert, sans le dire sur la sortie standard —, puis la boucle reprend ici
 * et sert la nouvelle fenêtre. Elle ne rend pas la main, comme le gtk_main
 * imbriqué de l'étalon ; elle n'en sort que si toutes les fenêtres sont
 * fermées. */
extern "C" void render_reprendre(void)
{
    if (!g_sdl_window) return;
    if (g_image_ouverte) {
        ImGuiIO &io = ImGui::GetIO();
        /* Ni assertion ni journal (il part sur la sortie standard) le temps
         * de cette fermeture ; l'infobulle d'erreur, jamais dessinée ici,
         * reste permise : ImGui refuse une reprise tout à fait muette. */
        const bool a = io.ConfigErrorRecoveryEnableAssert,
                   l = io.ConfigErrorRecoveryEnableDebugLog;
        io.ConfigErrorRecoveryEnableAssert = false;
        io.ConfigErrorRecoveryEnableDebugLog = false;
        ImGui::EndFrame();
        io.ConfigErrorRecoveryEnableAssert = a;
        io.ConfigErrorRecoveryEnableDebugLog = l;
        g_image_ouverte = false;
    }
    WidgetNode *nouvelle = sdl3_fenetre_dessus();
    if (nouvelle) listes_chargees(nouvelle);
    boucle_principale(g_sdl_window);
}

int render_loop(WidgetNode *root, const char *title, int win_w, int win_h)
{
    /* Mode rendu offscreen deterministe (--render-png FILE) : on cree une
     * fenetre CACHEE, on dessine quelques frames pour que la mise en page se
     * stabilise (auto-dimension au contenu), on lit le framebuffer OpenGL
     * (glReadPixels) et on ecrit un PNG, sans jamais entrer dans la boucle
     * d'evenements. Fonctionne sans display via le driver video « offscreen »
     * de SDL3 (SDL_VIDEODRIVER=offscreen, sinon xvfb-run -a). */
    const bool render_png_mode = (option_render_png && *option_render_png);

    /* ── SDL3 init ─────────────────────────────────────────────────────── */
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }

    /* OpenGL 3.3 Core */
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);

    SDL_WindowFlags win_flags =
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (render_png_mode)
        win_flags = SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN;   /* offscreen, pas de HiDPI */

    SDL_Window *window = SDL_CreateWindow(
        title ? title : "sdl3sermo",
        win_w > 0 ? win_w : 800,
        win_h > 0 ? win_h : 600,
        win_flags);

    if (!window) {
        fprintf(stderr, "SDL_CreateWindow: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    g_sdl_window = window;   /* fenetre mere du selecteur de fichier natif */

    SDL_GLContext gl_ctx = SDL_GL_CreateContext(window);
    SDL_GL_MakeCurrent(window, gl_ctx);
    /* PAS de vsync : sous Xvfb (llvmpipe/DRI3) et certains contextes,
     * l'attente de present-complete BLOQUE glXSwapBuffers pour toujours —
     * la fenetre n'apparaissait jamais. La cadence vient du SDL_Delay
     * de la boucle. */
    SDL_GL_SetSwapInterval(0);

    /* Titre UTF-8 fiable : sous une locale non-UTF8 (le script force LC_ALL=C)
     * SDL3 ne pose pas _NET_WM_NAME, seulement WM_NAME en octets bruts lus en
     * Latin-1 par le WM. On pose _NET_WM_NAME (UTF8_STRING) via X11. */
    sermo_x11_set_utf8_title(window, title ? title : "sdl3sermo");

    /* Icône de fenêtre : le logo porté par le binaire (sermo_icone.h), le même
     * que le paquet soit installé ou non. Jusqu'au 2026-12-27 elle était
     * cherchée dans le thème d'icônes sous « sdl3sermo » puis « sdl3dialog » :
     * une vieille icône de ce nom, restée sur le poste, passait devant le logo. */
    {
        SDL_Surface *surf = SDL_CreateSurfaceFrom(SERMO_ICONE_COTE, SERMO_ICONE_COTE,
            SDL_PIXELFORMAT_RGBA32, (void *)SERMO_ICONE_RVBA, SERMO_ICONE_COTE * 4);
        if (surf) { SDL_SetWindowIcon(window, surf); SDL_DestroySurface(surf); }
    }

    /* ── ImGui init ────────────────────────────────────────────────────── */
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    /* Police par défaut + police mono pour le terminal */
    /* Police du systeme si presente (la ProggyClean d'ImGui fait « jeu
     * video ») ; Fonts[1] reste la mono du terminal. */
    {
        const char *sans = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
        const char *mono = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";
        const char *env  = getenv("SERMO_FONT");
        if (env && *env) sans = env;
        if (!io.Fonts->AddFontFromFileTTF(sans, 15.0f)) io.Fonts->AddFontDefault();
        if (!io.Fonts->AddFontFromFileTTF(mono, 14.0f)) io.Fonts->AddFontDefault();
    }

    apply_catppuccin(sermo_desktop_is_dark());   /* suit le theme systeme (defaut clair) */

    ImGui_ImplSDL3_InitForOpenGL(window, gl_ctx);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    /* ── Rendu offscreen (--render-png) ────────────────────────────────── */
    if (render_png_mode) {
        /* On dessine plusieurs frames : la 1re construit l'atlas de polices,
         * l'auto-dimension au contenu se declenche a la frame >= 3, puis on
         * laisse quelques frames pour que le redimensionnement du drawable
         * (back buffer) soit pris en compte avant la lecture des pixels. */
        const int WARMUP = 12;
        int cap_w = 0, cap_h = 0;
        bool redimensionne = false;   /* une seule fois — voir plus bas */
        std::vector<unsigned char> pixels;

        for (int frame = 0; frame < WARMUP; ++frame) {
            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplSDL3_NewFrame();
            ImGui::NewFrame();

            render_widget(root);

            /* Auto-dimension au contenu — UNE SEULE FOIS, comme la boucle
             * vivante (qui pose son drapeau « resized »).
             *
             * Ce drapeau manquait ici, et le commentaire affirmait pourtant
             * « meme logique ». Sans lui, les douze frames de chauffe
             * redimensionnaient l'une apres l'autre, et la mesure s'emballait :
             * un enfant space-expand prend la hauteur RESTANTE, donc agrandir
             * la fenetre augmente ce qu'il reclame, ce qui agrandit encore.
             * Mesure du 2026-09-20 sur examples/showcase/02-conteneurs.sh
             * (demande 560x420) : 560x1530 en PNG contre 560x531 a l'ecran,
             * pour le meme arbre. La galerie du site publiait l'image emballee,
             * vide sur les deux tiers. */
            if (!redimensionne && frame >= 2 && g_need_h > 20.0f) {
                int cur_w, cur_h;
                SDL_GetWindowSize(window, &cur_w, &cur_h);
                if (root->height <= 0 || (int)g_need_h > cur_h) {
                    SDL_SetWindowSize(window,
                                      root->width > 0 ? root->width : cur_w,
                                      (int)g_need_h);
                }
                redimensionne = true;
            }

            ImGui::Render();
            int fw, fh;
            SDL_GetWindowSizeInPixels(window, &fw, &fh);
            glViewport(0, 0, fw, fh);
            glClearColor(0.118f, 0.118f, 0.180f, 1.0f);   /* base Mocha */
            glClear(GL_COLOR_BUFFER_BIT);
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            cap_w = fw;
            cap_h = fh;
        }

        /* Lecture du framebuffer (back buffer, non presente). */
        glFinish();
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadBuffer(GL_BACK);
        if (cap_w > 0 && cap_h > 0) {
            pixels.resize((size_t)cap_w * (size_t)cap_h * 4u);
            glReadPixels(0, 0, cap_w, cap_h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
        }

        bool ok = (cap_w > 0 && cap_h > 0) &&
                  sermo_write_png_rgba_flipped(option_render_png, cap_w, cap_h, pixels.data());
        if (!ok)
            fprintf(stderr, "render-png: echec ecriture %s\n", option_render_png);

        /* Cleanup identique a la sortie normale. */
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
        SDL_GL_DestroyContext(gl_ctx);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return ok ? 0 : 1;
    }

    /* ── Boucle principale ─────────────────────────────────────────────── */
    g_dessus = root;
    listes_chargees(root);   /* un « exit:… » peut sortir ici, via le cœur */
    boucle_principale(window);
    root = g_dessus ? g_dessus : root;

    /* ── Export final — garantit que --do reçoit tous les états widgets ── */
    render_export_all_from_tree(root);

    /* ── Cleanup ───────────────────────────────────────────────────────── */
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    SDL_GL_DestroyContext(gl_ctx);
    SDL_DestroyWindow(window);
    SDL_Quit();

    return 0;
}
