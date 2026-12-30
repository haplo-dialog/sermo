/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_rendus_module.h — les rendus render="gauge", "trend", "ring" et
 * "shape" par un module chargé à la demande : en images prêtes à glisser dans
 * une page (html), ou en pixels bruts (lvgl).
 *
 * Pour les ports qui doivent rester sans dépendance (html, lvgl) : ils ne sont liés
 * ni à Cairo, ni à Pango, ni à GLib. Le dessin commun
 * (sermo_metron_image.c) est construit À PART, en bibliothèque partagée
 * « libsermo-rendus.so.1 », que le port demande au chargeur du système par
 * son nom, au premier besoin — comme sermo demande déjà la bibliothèque de
 * rendu elle-même (sermo_metron.h). Absente, ou d'un autre numéro
 * d'interface : aucun rendu, le port garde ses barres.
 *
 * Interface en C pur, sans aucun type de GLib : le port qui la charge n'en
 * connaît pas.
 */
#ifndef SERMO_RENDUS_MODULE_H
#define SERMO_RENDUS_MODULE_H

#define SERMO_RENDUS_MODULE     "libsermo-rendus.so.1"
#define SERMO_RENDUS_INTERFACE  1u

#ifdef __cplusplus
extern "C" {
#endif

/* Le numéro d'interface de ce module : SERMO_RENDUS_INTERFACE. */
unsigned sermo_rendus_interface(void);

/* Chaque fonction rend une adresse « data:image/png;base64,… » d'une image de
 * largeur × hauteur pixels, à fond TRANSPARENT, textes dans la teinte `encre`
 * (rouge, vert, bleu de 0 à 1) ; à libérer par sermo_rendus_liberer(). NULL :
 * le rendu n'est pas possible (bibliothèque de rendu absente ou écartée par
 * SERMO_NO_METRON=1, valeurs refusées) — l'appelant écrit sa barre ordinaire. */
char *sermo_rendus_jauge(int largeur, int hauteur, double valeur, double minimum,
    double maximum, double seuil_bas, double seuil_haut, const double encre[3]);
char *sermo_rendus_anneau(int largeur, int hauteur, const double *parts, unsigned n,
    const double encre[3]);
char *sermo_rendus_forme(int largeur, int hauteur, const double *valeurs,
    const double *minimums, const double *maximums, unsigned n, const double encre[3]);
void  sermo_rendus_liberer(char *adresse);

/* ─── En pixels bruts, pour un port qui affiche lui-même l'image (lvgl) ─────
 * Chaque fonction « _pixels » rend largeur × hauteur entiers de 32 bits,
 * alpha-rouge-vert-bleu PRÉMULTIPLIÉ dans l'ordre de la machine (sur une
 * machine petit-boutiste : octets bleu, vert, rouge, alpha), fond transparent ;
 * à libérer par sermo_rendus_pixels_liberer(). NULL : rendu impossible. */
unsigned char *sermo_rendus_jauge_pixels(int largeur, int hauteur, double valeur,
    double minimum, double maximum, double seuil_bas, double seuil_haut, const double encre[3]);
unsigned char *sermo_rendus_anneau_pixels(int largeur, int hauteur, const double *parts,
    unsigned n, const double encre[3]);
/* La courbe : mémoire des dernières valeurs, un point par refresh. */
void *sermo_rendus_courbe_nouvelle(const char *trend_points);
void  sermo_rendus_courbe_ajouter(void *courbe, double valeur);
void  sermo_rendus_courbe_detruire(void *courbe);
unsigned char *sermo_rendus_courbe_pixels(int largeur, int hauteur, const void *courbe,
    double minimum, double maximum, double seuil_bas, double seuil_haut, const double encre[3]);
/* La forme libre : mémoire des relevés (shape-echoes=), puis ses pixels. */
void *sermo_rendus_forme_nouvelle(const char *shape_echoes);
void  sermo_rendus_forme_detruire(void *memoire);
unsigned char *sermo_rendus_forme_pixels(int largeur, int hauteur, void *memoire,
    const double *valeurs, const double *minimums, const double *maximums, unsigned n,
    const double encre[3]);
void  sermo_rendus_pixels_liberer(unsigned char *pixels);

/* La place demandée par un rendu (« gauge », « trend », « ring », « shape »). */
void  sermo_rendus_place(const char *rendu, int *largeur, int *hauteur);
/* Lit un seuil (threshold-low / threshold-high) : NAN si absent ou illisible. */
double sermo_rendus_seuil_lire(const char *nom, const char *texte);

#ifdef __cplusplus
}
#endif
#endif
