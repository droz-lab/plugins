# Banc d'essai dans le navigateur : Compost et Humus, leurs vraies sources, compiles en WebAssembly. Voir LISEZMOI.md.
#   python3 tools/banc/construire.py
cmake_minimum_required(VERSION 3.25)
project(DrozBanc LANGUAGES C CXX)
if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "A compiler avec emcmake (tools/banc/construire.py le fait)")
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
get_filename_component(depot "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(ici "${CMAKE_CURRENT_SOURCE_DIR}")

# La version de JUCE et celle de choc sont celles des plugins : lues chez eux, jamais recopiees ici.
file(READ "${depot}/CMakeLists.txt" racine)
string(REGEX MATCH "juce-framework/JUCE\\.git[ \r\n]+GIT_TAG ([^ \r\n]+)" _ "${racine}")
set(juce_version "${CMAKE_MATCH_1}")
file(READ "${depot}/plugins/compost/moteur/CMakeLists.txt" moteur)
string(REGEX MATCH "Tracktion/choc\\.git[ \r\n]+GIT_TAG ([^ \r\n]+)" _ "${moteur}")
set(choc_version "${CMAKE_MATCH_1}")
if(NOT juce_version OR NOT choc_version)
  message(FATAL_ERROR "Version de JUCE ou de choc introuvable")
endif()
include(FetchContent)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG ${juce_version} GIT_SHALLOW TRUE SOURCE_SUBDIR aucun)
FetchContent_Declare(choc GIT_REPOSITORY https://github.com/Tracktion/choc.git GIT_TAG ${choc_version} SOURCE_SUBDIR aucun)
FetchContent_MakeAvailable(JUCE choc)
set(modules "${juce_SOURCE_DIR}/modules")

# -ffp-contract=off : le moteur de Compost calcule pareil partout (moteur/CMakeLists.txt).
add_compile_options(-O3 -msimd128 -fwasm-exceptions -ffp-contract=off -Wno-everything)
add_link_options(-O3 -fwasm-exceptions)
add_compile_definitions(
  NDEBUG=1 JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_STANDALONE_APPLICATION=0 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0
  JUCE_MODULE_AVAILABLE_juce_core=1 JUCE_MODULE_AVAILABLE_juce_events=1 JUCE_MODULE_AVAILABLE_juce_audio_basics=1
  JUCE_MODULE_AVAILABLE_juce_data_structures=1 JUCE_MODULE_AVAILABLE_juce_audio_processors_headless=1)
include_directories("${ici}/adaptation" "${modules}" "${depot}/libs/droz_dsp/include" "${depot}/libs/droz_live/include" "${depot}/plugins")

# JUCE, tel quel, sauf deux fichiers : les fils et les minuteries (adaptation/fils.cpp et minuterie.cpp disent pourquoi).
function(remplacer source cherche remplace sortie)
  file(READ "${source}" t)
  string(FIND "${t}" "${cherche}" trouve)
  if(trouve EQUAL -1)
    message(FATAL_ERROR "${source} : '${cherche}' introuvable, JUCE a change")
  endif()
  string(REPLACE "${cherche}" "${remplace}" t "${t}")
  file(CONFIGURE OUTPUT "${sortie}" CONTENT "${t}" @ONLY)
endfunction()
set(fabrique "${CMAKE_BINARY_DIR}/fabrique")
remplacer("${modules}/juce_core/juce_core.cpp" "\"threads/juce_Thread.cpp\"" "\"${ici}/adaptation/fils.cpp\"" "${fabrique}/coeur.cpp")
remplacer("${modules}/juce_events/juce_events.cpp" "\"timers/juce_Timer.cpp\"" "\"${ici}/adaptation/minuterie.cpp\"" "${fabrique}/evenements.cpp")
remplacer("${fabrique}/coeur.cpp" "#include \"native/juce_ThreadPriorities_native.h\"" "#include <emscripten.h>" "${fabrique}/coeur.cpp")
remplacer("${modules}/juce_data_structures/juce_data_structures.cpp" "#include \"app_properties/juce_PropertiesFile.cpp\"" "" "${fabrique}/donnees_juce.cpp")
remplacer("${fabrique}/donnees_juce.cpp" "#include \"app_properties/juce_ApplicationProperties.cpp\"" "" "${fabrique}/donnees_juce.cpp")
add_library(juce_banc STATIC
  "${fabrique}/coeur.cpp" "${fabrique}/evenements.cpp"
  "${modules}/juce_core/juce_core_CompilationTime.cpp"
  "${modules}/juce_audio_basics/juce_audio_basics.cpp"
  "${fabrique}/donnees_juce.cpp"
  "${modules}/juce_audio_processors_headless/juce_audio_processors_headless.cpp"
  "${ici}/adaptation/etat_apvts.cpp")
set_source_files_properties("${fabrique}/coeur.cpp" PROPERTIES INCLUDE_DIRECTORIES "${modules}/juce_core")
set_source_files_properties("${fabrique}/evenements.cpp" PROPERTIES INCLUDE_DIRECTORIES "${modules}/juce_events")

set_source_files_properties("${fabrique}/donnees_juce.cpp" PROPERTIES INCLUDE_DIRECTORIES "${modules}/juce_data_structures")

# La fenetre n'est pas du voyage : quand un plugin demande son PluginEditor.h, il recoit adaptation/PluginEditor.h.
set(calque "{ \"version\": 0, \"case-sensitive\": \"true\", \"roots\": [")
foreach(p compost humus)
  string(APPEND calque "{ \"name\": \"${depot}/plugins/${p}/src\", \"type\": \"directory\", \"contents\": [ { \"name\": \"PluginEditor.h\", \"type\": \"file\", \"external-contents\": \"${ici}/adaptation/PluginEditor.h\" } ] },")
endforeach()
string(REGEX REPLACE ",$" "] }" calque "${calque}")
file(WRITE "${fabrique}/calque.yaml" "${calque}")

function(plugin nom dossier)
  file(READ "${depot}/plugins/${dossier}/plugin.json" meta)
  string(JSON titre GET "${meta}" nom)
  string(JSON version GET "${meta}" version)
  add_library(${nom} STATIC ${ARGN})
  target_compile_options(${nom} PRIVATE -ivfsoverlay "${fabrique}/calque.yaml")
  target_compile_definitions(${nom} PRIVATE
    PluginProcessor=${nom}Processeur PluginEditor=${nom}Editeur createPluginFilter=creer${nom}
    JucePlugin_Name="${titre}" JucePlugin_VersionString="${version}" JucePlugin_IsSynth=1 JucePlugin_WantsMidiInput=1
    JucePlugin_ProducesMidiOutput=1 JucePlugin_IsMidiEffect=0 JucePlugin_Manufacturer="Droz" DROZ_PLUGIN_DOSSIER="${dossier}")
endfunction()

# Compost : le moteur, la base et la banque embarquees, le plugin. Les fichiers de la fenetre sont laisses de cote.
execute_process(COMMAND "${Python3_EXECUTABLE}" "${ici}/donnees.py" "${depot}/plugins/compost" "${fabrique}/donnees" COMMAND_ERROR_IS_FATAL ANY)
file(GLOB moteur_compost CONFIGURE_DEPENDS "${depot}/plugins/compost/moteur/src/*.cpp")
add_library(compost_moteur STATIC ${moteur_compost} "${fabrique}/donnees/CompostSavoir.cpp" "${fabrique}/donnees/CompostBanque.cpp")
target_include_directories(compost_moteur PUBLIC "${depot}/plugins/compost/moteur/include" "${choc_SOURCE_DIR}")
file(GLOB sources_compost CONFIGURE_DEPENDS "${depot}/plugins/compost/src/*.cpp")
foreach(f IN LISTS sources_compost)
  file(STRINGS "${f}" fenetre REGEX "#include \"(EditeurCommun|PluginEditor|Portee|BandeMacros)[.]h\"")
  if(fenetre AND NOT f MATCHES "/PluginProcessor[.]cpp$")
    list(REMOVE_ITEM sources_compost "${f}")
  endif()
endforeach()
list(FILTER sources_compost EXCLUDE REGEX "/(Portee|PluginEditor)[.]cpp$")
plugin(Compost compost ${sources_compost})
target_include_directories(Compost PRIVATE "${fabrique}/donnees")
target_link_libraries(Compost PUBLIC compost_moteur)

# Humus et les kits de la Drum Machine de Zomban.
set(tambours "${depot}/plugins/drum-machine/src/moteur")
file(GLOB sources_live CONFIGURE_DEPENDS "${depot}/libs/droz_live/src/*.cpp")
plugin(Humus humus "${depot}/plugins/humus/src/PluginProcessor.cpp" "${depot}/plugins/humus/src/frappes/Batterie.cpp"
  "${depot}/plugins/humus/src/frappes/Fx.cpp" "${tambours}/Voix.cpp" "${tambours}/Moteur.cpp" "${tambours}/Usine.cpp" ${sources_live})
target_include_directories(Humus PUBLIC "${tambours}")

add_executable(banc pont.cpp)
target_compile_options(banc PRIVATE -ivfsoverlay "${fabrique}/calque.yaml")
target_compile_definitions(banc PRIVATE JucePlugin_Name="Banc")
target_link_libraries(banc PRIVATE Compost Humus juce_banc)
target_link_options(banc PRIVATE $<$<BOOL:${PROFIL}>:--profiling-funcs>
  -sMODULARIZE=1 -sEXPORT_NAME=creerBanc -sENVIRONMENT=web,worker,node -sALLOW_MEMORY_GROWTH=1 -sINITIAL_MEMORY=128MB
  -sSTACK_SIZE=8MB -sEXPORTED_RUNTIME_METHODS=ccall,cwrap,HEAPF32,UTF8ToString -sINCOMING_MODULE_JS_API=wasmBinary)
