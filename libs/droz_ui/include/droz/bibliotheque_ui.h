// Navigateur de la bibliotheque de presets (droz/bibliotheque.h), le meme dans tous les plugins Droz.
//   onglets Reglages / Motifs / Sons / Kits / A trier ; recherche ; sous-categorie ; etiquette ; ce plugin ou tous ;
//   liste (etoiles, nom, sous-categorie, plugin, etiquettes) ; Charger, Pre-ecouter, Enregistrer, Ranger, Renommer,
//   etoiles, Supprimer ; cadenas R M S ; pre-ecoute (presets::preecoute) ; glisser une ligne vers le DAW (.mid ou .droz),
//   deposer un .droz (range puis charge).
// Le plugin dit ce qu'il sait lire et ecrire (Client) ; le navigateur ne connait aucun format.
// Le plugin doit lier droz::live. Acces fichiers sur le fil de l'interface seulement.
#pragma once

#include <droz/bibliotheque.h>
#include <droz/ui.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <functional>
#include <memory>
#include <optional>

namespace droz::ui
{

//==============================================================================
// Reglages : des parametres de l'APVTS, en texte "p.<id>=<valeur>" (valeur reelle, lisible).
namespace presets
{
inline std::string ecrireParams (juce::AudioProcessorValueTreeState& etat, const std::vector<const char*>& ids)
{
    std::string s;
    for (const auto* id : ids)
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (etat.getParameter (id)))
            s += std::string ("p.") + id + "=" + juce::String (p->convertFrom0to1 (p->getValue()), 4).toStdString() + "\n";
    return s;
}

/** Applique les lignes "p.<id>=" connues (sur le fil de l'interface) ; rend le nombre de parametres changes. */
inline int appliquerParams (juce::AudioProcessorValueTreeState& etat, const std::string& contenu)
{
    int n = 0;
    for (const auto& ligne : juce::StringArray::fromLines (juce::String::fromUTF8 (contenu.c_str())))
    {
        if (! ligne.startsWith ("p."))
            continue;
        const auto id = ligne.fromFirstOccurrenceOf ("p.", false, false).upToFirstOccurrenceOf ("=", false, false);
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (etat.getParameter (id)))
        {
            const float v = ligne.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
            ++n;
        }
    }
    return n;
}

/** Une ligne "cle=valeur" d'un contenu (vide si absente). */
inline juce::String valeur (const std::string& contenu, const juce::String& cle)
{
    for (const auto& ligne : juce::StringArray::fromLines (juce::String::fromUTF8 (contenu.c_str())))
        if (ligne.startsWith (cle + "="))
            return ligne.fromFirstOccurrenceOf ("=", false, false);
    return {};
}

/** Base64 d'un bloc binaire (etat complet d'un plugin dans un kit ou une extension). */
inline std::string base64 (const void* data, size_t taille)
{
    return juce::MemoryBlock (data, taille).toBase64Encoding().toStdString();
}
inline juce::MemoryBlock debase64 (const std::string& texte)
{
    juce::MemoryBlock mb;
    mb.fromBase64Encoding (juce::String (texte));
    return mb;
}

//==============================================================================
// Pre-ecoute : le preset joue dans le plugin, l'etat d'avant est garde et revient a la fin (Echap, Fermer, Charger).
class Preecoute
{
public:
    void jouer (juce::AudioProcessor& proc, const droz::biblio::Preset& p, const std::function<void (const droz::biblio::Preset&)>& charger)
    {
        if (avant.getSize() == 0)
            proc.getStateInformation (avant);
        if (charger)
            charger (p);
    }
    void revenir (juce::AudioProcessor& proc)
    {
        if (avant.getSize() == 0)
            return;
        juce::MemoryBlock m;
        m.swapWith (avant);
        proc.setStateInformation (m.getData(), (int) m.getSize());
    }
    bool enCours() const noexcept { return avant.getSize() > 0; }

private:
    juce::MemoryBlock avant;
};

/** Le Client::preecouter d'un plugin : charge le preset par-dessus, puis rend l'etat d'avant. */
inline std::function<void (const std::optional<droz::biblio::Preset>&)> preecoute (juce::AudioProcessor& proc,
                                                                                   std::function<void (const droz::biblio::Preset&)> charger)
{
    auto e = std::make_shared<Preecoute>();
    return [&proc, e, charger] (const std::optional<droz::biblio::Preset>& p) {
        if (p)
            e->jouer (proc, *p, charger);
        else
            e->revenir (proc);
    };
}

//==============================================================================
// Glisser vers le DAW : les motifs en notes deviennent un .mid (une mesure de rythme ; une phrase rendue dans
// l'harmonie du moment, sur do sans contexte), le reste part en fichier .droz (a deposer dans un autre plugin Droz).
inline std::optional<juce::MidiFile> versMidi (const droz::biblio::Preset& p, const std::optional<droz::biblio::Contexte>& ctx = std::nullopt)
{
    constexpr int ppq = 960;
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent (500000), 0.0);
    double fin = 0.0;
    if (p.format == droz::biblio::format::rythme)
    {
        droz::biblio::Rythme r;
        if (! droz::biblio::lireRythme (p.contenu, r) || r.pistes.empty())
            return std::nullopt;
        seq.addEvent (juce::MidiMessage::timeSignatureMetaEvent (r.pasParTemps == 3 ? r.tempsParMesure * 3 : r.tempsParMesure,
                                                                 r.pasParTemps == 3 ? 8 : 4), 0.0);
        const double pas = (double) ppq / juce::jmax (1, r.pasParTemps);
        for (const auto& t : r.pistes)
        {
            if (t.note < 0 || t.note > 127)
                continue;
            for (size_t k = 0; k < t.velocites.size(); ++k)
                if (t.velocites[k] > 0)
                {
                    const double d = (double) k * pas;
                    seq.addEvent (juce::MidiMessage::noteOn (1, t.note, (juce::uint8) juce::jlimit (1, 127, (int) t.velocites[k])), d);
                    seq.addEvent (juce::MidiMessage::noteOff (1, t.note), d + pas * 0.5);
                    fin = juce::jmax (fin, (double) t.velocites.size() * pas);
                }
        }
    }
    else if (p.format == droz::biblio::format::phrase)
    {
        droz::biblio::Phrase ph;
        if (! droz::biblio::lirePhrase (p.contenu, ph) || ph.notes.empty())
            return std::nullopt;
        const double seize = ppq / 4.0;
        const auto notes = ctx ? droz::biblio::rendre (ph, *ctx, ph.lecture) : ph.notes;
        const int base = 60 + (ctx ? ctx->tonique : (ph.aContexte ? ph.contexte.tonique : 0));
        for (const auto& n : notes)
        {
            const int note = juce::jlimit (0, 127, base + n.hauteur);
            seq.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) juce::jlimit (1, 127, n.velocite)), n.debut * seize);
            seq.addEvent (juce::MidiMessage::noteOff (1, note), (n.debut + n.duree) * seize - 1.0);
        }
        fin = ph.longueur * seize;
    }
    else
        return std::nullopt;
    seq.updateMatchedPairs();
    seq.addEvent (juce::MidiMessage::endOfTrack(), juce::jmax (fin, seq.getEndTime()));
    juce::MidiFile f;
    f.setTicksPerQuarterNote (ppq);
    f.addTrack (seq);
    return f;
}

/** Le fichier a glisser hors du plugin (.mid si le preset est en notes, sinon .droz), dans le dossier temporaire. */
inline juce::File fichierAGlisser (const droz::biblio::Preset& p, const std::optional<droz::biblio::Contexte>& ctx = std::nullopt)
{
    auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Droz").getChildFile ("Glisser");
    dossier.createDirectory();
    auto nom = juce::File::createLegalFileName (juce::String::fromUTF8 (p.nom.c_str())).trim();
    if (nom.isEmpty())
        nom = "preset";
    if (auto m = versMidi (p, ctx))
    {
        auto f = dossier.getChildFile (nom + ".mid");
        f.deleteFile();
        juce::FileOutputStream out (f);
        if (out.openedOk() && m->writeTo (out))
            return f;
    }
    auto f = dossier.getChildFile (nom + ".droz");
    f.replaceWithText (juce::String::fromUTF8 (droz::biblio::ecrireTexte (p).c_str()), false, false, "\n");
    return f;
}
/** Un .mid depose : la piste la plus fournie devient une phrase (double-croches), rangee dans l'harmonie du moment. */
inline std::optional<droz::biblio::Phrase> depuisMidi (const juce::File& f, const droz::biblio::Contexte& ctx)
{
    juce::FileInputStream in (f);
    juce::MidiFile mf;
    if (! in.openedOk() || ! mf.readFrom (in))
        return std::nullopt;
    const int ppq = mf.getTimeFormat() > 0 ? mf.getTimeFormat() : 960;
    const juce::MidiMessageSequence* meilleure = nullptr;
    int plus = 0;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        int n = 0;
        for (const auto* e : *mf.getTrack (t))
            n += e->message.isNoteOn() ? 1 : 0;
        if (n > plus)
        {
            plus = n;
            meilleure = mf.getTrack (t);
        }
    }
    if (meilleure == nullptr)
        return std::nullopt;
    juce::MidiMessageSequence seq (*meilleure);
    seq.updateMatchedPairs();
    droz::biblio::Phrase ph;
    ph.aContexte = true;
    ph.contexte = ctx;
    const double seize = ppq / 4.0;
    int fin = 0;
    for (int i = 0; i < seq.getNumEvents() && ph.notes.size() < 512; ++i)
    {
        const auto* e = seq.getEventPointer (i);
        if (! e->message.isNoteOn())
            continue;
        droz::biblio::NotePhrase n;
        n.debut = juce::jmax (0, (int) std::lround (e->message.getTimeStamp() / seize));
        const double off = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() : e->message.getTimeStamp() + seize;
        n.duree = juce::jmax (1, (int) std::lround ((off - e->message.getTimeStamp()) / seize));
        n.hauteur = juce::jlimit (-96, 96, e->message.getNoteNumber() - 60 - ctx.tonique);
        n.velocite = juce::jlimit (1, 127, (int) e->message.getVelocity());
        fin = juce::jmax (fin, n.debut + n.duree);
        ph.notes.push_back (n);
    }
    if (ph.notes.empty())
        return std::nullopt;
    ph.longueur = juce::jlimit (16, 1024, ((fin + 15) / 16) * 16);
    return ph;
}
} // namespace presets

class Bibliotheque : public juce::Component, public juce::FileDragAndDropTarget, private juce::ListBoxModel, private juce::KeyListener
{
public:
    using Preset = droz::biblio::Preset;
    using Type = droz::biblio::Type;

    struct Client
    {
        std::string plugin;                       // dossier du plugin ("drum-sequencer"...)
        std::vector<std::string> formatsLus;      // formats que le plugin sait charger
        std::vector<std::string> sousCatsEcrites; // ce que "Enregistrer" peut produire (sc::...)
        /** Fabrique le preset de la sous-categorie demandee (contenu, format, etiquettes automatiques). */
        std::function<std::optional<Preset> (const std::string& sousCat)> fabriquer;
        /** Charge le preset (le navigateur a deja verifie le format et le cadenas). */
        std::function<void (const Preset&)> charger;
        /** Pre-ecoute : un preset, ou nullopt pour revenir a l'etat d'avant. */
        std::function<void (const std::optional<Preset>&)> preecouter;
        std::function<void (const droz::biblio::Cadenas&)> cadenasChange;
        std::function<void()> fermer;
        /** L'harmonie du moment (tonalite, gamme, grille) : phrases glissees vers le DAW, .mid deposes. */
        std::function<droz::biblio::Contexte()> contexte;
        /** Ce que le plugin sait de son etat (style, role, energie, longueur, tonalite) : etiquettes posees a l'enregistrement. */
        std::function<droz::biblio::Auto()> etiquettesAuto;
    };

    explicit Bibliotheque (Client c) : client (std::move (c))
    {
        const char* noms[] = { "R\xc3\xa9glages", "Motifs", "Sons", "Kits", "\xc3\x80 trier" };
        for (int i = 0; i < 5; ++i)
        {
            auto& b = onglets[(size_t) i];
            b.setButtonText (juce::String::fromUTF8 (noms[i]));
            b.setClickingTogglesState (true);
            b.setRadioGroupId (4207);
            b.onClick = [this, i] { if (onglets[(size_t) i].getToggleState()) choisirOnglet (i); };
            addAndMakeVisible (b);
        }
        onglets[1].setToggleState (true, juce::dontSendNotification);

        recherche.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Chercher (nom, étiquette)"), colours::dim);
        recherche.onTextChange = [this] { rafraichir(); };
        recherche.setFont (body (14.0f));
        nom.setFont (body (14.0f));
        recherche.setTooltip (juce::String::fromUTF8 ("Cherche dans les noms et les étiquettes, sans accents ni majuscules."));
        addAndMakeVisible (recherche);

        sousCat.onChange = [this] { rafraichir(); };
        sousCat.setTooltip (juce::String::fromUTF8 ("Sous-catégorie"));
        addAndMakeVisible (sousCat);
        etiquette.onChange = [this] { rafraichir(); };
        etiquette.setTooltip (juce::String::fromUTF8 ("Filtrer par étiquette"));
        addAndMakeVisible (etiquette);

        tousPlugins.setButtonText ("Tous les plugins");
        tousPlugins.setTooltip (juce::String::fromUTF8 ("Éteint : seulement ce que ce plugin a écrit ou sait lire. Allumé : toute la bibliothèque."));
        tousPlugins.onClick = [this] { rafraichir(); };
        addAndMakeVisible (tousPlugins);

        bFavoris.setButtonText (juce::String::fromUTF8 ("\xe2\x98\x85"));
        bFavoris.setTooltip (juce::String::fromUTF8 ("Favoris : seulement les presets étoilés."));
        bFavoris.setClickingTogglesState (true);
        bFavoris.onClick = [this] { rafraichir(); };
        addAndMakeVisible (bFavoris);
        bRecents.setButtonText (juce::String::fromUTF8 ("Récents"));
        bRecents.setTooltip (juce::String::fromUTF8 ("Les 20 derniers presets chargés, le plus récent en haut."));
        bRecents.setClickingTogglesState (true);
        bRecents.onClick = [this] { rafraichir(); };
        addAndMakeVisible (bRecents);

        lecture.addItem (juce::String::fromUTF8 (droz::biblio::nomLecture (droz::biblio::Lecture::accord)), 1);
        lecture.addItem (juce::String::fromUTF8 (droz::biblio::nomLecture (droz::biblio::Lecture::gamme)), 2);
        lecture.addItem (juce::String::fromUTF8 (droz::biblio::nomLecture (droz::biblio::Lecture::fixe)), 3);
        lecture.setSelectedId (1, juce::dontSendNotification);
        lecture.setTooltip (juce::String::fromUTF8 ("Comment une phrase se cale sur l'harmonie du moment. Suit l'accord : une tierce reste une tierce. "
                                                     "Suit la gamme : chaque note garde son degré. Fixe : les notes telles quelles."));
        addAndMakeVisible (lecture);

        liste.setModel (this);
        liste.addMouseListener (this, true); // glisser une ligne hors du plugin
        liste.setRowHeight (34);
        liste.setColour (juce::ListBox::backgroundColourId, colours::background);
        liste.setColour (juce::ListBox::outlineColourId, colours::line);
        liste.setOutlineThickness (1);
        addAndMakeVisible (liste);

        auto bouton = [this] (juce::TextButton& b, const char* texte, const char* aide, std::function<void()> f) {
            b.setButtonText (juce::String::fromUTF8 (texte));
            b.setTooltip (juce::String::fromUTF8 (aide));
            b.onClick = std::move (f);
            addAndMakeVisible (b);
        };
        bouton (bCharger, "Charger", "Charge le preset choisi (double-clic ou Entrée). Respecte les cadenas.", [this] { chargerChoisi(); });
        bouton (bEcouter, "Pré-écouter", "Joue le preset choisi sans rien enregistrer. Entrée = le garder, Échap = revenir.", [this] { basculerEcoute(); });
        bEcouter.setClickingTogglesState (true);
        bouton (bHasard, "Surprends-moi", "Charge un preset au hasard parmi ceux de la liste (jamais deux fois le même de suite). Respecte les cadenas.",
                [this] { surprendre(); });
        bouton (bEnregistrer, "Enregistrer", "Enregistre l'état actuel dans la sous-catégorie choisie, sous le nom tapé.", [this] { enregistrer(); });
        bouton (bRanger, "Ranger", "Sort le preset de « À trier » et le range dans sa sous-catégorie.", [this] { ranger(); });
        bouton (bRenommer, "Renommer", "Donne au preset choisi le nom tapé à gauche.", [this] { renommer(); });
        bouton (bEtoile, "\xe2\x98\x85", "Étoiles : 0, 1, 2 ou 3 (les mieux notés en tête).", [this] { etoile(); });
        bouton (bSupprimer, "Supprimer", "Supprime le preset choisi (deux clics). Les presets Droz ne se suppriment pas.", [this] { supprimer(); });
        bouton (bFermer, "Fermer", "Ferme la bibliothèque (Échap).", [this] { fermer(); });

        nom.setTextToShowWhenEmpty ("Nom du preset", colours::dim);
        nom.setTooltip ("Nom pour Enregistrer ou Renommer.");
        addAndMakeVisible (nom);

        const char* lettres[] = { "R", "M", "S" };
        const char* aides[] = { "Cadenas Réglages : un chargement ou une mémoire ne change pas les réglages.",
                                "Cadenas Motifs : un chargement ou une mémoire ne change pas les motifs.",
                                "Cadenas Sons : un chargement ou une mémoire ne change pas les sons." };
        for (int i = 0; i < 3; ++i)
        {
            auto& b = cadenasB[(size_t) i];
            b.setButtonText (lettres[i]);
            b.setTooltip (juce::String::fromUTF8 (aides[i]));
            b.setClickingTogglesState (true);
            b.onClick = [this] {
                cadenas.reglages = cadenasB[0].getToggleState();
                cadenas.motifs = cadenasB[1].getToggleState();
                cadenas.sons = cadenasB[2].getToggleState();
                if (client.cadenasChange)
                    client.cadenasChange (cadenas);
            };
            addAndMakeVisible (b);
        }

        addKeyListener (this);
        setWantsKeyboardFocus (true);
        choisirOnglet (1);
    }

    ~Bibliotheque() override { arreterEcoute(); }

    using juce::Component::keyPressed;

    void poserCadenas (const droz::biblio::Cadenas& c)
    {
        cadenas = c;
        cadenasB[0].setToggleState (c.reglages, juce::dontSendNotification);
        cadenasB[1].setToggleState (c.motifs, juce::dontSendNotification);
        cadenasB[2].setToggleState (c.sons, juce::dontSendNotification);
    }

    /** Ouvre sur un onglet (0 Reglages, 1 Motifs, 2 Sons, 3 Kits, 4 A trier) et une sous-categorie (vide = toutes). */
    void ouvrirSur (int o, const std::string& sc = {})
    {
        onglets[(size_t) juce::jlimit (0, 4, o)].setToggleState (true, juce::dontSendNotification);
        choisirOnglet (juce::jlimit (0, 4, o), sc);
    }

    void rafraichir()
    {
        droz::biblio::Filtre f;
        if (onglet == 4)
            f.aTrierSeulement = true;
        else
            f.type = (Type) onglet;
        const int id = sousCat.getSelectedId();
        if (id > 1 && id - 2 < (int) scs.size())
            f.sousCat = scs[(size_t) (id - 2)];
        f.texte = recherche.getText().toStdString();
        if (const int e = etiquette.getSelectedId(); e > 1 && e - 2 < (int) etiquettesBrutes.size())
            f.etiquettes = { etiquettesBrutes[(size_t) (e - 2)] };
        f.etoilesMin = bFavoris.getToggleState() ? 1 : 0;
        f.recentsSeulement = bRecents.getToggleState();

        auto tous = droz::biblio::chercher (f);
        resultats.clear();
        for (auto& p : tous)
            if (tousPlugins.getToggleState() || lisible (p) || p.plugin == client.plugin)
                resultats.push_back (std::move (p));
        liste.updateContent();
        liste.repaint();
        majBoutons();

        // Etiquettes proposees (sans perdre le choix courant).
        const auto choisie = f.etiquettes.empty() ? std::string() : f.etiquettes.front();
        etiquette.clear (juce::dontSendNotification);
        etiquettesBrutes.clear();
        etiquette.addItem (juce::String::fromUTF8 ("Toutes les \xc3\xa9tiquettes"), 1);
        auto g = f;
        g.etiquettes.clear();
        for (const auto& e : droz::biblio::etiquettesConnues (g))
        {
            if (etiquettesBrutes.size() >= 40)
                break;
            etiquettesBrutes.push_back (e);
            etiquette.addItem (juce::String::fromUTF8 (droz::biblio::afficherEtiquette (e).c_str()), (int) etiquettesBrutes.size() + 1);
        }
        etiquette.setSelectedId (1, juce::dontSendNotification);
        for (size_t i = 0; i < etiquettesBrutes.size(); ++i)
            if (etiquettesBrutes[i] == choisie)
                etiquette.setSelectedId ((int) i + 2, juce::dontSendNotification);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (colours::background.withAlpha (0.97f));
        g.setColour (colours::line);
        g.drawRect (getLocalBounds(), 1);
        g.setColour (colours::text);
        g.setFont (caps (12.0f));
        g.drawText (upper (juce::String::fromUTF8 ("Bibliothèque")), getLocalBounds().reduced (metrics::margin, 0).removeFromTop (36),
                    juce::Justification::centredLeft);
        g.setColour (colours::dim);
        g.setFont (body (12.0f));
        g.drawText (juce::String (resultats.size()) + " preset" + (resultats.size() > 1 ? "s" : ""),
                    getLocalBounds().reduced (metrics::margin, 0).removeFromTop (36), juce::Justification::centredRight);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        if (! resultats.empty())
            return;
        g.setColour (colours::dim);
        g.setFont (body (14.0f));
        g.drawFittedText (juce::String::fromUTF8 (onglet == 4 ? "Rien à trier : les captures du jam arrivent ici."
                                                              : "Aucun preset ici pour l'instant.\nRègle le plugin, tape un nom en bas, puis Enregistrer."),
                          liste.getBounds().reduced (24), juce::Justification::centred, 3);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (metrics::margin, 0);
        r.removeFromTop (36);
        auto haut = r.removeFromTop (metrics::row);
        const int w = haut.getWidth() / 5;
        for (auto& b : onglets)
            b.setBounds (haut.removeFromLeft (w).reduced (2, 0));
        r.removeFromTop (8);
        auto filtres = r.removeFromTop (metrics::row);
        tousPlugins.setBounds (filtres.removeFromRight (130));
        filtres.removeFromRight (8);
        bRecents.setBounds (filtres.removeFromRight (80));
        filtres.removeFromRight (4);
        bFavoris.setBounds (filtres.removeFromRight (32));
        filtres.removeFromRight (8);
        etiquette.setBounds (filtres.removeFromRight (juce::jmin (150, filtres.getWidth() / 4)));
        filtres.removeFromRight (8);
        sousCat.setBounds (filtres.removeFromRight (juce::jmin (140, filtres.getWidth() / 3)));
        filtres.removeFromRight (8);
        recherche.setBounds (filtres);
        r.removeFromBottom (metrics::margin);
        auto bas2 = r.removeFromBottom (metrics::row);
        r.removeFromBottom (6);
        auto bas1 = r.removeFromBottom (metrics::row);
        r.removeFromBottom (8);
        r.removeFromTop (8);
        liste.setBounds (r);

        for (int i = 2; i >= 0; --i)
        {
            cadenasB[(size_t) i].setBounds (bas1.removeFromRight (28));
            bas1.removeFromRight (4);
        }
        bas1.removeFromRight (8);
        bCharger.setBounds (bas1.removeFromLeft (96));
        bas1.removeFromLeft (6);
        bEcouter.setBounds (bas1.removeFromLeft (110));
        bas1.removeFromLeft (6);
        bHasard.setBounds (bas1.removeFromLeft (124));
        bas1.removeFromLeft (6);
        bRanger.setBounds (bas1.removeFromLeft (80));
        bas1.removeFromLeft (6);
        bEtoile.setBounds (bas1.removeFromLeft (36));
        bas1.removeFromLeft (6);
        bSupprimer.setBounds (bas1.removeFromLeft (100));

        bFermer.setBounds (bas2.removeFromRight (80));
        bas2.removeFromRight (8);
        bRenommer.setBounds (bas2.removeFromRight (90));
        bas2.removeFromRight (6);
        bEnregistrer.setBounds (bas2.removeFromRight (110));
        bas2.removeFromRight (8);
        lecture.setBounds (bas2.removeFromLeft (150));
        bas2.removeFromLeft (8);
        nom.setBounds (bas2);
    }

private:
    //==========================================================================
    bool lisible (const Preset& p) const
    {
        return std::find (client.formatsLus.begin(), client.formatsLus.end(), p.format) != client.formatsLus.end();
    }

    const Preset* choisi() const
    {
        const int i = liste.getSelectedRow();
        return i >= 0 && i < (int) resultats.size() ? &resultats[(size_t) i] : nullptr;
    }

    void choisirOnglet (int i, const std::string& sc = {})
    {
        arreterEcoute();
        onglet = i;
        scs.clear();
        sousCat.clear (juce::dontSendNotification);
        sousCat.addItem (juce::String::fromUTF8 ("Toutes"), 1);
        if (i < 4)
            for (const auto& s : droz::biblio::sousCategoriesDe ((Type) i))
            {
                scs.push_back (s.id);
                sousCat.addItem (juce::String::fromUTF8 (s.nom), (int) scs.size() + 1);
            }
        sousCat.setSelectedId (1, juce::dontSendNotification);
        for (size_t k = 0; k < scs.size(); ++k)
            if (scs[k] == sc)
                sousCat.setSelectedId ((int) k + 2, juce::dontSendNotification);
        sousCat.setVisible (i < 3);
        confirmer = -1;
        rafraichir();
    }

    void majBoutons()
    {
        const auto* p = choisi();
        const bool ok = p != nullptr && lisible (*p) && ! cadenas.bloque (p->type);
        bCharger.setEnabled (ok);
        bEcouter.setEnabled (ok && client.preecouter != nullptr);
        bHasard.setEnabled (! candidatsHasard().empty() && client.charger != nullptr);
        lecture.setEnabled (p != nullptr && p->format == droz::biblio::format::phrase);
        bRanger.setVisible (onglet == 4);
        bRanger.setEnabled (p != nullptr && p->aTrier);
        bRenommer.setEnabled (p != nullptr && ! p->lectureSeule());
        bEtoile.setEnabled (p != nullptr && ! p->lectureSeule());
        bSupprimer.setEnabled (p != nullptr && ! p->lectureSeule());
        bSupprimer.setButtonText (confirmer >= 0 ? "Confirmer ?" : "Supprimer");
        bEnregistrer.setEnabled (! scsEcrites().empty() && client.fabriquer != nullptr);
        if (p != nullptr && ! lisible (*p))
            bCharger.setTooltip (juce::String::fromUTF8 ("Ce plugin ne sait pas lire ce preset (écrit par ") + p->plugin + ").");
        else if (p != nullptr && cadenas.bloque (p->type))
            bCharger.setTooltip (juce::String::fromUTF8 ("Cadenas fermé sur ce type : ouvre-le pour charger."));
        else
            bCharger.setTooltip (juce::String::fromUTF8 ("Charge le preset choisi (double-clic ou Entrée). Respecte les cadenas."));
    }

    /** Sous-categories que "Enregistrer" peut produire dans l'onglet courant. */
    std::vector<std::string> scsEcrites() const
    {
        std::vector<std::string> r;
        const int id = sousCat.getSelectedId();
        const std::string voulue = id > 1 && id - 2 < (int) scs.size() ? scs[(size_t) (id - 2)] : std::string();
        for (const auto& s : client.sousCatsEcrites)
        {
            const auto* d = droz::biblio::sousCategorie (s);
            if (d == nullptr)
                continue;
            const bool memeOnglet = onglet == 4 || (int) d->type == onglet;
            if (memeOnglet && (voulue.empty() || voulue == s))
                r.push_back (s);
        }
        return r;
    }

    void chargerChoisi()
    {
        const Preset* p = choisi();
        if (p == nullptr || ! lisible (*p) || cadenas.bloque (p->type) || client.charger == nullptr)
            return;
        const auto preset = avecLectureChoisie (*p); // la pre-ecoute rend l'etat d'avant, puis le chargement se fait pour de bon
        arreterEcoute();
        client.charger (preset);
        droz::biblio::noterRecent (preset.id);
        p = &preset;
        if (p->type != Type::sons && p->type != Type::kit)
            nom.setText (juce::String::fromUTF8 (p->nom.c_str()), juce::dontSendNotification);
    }

    void basculerEcoute()
    {
        if (! bEcouter.getToggleState())
        {
            arreterEcoute();
            return;
        }
        if (const auto* p = choisi(); p != nullptr && client.preecouter != nullptr)
        {
            ecoute = true;
            client.preecouter (avecLectureChoisie (*p));
        }
        else
            bEcouter.setToggleState (false, juce::dontSendNotification);
    }

    void arreterEcoute()
    {
        if (ecoute && client.preecouter != nullptr)
            client.preecouter (std::nullopt);
        ecoute = false;
        bEcouter.setToggleState (false, juce::dontSendNotification);
    }

    void enregistrer()
    {
        const auto possibles = scsEcrites();
        if (possibles.empty() || client.fabriquer == nullptr)
            return;
        auto faire = [this] (const std::string& sc) {
            auto p = client.fabriquer (sc);
            if (! p)
                return;
            p->id.clear();
            p->origine = droz::biblio::Origine::mes;
            p->aTrier = false;
            p->plugin = client.plugin;
            if (nom.getText().isNotEmpty())
                p->nom = nom.getText().toStdString();
            if (client.etiquettesAuto)
                droz::biblio::etiqueterAuto (*p, client.etiquettesAuto());
            if (droz::biblio::enregistrer (*p))
            {
                const auto* d = droz::biblio::sousCategorie (sc);
                if (d != nullptr && onglet != (int) d->type)
                    ouvrirSur ((int) d->type);
                else
                    rafraichir();
                for (int i = 0; i < (int) resultats.size(); ++i)
                    if (resultats[(size_t) i].id == p->id)
                        liste.selectRow (i);
            }
        };
        if (possibles.size() == 1)
        {
            faire (possibles[0]);
            return;
        }
        juce::PopupMenu m;
        for (size_t i = 0; i < possibles.size(); ++i)
            if (const auto* d = droz::biblio::sousCategorie (possibles[i]))
                m.addItem ((int) i + 1, juce::String::fromUTF8 (droz::biblio::nomType (d->type)) + " : " + juce::String::fromUTF8 (d->nom));
        juce::Component::SafePointer<Bibliotheque> moi (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&bEnregistrer), [moi, possibles, faire] (int r) {
            if (moi != nullptr && r > 0 && r <= (int) possibles.size())
                faire (possibles[(size_t) r - 1]);
        });
    }

    droz::biblio::Lecture lectureChoisie() const
    {
        const int i = lecture.getSelectedId();
        return i == 2 ? droz::biblio::Lecture::gamme : i == 3 ? droz::biblio::Lecture::fixe : droz::biblio::Lecture::accord;
    }

    Preset avecLectureChoisie (Preset p) const
    {
        if (p.format == droz::biblio::format::phrase)
            p.contenu = droz::biblio::avecLecture (p.contenu, lectureChoisie());
        return p;
    }

    std::vector<Preset> candidatsHasard() const
    {
        std::vector<Preset> c;
        for (const auto& p : resultats)
            if (lisible (p) && ! cadenas.bloque (p.type))
                c.push_back (p);
        return c;
    }

    /** Surprends-moi : un preset de la liste au hasard, charge (la bascule suit la quantification du plugin). */
    void surprendre()
    {
        const auto c = candidatsHasard();
        if (c.empty())
            return;
        if (graineHasard == 0)
            graineHasard = (uint64_t) juce::Time::currentTimeMillis() | 1u;
        const auto courant = choisi() != nullptr ? choisi()->id : std::string();
        if (auto h = droz::biblio::auHasard (c, courant, graineHasard))
        {
            for (int i = 0; i < (int) resultats.size(); ++i)
                if (resultats[(size_t) i].id == h->id)
                    liste.selectRow (i);
            chargerChoisi();
        }
    }

    void ranger()
    {
        if (const auto* p = choisi(); p != nullptr && droz::biblio::ranger (p->id))
            rafraichir();
    }

    void renommer()
    {
        if (const auto* p = choisi(); p != nullptr && nom.getText().isNotEmpty())
        {
            const auto id = p->id;
            if (droz::biblio::renommer (id, nom.getText().toStdString()))
                reselectionner (id);
        }
    }

    void etoile()
    {
        if (const auto* p = choisi())
        {
            const auto id = p->id;
            if (droz::biblio::noter (id, (p->etoiles + 1) % 4))
                reselectionner (id);
        }
    }

    void supprimer()
    {
        const auto* p = choisi();
        if (p == nullptr || p->lectureSeule())
            return;
        if (confirmer != liste.getSelectedRow())
        {
            confirmer = liste.getSelectedRow();
            majBoutons();
            return;
        }
        confirmer = -1;
        droz::biblio::supprimer (p->id);
        rafraichir();
    }

    void reselectionner (const std::string& id)
    {
        rafraichir();
        for (int i = 0; i < (int) resultats.size(); ++i)
            if (resultats[(size_t) i].id == id)
                liste.selectRow (i);
    }

    void fermer()
    {
        arreterEcoute();
        if (client.fermer)
            client.fermer();
    }

    //==========================================================================
    int getNumRows() override { return (int) resultats.size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (row < 0 || row >= (int) resultats.size())
            return;
        const auto& p = resultats[(size_t) row];
        if (selected)
        {
            g.setColour (colours::line);
            g.fillRect (0, 0, w, h);
        }
        auto r = juce::Rectangle<int> (0, 0, w, h).reduced (10, 3);
        if (p.couleur >= 0)
        {
            g.setColour (colours::track (p.couleur));
            g.fillRect (r.removeFromLeft (3).reduced (0, 4));
            r.removeFromLeft (7);
        }
        const bool lisibleIci = lisible (p);
        auto etoiles = r.removeFromRight (40);
        g.setFont (body (12.0f));
        g.setColour (p.etoiles > 0 ? colours::accent : colours::line);
        juce::String e;
        for (int i = 0; i < 3; ++i)
            e += juce::String::fromUTF8 (i < p.etoiles ? "\xe2\x98\x85" : "\xe2\x98\x86");
        g.drawText (e, etoiles, juce::Justification::centredRight);

        auto haut = r.removeFromTop (r.getHeight() / 2);
        g.setFont (body (14.0f));
        g.setColour (lisibleIci ? colours::text : colours::dim);
        g.drawText (juce::String::fromUTF8 (p.nom.c_str()), haut, juce::Justification::bottomLeft, true);

        juce::String detail;
        if (const auto* d = droz::biblio::sousCategorie (p.sousCat))
            detail << juce::String::fromUTF8 (d->nom);
        detail << "  \xc2\xb7  " << (p.origine == droz::biblio::Origine::droz ? juce::String ("Droz") : juce::String (p.plugin));
        for (const auto& x : p.etiquettes)
            detail << "  \xc2\xb7  " << juce::String::fromUTF8 (droz::biblio::afficherEtiquette (x).c_str());
        if (! lisibleIci)
            detail << juce::String::fromUTF8 ("  \xc2\xb7  non lisible ici");
        g.setFont (body (11.5f));
        g.setColour (colours::dim);
        g.drawText (detail, r, juce::Justification::topLeft, true);
    }

    void selectedRowsChanged (int) override
    {
        confirmer = -1;
        majBoutons();
        if (ecoute)
        {
            if (const auto* p = choisi(); p != nullptr && lisible (*p) && client.preecouter != nullptr)
                client.preecouter (avecLectureChoisie (*p));
        }
        if (const auto* p = choisi())
            nom.setText (juce::String::fromUTF8 (p->nom.c_str()), juce::dontSendNotification);
    }

    void listBoxItemDoubleClicked (int, const juce::MouseEvent&) override { chargerChoisi(); }
    void returnKeyPressed (int) override { chargerChoisi(); }

    juce::String getTooltipForRow (int row) override
    {
        if (row < 0 || row >= (int) resultats.size())
            return {};
        return juce::String::fromUTF8 (resultats[(size_t) row].nom.c_str());
    }

    bool keyPressed (const juce::KeyPress& k, juce::Component*) override
    {
        if (k == juce::KeyPress::escapeKey)
        {
            if (ecoute)
                arreterEcoute();
            else
                fermer();
            return true;
        }
        if (k == juce::KeyPress::returnKey && ! nom.hasKeyboardFocus (true) && ! recherche.hasKeyboardFocus (true))
        {
            chargerChoisi();
            return true;
        }
        return false;
    }

    //==========================================================================
    // Glisser-deposer
    bool glisse = false;

    void mouseDown (const juce::MouseEvent&) override { glisse = false; }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (glisse || e.getDistanceFromDragStart() < 10 || ! liste.isParentOf (e.originalComponent))
            return;
        const auto* p = choisi();
        if (p == nullptr)
            return;
        glisse = true;
        const auto f = presets::fichierAGlisser (*p, client.contexte ? std::optional<droz::biblio::Contexte> (client.contexte()) : std::nullopt);
        if (f.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
    }

    bool isInterestedInFileDrag (const juce::StringArray& fichiers) override
    {
        for (const auto& f : fichiers)
            if (f.endsWithIgnoreCase (".droz") || f.endsWithIgnoreCase (".mid") || f.endsWithIgnoreCase (".midi"))
                return true;
        return false;
    }

    /** Un preset depose (venu d'un autre plugin Droz ou d'un dossier) : range dans la bibliotheque, puis charge s'il est lisible ici. */
    void filesDropped (const juce::StringArray& fichiers, int, int) override
    {
        std::string dernier;
        for (const auto& chemin : fichiers)
        {
            if (chemin.endsWithIgnoreCase (".mid") || chemin.endsWithIgnoreCase (".midi"))
            {
                const auto ctx = client.contexte ? client.contexte() : droz::biblio::Contexte {};
                if (auto ph = presets::depuisMidi (juce::File (chemin), ctx))
                {
                    Preset p;
                    p.type = Type::motifs;
                    p.sousCat = droz::biblio::sc::phrase;
                    p.format = droz::biblio::format::phrase;
                    p.plugin = "midi";
                    p.nom = juce::File (chemin).getFileNameWithoutExtension().toStdString();
                    p.contenu = droz::biblio::ecrirePhrase (*ph);
                    droz::biblio::Auto a;
                    a.mesures = ph->longueur / 16;
                    a.tonique = ctx.tonique;
                    a.masque = ctx.masque;
                    droz::biblio::etiqueterAuto (p, a);
                    if (droz::biblio::enregistrer (p))
                        dernier = p.id;
                }
                continue;
            }
            if (! chemin.endsWithIgnoreCase (".droz"))
                continue;
            auto p = droz::biblio::lireTexte (juce::File (chemin).loadFileAsString().toStdString());
            if (! p)
                continue;
            if (! droz::biblio::trouver (p->id))
            {
                p->origine = droz::biblio::Origine::mes;
                p->fichier.clear();
                if (! droz::biblio::enregistrer (*p))
                    continue;
            }
            dernier = p->id;
        }
        if (dernier.empty())
            return;
        if (auto p = droz::biblio::trouver (dernier))
        {
            ouvrirSur (p->type == Type::kit ? 3 : (int) p->type, p->type == Type::kit ? std::string() : p->sousCat);
            reselectionner (dernier);
            if (lisible (*p) && ! cadenas.bloque (p->type))
                chargerChoisi();
        }
    }

    Client client;
    droz::biblio::Cadenas cadenas;
    int onglet = 1;
    int confirmer = -1;
    bool ecoute = false;
    std::vector<std::string> scs;
    std::vector<Preset> resultats;

    std::array<juce::TextButton, 5> onglets;
    juce::TextEditor recherche, nom;
    juce::ComboBox sousCat, etiquette;
    juce::ToggleButton tousPlugins;
    juce::ListBox liste;
    std::vector<std::string> etiquettesBrutes;
    juce::TextButton bFavoris, bRecents, bHasard;
    juce::ComboBox lecture;
    uint64_t graineHasard = 0;
    juce::TextButton bCharger, bEcouter, bEnregistrer, bRanger, bRenommer, bEtoile, bSupprimer, bFermer;
    std::array<juce::TextButton, 3> cadenasB;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Bibliotheque)
};

/** Le navigateur par-dessus l'editeur. Editeur mis a l'echelle (taille logique + transformation) : passer la zone
    logique et la transformation des autres enfants. */
class FenetreBibliotheque
{
public:
    void ouvrir (juce::Component& hote, Bibliotheque::Client c, int onglet = 1, const std::string& sc = {},
                 juce::Rectangle<int> zone = {}, juce::AffineTransform t = {})
    {
        auto f = c.fermer;
        c.fermer = [this, f] {
            if (f)
                f();
            std::weak_ptr<int> v = vivant;
            juce::MessageManager::callAsync ([this, v] { if (! v.expired()) nav.reset(); });
        };
        nav = std::make_unique<Bibliotheque> (std::move (c));
        hote.addAndMakeVisible (*nav);
        suivre (zone.isEmpty() ? hote.getLocalBounds() : zone, t);
        nav->ouvrirSur (onglet, sc);
        nav->grabKeyboardFocus();
    }

    void fermer() { nav.reset(); }
    bool ouverte() const noexcept { return nav != nullptr; }
    Bibliotheque* navigateur() noexcept { return nav.get(); }

    /** A appeler dans resized() de l'editeur (zone logique, transformation des enfants). */
    void suivre (juce::Rectangle<int> zone, juce::AffineTransform t = {})
    {
        if (nav == nullptr)
            return;
        nav->setBounds (zone.reduced (juce::jmin (60, zone.getWidth() / 10), juce::jmin (40, zone.getHeight() / 12)));
        nav->setTransform (t);
        nav->toFront (true);
    }

private:
    std::unique_ptr<Bibliotheque> nav;
    std::shared_ptr<int> vivant = std::make_shared<int> (0);
};
} // namespace droz::ui
