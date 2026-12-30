#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
// Monter ce numero a chaque changement de format de l'etat, et gerer l'ancien dans setStateInformation.
// 1 : volume seul (0.1.0). 2 : les reglages de la voix (0.2.0), ajoutes avec leur valeur par defaut.
// 3 : couche B, grave, bruit, filtre 2, routage, macros, page montree (0.3.0), ajoutes avec une valeur neutre.
// 4 : un seul ecran (0.3.1). Plus de page montree ; la fenetre a change de proportions, la taille gardee par un
//     etat plus ancien est oubliee.
// 5 : le mouvement (0.4.0) : trois Ondes, huit liens, Hauteur. Le Mouvement d'avant devient des Ondes et des liens
//     (`convertirMouvement`). La fenetre a encore grandi, meme regle qu'au 4.
constexpr int stateVersion = 5;

juce::String texte (const char* utf8) { return juce::String::fromUTF8 (utf8); }
}

PluginProcessor::PluginProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ETAT", createLayout())
{
    const auto lire = [this] (const char* id) { return apvts.getRawParameterValue (id); };
    lu = { lire ("volume"), lire ("a_forme"), lire ("a_epaisseur"), lire ("f1_coupure"), lire ("f1_resonance"),
           lire ("f1_env"), lire ("duree"), lire ("saturation"), lire ("role"), lire ("geste"), lire ("f1_type"),
           lire ("glisse"), lire ("glisse_mode"), lire ("accent"), lire ("f1_suivi"), lire ("a_phase"),
           lire ("a_moteur"), lire ("a_niveau"), lire ("a_octave"), lire ("a_accord"), lire ("a_fin"),
           lire ("b_moteur"), lire ("b_forme"), lire ("b_epaisseur"), lire ("b_niveau"), lire ("b_octave"),
           lire ("b_accord"), lire ("b_fin"),
           lire ("grave"), lire ("grave_octave"), lire ("grave_forme"), lire ("bruit"), lire ("bruit_couleur"),
           lire ("f2_type"), lire ("f2_coupure"), lire ("f2_resonance"), lire ("f2_env"), lire ("f2_suivi"), lire ("routage"),
           lire ("m_energie"), lire ("m_souffle"), lire ("m_eclat"), lire ("m_timbre"), lire ("m_epaisseur"),
           lire ("m_mouvement"), lire ("m_espace"), lire ("hauteur"), {}, {} };
    for (int i = 0; i < humus::nombreDOndes; ++i)
    {
        const auto id = "o" + juce::String (i + 1) + "_";
        const auto lireOnde = [&] (const char* suffixe) { return apvts.getRawParameterValue (id + suffixe); };
        lu.ondes[i] = { lireOnde ("forme"), lireOnde ("calage"), lireOnde ("pas"), lireOnde ("hz"), lireOnde ("depart") };
    }
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto id = "l" + juce::String (i + 1) + "_";
        lu.liens[i] = { apvts.getRawParameterValue (id + "source"), apvts.getRawParameterValue (id + "cible"), apvts.getRawParameterValue (id + "dose") };
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout PluginProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Les identifiants et leur numero de version (1) ne changent JAMAIS apres une sortie : les projets et les
    // automations des DAW en dependent. Le libelle, lui, peut changer (il changera avec le theme, palier 5).
    // Un nouveau parametre s'ajoute en fin de liste. Prefixes : a_ et b_ = les deux couches, f1_ et f2_ = les deux
    // filtres, m_ = les macros.
    const auto pourcent = [&layout] (const char* id, const char* nom, float defaut) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom), juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), defaut,
            juce::AudioParameterFloatAttributes().withLabel ("%")));
    };
    const auto choix = [&layout] (const char* id, const char* nom, const juce::StringArray& liste, int defaut = 0) {
        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, texte (nom), liste, defaut));
    };
    // Coupure : echelle logarithmique, une octave prend la meme course partout.
    const auto coupure = [&layout] (const char* id, const char* nom, float defaut) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 },
            texte (nom),
            juce::NormalisableRange<float> (
                20.0f, 20000.0f,
                [] (float debut, float fin, float n) { return debut * std::pow (fin / debut, n); },
                [] (float debut, float fin, float v) { return std::log (v / debut) / std::log (fin / debut); },
                [] (float debut, float fin, float v) { return juce::jlimit (debut, fin, v); }),
            defaut,
            juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
                [] (float v, int) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) : juce::String (v / 1000.0f, 2) + " k"; })));
    };
    const auto etendue = [&layout] (const char* id, const char* nom, float bas, float haut, float pas, float defaut, const char* unite) {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, texte (nom), juce::NormalisableRange<float> (bas, haut, pas), defaut,
            juce::AudioParameterFloatAttributes().withLabel (texte (unite))));
    };

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 },
        "Volume",
        juce::NormalisableRange<float> (-60.0f, 0.0f, 0.01f),
        -6.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    pourcent ("a_forme", "Forme", 0.0f);
    pourcent ("a_epaisseur", "Épaisseur", 0.0f);
    coupure ("f1_coupure", "Coupure", 300.0f);
    pourcent ("f1_resonance", "Résonance", 25.0f);
    pourcent ("f1_env", "Balayage", 55.0f);
    pourcent ("duree", "Durée", 50.0f);
    pourcent ("saturation", "Saturation", 20.0f);

    choix ("role", "Rôle", { "Basse", "Libre", texte ("Mélodie"), "Nappe" });
    choix ("geste", "Geste", { texte ("Frappé"), texte ("Pincé"), texte ("Soufflé"), texte ("Frotté"), "Tenu" });
    choix ("f1_type", "Filtre", { texte ("Échelle 24 dB"), "Passe-bas 12 dB", "Passe-bande", "Passe-haut" });
    {
        juce::NormalisableRange<float> plage (0.0f, 1000.0f, 1.0f);
        plage.setSkewForCentre (150.0f);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { "glisse", 1 }, texte ("Glissé"), plage, 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("ms")));
    }
    choix ("glisse_mode", "Quand glisser", { texte ("Notes liées"), "Toujours" });
    pourcent ("accent", "Accent", 50.0f);
    pourcent ("f1_suivi", "Suivi", 50.0f);
    choix ("a_phase", "Départ d'onde", { texte ("Remis à zéro"), "Libre" });

    // 0.3.0 : chaque nouveau reglage a une valeur par defaut qui ne change pas le son d'un projet de la 0.2.0.
    const juce::StringArray moteurs { "Analogique", "Table Harmoniques", "Table Voyelles", texte ("Table Résonance"), "Table Creuse",
                                      "FM douce", "FM creuse", "FM cloche" };
    const juce::StringArray octaves { "-2", "-1", "0", "+1", "+2" };
    const juce::StringArray filtres { texte ("Échelle 24 dB"), "Passe-bas 12 dB", "Passe-bande", "Passe-haut" };
    choix ("a_moteur", "Moteur A", moteurs);
    pourcent ("a_niveau", "Niveau A", 100.0f);
    choix ("a_octave", "Octave A", octaves, 2);
    etendue ("a_accord", "Accord A", -12.0f, 12.0f, 1.0f, 0.0f, "demi-tons");
    etendue ("a_fin", "Fin A", -50.0f, 50.0f, 0.1f, 0.0f, "cents");
    choix ("b_moteur", "Moteur B", moteurs);
    pourcent ("b_forme", "Forme B", 0.0f);
    pourcent ("b_epaisseur", "Épaisseur B", 0.0f);
    pourcent ("b_niveau", "Niveau B", 0.0f);
    choix ("b_octave", "Octave B", octaves, 2);
    etendue ("b_accord", "Accord B", -12.0f, 12.0f, 1.0f, 0.0f, "demi-tons");
    etendue ("b_fin", "Fin B", -50.0f, 50.0f, 0.1f, 0.0f, "cents");
    pourcent ("grave", "Grave", 0.0f);
    choix ("grave_octave", "Octave du grave", { "Une octave dessous", "Deux octaves dessous" });
    choix ("grave_forme", "Forme du grave", { "Son pur", texte ("Carré") });
    pourcent ("bruit", "Bruit", 0.0f);
    pourcent ("bruit_couleur", "Couleur du bruit", 50.0f);
    choix ("f2_type", "Filtre 2", filtres, 1);
    coupure ("f2_coupure", "Coupure 2", 2000.0f);
    pourcent ("f2_resonance", "Résonance 2", 25.0f);
    pourcent ("f2_env", "Balayage 2", 0.0f);
    pourcent ("f2_suivi", "Suivi 2", 50.0f);
    choix ("routage", "Routage", { "Filtre 1 seul", texte ("En série"), texte ("En parallèle"), texte ("Séparés") });
    pourcent ("m_energie", "Énergie", 100.0f);
    pourcent ("m_souffle", "Souffle", 100.0f);
    pourcent ("m_eclat", "Éclat", 50.0f);
    pourcent ("m_timbre", "Timbre", 50.0f);
    pourcent ("m_epaisseur", "Épaisseur en plus", 0.0f);
    pourcent ("m_mouvement", "Mouvement", 100.0f); // 0 jusqu'a la 0.3.1 : sans lien, 100 ne change rien au son
    pourcent ("m_espace", "Espace", 50.0f);

    // 0.4.0 : le mouvement. La source et la cible d'un lien sont des nombres a plage large (0 a 15, 0 a 63) : une
    // source ou une cible ajoutee plus tard ne decalera pas les automations.
    etendue ("hauteur", "Hauteur", -12.0f, 12.0f, 0.01f, 0.0f, "demi-tons");
    static const int pasDeDepart[humus::nombreDOndes] = { 3, 6, 12 }; // une mesure, une noire, une double croche
    for (int i = 0; i < humus::nombreDOndes; ++i)
    {
        const auto id = "o" + juce::String (i + 1) + "_";
        const auto nom = " " + juce::String (i + 1);
        const auto choixOnde = [&] (const char* suffixe, const char* debut, const juce::StringArray& liste, int defaut) {
            layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id + suffixe, 1 }, texte (debut) + nom, liste, defaut));
        };
        choixOnde ("forme", "Forme Onde", { "Sinus", "Rampe", texte ("Carré"), "Hasard", texte ("Dérive") }, 0);
        choixOnde ("calage", "Calage Onde", { "Tempo", "Libre" }, 0);
        choixOnde ("pas", "Vitesse Onde",
                   { "8 mesures", "4 mesures", "2 mesures", "1 mesure", "1/2", texte ("1/4 pointée"), "1/4", texte ("1/8 pointée"), "1/4 triolet",
                     "1/8", texte ("1/16 pointée"), "1/8 triolet", "1/16", "1/16 triolet", "1/32" },
                   pasDeDepart[i]);
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id + "hz", 1 },
            "Vitesse libre Onde" + nom,
            juce::NormalisableRange<float> (
                0.02f, 40.0f,
                [] (float debut, float fin, float n) { return debut * std::pow (fin / debut, n); },
                [] (float debut, float fin, float v) { return std::log (v / debut) / std::log (fin / debut); },
                [] (float debut, float fin, float v) { return juce::jlimit (debut, fin, v); }),
            1.0f,
            juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction (
                [] (float v, int) { return juce::String (v, v < 10.0f ? 2 : 1); })));
        choixOnde ("depart", "Départ Onde", { "Continu", texte ("À la note") }, 0);
    }
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto id = "l" + juce::String (i + 1) + "_";
        const auto nom = "Lien " + juce::String (i + 1);
        // Pas d'automation : on ne rebranche pas un lien depuis une courbe. La dose, elle, s'automatise.
        const auto fixe = juce::AudioParameterIntAttributes().withAutomatable (false);
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id + "source", 1 }, nom + " source", 0, 15, 0, fixe));
        layout.add (std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id + "cible", 1 }, nom + " cible", 0, 63, 0, fixe));
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id + "dose", 1 }, nom + " dose", juce::NormalisableRange<float> (-100.0f, 100.0f, 0.01f, 0.5f, true), 0.0f,
            juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction (
                [] (float v, int) { return juce::String (v, std::abs (v) < 10.0f ? 2 : 1); })));
    }

    return layout;
}

humus::Reglages PluginProcessor::lireReglages() const noexcept
{
    const auto rang = [] (const std::atomic<float>* p) { return juce::roundToInt (p->load()); };
    const auto pourcent = [] (const std::atomic<float>* p) { return p->load() * 0.01f; };
    humus::Reglages r;
    r.a = { juce::jlimit (0, humus::nombreDeMoteurs - 1, rang (lu.moteurA)), pourcent (lu.formeA), pourcent (lu.epaisseurA),
            pourcent (lu.niveauA), rang (lu.octaveA) - 2, lu.accordA->load(), lu.finA->load() };
    r.b = { juce::jlimit (0, humus::nombreDeMoteurs - 1, rang (lu.moteurB)), pourcent (lu.formeB), pourcent (lu.epaisseurB),
            pourcent (lu.niveauB), rang (lu.octaveB) - 2, lu.accordB->load(), lu.finB->load() };
    r.grave = pourcent (lu.grave);
    r.graveOctaves = rang (lu.graveOctave) + 1;
    r.graveCarre = rang (lu.graveForme) == 1;
    r.bruit = pourcent (lu.bruit);
    r.bruitCouleur = pourcent (lu.bruitCouleur);
    r.f1 = { static_cast<humus::TypeFiltre> (juce::jlimit (0, 3, rang (lu.filtre1))), lu.coupure1->load(), pourcent (lu.resonance1),
             pourcent (lu.balayage1), pourcent (lu.suivi1) };
    r.f2 = { static_cast<humus::TypeFiltre> (juce::jlimit (0, 3, rang (lu.filtre2))), lu.coupure2->load(), pourcent (lu.resonance2),
             pourcent (lu.balayage2), pourcent (lu.suivi2) };
    r.routage = static_cast<humus::Routage> (juce::jlimit (0, 3, rang (lu.routage)));
    r.duree = pourcent (lu.duree);
    r.saturation = pourcent (lu.saturation);
    r.glisse = lu.glisse->load() * 0.001f;
    r.accent = pourcent (lu.accent);
    r.role = static_cast<humus::Role> (juce::jlimit (0, 3, rang (lu.role)));
    r.geste = static_cast<humus::Geste> (juce::jlimit (0, 4, rang (lu.geste)));
    r.modeGlisse = rang (lu.modeGlisse) == 0 ? humus::ModeGlisse::liees : humus::ModeGlisse::toujours;
    r.phaseZero = rang (lu.phase) == 0;
    r.energie = pourcent (lu.energie);
    r.souffle = pourcent (lu.souffle);
    r.eclat = pourcent (lu.eclat);
    r.timbre = pourcent (lu.timbre);
    r.epaisseur = pourcent (lu.epaisseur);
    r.mouvement = pourcent (lu.mouvement);
    r.espace = pourcent (lu.espace);
    r.hauteur = lu.hauteur->load();
    for (size_t i = 0; i < r.ondes.size(); ++i)
    {
        const auto& o = lu.ondes[i];
        r.ondes[i] = { static_cast<humus::FormeOnde> (juce::jlimit (0, 4, rang (o.forme))), rang (o.calage) == 0,
                       juce::jlimit (0, humus::nombreDePas - 1, rang (o.pas)), o.hertz->load(), rang (o.depart) == 1 };
    }
    for (size_t i = 0; i < r.liens.size(); ++i)
        r.liens[i] = { rang (lu.liens[i].source), rang (lu.liens[i].cible), pourcent (lu.liens[i].dose) };
    return r;
}

void PluginProcessor::lireTransport() noexcept
{
    // Tout peut manquer : la tete de lecture, le tempo, la position (docs/METHODE.md, 5.5).
    double bpm = 0.0, noires = 0.0;
    bool lecture = false;
    if (auto* tete = getPlayHead())
        if (const auto info = tete->getPosition())
        {
            bpm = info->getBpm().orFallback (0.0);
            if (const auto ppq = info->getPpqPosition())
            {
                noires = *ppq;
                lecture = info->getIsPlaying();
            }
        }
    moteur.transport (bpm, noires, lecture);
}

void PluginProcessor::prepareToPlay (double sampleRate, int)
{
    moteur.preparer (sampleRate);
    moteur.regler (lireReglages());
    volume.reset (sampleRate, 20.0f);
    volume.snap (droz::dbToGain (lu.volume->load(), -60.0f));
    niveauSortie = 0.0f;
    voixActives = 0;
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // Instrument : pas d'entree audio, sortie mono ou stereo.
    const auto out = layouts.getMainOutputChannelSet();
    return layouts.getMainInputChannelSet().isDisabled()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();
    if (numChannels == 0)
        return;

    moteur.regler (lireReglages());
    lireTransport();
    volume.setTarget (droz::dbToGain (lu.volume->load(), -60.0f));

    // Le son se calcule par tranches entre deux messages MIDI : chaque note part a l'echantillon pres, quelle que
    // soit la taille du bloc (l'export sonne comme l'ecoute). Sortie mono : la demi-somme des deux canaux.
    float* gauche = buffer.getWritePointer (0);
    float* droite = numChannels > 1 ? buffer.getWritePointer (1) : nullptr;
    float crete = 0.0f;
    int position = 0;
    const auto rendre = [&] (int fin)
    {
        constexpr int tranche = 128;
        float g[tranche], d[tranche];
        while (position < fin)
        {
            const int n = juce::jmin (tranche, fin - position);
            moteur.rendre (g, d, n);
            for (int i = 0; i < n; ++i)
            {
                const float v = volume.next();
                if (droite != nullptr)
                {
                    gauche[position + i] = g[i] * v;
                    droite[position + i] = d[i] * v;
                }
                else
                    gauche[position + i] = 0.5f * (g[i] + d[i]) * v;
                crete = juce::jmax (crete, std::abs (g[i] * v), std::abs (d[i] * v));
            }
            position += n;
        }
    };

    for (const auto meta : midi)
    {
        rendre (juce::jlimit (position, numSamples, meta.samplePosition));
        if (meta.numBytes > 3)
            continue; // SysEx : rien pour nous, et le lire en juce::MidiMessage allouerait
        const auto message = meta.getMessage();
        if (message.isNoteOn())
            moteur.noteOn (message.getNoteNumber(), message.getFloatVelocity());
        else if (message.isNoteOff())
            moteur.noteOff (message.getNoteNumber());
        else if (message.isController())
            moteur.controleur (message.getControllerNumber(), message.getControllerValue()); // macros, RPN, CC 120, 121, 123
        else if (message.isChannelPressure())
            moteur.pression (static_cast<float> (message.getChannelPressureValue()) / 127.0f);
        else if (message.isPitchWheel())
            moteur.hauteurMolette (static_cast<float> (message.getPitchWheelValue() - 8192) / 8192.0f);
    }
    rendre (numSamples);

    for (int ch = 2; ch < numChannels; ++ch)
        buffer.clear (ch, 0, numSamples);

    niveauSortie.store (crete, std::memory_order_relaxed);
    voixActives.store (moteur.voixActives(), std::memory_order_relaxed);
    for (int i = 0; i < humus::nombreDeSources; ++i)
        sources[(size_t) i].store (moteur.valeurSource (i), std::memory_order_relaxed);
    for (int i = 0; i < humus::nombreDeCibles; ++i)
        mouvements[(size_t) i].store (moteur.mouvementDe (i), std::memory_order_relaxed);
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("version_etat", stateVersion, nullptr);
    state.setProperty ("largeur", editorWidth.load(), nullptr);
    state.setProperty ("hauteur", editorHeight.load(), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return; // etat illisible : on garde les reglages courants plutot que de planter

    auto state = juce::ValueTree::fromXml (*xml);
    // Etats de la 0.1.0 (version 1, le volume seul) et de la 0.2.0 (version 2, la voix) : rien a convertir, les
    // reglages absents gardent leur valeur par defaut, choisie pour ne pas changer le son. La fenetre de la 0.1.0
    // etait plus petite que le minimum actuel.
    // Jusqu'a la 0.3.1 la fenetre etait plus petite et d'autres proportions : sa taille gardee ne vaut plus, la
    // fenetre reprend sa taille de premiere ouverture (0 = a choisir par l'editeur).
    // Zero : la fenetre n'avait jamais ete ouverte quand l'etat a ete ecrit.
    const int version = static_cast<int> (state.getProperty ("version_etat", 1));
    const bool tailleValable = version >= 5
                               && static_cast<int> (state.getProperty ("largeur", 0)) > 0
                               && static_cast<int> (state.getProperty ("hauteur", 0)) > 0;
    editorWidth = tailleValable ? juce::jlimit (900, 2400, static_cast<int> (state.getProperty ("largeur"))) : 0;
    editorHeight = tailleValable ? juce::jlimit (660, 1760, static_cast<int> (state.getProperty ("hauteur"))) : 0;
    // Un etat plus ancien ne porte pas les reglages ajoutes depuis : `replaceState` leur laisserait leur valeur
    // du moment. Ils reprennent leur valeur par defaut, choisie pour ne pas changer le son.
    juce::StringArray presents;
    for (const auto& enfant : state)
        presents.add (enfant.getProperty ("id").toString());
    apvts.replaceState (state);
    for (auto* parametre : getParameters())
        if (auto* avecId = dynamic_cast<juce::RangedAudioParameter*> (parametre))
            if (! presents.contains (avecId->getParameterID()))
                avecId->setValueNotifyingHost (avecId->getDefaultValue());
    if (version < 5)
        convertirMouvement (presents.contains ("m_mouvement"));
}

void PluginProcessor::poser (const juce::String& id, float valeur)
{
    if (auto* parametre = apvts.getParameter (id))
        parametre->setValueNotifyingHost (parametre->convertTo0to1 (valeur));
}

/** Avant la 0.4.0, Mouvement faisait onduler la Forme, les filtres et la hauteur a des vitesses fixes. Un projet qui
    s'en servait garde son son : trois Ondes libres, quatre liens. Sinon, pas de lien et Mouvement a 100 %. */
void PluginProcessor::convertirMouvement (bool present)
{
    if (! present || lu.mouvement->load() <= 0.0f)
    {
        poser ("m_mouvement", 100.0f);
        return;
    }
    const auto ondes = humus::ondesDOrigine();
    const auto liens = humus::liensDOrigine();
    for (int i = 0; i < humus::nombreDOndes; ++i)
    {
        const auto id = "o" + juce::String (i + 1) + "_";
        poser (id + "calage", 1.0f);
        poser (id + "hz", ondes[(size_t) i].hertz);
    }
    for (int i = 0; i < humus::nombreDeLiens; ++i)
    {
        const auto id = "l" + juce::String (i + 1) + "_";
        poser (id + "source", (float) liens[(size_t) i].source);
        poser (id + "cible", (float) liens[(size_t) i].cible);
        poser (id + "dose", 100.0f * liens[(size_t) i].dose);
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}
