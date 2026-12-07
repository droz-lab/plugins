# Plugin importe de la suite CCB (yoy) : son code est garde tel quel, copie du depot CCB.
# Ce fichier remplace le CMakeLists.txt de CCB dans la chaine Droz : il compile les memes sources dans la
# cible ${cible} (sans les cibles ccb_* de shared/, dont les noms sont les memes dans les trois plugins CCB).
set(ccb_racine "${CMAKE_CURRENT_LIST_DIR}")
set(ccb_src "${ccb_racine}/plugins/CCBRack/src")
file(GLOB_RECURSE ccb_sources CONFIGURE_DEPENDS "${ccb_racine}/shared/*.cpp" "${ccb_src}/*.cpp")
target_sources(${cible} PRIVATE ${ccb_sources})
target_include_directories(${cible} PRIVATE "${ccb_racine}/shared" "${ccb_src}")
juce_add_binary_data(${cible}_polices_ccb
  NAMESPACE ccb_binary
  SOURCES
    "${ccb_racine}/shared/ui/fonts/ChakraPetch-SemiBold.ttf"
    "${ccb_racine}/shared/ui/fonts/ShareTechMono-Regular.ttf")
set_target_properties(${cible}_polices_ccb PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(${cible} PRIVATE ${cible}_polices_ccb)
target_include_directories(${cible} PRIVATE "${ccb_racine}/shared/shaper")
set_target_properties(${cible} PROPERTIES JUCE_EDITOR_WANTS_KEYBOARD_FOCUS TRUE) # raccourcis clavier du Rack
