# Reglages propres a Courbes (inclus par cmake/DrozPlugin.cmake, variables cible / dir / dossier).

# Courbes envoie des CC MIDI : le VST3 doit declarer une sortie MIDI (le modele commun la laisse a FALSE).
# JUCE lit cette propriete au moment de generer : la changer ici suffit.
set_target_properties(${cible} PROPERTIES JUCE_NEEDS_MIDI_OUTPUT TRUE)

# v0.5 : Courbes heberge des plugins VST3 (comme Stride) : on les charge dedans et on mappe leurs reglages.
target_compile_definitions(${cible} PUBLIC JUCE_PLUGINHOST_VST3=1)
