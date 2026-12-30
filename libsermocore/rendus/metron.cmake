# SPDX-License-Identifier: GPL-2.0-or-later
# libsermocore/rendus/metron.cmake — la bibliothèque de rendu des jauges.
#
# « libmetron-rendu.so.0 » dessine l'arc, la courbe, l'anneau et la forme des
# rendus render="gauge", "trend", "ring" et "shape" (sources :
# libsermocore/rendus/metron/). Elle ne demande que Cairo et GLib. Personne
# n'y est lié : gtk3 et gtk4, et le module libsermo-rendus des autres ports,
# la chargent à la demande (sermo_metron.h).
#
# Elle est construite à côté du binaire du port et installée dans le dossier
# PRIVÉ de sermo (<libdir>/sermo/) : ce nom de fichier est aussi celui de la
# bibliothèque du projet Metron, d'où elle vient, et qui peut être installée
# dans le dossier commun. sermo ne cherche qu'en deux lieux, par chemin
# complet : ce dossier privé, puis le dossier de son propre programme. Jamais
# par le nom seul : celle d'un autre logiciel n'est pas chargée.
#
# À inclure après add_executable(…) ; puis, sur chaque cible qui inclut
# sermo_metron.h :   sermo_metron_chemin(<cible>)
# -DSERMO_METRON=OFF écarte la construction ; Windows n'a pas de dlopen.
include(GNUInstallDirs)
set(SERMO_METRON_DOSSIER "${CMAKE_INSTALL_FULL_LIBDIR}/sermo" CACHE STRING
    "Dossier privé où sermo installe et cherche libmetron-rendu.so.0")
set(SERMO_METRON_SOURCES ${CMAKE_CURRENT_LIST_DIR}/metron)

# Donne à une cible le chemin du dossier privé (premier lieu de recherche).
function(sermo_metron_chemin cible)
  target_compile_definitions(${cible} PRIVATE
    SERMO_METRON_PRIVEE="${SERMO_METRON_DOSSIER}/libmetron-rendu.so.0")
endfunction()

option(SERMO_METRON "Bibliothèque de rendu des jauges (Cairo et GLib)" ON)
if(SERMO_METRON AND NOT WIN32 AND NOT TARGET metron-rendu)
  pkg_check_modules(SERMO_METRON_DEPS cairo glib-2.0)
  if(SERMO_METRON_DEPS_FOUND)
    message(STATUS "bibliothèque de rendu des jauges construite (Cairo et GLib trouvés)")
    add_library(metron-rendu SHARED
      ${SERMO_METRON_SOURCES}/rendu-commun.c
      ${SERMO_METRON_SOURCES}/rendu-forme.c
      ${SERMO_METRON_SOURCES}/rendu-oscilloscope.c)
    set_target_properties(metron-rendu PROPERTIES SOVERSION 0 LINKER_LANGUAGE C)
    target_include_directories(metron-rendu PRIVATE ${SERMO_METRON_SOURCES} ${SERMO_METRON_DEPS_INCLUDE_DIRS})
    target_compile_options(metron-rendu PRIVATE ${SERMO_METRON_DEPS_CFLAGS_OTHER}
      -D_FORTIFY_SOURCE=3 -fstack-protector-strong -fstack-clash-protection ${SERMO_FLOT_CONTROLE})
    target_link_libraries(metron-rendu PRIVATE ${SERMO_METRON_DEPS_LINK_LIBRARIES} m)
    target_link_options(metron-rendu PRIVATE -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack)
    install(TARGETS metron-rendu LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}/sermo NAMELINK_SKIP)
  else()
    message(STATUS "bibliothèque de rendu des jauges NON construite (ni Cairo ni GLib) — les barres")
  endif()
endif()
