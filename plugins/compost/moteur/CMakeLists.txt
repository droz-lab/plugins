# Moteur de theorie de Compost : C++20 pur, sans JUCE.
# Seul :   cmake -S plugins/compost/moteur -B build-moteur && cmake --build build-moteur && ctest --test-dir build-moteur
# Dans le depot : inclus par plugins/compost/plugin.cmake, ses tests tournent avec ceux du plugin.
cmake_minimum_required(VERSION 3.25)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(CompostMoteur VERSION 0.9.0 LANGUAGES CXX)
  set(CMAKE_CXX_STANDARD 20)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  set(CMAKE_POSITION_INDEPENDENT_CODE ON)
  if(MSVC)
    add_compile_options(/utf-8)
  endif()
  enable_testing()
endif()

include(FetchContent)
# choc (Tracktion, licence ISC) : JSON ; son lecteur de fichiers MIDI sert aux tests (le moteur ecrit les siens,
# docs/PIEGES.md). En-tetes seuls, fige a un commit.
# Pour reutiliser une copie locale : -DFETCHCONTENT_SOURCE_DIR_CHOC=/chemin/vers/choc
FetchContent_Declare(choc
  GIT_REPOSITORY https://github.com/Tracktion/choc.git
  GIT_TAG 8af031c2ba4f5723f4b0a5ca14e0b4984af15b0e
  SOURCE_SUBDIR aucun) # pas de CMake a lancer chez choc
FetchContent_MakeAvailable(choc)

# RapidCheck (emil-e, licence BSD-2) : tests de proprietes. Sert aux tests seulement, fige a un commit.
FetchContent_Declare(rapidcheck
  GIT_REPOSITORY https://github.com/emil-e/rapidcheck.git
  GIT_TAG 2c3c4365aca21ef4e612768fdc95b1ce8b39a651)
FetchContent_MakeAvailable(rapidcheck)
set_target_properties(rapidcheck PROPERTIES FOLDER "plugins/compost")

add_library(compost_moteur STATIC
  src/savoir.cpp
  src/hauteurs.cpp
  src/gammes.cpp
  src/accords.cpp
  src/tables.cpp
  src/hasard.cpp
  src/calcul.cpp
  src/modele.cpp
  src/progression.cpp
  src/voix.cpp
  src/recette.cpp
  src/export.cpp
  src/motifs.cpp
  src/familles.cpp
  src/lignes.cpp
  src/batterie.cpp
  src/formes.cpp
  src/navigateur.cpp
  src/tension.cpp
  src/ornements.cpp
  src/ternaire.cpp
  src/groove.cpp
  src/modulation.cpp
  src/critique.cpp
  src/messages.cpp
  src/fx.cpp
  src/bend.cpp
  src/accordage.cpp
  src/grille.cpp
  src/retouche.cpp
  include/compost/savoir.h
  include/compost/hauteurs.h
  include/compost/gammes.h
  include/compost/accords.h
  include/compost/tables.h
  include/compost/hasard.h
  include/compost/calcul.h
  include/compost/modele.h
  include/compost/progression.h
  include/compost/voix.h
  include/compost/recette.h
  include/compost/motifs.h
  include/compost/familles.h
  include/compost/lignes.h
  include/compost/batterie.h
  include/compost/formes.h
  include/compost/navigateur.h
  include/compost/tension.h
  include/compost/ornements.h
  include/compost/ternaire.h
  include/compost/groove.h
  include/compost/modulation.h
  include/compost/critique.h
  include/compost/messages.h
  include/compost/bend.h
  include/compost/grille.h
  include/compost/retouche.h
  include/compost/version.h)
add_library(compost::moteur ALIAS compost_moteur)
target_include_directories(compost_moteur PUBLIC include)
target_include_directories(compost_moteur SYSTEM PRIVATE "${choc_SOURCE_DIR}")
target_compile_features(compost_moteur PUBLIC cxx_std_20)
# Calcul reproductible (include/compost/calcul.h) : pas de fusion multiplication-addition, qui change
# le dernier chiffre d'une machine a l'autre.
if(MSVC)
  target_compile_options(compost_moteur PRIVATE /W4)
  target_compile_options(compost_moteur PRIVATE /fp:precise)
else()
  target_compile_options(compost_moteur PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
  target_compile_options(compost_moteur PRIVATE -ffp-contract=off)
endif()
set_target_properties(compost_moteur PROPERTIES FOLDER "plugins/compost")

# Tests : chargement de la base, theorie, oracle music21 (fichier de reference garde dans le depot),
# tables de comptage (dont les tableaux publies par de Clercq et Temperley 2011), hasard a compteur
# (vecteurs de reference publies), modele de style, fonctions, profils et progressions, conduite des voix
# et critique (dont l'oracle music21 des paralleles et directes).
add_executable(compost_moteur_tests
  tests/main.cpp
  tests/savoir_tests.cpp
  tests/theorie_tests.cpp
  tests/oracle_tests.cpp
  tests/tables_tests.cpp
  tests/hasard_tests.cpp
  tests/progression_tests.cpp
  tests/voix_tests.cpp
  tests/recette_tests.cpp
  tests/suggestions_tests.cpp
  tests/catalogue_tests.cpp
  tests/styles_tests.cpp
  tests/motifs_tests.cpp
  tests/familles_tests.cpp
  tests/lignes_tests.cpp
  tests/melodie_tests.cpp
  tests/elastiques_tests.cpp
  tests/batterie_tests.cpp
  tests/navigateur_tests.cpp
  tests/tension_tests.cpp
  tests/ornements_tests.cpp
  tests/ternaire_tests.cpp
  tests/groove_tests.cpp
  tests/modulation_tests.cpp
  tests/critique_tests.cpp
  tests/messages_tests.cpp
  tests/bend_tests.cpp
  tests/accordage_tests.cpp
  tests/nappe_tests.cpp
  tests/contrechant_tests.cpp
  tests/grille_tests.cpp
  tests/retouche_tests.cpp
  tests/fx_tests.cpp
  tests/phrases_tests.cpp
  tests/essais.h)
target_link_libraries(compost_moteur_tests PRIVATE compost::moteur)
target_include_directories(compost_moteur_tests SYSTEM PRIVATE "${choc_SOURCE_DIR}")
# Le test recoit ses dossiers en arguments : les exemples, puis la vraie base.
add_test(NAME compost_moteur
  COMMAND compost_moteur_tests "${CMAKE_CURRENT_SOURCE_DIR}/tests/donnees" "${CMAKE_CURRENT_SOURCE_DIR}/../savoir")

# Tests de proprietes. Graine fixe : le meme passage redonne les memes cas.
add_executable(compost_moteur_proprietes tests/proprietes.cpp)
target_link_libraries(compost_moteur_proprietes PRIVATE compost::moteur rapidcheck)
add_test(NAME compost_moteur_proprietes
  COMMAND compost_moteur_proprietes "${CMAKE_CURRENT_SOURCE_DIR}/../savoir")
set_tests_properties(compost_moteur_proprietes PROPERTIES ENVIRONMENT "RC_PARAMS=seed=20261201 max_success=300")

# Essais des lecteurs de corpus et du comptage (outils/donnees/tables.py essais) : des cas ecrits a la
# main, bibliotheque standard de Python, aucun corpus. Lances seulement si Python 3 est la : ni la
# compilation ni le moteur n'en dependent.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
  add_test(NAME compost_donnees
    COMMAND "${Python3_EXECUTABLE}" -I -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/../outils/donnees/tables.py" essais)
  # Etape CE1 (chaine 8) : chaque preset de la banque principale ne nomme que ce qui existe dans le plugin.
  add_test(NAME compost_repertoire
    COMMAND "${Python3_EXECUTABLE}" -I -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/../outils/donnees/repertoire.py" verifier)
endif()

# Releve pour l'oracle music21 (outils/donnees/oracle_music21.py verifier). Pas un test.
add_executable(compost_moteur_releve tests/releve.cpp)
target_link_libraries(compost_moteur_releve PRIVATE compost::moteur)

# Ligne de commande : recette en entree, fichiers MIDI, MusicXML et rapport en sortie (outils/cli/).
add_executable(compost_cli ../outils/cli/compost.cpp)
target_link_libraries(compost_cli PRIVATE compost::moteur)
target_compile_definitions(compost_cli PRIVATE COMPOST_SAVOIR_DEFAUT="${CMAKE_CURRENT_SOURCE_DIR}/../savoir")
set_target_properties(compost_cli PROPERTIES OUTPUT_NAME compost)
if(MSVC)
  target_compile_options(compost_cli PRIVATE /W4)
else()
  target_compile_options(compost_cli PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()

# Serveur MCP (outils/mcp/) : ses outils appellent la ligne de commande. Essais en bibliotheque standard de Python
# (compost_mcp), et de bout en bout par le SDK officiel s'il est installe (compost_mcp_sdk, saute sinon : code 77).
if(Python3_Interpreter_FOUND)
  add_test(NAME compost_mcp
    COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/../outils/mcp/essais.py" $<TARGET_FILE:compost_cli>)
  add_test(NAME compost_mcp_sdk
    COMMAND "${Python3_EXECUTABLE}" -X utf8 "${CMAKE_CURRENT_SOURCE_DIR}/../outils/mcp/essais_sdk.py" $<TARGET_FILE:compost_cli>)
  set_tests_properties(compost_mcp_sdk PROPERTIES SKIP_RETURN_CODE 77)
endif()

set_target_properties(compost_cli compost_moteur_tests compost_moteur_proprietes compost_moteur_releve PROPERTIES FOLDER "plugins/compost")

# Mesures de la melodie (chaine 6, etape AC ; regle 17) : tableau sur toutes les recettes, objectifs verifies.
add_executable(compost_moteur_mesures tests/mesures.cpp)
target_link_libraries(compost_moteur_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_mesures
  COMMAND compost_moteur_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures des progressions (chaine 6, etape AD ; regle 17) : cadences et reprises par style et par recette.
add_executable(compost_moteur_cadences tests/cadences.cpp)
target_link_libraries(compost_moteur_cadences PRIVATE compost::moteur)
add_test(NAME compost_moteur_cadences
  COMMAND compost_moteur_cadences "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)
# Mesures de la tension et de la forme (chaine 6, etape AE ; regle 17).
add_executable(compost_moteur_tension tests/tension.cpp)
target_link_libraries(compost_moteur_tension PRIVATE compost::moteur)
add_test(NAME compost_moteur_tension
  COMMAND compost_moteur_tension "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures des ornements d'accords (chaine 6, etape AF ; regle 17).
add_executable(compost_moteur_ornements tests/ornements.cpp)
target_link_libraries(compost_moteur_ornements PRIVATE compost::moteur)
add_test(NAME compost_moteur_ornements
  COMMAND compost_moteur_ornements "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures du ternaire, du swing, des reglages de la batterie et des jeux de basse (chaine 6, etape AG ; regle 17).
add_executable(compost_moteur_rythme tests/rythme.cpp)
target_link_libraries(compost_moteur_rythme PRIVATE compost::moteur)
add_test(NAME compost_moteur_rythme
  COMMAND compost_moteur_rythme "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures des grooves et de la grille rythmique commune (chaine 6, etape AH ; regle 17).
add_executable(compost_moteur_accents tests/accents.cpp)
target_link_libraries(compost_moteur_accents PRIVATE compost::moteur)
add_test(NAME compost_moteur_accents
  COMMAND compost_moteur_accents "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures de la modulation (chaine 6, etape AI ; regle 17) : entree, cadence du nouveau ton, retour au ton principal.
add_executable(compost_moteur_modulation tests/modulation.cpp)
target_link_libraries(compost_moteur_modulation PRIVATE compost::moteur)
add_test(NAME compost_moteur_modulation
  COMMAND compost_moteur_modulation "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures du critique visible (chaine 6, etape AJ ; regle 17) : remarques par role et par niveau, reparation conseillee.
add_executable(compost_moteur_critique tests/critique.cpp)
target_link_libraries(compost_moteur_critique PRIVATE compost::moteur)
add_test(NAME compost_moteur_critique
  COMMAND compost_moteur_critique "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures des messages de controle (chaine 6, etape AK ; regle 17) : ducking sur les kicks, courbes, densite des messages.
add_executable(compost_moteur_messages tests/messages.cpp)
target_link_libraries(compost_moteur_messages PRIVATE compost::moteur)
add_test(NAME compost_moteur_messages
  COMMAND compost_moteur_messages "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures de la batterie hors 4/4 (chaine 6, etape AL ; regle 17) : grille de la vraie mesure, temps 1, basse sur kick.
add_executable(compost_moteur_batterie_mesures tests/batterie_mesures.cpp)
target_link_libraries(compost_moteur_batterie_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_batterie_mesures
  COMMAND compost_moteur_batterie_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures du pitch bend de la melodie et des reperes de la forme (chaine 6, etape AM ; regle 17).
add_executable(compost_moteur_bend_mesures tests/bend_mesures.cpp)
target_link_libraries(compost_moteur_bend_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_bend_mesures
  COMMAND compost_moteur_bend_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures de la nappe (chaine 6, etape AN ; regle 17).
add_executable(compost_moteur_nappe_mesures tests/nappe_mesures.cpp)
target_link_libraries(compost_moteur_nappe_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_nappe_mesures
  COMMAND compost_moteur_nappe_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures des FX / Transitions (chaine 8, etape CF ; regle 17).
add_executable(compost_moteur_fx_mesures tests/fx_mesures.cpp)
target_link_libraries(compost_moteur_fx_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_fx_mesures
  COMMAND compost_moteur_fx_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" - --verifier)

# Mesures de la suite des FX (chaine 9, etape DB ; regle 17) : echo, coupure, descente de 808, balayage.
add_executable(compost_moteur_fx_suite_mesures tests/fx_suite_mesures.cpp)
target_link_libraries(compost_moteur_fx_suite_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_fx_suite_mesures
  COMMAND compost_moteur_fx_suite_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" - --verifier)

# Mesures du contrechant (chaine 6, etape AO ; regle 17).
add_executable(compost_moteur_contrechant_mesures tests/contrechant_mesures.cpp)
target_link_libraries(compost_moteur_contrechant_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_contrechant_mesures
  COMMAND compost_moteur_contrechant_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)

# Mesures des accordages (chaine 7, etape BH ; regle 17) : ecart au pur des tierces et quintes des accords, par accordage.
add_executable(compost_moteur_accordage_mesures tests/accordage_mesures.cpp)
target_link_libraries(compost_moteur_accordage_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_accordage_mesures
  COMMAND compost_moteur_accordage_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)
set_target_properties(compost_moteur_accordage_mesures PROPERTIES FOLDER "plugins/compost")

# Mesures des retouches faites dans Live (chaine 7, etape BE ; regle 17) : clips relus, accords reconnus, notes retrouvees.
add_executable(compost_moteur_retouche_mesures tests/retouche_mesures.cpp)
target_link_libraries(compost_moteur_retouche_mesures PRIVATE compost::moteur)
add_test(NAME compost_moteur_retouche_mesures
  COMMAND compost_moteur_retouche_mesures "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes" --verifier)
set_target_properties(compost_moteur_retouche_mesures PROPERTIES FOLDER "plugins/compost")

# Temoins musicaux (chaine 9, etape DT ; docs/METHODE.md, 4.1) : chaque recette du depot redonne, note a note, ce que
# garde recettes/temoins/. Orbiter et Cosmogony utilisent ce moteur : un changement de musique se voit avant la fusion.
add_executable(compost_moteur_temoins tests/temoins.cpp)
target_link_libraries(compost_moteur_temoins PRIVATE compost::moteur)
target_include_directories(compost_moteur_temoins SYSTEM PRIVATE "${choc_SOURCE_DIR}")
add_test(NAME compost_moteur_temoins
  COMMAND compost_moteur_temoins "${CMAKE_CURRENT_SOURCE_DIR}/../savoir" "${CMAKE_CURRENT_SOURCE_DIR}/../recettes")
set_target_properties(compost_moteur_temoins PROPERTIES FOLDER "plugins/compost")
