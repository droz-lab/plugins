# Droz Biocycles FX : les sources de Biocycles (plugins/courbes/src), compilees en effet (entree audio).
# Inclus par cmake/DrozPlugin.cmake (variables cible / dir / dossier). Ce dossier n'a pas de src/ a lui :
# toute correction de Biocycles profite aux deux plugins.

get_filename_component(_biocycles "${dir}/../courbes/src" ABSOLUTE)
file(GLOB_RECURSE _sources_biocycles CONFIGURE_DEPENDS "${_biocycles}/*.cpp" "${_biocycles}/*.h")
target_sources(${cible} PRIVATE ${_sources_biocycles})
target_include_directories(${cible} PRIVATE "${_biocycles}")
target_compile_definitions(${cible} PUBLIC BIOCYCLES_FX=1)

# Comme Biocycles : sortie MIDI (CC des courbes) et entree MIDI (depart "Note", notes vers la chaine).
set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE JUCE_NEEDS_MIDI_INPUT TRUE)

# Il heberge des plugins VST3, comme Biocycles.
target_compile_definitions(${cible} PUBLIC JUCE_PLUGINHOST_VST3=1)
