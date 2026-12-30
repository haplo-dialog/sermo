/* SPDX-License-Identifier: GPL-2.0-or-later */
/*
 * sermo_metron_image.h — les rendus de la bibliothèque facultative, en images.
 *
 * Pour les ports qui ne dessinent pas avec Cairo (fltk1, qt6, …). Les rendus
 * render="gauge", "trend", "ring" et "shape" sont tracés dans une image en
 * mémoire par sermo_metron_image.c, avec les tracés communs de libsermocore
 * (include/sermo_metron_*.h), et le port affiche cette image à la place de sa
 * barre ou de sa boîte.
 *
 * Chaque fonction de dessin rend un tampon de largeur × hauteur × 3 octets
 * (rouge, vert, bleu), à libérer par sermo_metron_image_liberer(), ou NULL :
 * le rendu n'est pas possible, et l'appelant dessine sa barre ordinaire.
 * NULL toujours quand le port est construit sans Cairo ni Pango
 * (SERMO_AVEC_METRON non défini).
 *
 * API en C pur. Depuis le 2026-12-27 aucun port ne lie ce fichier : il est
 * construit dans le module « libsermo-rendus.so.1 » (module.cmake), et les
 * ports y prennent ces mêmes fonctions par sermo_rendus_client.h (fltk1, qt6,
 * efl1, sdl3) ou par l'interface du module (html, lvgl).
 */
#ifndef SERMO_METRON_IMAGE_H
#define SERMO_METRON_IMAGE_H

#ifdef __cplusplus
extern "C" {
#endif

/* 1 si la jauge en arc peut être dessinée ici (port construit avec Cairo et
 * Pango, bibliothèque de rendu chargée) ; de même pour les autres. */
int sermo_metron_image_jauge_possible(void);
int sermo_metron_image_courbe_possible(void);
int sermo_metron_image_anneau_possible(void);
int sermo_metron_image_forme_possible(void);

void sermo_metron_image_liberer(void *tampon_ou_memoire);

/* Format des tampons rendus par les fonctions de dessin, pour tout le
 * programme. 0 (défaut) : rouge, vert, bleu, trois octets par pixel, sur le
 * fond donné. 1 : un entier de 32 bits par pixel, alpha-rouge-vert-bleu
 * prémultiplié dans l'ordre de la machine (le format des images d'Evas et de
 * Cairo), sur fond TRANSPARENT — le fond donné est alors ignoré. Pour les ports
 * qui posent l'image sur leur propre fond (efl1). À régler une fois, avant le
 * premier dessin. */
void sermo_metron_image_format_argb(int oui);

/* Lit threshold-low= / threshold-high= : NAN si absent ou illisible (dit). */
double sermo_metron_image_seuil_lire(const char *nom, const char *texte);

unsigned char *sermo_metron_image_jauge(int largeur, int hauteur,
    double valeur, double minimum, double maximum, double seuil_bas, double seuil_haut,
    const double fond[3], const double encre[3]);

/* La courbe : mémoire des dernières valeurs, un point par refresh. */
void *sermo_metron_image_courbe_nouvelle(const char *trend_points);
void  sermo_metron_image_courbe_ajouter(void *courbe, double valeur);
void  sermo_metron_image_courbe_detruire(void *courbe);
unsigned char *sermo_metron_image_courbe(int largeur, int hauteur, const void *courbe,
    double minimum, double maximum, double seuil_bas, double seuil_haut,
    const double fond[3], const double encre[3]);

unsigned char *sermo_metron_image_anneau(int largeur, int hauteur,
    const double *parts, unsigned n, const double fond[3], const double encre[3]);

/* La forme libre : mémoire des relevés (shape-echoes=), puis l'image. */
void *sermo_metron_image_forme_nouvelle(const char *shape_echoes);
unsigned char *sermo_metron_image_forme(int largeur, int hauteur, void *memoire,
    const double *valeurs, const double *minimums, const double *maximums, unsigned n,
    const double fond[3], const double encre[3]);

/* Places demandées, les mêmes que sur gtk3 et gtk4. */
void sermo_metron_image_place(const char *rendu, int *largeur, int *hauteur);

#ifdef __cplusplus
}
#endif
#endif
