# Reglages propres a Compost (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Generateur MIDI : le VST3 doit declarer une sortie MIDI (docs/PIEGES.md, MIDI).
set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE)

# Moteur de theorie (palier 1) : bibliotheque sans JUCE, liee au plugin (palier 2). Ses tests tournent ici.
add_subdirectory("${dir}/moteur" "${CMAKE_BINARY_DIR}/compost_moteur")
set_target_properties(compost_moteur PROPERTIES POSITION_INDEPENDENT_CODE ON) # lie dans le VST3, une bibliotheque partagee
target_link_libraries(${cible} PRIVATE compost::moteur)

# Base de connaissances embarquee (paliers/PALIER-2.md, etape 1) : les fichiers JSON de savoir/ dans le binaire, lus
# en memoire par le meme chargeur que la ligne de commande (src/Savoir.cpp). juce_add_binary_data ne garde que le nom
# du fichier, sans son dossier : on verifie qu'aucun nom ne revient deux fois, et on ecrit a cote la table des noms
# relatifs a la base ("modes/fx.json") que le chargeur attend.
file(GLOB_RECURSE compost_savoir CONFIGURE_DEPENDS "${dir}/savoir/*.json")
list(SORT compost_savoir)
set(compost_savoir_noms "")
set(compost_savoir_vus "")
foreach(f IN LISTS compost_savoir)
  file(RELATIVE_PATH relatif "${dir}/savoir" "${f}")
  get_filename_component(court "${f}" NAME)
  if(court IN_LIST compost_savoir_vus)
    message(FATAL_ERROR "savoir/ : deux fichiers s'appellent ${court} ; juce_add_binary_data ne les distingue pas, renommer l'un")
  endif()
  list(APPEND compost_savoir_vus "${court}")
  string(APPEND compost_savoir_noms "    { \"${relatif}\", \"${court}\" },\n")
endforeach()
juce_add_binary_data(${cible}_savoir NAMESPACE CompostSavoir HEADER_NAME CompostSavoir.h SOURCES ${compost_savoir})
set_target_properties(${cible}_savoir PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/compost_savoir/CompostSavoirNoms.h" CONTENT "// Fabrique par plugins/compost/plugin.cmake : nom relatif a la base, nom du fichier embarque.
#pragma once
static constexpr const char* compostSavoirNoms[][2] = {
${compost_savoir_noms}};
" @ONLY)
target_include_directories(${cible} PRIVATE "${CMAKE_BINARY_DIR}/compost_savoir")
target_link_libraries(${cible} PRIVATE ${cible}_savoir)

# Tests du plugin entier : note-off, taille de bloc, arret, saut, chef et pupitre, base embarquee.
add_executable(${cible}_routage_tests "${dir}/tests/routage_tests.cpp")
target_link_libraries(${cible}_routage_tests PRIVATE ${cible} droz::dsp compost::moteur)
target_compile_definitions(${cible}_routage_tests PRIVATE
  COMPOST_SAVOIR_DISQUE="${dir}/savoir" COMPOST_RECETTES="${dir}/recettes" COMPOST_TESTS="${dir}/tests"
  COMPOST_CLI="$<TARGET_FILE:compost_cli>")
add_dependencies(${cible}_routage_tests compost_cli) # le test du chef lance la vraie ligne de commande
target_compile_definitions(${cible}_routage_tests PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_routage_tests PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES>)
set_target_properties(${cible}_routage_tests PROPERTIES FOLDER "plugins/${dossier}")
add_test(NAME ${dossier}_routage COMMAND ${cible}_routage_tests)
# Le script du device Max (m4l/cases.js, copie dans Compost.maxpat par build.py) : essai sans Live, si node est la.
find_program(COMPOST_NODE node)
if(COMPOST_NODE)
  add_test(NAME ${dossier}_device_max COMMAND ${COMPOST_NODE} "${dir}/tests/cases_test.mjs")
endif()
# La Table du chef porte les lignes des roles (etape N, environ 27 Ko) et les fonctions de test en gardent beaucoup sur
# la pile : 8 Mo pour le fil principal des tests sous Windows (1 Mo par defaut ; Linux et Mac en ont deja 8).
if(MSVC)
  target_link_options(${cible}_routage_tests PRIVATE "/STACK:8388608")
endif()

# Police de notation SMuFL (etape B des retours d'ecoute, portee du cycle) : Leland 0.77 de MuseScore, SIL OFL 1.1
# (notation/Leland-OFL.txt), embarquee telle quelle, sans modification. Paquet npm @vexflow-fonts/leland 1.0.1,
# fichier d'origine https://github.com/MuseScoreFonts/Leland ; sha256 dans notation/LISEZMOI.md.
juce_add_binary_data(${cible}_notation NAMESPACE CompostNotation HEADER_NAME CompostNotation.h
  SOURCES "${dir}/notation/Leland.otf")
set_target_properties(${cible}_notation PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE ${cible}_notation)

# Etape EA : le sol, la gaine aux huit spores et les graines (domaine public, sources dans images/LISEZMOI.md).
juce_add_binary_data(${cible}_images NAMESPACE CompostImages HEADER_NAME CompostImages.h
  SOURCES "${dir}/images/asque.png" "${dir}/images/spores.png" "${dir}/images/graines.png" "${dir}/images/sol.jpg")
set_target_properties(${cible}_images PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE ${cible}_images)

# Etape CE2 (CHAINE-8.md, R4 ; reponse 5 a de Fx) : le repertoire de la banque principale reste dans recettes/banque/ et
# s'embarque a part de la base (src/Banque.cpp le lit ; le chargeur de savoir/ n'en sait rien).
juce_add_binary_data(${cible}_banque NAMESPACE CompostBanque HEADER_NAME CompostBanque.h
  SOURCES "${dir}/recettes/banque/repertoire.json")
set_target_properties(${cible}_banque PROPERTIES POSITION_INDEPENDENT_CODE ON FOLDER "plugins/${dossier}")
target_link_libraries(${cible} PRIVATE ${cible}_banque)

# Etape BC (CHAINE-7.md, question 1 a) : l'application autonome. Pas le format Standalone de JUCE (il demanderait de
# changer DROZ_FORMATS pour tous les plugins, et ajoute JucePlugin_Build_Standalone au code du VST3) : une application
# JUCE a nous, liee au meme code que le plugin (comme <cible>_outil), qui ouvre la meme fenetre et y ajoute le transport.
# Produit "Compost" (Compost.exe, Compost.app) dans <build>/Compost_artefacts/Application.
add_executable(${cible}_Application WIN32 MACOSX_BUNDLE "${dir}/app/Application.cpp" "${dir}/app/Transport.h" "${dir}/app/Fichiers.h")
target_link_libraries(${cible}_Application PRIVATE ${cible} droz::dsp droz::ui compost::moteur)
target_compile_definitions(${cible}_Application PRIVATE $<TARGET_PROPERTY:${cible},COMPILE_DEFINITIONS>)
target_include_directories(${cible}_Application PRIVATE $<TARGET_PROPERTY:${cible},INCLUDE_DIRECTORIES> "${dir}/app")
set_target_properties(${cible}_Application PROPERTIES
  OUTPUT_NAME "Compost"
  FOLDER "plugins/${dossier}"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/${cible}_artefacts/Application"
  MACOSX_BUNDLE_BUNDLE_NAME "Compost"
  MACOSX_BUNDLE_GUI_IDENTIFIER "com.droz.compost"
  MACOSX_BUNDLE_SHORT_VERSION_STRING "${version}"
  MACOSX_BUNDLE_BUNDLE_VERSION "${version}")
if(MSVC)
  target_link_options(${cible}_Application PRIVATE "/STACK:8388608") # la Table du chef sur la pile, comme les tests
endif()
target_include_directories(${cible}_routage_tests PRIVATE "${dir}/app") # tests du transport (Transport.h)
