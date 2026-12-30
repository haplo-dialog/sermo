# SPDX-License-Identifier: GPL-2.0-or-later
# libsermocore/rendus/module.cmake — le module de rendus chargé à la demande.
#
# Pour tous les ports qui ne dessinent pas avec Cairo (fltk1, qt6, efl1, sdl3,
# html, lvgl) : aucun n'est lié à Cairo ni à Pango pour ces rendus. Le dessin est construit À PART, en bibliothèque
# partagée « libsermo-rendus.so.1 », que le port demande au chargeur du système
# par son nom (sermo_rendus_module.h). Elle n'est construite que si Cairo et
# Pango sont là ; -DSERMO_RENDUS=OFF l'écarte. Sans elle, les barres.
#
# À inclure après add_executable(<port>sermo …) et la recherche de sermocore :
#   set(SERMO_RENDUS_PORT <port>sermo)
#   include(${CMAKE_CURRENT_SOURCE_DIR}/../libsermocore/rendus/module.cmake)
# Le port reçoit le dossier d'en-têtes et ${CMAKE_DL_LIBS}, rien d'autre.
option(SERMO_RENDUS "Module de rendus render=… (Cairo et Pango)" ON)
include(${CMAKE_CURRENT_LIST_DIR}/metron.cmake)   # la bibliothèque que le module charge
set(SERMO_RENDUS_DIR ${CMAKE_CURRENT_LIST_DIR})
target_include_directories(${SERMO_RENDUS_PORT} PRIVATE ${SERMO_RENDUS_DIR})
# CMake refuse de mêler, sur une même cible, target_link_libraries avec et sans
# mot-clé : un port qui l'écrit sans (fltk1, efl1) pose SERMO_RENDUS_LIEN_SIMPLE.
if(SERMO_RENDUS_LIEN_SIMPLE)
  target_link_libraries(${SERMO_RENDUS_PORT} ${CMAKE_DL_LIBS})
else()
  target_link_libraries(${SERMO_RENDUS_PORT} PRIVATE ${CMAKE_DL_LIBS})
endif()
if(SERMO_RENDUS)
  pkg_check_modules(SERMO_PANGOCAIRO pangocairo)
endif()
if(SERMO_PANGOCAIRO_FOUND)
  message(STATUS "${SERMO_RENDUS_PORT} : module de rendus construit (Cairo et Pango trouvés)")
  add_library(sermo-rendus SHARED
    ${SERMO_RENDUS_DIR}/sermo_metron_image.c
    ${SERMO_RENDUS_DIR}/sermo_rendus_module.c)
  set_target_properties(sermo-rendus PROPERTIES VERSION 1.0.0 SOVERSION 1
    LINKER_LANGUAGE C)
  target_include_directories(sermo-rendus PRIVATE ${SERMO_RENDUS_DIR}
    ${SERMOCORE_INCLUDE_DIRS} ${SERMO_PANGOCAIRO_INCLUDE_DIRS})
  target_compile_options(sermo-rendus PRIVATE ${SERMO_PANGOCAIRO_CFLAGS_OTHER}
    -D_FORTIFY_SOURCE=3 -fstack-protector-strong -fstack-clash-protection ${SERMO_FLOT_CONTROLE})
  target_compile_definitions(sermo-rendus PRIVATE SERMO_AVEC_METRON=1)
  sermo_metron_chemin(sermo-rendus)
  target_link_libraries(sermo-rendus PRIVATE ${SERMO_PANGOCAIRO_LINK_LIBRARIES} ${CMAKE_DL_LIBS} m)
  target_link_options(sermo-rendus PRIVATE -Wl,-z,relro -Wl,-z,now -Wl,-z,noexecstack)
  include(GNUInstallDirs)
  install(TARGETS sermo-rendus LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR})
else()
  message(STATUS "${SERMO_RENDUS_PORT} : module de rendus NON construit (SERMO_RENDUS=OFF, ou ni Cairo ni Pango) — les barres")
endif()
