// Tests du sequenceur dans la Drum Machine : jeu, etat, memoires pattern + kit, courbes sur les sons, page Live.
#include <numeric>
#include <set>
#include "PluginEditor.h"
#include "Fusion.h"
#include "ui/PageLive.h"
#include "ui/PageSon.h"

#include <chrono>
#include <cstdio>
#include <cstring>
#include <functional>

using namespace ddm;

namespace
{
int echecs = 0;
juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
void verifier (bool ok, const juce::String& quoi)
{
    std::printf ("%s %s\n", ok ? "ok   " : "ECHEC", quoi.toRawUTF8());
    std::fflush (stdout);
    if (! ok)
        ++echecs;
}

struct Tete : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0;
    bool joue = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setPpqPosition (ppq);
        p.setBpm (bpm);
        p.setTimeSignature (TimeSignature { 4, 4 });
        p.setIsPlaying (joue);
        return p;
    }
};

/** Un hote qui avance bloc par bloc. */
struct Banc
{
    explicit Banc (PluginProcessor& q, int taille = 256, double freq = 48000.0) : p (q), bloc (taille), sr (freq)
    {
        p.setRateAndBufferSizeDetails (sr, bloc);
        p.prepareToPlay (sr, bloc);
        p.setPlayHead (&t);
        b.setSize (std::max (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), bloc);
    }
    ~Banc() { p.setPlayHead (nullptr); }
    /** Avance de tant de noires ; rend la sortie principale. */
    juce::AudioBuffer<float> avancer (double noires, const std::function<void()>& apres = {}, bool interface = true)
    {
        const int n = (int) std::llround (noires * 60.0 / t.bpm * sr);
        juce::AudioBuffer<float> tout (2, n);
        for (int i = 0; i < n; i += bloc)
        {
            const int m = std::min (bloc, n - i);
            b.setSize (b.getNumChannels(), m, false, false, true);
            b.clear();
            midi.clear();
            p.processBlock (b, midi);
            notes += midi.getNumEvents();
            for (int c = 0; c < 2; ++c)
                tout.copyFrom (c, i, b, c, 0, m);
            if (t.joue)
                t.ppq = (joues += m) / sr * t.bpm / 60.0;
            if (interface)
            {
                p.seq->synchroniser();
                p.accorder();
            }
            if (apres)
                apres();
        }
        return tout;
    }
    PluginProcessor& p;
    int bloc;
    double sr;
    Tete t;
    juce::int64 joues = 0;
    int notes = 0;
    juce::AudioBuffer<float> b;
    juce::MidiBuffer midi;
};

void regler (juce::AudioProcessorValueTreeState& a, const juce::String& id, float v)
{
    auto* q = a.getParameter (id);
    jassert (q != nullptr);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}
float lire (juce::AudioProcessorValueTreeState& a, const juce::String& id) { return a.getRawParameterValue (id)->load(); }
float crete (const juce::AudioBuffer<float>& b) { return b.getMagnitude (0, b.getNumSamples()); }
bool finie (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)))
                return false;
    return true;
}
float ecart (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    float e = 0.0f;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < std::min (a.getNumSamples(), b.getNumSamples()); ++i)
            e = std::max (e, std::abs (a.getSample (c, i) - b.getSample (c, i)));
    return e;
}

void testJeu()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    Banc h (p);
    verifier (p.seqActif(), "sequenceur : allume dans une instance neuve");
    const auto s = h.avancer (16.0);
    verifier (crete (s) > 0.1f && crete (s) < 1.0f && finie (s), "sequenceur : il joue les sons, crete " + juce::String (crete (s), 2));
    verifier (h.notes == 0, "sortie MIDI : muette par defaut");
    p.sortieMidi = true;
    h.avancer (4.0);
    verifier (h.notes > 10, "sortie MIDI : " + juce::String (h.notes) + " notes quand on l'allume");
    p.sortieMidi = false;
    h.t.joue = false;
    h.avancer (16.0);
    verifier (juce::exactlyEqual (crete (h.avancer (1.0)), 0.0f), "arret : retour au silence");
    regler (p.apvts, "seq_actif", 0.0f);
    h.t.joue = true;
    verifier (juce::exactlyEqual (crete (h.avancer (8.0)), 0.0f), "sequenceur eteint : rien ne joue sans notes");
}

void testBlocs()
{
    juce::AudioBuffer<float> r[3];
    int k = 0;
    for (int bloc : { 256, 64, 1024 })
    {
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        regler (p.apvts, "live_fill_macro", 0.0f); // les macros du drop et des fills avancent par bloc
        Banc h (p, bloc);
        r[k++] = h.avancer (32.0);
    }
    verifier (ecart (r[0], r[1]) < 0.02f && ecart (r[0], r[2]) < 0.02f, "taille de bloc : meme son, ecarts " + juce::String (ecart (r[0], r[1]), 4) + " et " + juce::String (ecart (r[0], r[2]), 4));
}

void testEtatFusion()
{
    juce::MemoryBlock etat;
    juce::AudioBuffer<float> avant;
    {
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        regler (p.seq->apvts, "densite", 71.0f);
        regler (p.seq->apvts, "graine", 1234.0f);
        regler (p.apvts, PluginProcessor::idLive (live::rangMacro ("poids")), 40.0f);
        p.changerMontre ([] (live::Montre& m) { m.m[0] = (int8_t) live::rangMacro ("dub"); m.p[1] = (int8_t) live::padRolls; m.ressort = true; });
        p.porteeMemoire = PluginProcessor::pSons;
        p.chargerKit (usine::kits()[5]);
        p.seq->rangerMemoire (3);
        p.accorder();
        p.getStateInformation (etat);
        Banc h (p);
        avant = h.avancer (16.0);
    }
    const auto tas_q = std::make_unique<PluginProcessor>();
    auto& q = *tas_q;
    q.setStateInformation (etat.getData(), (int) etat.getSize());
    const auto m = q.montre();
    verifier (juce::roundToInt (lire (q.seq->apvts, "densite")) == 71 && q.seqActif() && q.seq->memoire (3).pleine && q.memoireAvecSons (3), "etat : sequenceur et memoires relus");
    verifier (juce::roundToInt (lire (q.apvts, PluginProcessor::idLive (live::rangMacro ("poids")))) == 40 && m.m[0] == live::rangMacro ("dub") && m.p[1] == live::padRolls && m.ressort
                  && q.porteeMemoire.load() == PluginProcessor::pSons, "etat : page Live relue");
    Banc h (q);
    const auto apres = h.avancer (16.0);
    verifier (ecart (avant, apres) < 1.0e-5f, "etat : le projet rouvert joue pareil, ecart " + juce::String (ecart (avant, apres), 6));

    // Un projet d'avant la 0.6
    auto x = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize());
    x->deleteAllChildElementsWithTagName ("SEQUENCEUR");
    x->deleteAllChildElementsWithTagName ("MEMOIRES_SONS");
    x->setAttribute ("version_etat", 1);
    for (auto* e = x->getFirstChildElement(); e != nullptr;)
    {
        auto* s = e->getNextElement();
        if (e->getStringAttribute ("id").startsWith ("live_") || e->getStringAttribute ("id") == "seq_actif")
            x->removeChildElement (e, true);
        e = s;
    }
    juce::MemoryBlock vieux;
    juce::AudioProcessor::copyXmlToBinary (*x, vieux);
    const auto tas_v = std::make_unique<PluginProcessor>();
    auto& v = *tas_v;
    v.setStateInformation (vieux.getData(), (int) vieux.getSize());
    verifier (! v.seqActif() && v.modele().kit == juce::String (usine::kits()[5].id), "etat : un projet d'avant garde son kit, sequenceur eteint");
}

void testRelais()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    juce::AudioProcessorParameter* relais = nullptr;
    int nb = 0;
    for (auto* q : p.getParameters())
        if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (q); w != nullptr && w->paramID.startsWith ("seq_") && w->paramID != "seq_actif")
        {
            ++nb;
            if (w->paramID == "seq_energie")
                relais = q;
        }
    verifier (relais != nullptr && nb > 50, "relais : " + juce::String (nb) + " reglages du sequenceur montres a l'hote");
    if (relais == nullptr)
        return;
    struct Ecoute : juce::AudioProcessorParameter::Listener
    {
        void parameterValueChanged (int, float v) override { ++nb; valeur = v; }
        void parameterGestureChanged (int, bool) override {}
        int nb = 0;
        float valeur = 0.0f;
    } e;
    relais->addListener (&e);
    relais->setValue (0.8f);
    verifier (juce::roundToInt (lire (p.seq->apvts, "energie")) == 80 && e.nb == 0, "relais : l'automation regle le sequenceur, sans echo");
    regler (p.seq->apvts, "energie", 30.0f);
    verifier (e.nb == 1 && std::abs (e.valeur - 0.3f) < 0.01f, "relais : la main previent l'hote une fois");
    relais->removeListener (&e);
}

void testMemoires()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    const auto& a = usine::kits()[2];
    const auto& b = usine::kits()[9];
    p.chargerKit (a);
    regler (p.seq->apvts, "densite", 20.0f);
    p.seq->rangerMemoire (0);
    p.chargerKit (b);
    regler (p.seq->apvts, "densite", 80.0f);
    regler (p.apvts, "p1_niveau", -7.0f);
    p.seq->rangerMemoire (1);
    p.accorder();
    regler (p.seq->apvts, "bascule", 1.0f); // a la mesure
    Banc h (p);
    h.avancer (5.0);
    p.seq->rappelerMemoire (0);
    h.avancer (1.0);
    verifier (p.modele().kit == juce::String (b.id), "memoire : rien ne bouge avant la mesure");
    // L'interface dort (rendu hors temps reel) : les sons changent quand meme au bon endroit
    h.avancer (2.5, {}, false);
    verifier (p.moteur.piste (0).nom == juce::String::fromUTF8 (usine::trouverSon (a.sons[0])->nom).toStdString(), "memoire : l'audio a change de kit tout seul");
    verifier (p.modele().kit == juce::String (b.id), "memoire : l'interface n'a pas encore suivi");
    h.avancer (0.5);
    verifier (p.modele().kit == juce::String (a.id) && juce::roundToInt (lire (p.seq->apvts, "densite")) == 20 && std::abs (lire (p.apvts, "p1_niveau") - a.niveaux[0]) < 1.0f,
              "memoire : pattern et kit rappeles ensemble");
    p.porteeMemoire = PluginProcessor::pSons;
    p.seq->rappelerMemoire (1);
    h.avancer (8.0);
    verifier (p.modele().kit == juce::String (b.id) && juce::roundToInt (lire (p.seq->apvts, "densite")) == 20 && juce::roundToInt (lire (p.apvts, "p1_niveau")) == -7, "memoire : les sons seulement");
    p.porteeMemoire = PluginProcessor::pPattern;
    p.seq->rappelerMemoire (0);
    h.avancer (8.0);
    p.seq->rappelerMemoire (1);
    h.avancer (8.0);
    p.seq->rappelerMemoire (0);
    h.avancer (8.0);
    verifier (p.modele().kit == juce::String (b.id) && juce::roundToInt (lire (p.seq->apvts, "densite")) == 20, "memoire : le pattern seulement");
    h.t.joue = false;
    h.avancer (0.5);
    p.porteeMemoire = PluginProcessor::pTout;
    p.seq->rappelerMemoire (0);
    verifier (p.modele().kit == juce::String (a.id), "memoire : a l'arret, tout de suite");
    {
        // Les macros de Live : rangees avec la memoire, rappelees au meme instant, ou laissees en place
        const auto salete = PluginProcessor::idLive (live::rangMacro ("salete"));
        regler (p.apvts, salete, 70.0f);
        p.seq->rangerMemoire (2);
        regler (p.apvts, salete, 10.0f);
        p.seq->rangerMemoire (3, false); // depuis Sequences : le pattern seul
        verifier (p.memoireAvecMacros (2) && ! p.memoireAvecMacros (3), "memoire : les macros vont avec celles de Live seulement");
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        const auto tas_q = std::make_unique<PluginProcessor>();
        tas_q->setStateInformation (etat.getData(), (int) etat.getSize());
        h.t.joue = true;
        h.avancer (1.0);
        for (auto* q : { &p, tas_q.get() })
        {
            q->rappelMacros = false;
            if (q == &p)
            {
                q->seq->rappelerMemoire (2);
                h.avancer (8.0);
                verifier (std::abs (lire (q->apvts, salete) - 10.0f) < 0.1f, "memoire : macros laissees en place si on le choisit");
            }
            q->rappelMacros = true;
        }
        p.seq->rappelerMemoire (3);
        h.avancer (8.0);
        verifier (std::abs (lire (p.apvts, salete) - 10.0f) < 0.1f, "memoire : sans macros, rien ne bouge");
        p.seq->rappelerMemoire (2);
        const auto rang = (size_t) live::rangMacro ("salete");
        float vu = 0.0f;
        for (int k = 0; k < 400 && vu < 0.6f; ++k) // l'interface dort : l'audio les prend seul
        {
            h.avancer (0.02, {}, false);
            vu = p.valeursLive[rang].load();
        }
        verifier (std::abs (vu - 0.7f) < 0.01f && std::abs (lire (p.apvts, salete) - 10.0f) < 0.1f, "memoire : l'audio prend les macros a la bascule, sans l'interface");
        h.avancer (0.5);
        verifier (std::abs (lire (p.apvts, salete) - 70.0f) < 0.1f, "memoire : macros rappelees");
        regler (p.apvts, salete, 20.0f);
        h.avancer (0.5);
        verifier (std::abs (p.valeursLive[rang].load() - 0.2f) < 0.01f, "memoire : la main reprend les macros apres le rappel");
        tas_q->seq->rappelerMemoire (2); // a l'arret, dans le projet relu
        verifier (std::abs (lire (tas_q->apvts, salete) - 70.0f) < 0.1f, "memoire : les macros sont gardees dans le projet");
        h.t.joue = false;
        h.avancer (0.5);
    }
    p.seq->viderMemoire (0);
    verifier (! p.memoireAvecSons (0) && p.memoireAvecSons (1), "memoire : videe des deux cotes");
}

void testMuets()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    regler (p.apvts, "p2_coupe", 1.0f);
    p.accorder();
    verifier (p.seq->piste_muette (1), "muet : coupe dans Kit, coupe dans la grille");
    p.seq->basculerMuet (4);
    p.accorder();
    verifier (lire (p.apvts, "p5_coupe") > 0.5f && lire (p.apvts, "p2_coupe") > 0.5f, "muet : coupe dans la grille, coupe dans Kit");
    p.seq->basculerMuet (4);
    p.accorder();
    verifier (lire (p.apvts, "p5_coupe") < 0.5f && ! p.seq->piste_muette (4), "muet : rendu");

    // Une memoire qui rend le kick : son premier coup sonne, meme si l'interface n'a pas encore suivi
    auto rendreMemoire = [] (bool coupeAvant) {
        const auto tas_q = std::make_unique<PluginProcessor>();
        auto& q = *tas_q;
        q.porteeMemoire = PluginProcessor::pPattern;
        q.seq->rangerMemoire (0);
        for (int i = 0; i < nbPistes; ++i)
            if (i != 0)
                regler (q.apvts, PluginProcessor::id (i, "niveau"), -60.0f);
        if (coupeAvant)
            regler (q.apvts, "p1_coupe", 1.0f);
        q.accorder();
        regler (q.seq->apvts, "bascule", 1.0f);
        q.seq->synchroniser();
        Banc h (q);
        h.avancer (2.0);
        q.seq->rappelerMemoire (0);
        h.avancer (4.0, {}, false); // l'interface dort
        const auto fin = h.avancer (4.0, {}, false);
        q.seq->synchroniser();
        q.accorder();
        h.avancer (0.5);
        return std::pair { crete (fin), lire (q.apvts, "p1_coupe") };
    };
    const auto [avec, m1] = rendreMemoire (true);
    const auto [sans, m2] = rendreMemoire (false);
    verifier (sans > 0.05f && avec > 0.9f * sans && m1 < 0.5f, "muet : une memoire rend le kick sans attendre l'interface (" + juce::String (avec, 2) + " / " + juce::String (sans, 2) + ")");
}

/** Eteindre le sequenceur, contourner le plugin ou couper la sortie MIDI en pleine lecture : rien ne reste tenu. */
void testArret()
{
    for (int cas = 0; cas < 3; ++cas)
    {
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        p.sortieMidi = true;
        Banc h (p);
        std::array<int, 128> tenues {};
        auto suivre = [&] {
            for (const auto m : h.midi)
                if (m.getMessage().isNoteOn())
                    tenues[(size_t) m.getMessage().getNoteNumber()] = 1;
                else if (m.getMessage().isNoteOff())
                    tenues[(size_t) m.getMessage().getNoteNumber()] = 0;
        };
        auto total = [&] { return std::accumulate (tenues.begin(), tenues.end(), 0); };
        for (int k = 0; k < 4000 && total() == 0; ++k)
            h.avancer (0.01, suivre);
        const int avant = total();
        if (cas == 0)
            regler (p.apvts, "seq_actif", 0.0f);
        if (cas == 1)
            p.sortieMidi = false;
        if (cas == 2)
        {
            h.midi.clear();
            p.processBlockBypassed (h.b, h.midi);
            suivre();
        }
        else
            h.avancer (0.01, suivre);
        verifier (avant > 0 && total() == 0, "arret " + juce::String (cas) + " : " + juce::String (avant) + " note tenue, puis aucune");
        if (cas == 0)
        {
            p.seq->rangerMemoire (3);
            p.seq->rappelerMemoire (3);
            verifier (! p.seq->hostPlaying.load() && p.seq->memoireArmee() < 0, "arret : eteint, une memoire se rappelle tout de suite");
        }
    }
}

void testPresnare()
{
    // Presence a fond, fills et roulements partout : aucun elan ne doit viser un coup de fill
    int elans = 0, surFill = 0, sansCoup = 0;
    for (int graine : { 3, 77, 512, 4021 })
    {
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        p.modifier ([] (Modele& m) {
            auto& e = m.r.pistes[2].elan;
            e.type = (uint8_t) TypeElan::aspire;
            e.presence = 1.0f;
            e.longueur = 2;
        });
        regler (p.seq->apvts, "graine", (float) graine);
        regler (p.seq->apvts, "energie", 90.0f);
        regler (p.seq->apvts, "variation", 90.0f);
        for (int i = 1; i <= 4; ++i)
            regler (p.seq->apvts, "fill_" + juce::String (i), 1.0f);
        Banc h (p);
        double vise = -1.0e18;
        h.avancer (64.0, [&] {
            if (vise > -1.0e17 && h.t.ppq > vise + 0.03)
            {
                const auto g = (size_t) (((int64_t) std::floor (vise * 4.0 + 0.5)) % p.nbPas.load());
                sansCoup += p.pasJoues[2][g].load() <= 0.0f ? 1 : 0;
                surFill += p.seq->fillEnCours.load() ? 1 : 0;
                vise = -1.0e18;
            }
            if (const double e = p.elanVise (2); e > h.t.ppq && std::abs (e - vise) > 0.05)
            {
                vise = e;
                ++elans;
            }
        });
    }
    verifier (elans > 8 && surFill == 0 && sansCoup == 0, "presnare : " + juce::String (elans) + " elans, " + juce::String (surFill) + " sur un fill, " + juce::String (sansCoup) + " sans snare");
}

void testCourbes()
{
    auto jouer = [] (int parametre, int cc) {
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        for (int i = p.seq->courbes().nb - 1; i >= 0; --i)
            p.seq->supprimerCourbe (i);
        if (parametre >= 0)
        {
            p.seq->ajouterCourbe();
            auto c = p.seq->courbes().c[0];
            c.par = (uint8_t) parametre;
            c.cc = (uint8_t) cc;
            c.cible = dds::courbes::gTout;
            p.seq->modifierCourbe (0, c);
        }
        Banc h (p);
        return h.avancer (8.0);
    };
    const auto sans = jouer (-1, 0);
    using namespace dds::courbes;
    for (const auto& [par, nom] : std::initializer_list<std::pair<int, const char*>> { { filtre, "filtre" }, { decay, "longueur" }, { volume, "volume" }, { pan, "panoramique" }, { effet, "reverbe" }, { ccLibre, "macro" } })
    {
        const auto avec = jouer (par, 3);
        verifier (ecart (sans, avec) > 0.01f && finie (avec) && crete (avec) < 1.0f, juce::String ("courbe : ") + nom + " bouge le son, ecart " + juce::String (ecart (sans, avec), 3));
    }
}

void testLive()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    regler (p.apvts, "live_drop_macro", 0.0f);
    regler (p.apvts, "live_fill_macro", 0.0f);
    auto rendu = [&p] {
        Banc h (p);
        return h.avancer (8.0);
    };
    const float swing = lire (p.seq->apvts, "swing");
    const auto neutre = rendu();
    juce::StringArray sourdes, folles;
    for (int i = 0; i < live::nbLive; ++i)
        for (float v : { 100.0f, -100.0f })
        {
            if (live::retiree (i))
                continue;
            if (v < 0.0f && ! live::macros[i].deuxSens)
                continue;
            regler (p.apvts, PluginProcessor::idLive (i), v);
            const auto s = rendu();
            if (ecart (neutre, s) < 0.02f)
                sourdes.add (juce::String (live::macros[i].id) + (v > 0 ? "+" : "-"));
            if (! finie (s) || crete (s) >= 1.0f)
                folles.add (live::macros[i].id);
            regler (p.apvts, PluginProcessor::idLive (i), 0.0f);
            p.accorder();
            regler (p.seq->apvts, "swing", swing);
            p.accorder();
        }
    verifier (sourdes.isEmpty(), "live : chaque macro s'entend " + sourdes.joinIntoString (" "));
    verifier (folles.isEmpty(), "live : aucune ne deborde " + folles.joinIntoString (" "));
    verifier (ecart (neutre, rendu()) < 1.0e-5f, "live : tout au neutre, le son d'avant");

    // Un drop pousse sa macro, puis la rend
    regler (p.apvts, "live_drop_macro", (float) (1 + live::rangMacro ("tension")));
    regler (p.apvts, "live_drop_dose", 80.0f);
    regler (p.seq->apvts, "drop_intensite", 5.0f);
    Banc h (p);
    h.avancer (4.0);
    p.seq->demanderDrop();
    float haut = 0.0f;
    const auto k = (size_t) live::rangMacro ("tension");
    h.avancer (24.0, [&] { haut = std::max (haut, p.valeursLive[k].load()); });
    verifier (haut > 0.6f && p.valeursLive[k].load() < 0.01f, "live : le drop pousse sa macro a " + juce::String (haut, 2) + " puis la lache");
}

/** TouchOSC : la page Live depuis la tablette (commandes 200 a 245). */
void testTablette()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    const auto m0 = p.montre();
    p.commanderTablette (208); // la macro 1 passe a la suivante, qui etait ailleurs : echange
    const auto m1 = p.montre();
    auto trie = m1.m;
    std::sort (trie.begin(), trie.end());
    verifier (m1.m[0] == live::macroVoisine (m0.m[0], 1), "tablette : macro suivante");
    verifier (std::adjacent_find (trie.begin(), trie.end()) == trie.end(), "tablette : jamais deux fois la meme macro");
    bool rolls = false;
    for (int i = 0; i < live::nbPadsLive * 2; ++i)
    {
        p.commanderTablette (i % 2 == 0 ? 220 : 221);
        for (const auto x : { p.montre().p[0], p.montre().p[1] })
            rolls = rolls || x == live::padRolls;
    }
    verifier (! rolls, "tablette : le pad Rolls a son bouton, il n'est pas propose");
    p.commanderTablette (230);
    p.commanderTablette (232);
    verifier (p.seq->fillTenu.load() && p.seq->padRollX.load() >= 0.0f, "tablette : fill et roll tenus");
    p.commanderTablette (231);
    p.commanderTablette (233);
    verifier (! p.seq->fillTenu.load() && p.seq->padRollX.load() < 0.0f, "tablette : fill et roll laches");
    const auto kicks = [&p] {
        int n = 0;
        const auto m = p.modele();
        for (int i = 0; i < nbPistes; ++i)
            n += m.r.pistes[(size_t) i].active != 0 && m.r.pistes[(size_t) i].groupe == droz::kit::gKick && p.parametre (i, "coupe")->getValue() > 0.5f ? 1 : 0;
        return n;
    };
    p.commanderTablette (234);
    verifier (kicks() > 0, "tablette : sans kick");
    p.commanderTablette (234);
    verifier (kicks() == 0, "tablette : les kicks reviennent");
    const auto coupees = [&p] {
        int n = 0;
        for (int i = 0; i < nbPistes; ++i)
            n += p.parametre (i, "coupe")->getValue() > 0.5f ? 1 : 0;
        return n;
    };
    for (const int note : { 252, 253 })
    {
        p.commanderTablette (note);
        const int n = coupees();
        p.commanderTablette (note);
        verifier (n > 0 && coupees() == 0, "tablette : une famille se coupe, puis revient (" + juce::String (note) + ")");
    }
    for (const int note : { 234, 235, 252, 253 })
        p.commanderTablette (note);
    int actives = 0;
    for (const auto& q : p.modele().r.pistes)
        actives += q.active != 0 ? 1 : 0;
    verifier (coupees() == actives, "tablette : les quatre familles couvrent toutes les pistes, une seule fois");
    for (const int note : { 234, 235, 252, 253 })
        p.commanderTablette (note);
    verifier (coupees() == 0, "tablette : tout est rendu");
    p.commanderTablette (249);
    const bool base = p.buildActif();
    p.commanderTablette (249);
    verifier (base && ! p.buildActif(), "tablette : Build, puis tout revient");
    p.commanderTablette (250);
    verifier (p.etapeBuild.load() == 0, "tablette : l'etape s'arrete a la premiere");
    p.commanderTablette (251);
    p.commanderTablette (254);
    verifier (p.etapeBuild.load() == 1 && p.cheminBuild.load() == PluginProcessor::nbChemins - 1, "tablette : etape suivante, chemin precedent");
    p.commanderTablette (255);
    p.commanderTablette (250);
    for (int g = 0; g < 3; ++g)
    {
        const auto kit = p.photo()->toString();
        p.commanderTablette (242); // les sons seulement
        p.commanderTablette (246 + g);
        const bool bouge = p.photo()->toString() != kit;
        p.commanderTablette (237);
        verifier (bouge && p.photo()->toString() == kit, "tablette : Developper, Contraster, Depouiller, puis avant (" + juce::String (g) + ")");
    }
    p.commanderTablette (241);
    verifier (p.porteeMemoire.load() == 1 && p.porteeVarier.load() == 1, "tablette : un seul « Agit sur »");
    p.commanderTablette (242);
    const auto x = p.photo()->toString();
    p.commanderTablette (236);
    const bool change = p.photo()->toString() != x;
    p.commanderTablette (237);
    verifier (change && p.photo()->toString() == x, "tablette : varier, puis avant");
}

/** Les trois pages : elles s'ouvrent, partagent la piste choisie, et rien ne reste tenu quand la fenetre se ferme. */
void testPages()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    Banc h (p);
    h.avancer (4.0);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* e = dynamic_cast<PluginEditor*> (ed.get());
    verifier (e->pageOuverte() == PluginEditor::sequences, "pages : le sequenceur allume ouvre Sequences");
    for (int k = 0; k < PluginEditor::nbPages; ++k)
    {
        e->ouvrir (k);
        h.avancer (1.0);
        for (int i = 0; i < 5; ++i)
            e->battre();
        const auto image = e->createComponentSnapshot (e->getLocalBounds());
        verifier (image.isValid() && e->pageOuverte() == k, "pages : la page " + juce::String (k + 1) + " se dessine");
    }
    e->choisirPiste (4);
    e->montrer (PluginEditor::mix);
    verifier (e->pageOuverte() == PluginEditor::synthese && e->pisteChoisie() == 4, "pages : la piste choisie reste en changeant de page");
    p.seq->fillTenu = true;
    p.seq->padRollX = 0.5f;
    e->laPageLive().lacher();
    verifier (! p.seq->fillTenu.load() && p.seq->padRollX.load() < 0.0f, "live : quitter la page relache fill et roll");
    p.editorBeingDeleted (e);
    ed.reset();
    ed.reset (p.createEditorAndMakeActive());
    e = dynamic_cast<PluginEditor*> (ed.get());
    verifier (e->pageOuverte() == PluginEditor::synthese, "pages : la fenetre rouvre sur la page quittee");
    p.editorBeingDeleted (e);
}

/** Le fill tenu change ce qui joue, et le lacher rend exactement le motif. */
void testTenir()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    regler (p.apvts, "live_fill_macro", 0.0f);
    auto rendu = [&p] (bool tenu) {
        p.seq->fillTenu = tenu;
        Banc h (p);
        const auto s = h.avancer (4.0);
        p.seq->fillTenu = false;
        return s;
    };
    const auto a = rendu (false), b = rendu (true), d = rendu (false);
    verifier (ecart (a, b) > 0.05f && finie (b) && crete (b) < 1.0f, "fill tenu : il s'entend");
    verifier (ecart (a, d) < 1.0e-5f, "fill tenu : lache, le motif d'avant revient");

    // Le solo est le meme des deux cotes
    using C = SeqProcessor::ChampPiste;
    p.accorder();
    regler (p.apvts, "p3_solo", 1.0f);
    p.accorder();
    verifier (p.seq->reglagePiste (2, C::solo) != 0, "solo : du son vers la grille");
    p.seq->reglerPiste (2, C::solo, 0);
    p.accorder();
    verifier (lire (p.apvts, "p3_solo") < 0.5f, "solo : de la grille vers le son");
}

/** L'export joue la meme chose que la lecture, a la bonne longueur. */
void testExport()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    regler (p.apvts, "p1_m1", 70.0f);
    Banc h (p, 512);
    const auto direct = h.avancer (16.0);
    const auto dossier = juce::File::createTempFile ("export");
    dossier.createDirectory();
    ExportAudio ex;
    juce::Array<juce::File> recus;
    ex.fini = [&recus] (const juce::Array<juce::File>& f) { recus = f; };
    verifier (ex.lancer (p, dossier.getChildFile ("tout.wav"), 4, false) && ! ex.lancer (p, dossier.getChildFile ("trop.wav"), 4, false), "export : un seul a la fois");
    ex.attendre();
    auto lireWav = [] (const juce::File& f) {
        juce::WavAudioFormat w;
        juce::AudioBuffer<float> b;
        if (std::unique_ptr<juce::AudioFormatReader> r (w.createReaderFor (f.createInputStream().release(), true)); r != nullptr)
        {
            b.setSize (2, (int) r->lengthInSamples);
            r->read (&b, 0, b.getNumSamples(), 0, true, true);
        }
        return b;
    };
    const auto s = lireWav (dossier.getChildFile ("tout.wav"));
    verifier (recus.size() == 1 && s.getNumSamples() == 384000, "export : 4 mesures a 120, " + juce::String (s.getNumSamples()) + " echantillons");
    float e = 0.0f;
    const int latence = p.getLatencySamples();
    for (int i = 0; i + latence < std::min (s.getNumSamples(), direct.getNumSamples()); ++i)
        e = std::max (e, std::abs (s.getSample (0, i) - direct.getSample (0, i + latence)));
    verifier (e < 1.0e-3f, "export : il sonne comme la lecture, ecart " + juce::String (e, 5));
    ex.lancer (p, dossier.getChildFile ("groupes.wav"), 1, true);
    ex.attendre();
    int sonnent = 0;
    for (const auto& f : recus)
        sonnent += crete (lireWav (f)) > 0.01f ? 1 : 0;
    verifier (recus.size() == 6 && sonnent >= 3, "export : un fichier par groupe, " + juce::String (recus.size()) + " fichiers dont " + juce::String (sonnent) + " qui sonnent");
    dossier.deleteRecursively();
}

/** Dans le live : Cosmogony (et la tablette derriere lui) mene le sequenceur, Orbiter entend les coups, comme avec les deux plugins separes. */
void testLiens()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    droz::boson::Lien lien;
    auto curseur = lien.teteActuelle();
    Banc h (p);
    h.avancer (6.0);
    int frappes = 0, sequenceurs = 0, machines = 0;
    for (droz::boson::Evenement e; lien.recevoir (curseur, e);)
    {
        frappes += e.type == droz::boson::TypeEvenement::frappe && e.source == droz::boson::Source::drumSequencer ? 1 : 0;
        sequenceurs += e.type == droz::boson::TypeEvenement::presence && e.source == droz::boson::Source::drumSequencer ? 1 : 0;
        machines += e.type == droz::boson::TypeEvenement::presence && e.source == droz::boson::Source::drumMachine ? 1 : 0;
    }
    verifier (frappes > 4 && sequenceurs > 0 && machines > 0, "liens : " + juce::String (frappes) + " frappes publiees, sequenceur et sons tous deux presents");

    constexpr uint64_t meneur = 0xC05A0002u;
    const auto ms = [] { return (uint64_t) juce::Time::getMillisecondCounter() + 1; };
    if (! lien.devenirMeneur (meneur, ms()))
    {
        std::printf ("  (un autre Cosmogony publie sur cette machine : la suite est sautee)\n");
        return;
    }
    droz::boson::Etat e;
    e.lecture = 1;
    e.drop = droz::boson::PhaseDrop::montee;
    e.monteeMesures = 2;
    e.mesureImpact = 16.0;
    e.positionNoires = 8.0;
    lien.publier (e);
    h.t.ppq = 8.0;
    h.joues = 8 * 24000;
    bool drop = false;
    float tension = 0.0f;
    h.avancer (6.0, [&] {
        lien.devenirMeneur (meneur, ms());
        lien.publier (e);
        drop = drop || p.seq->dropProgression.load() > 0.0f;
        tension = std::max (tension, p.valeursLive[(size_t) live::rangMacro ("tension")].load());
    });
    verifier (drop && tension > 0.1f, "liens : le drop de Cosmogony lance celui d'ici, et sa macro (" + juce::String (tension, 2) + ")");
    e = {};
    lien.publier (e);
    lien.quitterMeneur (meneur); // sous Linux la zone partagee survit au test : un meneur oublie fait echouer droz_live_tests

    p.seq->apvts.getParameter ("densite")->setValueNotifyingHost (0.5f);
    regler (p.apvts, "seq_actif", 0.0f);
    curseur = lien.teteActuelle();
    h.avancer (6.0);
    sequenceurs = 0;
    for (droz::boson::Evenement q; lien.recevoir (curseur, q);)
        sequenceurs += q.source == droz::boson::Source::drumSequencer ? 1 : 0;
    verifier (sequenceurs == 0, "liens : eteint, le sequenceur se tait aussi sur Boson");
}

/** Un morceau de demonstration : le motif, les macros, un fill tenu, un drop. */
int rendreDemo (const juce::File& f)
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    regler (p.apvts, "live_drop_dose", 70.0f);
    Banc h (p, 512);
    h.t.bpm = 140.0;
    regler (p.seq->apvts, "bascule", 1.0f);
    p.seq->synchroniser();
    juce::AudioBuffer<float> tout (2, 0);
    auto ajouter = [&] (double noires) {
        const auto s = h.avancer (noires);
        const int n = tout.getNumSamples();
        tout.setSize (2, n + s.getNumSamples(), true);
        for (int c = 0; c < 2; ++c)
            tout.copyFrom (c, n, s, c, 0, s.getNumSamples());
    };
    if (f.getFileName().contains ("tribal")) // les styles et les kits tribaux, l'un apres l'autre, puis un Build ; les niveaux face aux autres kits
    {
        const auto jouer = [&] (int style, const usine::Kit& k, double noires) {
            p.seq->choisirStyle (style);
            p.chargerKit (k);
            p.accorder();
            h.t.bpm = dds::styleDuRang (style).bpm > 0 ? dds::styleDuRang (style).bpm : 120.0;
            h.avancer (1.0);
            const int n = tout.getNumSamples();
            ajouter (noires);
            printf ("%-16s %-18s bpm %.0f crete %.2f efficace %.1f dB\n", dds::styleDuRang (style).nom, k.nom, h.t.bpm, (double) tout.getMagnitude (n, tout.getNumSamples() - n),
                    juce::Decibels::gainToDecibels ((double) tout.getRMSLevel (0, n, tout.getNumSamples() - n)));
        };
        const auto style = [] (const char* nom) {
            for (int s = 0; s < dds::donnees::nbStyles; ++s)
                if (std::strcmp (dds::styleDuRang (s).nom, nom) == 0)
                    return s;
            return 0;
        };
        for (const char* autre : { "Techno", "Trap", "House", "Breakbeat" }) // le repere, coupe ensuite
            jouer (style (autre), usine::kits()[(size_t) style (autre) % 12], 8.0);
        tout.setSize (2, 0);
        static constexpr const char* six[][2] = { { "Djembé", "djembe" }, { "Taïko", "taiko" }, { "Chamane", "chamane" }, { "Derbouka", "derbouka" }, { "Tribal techno", "tribaltek" }, { "Batucada", "batucada" } };
        for (const auto& q : six)
            jouer (style (q[0]), *usine::trouverKit (q[1]), 16.0);
        regler (p.apvts, "live_drop_macro", 0.0f); // puis un Build, chemin tribal
        for (int e = 0; e < PluginProcessor::nbEtapes; ++e)
        {
            p.reglerBuild (1, e);
            if (e == 0 && ! p.buildActif())
                p.basculerBuild();
            ajouter (8.0);
        }
        p.basculerBuild();
        ajouter (8.0);
    }
    else if (f.getFileName().contains ("0.10")) // kicks et styles retravailles, chacun sur un kit repris ; puis la snare de YoY sur le meme motif
    {
        static constexpr const char* six[][2] = { { "Techno", "ogre" }, { "House", "rebond" }, { "Trance", "eclat" }, { "Psytrance", "abysse" }, { "Organic house", "grenier" }, { "Boom bap", "feutre" } };
        for (const auto& q : six)
            if (const auto* k = usine::trouverKit (q[1]))
            {
                for (int s = 0; s < dds::donnees::nbStyles; ++s)
                    if (std::strcmp (dds::styleDuRang (s).nom, q[0]) == 0)
                    {
                        p.seq->choisirStyle (s);
                        h.t.bpm = dds::styleDuRang (s).bpm;
                    }
                p.chargerKit (*k);
                p.accorder();
                h.avancer (1.0);
                ajouter (15.0);
            }
        const auto y = yoy::Snare::creer();
        for (int k : { 0, 3, 7 })
        {
            y->presetUsine (k);
            for (int i = 0; i < nbPistes; ++i)
                if (p.modele().r.pistes[(size_t) i].machine == Machine::snare && p.modele().r.pistes[(size_t) i].varianteDe < 0)
                {
                    p.poserSnareYoy (i, *y);
                    break;
                }
            ajouter (8.0);
        }
    }
    else
    {
    ajouter (16.0);
    regler (p.apvts, "live_poids", 60.0f);
    regler (p.apvts, "live_salete", 45.0f);
    ajouter (14.0);
    p.seq->fillTenu = true;
    ajouter (2.0);
    p.seq->fillTenu = false;
    p.neutreLive();
    regler (p.apvts, "live_dub", 60.0f);
    ajouter (12.0);
    p.neutreLive();
    p.seq->demanderDrop();
    ajouter (28.0);
    }
    f.deleteFile();
    juce::WavAudioFormat w;
    std::unique_ptr<juce::OutputStream> flux = f.createOutputStream();
    auto e = w.createWriterFor (flux, juce::AudioFormatWriterOptions {}.withSampleRate (48000.0).withNumChannels (2).withBitsPerSample (24));
    return e != nullptr && e->writeFromAudioSampleBuffer (tout, 0, tout.getNumSamples()) ? 0 : 1;
}

void testPistes()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    p.accorder();
    const auto s = droz::kit::Son::cloche;
    p.seq->choisirSon (5, (int) s);
    p.accorder();
    const auto m = p.modele();
    verifier (m.r.pistes[5].son == s && m.r.pistes[5].machine == usine::sonDeDepart (s).machine && p.seq->sonDe (5) == s && p.seq->nomPiste (5) == juce::String::fromUTF8 (droz::kit::info (s).nom), "piste : le son choisi dans la grille arrive dans le kit");
    for (int i = 0; i < droz::kit::nbSons; ++i)
        if (usine::trouverSon (usine::sonDeDepart ((droz::kit::Son) i).id) == nullptr || (i > 0 && &usine::sonDeDepart ((droz::kit::Son) i) == &usine::sons().front()))
            verifier (false, "son de depart " + juce::String (i));
    const auto avant = p.modele().kit;
    p.porteeVarier = PluginProcessor::pPattern;
    const auto g = lire (p.seq->apvts, "graine");
    const auto x = p.photo()->toString();
    p.varierPortee();
    verifier (p.photo()->toString() == x, "varier : le pattern seulement");
    p.porteeVarier = PluginProcessor::pSons;
    const auto g2 = lire (p.seq->apvts, "graine");
    p.varierPortee();
    verifier (p.photo()->toString() != x && juce::exactlyEqual (g2, lire (p.seq->apvts, "graine")), "varier : les sons seulement");
    juce::ignoreUnused (g, avant);
}

void testCharge()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    Banc h (p, 128);
    h.avancer (4.0);
    using H = std::chrono::steady_clock;
    double pire = 0.0;
    auto t0 = H::now();
    auto t = t0;
    int blocs = 0;
    h.avancer (64.0, [&] { const auto m = H::now(); pire = std::max (pire, std::chrono::duration<double> (m - t).count()); t = m; ++blocs; }, false);
    const double total = std::chrono::duration<double> (H::now() - t0).count(), duree = 32.0;
    std::printf ("      charge : %.1f %% d'un coeur en moyenne, pire bloc %.2f ms pour 2,67\n", 100.0 * total / duree, pire * 1000.0);
    // Une macro du jeu qui bouge sans arret refait le motif : cela doit tenir aussi
    double pire2 = 0.0;
    int i = 0;
    t = H::now();
    h.avancer (16.0, [&] {
        const auto m = H::now();
        pire2 = std::max (pire2, std::chrono::duration<double> (m - t).count());
        regler (p.apvts, PluginProcessor::idLive (live::rangMacro ("densite")), 100.0f * std::sin (0.02f * (float) ++i));
        t = H::now();
    }, false);
    std::printf ("      charge : pire bloc %.2f ms pendant qu'une macro bouge\n", pire2 * 1000.0);
    verifier (total < duree * 0.6, "charge : tient en temps reel");
}
} // namespace

namespace
{
/** Les notes jouees, dans l'ordre : pas, note, velocite. */
std::vector<std::array<int, 3>> notesDe (Banc& h, double noires)
{
    std::vector<std::array<int, 3>> n;
    h.p.sortieMidi = true;
    h.avancer (noires, [&] {
        for (const auto m : h.midi)
            if (m.getMessage().isNoteOn())
                n.push_back ({ (int) std::floor (h.t.ppq * 4.0), m.getMessage().getNoteNumber(), m.getMessage().getVelocity() });
    });
    return n;
}

/** « Build » : chaque etape ajoute des sons, sans crash ni fill, la meme mesure en boucle ; puis exactement ce qu'il y avait. */
void testBase()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    regler (p.seq->apvts, "variation", 60.0f);
    p.accorder();
    const auto jouer = [&p] { Banc h (p); return notesDe (h, 32.0); };
    const auto sonsDe = [] (const auto& l) { std::set<int> s; for (const auto& n : l) s.insert (n[1]); return s; };
    uint32_t crashs = 0;
    for (int v = 0; v < nbPistes; ++v)
        if (const auto& q = p.modele().r.pistes[(size_t) v]; q.active != 0 && q.son == droz::kit::Son::crash)
            crashs |= 1u << v;
    const auto avant = jouer();
    p.basculerBuild();
    for (int ch = 0; ch < PluginProcessor::nbChemins; ++ch)
    {
        uint32_t precedent = 0;
        bool monte = true, sansCrash = true;
        for (int e = 0; e < PluginProcessor::nbEtapes; ++e)
        {
            p.reglerBuild (ch, e);
            const uint32_t m = p.seq->baseMasque.load();
            monte = monte && m != 0 && (m & precedent) == precedent;
            sansCrash = sansCrash && (m & crashs) == 0;
            precedent = m;
        }
        verifier (monte && sansCrash, "build : " + juce::String::fromUTF8 (PluginProcessor::nomChemin (ch)) + ", chaque etape garde les sons d'avant, jamais de crash");
    }
    p.reglerBuild (0, 1);
    p.accorder();
    const auto base = jouer();
    const auto sons = sonsDe (base);
    bool boucle = true;
    std::array<std::vector<std::array<int, 2>>, 8> mesures;
    for (const auto& n : base)
        if (n[0] / 16 < 8)
            mesures[(size_t) (n[0] / 16)].push_back ({ n[0] % 16, n[1] });
    verifier (p.buildActif() && ! base.empty() && sons.size() <= 3 && base.size() < avant.size(), "build, kick snare hat : " + juce::String ((int) sons.size()) + " sons, " + juce::String ((int) base.size()) + " coups au lieu de " + juce::String ((int) avant.size()));
    for (auto& m : mesures) // le placement humain croise deux coups du meme pas
        std::sort (m.begin(), m.end());
    for (int k = 2; k < 7; ++k)
        boucle = boucle && mesures[(size_t) k] == mesures[1];
    verifier (boucle, "build : la meme mesure, sans fill ni variation");
    p.seq->fillTenu = true;
    const auto rempli = jouer();
    p.seq->fillTenu = false;
    verifier (p.buildActif() && rempli.size() > 0 && rempli != base, "build : un fill tenu joue quand meme");
    // Roll sur la snare, alors que l'etape ne la garde pas
    p.reglerBuild (4, 0);
    p.reglerRouleur (PluginProcessor::rSnare);
    const auto hatSeul = jouer();
    p.seq->padRollY = 0.75f;
    p.seq->padRollX = 0.5f;
    const auto roule = jouer();
    p.reglerRouleur (PluginProcessor::rTourne);
    const auto tourne = sonsDe (jouer());
    p.seq->padRollX = -1.0f;
    p.reglerRouleur (PluginProcessor::rHat);
    verifier (sonsDe (hatSeul).size() == 1 && sonsDe (roule).size() == 2 && roule.size() > 2 * hatSeul.size(), "roll : la snare roule, meme absente de l'etape");
    verifier (tourne.size() >= 3, "roll : a tour de role, " + juce::String ((int) tourne.size()) + " sons");
    // Un drop : la montee part de l'etape, l'impact ouvre tout et eteint Build
    p.reglerBuild (0, 0);
    regler (p.seq->apvts, "drop_montee", 0.0f);
    p.seq->demanderDrop();
    jouer();
    verifier (! p.buildActif(), "build : l'impact d'un drop rend les sequences completes");
    p.basculerBuild();
    juce::MemoryBlock etat;
    p.reglerBuild (3, 2);
    p.getStateInformation (etat);
    p.basculerBuild();
    const auto tas_q = std::make_unique<PluginProcessor>();
    tas_q->setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (! tas_q->buildActif() && tas_q->cheminBuild.load() == 3 && tas_q->etapeBuild.load() == 2, "build : le chemin et l'etape sont dans le projet, le bouton revient eteint");
}

/** Crashs rares et drops legers. */
void testLeger()
{
    const auto crashs = [] (const char* style) {
        const auto tas_p = std::make_unique<PluginProcessor>();
        auto& p = *tas_p;
        for (int i = 0; i < p.seq->apvts.getParameter ("style")->getNumSteps(); ++i)
            if (std::strcmp (dds::styleDuRang (i).nom, style) == 0)
                regler (p.seq->apvts, "style", (float) i);
        Banc h (p, 512);
        int n = 0;
        for (const auto& x : notesDe (h, 256.0))
            n += x[1] == 49 || x[1] == 57 || x[1] == 55 || x[1] == 52 ? 1 : 0;
        return n;
    };
    const int house = crashs ("Deep house"), jungle = crashs ("Jungle");
    verifier (house == 0 && jungle <= 4, "crashs : " + juce::String (house) + " en deep house, " + juce::String (jungle) + " en jungle sur 64 mesures");

    // Plus l'intensite monte, plus la montee du drop s'eloigne du groove
    const auto ecartDrop = [] (int intensite) {
        std::array<std::vector<std::array<int, 3>>, 2> n;
        for (int avec = 0; avec < 2; ++avec)
        {
            const auto tas_p = std::make_unique<PluginProcessor>();
            auto& p = *tas_p;
            regler (p.apvts, "live_drop_macro", 0.0f);
            regler (p.seq->apvts, "drop_intensite", (float) intensite);
            p.accorder();
            Banc h (p, 512);
            h.avancer (8.5);
            if (avec == 1)
                p.seq->demanderDrop();
            n[(size_t) avec] = notesDe (h, 7.5);
        }
        // jusqu'a l'impact ; les notes, sans la force
        std::set<std::array<int, 2>> a, b;
        for (const auto& [de, vers] : { std::pair { &n[0], &a }, { &n[1], &b } })
            for (const auto& x : *de)
                if (x[0] < 64)
                    vers->insert ({ x[0], x[1] });
        int d = 0;
        for (const auto& x : a) d += b.count (x) == 0 ? 1 : 0;
        for (const auto& x : b) d += a.count (x) == 0 ? 1 : 0;
        return d;
    };
    std::array<int, 5> d {};
    juce::String t;
    for (int i = 0; i < 5; ++i)
        t << (d[(size_t) i] = ecartDrop (i + 1)) << " ";
    verifier (d[0] <= d[1] && d[1] <= d[2] && d[2] < d[3] && d[3] < d[4] && d[0] <= 2, "drops : notes changees de 1 a 5 : " + t);
}

/** Complexite et Asymetrie changent vraiment le motif, sans toucher au 1 du kick, au backbeat ni a ce qu'on dessine. */
void testForme()
{
    const auto cases = [] (const dds::Motif& a, const dds::Motif& b) {
        int n = 0;
        for (int v = 0; v < dds::maxPistes; ++v)
            for (int s = 0; s < 16; ++s)
            {
                const auto &x = a.pistes[v].pas[s], &y = b.pistes[v].pas[s];
                n += x.on != y.on || (x.on && x.roll != y.roll) ? 1 : 0;
            }
        return n;
    };
    static constexpr float crans[] = { 0.0f, 0.2f, 0.4f, 0.7f, 1.0f };
    juce::StringArray faibles, casses;
    double total[2][5] {};
    int styles = 0;
    for (int st = 0; st < dds::donnees::nbStyles; ++st)
    {
        const auto& style = dds::styleDuRang (st);
        if (style.cache || style.pas != 16)
            continue;
        ++styles;
        for (int quoi = 0; quoi < 2; ++quoi)
        {
            double course = 0.0;
            for (int g = 1; g <= 8; ++g)
            {
                std::array<dds::Motif, 5> m;
                dds::Motif b;
                for (size_t k = 0; k < 5; ++k)
                {
                    dds::Reglages r;
                    r.style = st;
                    r.leger = true;
                    r.graine = (uint32_t) (g * 131);
                    (quoi == 0 ? r.complexite : r.symetrie) = quoi == 0 ? crans[k] : 1.0 - crans[k];
                    dds::generer (r, m[k], b);
                }
                for (size_t k = 0; k < 5; ++k)
                {
                    if (m[k].pistes[0].pas[0].on != m[2].pistes[0].pas[0].on)
                        casses.addIfNotAlreadyThere (style.nom);
                    if (k != 2)
                    {
                        const int n = cases (m[k], m[k < 2 ? k + 1 : k - 1]);
                        total[quoi][k] += n / 8.0;
                        course += n / 8.0;
                    }
                }
            }
            if (course < 10.0)
                faibles.add (juce::String (style.nom) + (quoi == 0 ? " complexite " : " asymetrie ") + juce::String (course, 1));
        }
    }
    juce::String t;
    bool assez = true;
    for (auto& q : total)
        for (int k : { 0, 1, 3, 4 })
        {
            t << juce::String (q[k] / styles, 1) << " ";
            assez = assez && q[k] / styles >= 4.0;
        }
    verifier (assez, "forme : chaque quart de tour change au moins quatre cases en moyenne : " + t);
    verifier (faibles.size() <= 2, "forme : aucun style ne reste sourd : " + faibles.joinIntoString (", ")); // le metal est deja tout droit
    verifier (casses.isEmpty(), "forme : le 1 du kick ne bouge pas " + casses.joinIntoString (" "));
}

/** 0.9 : un raccourci de Live et son reglage d'origine sont le meme bouton, dans les deux sens. */
void testRaccourcis()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    bool departs = true, aller = true, retour = true;
    for (int k = 0; k < live::nbRaccourcis; ++k)
    {
        const auto& r = live::raccourcis[k];
        auto* la = p.reglageDuRaccourci (k);
        const auto id = PluginProcessor::idLive (live::rangMacro (r.id));
        const auto vu = [&] { return live::versReglage (r, la->convertFrom0to1 (la->getValue())); };
        if (juce::String (r.id) != "swing") // celui du style
            departs = departs && std::abs (live::versReglage (r, la->convertFrom0to1 (la->getDefaultValue())) - r.depart) < 0.01f;
        for (float v : { 60.0f, 100.0f, 0.0f })
        {
            regler (p.apvts, id, v);
            p.accorder();
            aller = aller && std::abs (vu() - live::lu (r, v)) <= 0.51f && std::abs (lire (p.apvts, id) - v) < 0.1f;
        }
        const float x = r.bas + 0.8f * (r.haut - r.bas);
        la->setValueNotifyingHost (la->convertTo0to1 (live::versReglage (r, x)));
        p.accorder();
        retour = retour && std::abs (live::lu (r, lire (p.apvts, id)) - vu()) < 0.1f && p.apvts.getParameter (id)->getCurrentValueAsText() == juce::String (juce::roundToInt (vu()));
        p.accorder();
        retour = retour && std::abs (vu() - x) <= 0.51f;
    }
    verifier (departs, "raccourcis : le milieu du potard est le depart du reglage");
    verifier (aller, "raccourcis : tourner dans Live tourne le reglage");
    verifier (retour, "raccourcis : tourner le reglage tourne Live, avec la meme valeur ecrite");
    juce::MemoryBlock etat;
    const float x = lire (p.seq->apvts, "complexite");
    p.getStateInformation (etat);
    const auto tas_q = std::make_unique<PluginProcessor>();
    tas_q->setStateInformation (etat.getData(), (int) etat.getSize());
    tas_q->accorder();
    verifier (juce::exactlyEqual (lire (tas_q->seq->apvts, "complexite"), x), "raccourcis : un projet relu garde le reglage");
    p.neutreLive();
    p.accorder();
    verifier (juce::exactlyEqual (lire (p.seq->apvts, "complexite"), 40.0f) && juce::exactlyEqual (lire (p.apvts, "kit_largeur"), 100.0f), "raccourcis : Neutre les ramene au depart");
    // Un projet d'avant la 0.9 : la dose du raccourci s'ajoutait au reglage, elle passe dedans
    regler (p.seq->apvts, "densite", 50.0f);
    p.accorder();
    p.getStateInformation (etat);
    auto vieux = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize());
    vieux->removeAttribute ("live_build");
    for (auto* x : vieux->getChildIterator())
        if (x->getStringAttribute ("id") == "live_densite")
            x->setAttribute ("value", 40.0);
    juce::AudioProcessor::copyXmlToBinary (*vieux, etat);
    const auto tas_r = std::make_unique<PluginProcessor>();
    tas_r->setStateInformation (etat.getData(), (int) etat.getSize());
    tas_r->accorder();
    verifier (std::abs (lire (tas_r->seq->apvts, "densite") - 70.0f) < 0.6f, "raccourcis : un projet d'avant garde sa densite (" + juce::String (lire (tas_r->seq->apvts, "densite")) + ")");
    // Export hors ligne : l'automation du raccourci joue sans que l'interface tourne
    {
        Banc x (p);
        x.avancer (0.1);
        regler (p.apvts, "live_densite", 60.0f);
        x.avancer (0.1, {}, false);
        const auto jouee = [&p] { const float x = p.seq->pousseVers ("densite"); return x < 0.0f ? lire (p.seq->apvts, "densite") : 100.0f * x; };
        const float seul = jouee(), brut = lire (p.seq->apvts, "densite");
        x.avancer (0.1);
        x.avancer (0.1);
        verifier (std::abs (seul - 80.0f) < 0.6f && std::abs (brut - 50.0f) < 0.6f && std::abs (jouee() - 80.0f) < 0.6f, "raccourcis : l'automation joue sans l'interface, et pas deux fois");
        regler (p.apvts, "live_densite", 0.0f);
        p.accorder();
    }
    // Une macro qui pousse un reglage se voit sur sa page
    regler (p.apvts, "live_energie", 80.0f);
    regler (p.apvts, "live_poids", 80.0f);
    Banc h (p);
    h.avancer (0.2);
    verifier (p.seq->pousseVers ("energie") > 0.6f && p.seq->pousseVers ("complexite") < 0.0f && p.decalagesPiece[(size_t) (live::kGrave - live::nbJeu)].load() > 0.3f, "macros : ce qu'elles poussent se lit sur les autres pages");
}

/** Le point d'entree du kick seul, les exclusions des hats, les layouts de Live. */
void testRetouches()
{
    Kick k;
    k.etendue = 24.0f;
    k.hauteur.n = 3;
    k.hauteur.p[0] = { 0.0f, 1.0f, 0.0f };
    k.hauteur.p[1] = { 0.3f, 0.25f, 0.0f };
    k.hauteur.p[2] = { 1.0f, 0.0f, 0.0f };
    ui::GrandVisuel::poserHauteur (k, 0, 48.0f, 1.0f);
    const bool monte = std::abs (k.hauteur.p[0].y * k.etendue - 48.0f) < 0.01f && std::abs (k.hauteur.p[1].y * k.etendue - 6.0f) < 0.01f && k.hauteur.p[2].y < 1.0e-6f;
    ui::GrandVisuel::poserHauteur (k, 0, 12.0f, 1.0f);
    verifier (monte && std::abs (k.hauteur.p[0].y * k.etendue - 12.0f) < 0.01f && std::abs (k.hauteur.p[1].y * k.etendue - 6.0f) < 0.01f, "kick : le point d'entree bouge seul");

    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    p.modifier ([] (Modele& m) { m.r.pistes[3].coupePistes = (1u << 2) | (1u << 5); });
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    const auto tas_q = std::make_unique<PluginProcessor>();
    tas_q->setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (tas_q->modele().r.pistes[3].coupePistes == ((1u << 2) | (1u << 5)), "exclusions : plusieurs pistes, gardees avec le projet");

    std::unique_ptr<PluginEditor> e (dynamic_cast<PluginEditor*> (p.createEditor()));
    e->ouvrir (PluginEditor::live);
    std::function<ui::PageLive* (juce::Component&)> chercher = [&] (juce::Component& c) -> ui::PageLive* {
        if (auto* q = dynamic_cast<ui::PageLive*> (&c))
            return q;
        for (auto* f : c.getChildren())
            if (auto* q = chercher (*f))
                return q;
        return nullptr;
    };
    auto* page = chercher (*e);
    verifier (page != nullptr, "layouts : la page Live s'ouvre");
    if (page == nullptr)
        return;
    const auto depart = page->layoutEnCours();
    p.changerMontre ([] (live::Montre& m) { std::swap (m.m[0], m.m[5]); m.p[0] = (int8_t) live::padRolls; m.ressort = true; });
    const auto autre = page->layoutEnCours();
    page->poserLayout (depart);
    const bool revenu = page->layoutEnCours() == depart;
    page->poserLayout (autre);
    verifier (autre != depart && revenu && page->layoutEnCours() == autre, "layouts : garder et reprendre");
    page->poserLayout ("n'importe quoi");
    verifier (page->layoutEnCours() == autre, "layouts : un texte illisible ne change rien");
    page->poserLayout ("vide vide energie poids sec dub radio metal 5 5 0 1 0");
    auto m = p.montre().m;
    std::sort (m.begin(), m.end());
    verifier (std::adjacent_find (m.begin(), m.end()) == m.end() && std::none_of (m.begin(), m.end(), [] (int8_t x) { return live::retiree (x); }), "layouts : une macro retiree est remplacee, sans doublon");
}

/** L'evolution : chaque cycle change ce qu'on entend, meme quand le DAW boucle sur 4 mesures ; tourner le reglage ne touche pas
    au cycle qui joue ; un retour rend le pattern de depart. Et la grille montre ce qui sonne. */
/** Le DAW boucle sur une ou deux mesures, a n'importe quel endroit d'un bloc : chaque kick part une fois, ni zero ni deux. */
void testBoucle()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    auto& a = p.seq->apvts;
    const double sr = 44100.0;
    const int blocMax = 512;
    int bloc = blocMax;
    p.setRateAndBufferSizeDetails (sr, blocMax);
    p.prepareToPlay (sr, blocMax);
    p.sortieMidi = true;
    Tete t;
    p.setPlayHead (&t);
    juce::AudioBuffer<float> b (std::max (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), blocMax);
    juce::MidiBuffer midi;
    int perdus = 0, doubles = 0, tours = 0, debuts = 0, fins = 0;
    for (int st = 0; st < dds::donnees::nbStyles; st += 3)
    {
        p.seq->choisirGroove (st, 100u + (uint32_t) st, 3);
        for (auto* id : { "fills", "var_1", "var_2", "var_3", "var_4", "arc" })
            regler (a, id, 0.0f);
        regler (a, "forme", 4.0f);
        regler (a, "humain", 12.0f);
        for (int mode = 0; mode < 7; ++mode) // 4 a 6 : petits blocs, coups en avance, un roll sur le premier kick ; 0, 1 : la boucle tombe dans un bloc ; 2 : l'hote coupe le bloc ; 3 : et arrondit sa position
        {
            static constexpr int blocs[] = { 512, 512, 512, 512, 64, 128, 512 }, avances[] = { 0, 0, 0, 0, -15, -3, -18 };
            bloc = blocs[mode];
            for (int ro = 0; ro < 5; ++ro)
                p.seq->reglerPlaceGroupe (ro, avances[mode], false);
            if (mode == 4)
                for (int partie = 0; partie < 2; ++partie)
                {
                    dds::Pas x {};
                    x.on = true;
                    x.vel = 110;
                    x.prob = 100;
                    x.roll = 3;
                    p.seq->ecrirePas (partie, 0, 0, x);
                }
            const double debut = mode == 0 ? 0.0 : 4.0 * ((st / 3 * 5 + mode) % 13), tour = 4.0;
            t.bpm = 117.0 + st;
            const double parEch = t.bpm / 60.0 / sr;
            double pos = debut;
            const auto un = [&] (int m, double ppq) {
                b.setSize (b.getNumChannels(), m, false, false, true);
                b.clear();
                midi.clear();
                t.ppq = ppq;
                p.processBlock (b, midi);
                for (const auto e : midi)
                {
                    debuts += e.getMessage().isNoteOn() ? 1 : 0;
                    fins += e.getMessage().isNoteOff() ? 1 : 0;
                }
                p.seq->synchroniser();
                p.accorder();
            };
            t.joue = false;
            un (bloc, pos);
            t.joue = true;
            // combien il en faut : ce que dit la carte de ce qui sonne
            auto carte = std::make_unique<SeqProcessor::CarteJouee>();
            p.seq->carteJouee (*carte, (int) (debut / 4.0));
            int n = 0;
            for (const auto& x : carte->pas[(int) (debut / 4.0) % 4][0])
                n += x.on ? std::max (1, (int) x.roll) : 0;
            uint32_t vu = p.seq->coups[0].load();
            for (int k = 0; k < 8;)
            {
                int m = bloc;
                if (mode >= 2)
                    m = std::min (m, std::max (1, (int) std::ceil ((debut + tour - pos) / parEch - 1.0e-6)));
                un (m, mode == 3 ? std::max (0.0, pos + ((k * 7919 + (int) (pos * 1000.0)) % 3 - 1) * 2.0e-4) : pos);
                pos += m * parEch;
                if (pos < debut + tour - 1.0e-9)
                    continue;
                pos -= tour;
                if (mode >= 2)
                    pos = debut;
                // on compte au milieu du tour suivant : loin de la couture
                ++k;
                const double milieu = debut + 1.9;
                while (pos < milieu)
                {
                    un (bloc, pos);
                    pos += bloc * parEch;
                }
                const uint32_t ici = p.seq->coups[0].load();
                if (k >= 2)
                {
                    ++tours;
                    perdus += std::max (0, n - (int) (ici - vu));
                    doubles += std::max (0, (int) (ici - vu) - n);
                }
                vu = ici;
            }
        }
    }
    p.setPlayHead (nullptr);
    verifier (perdus == 0 && doubles == 0, "boucle du DAW : aucun kick perdu (" + juce::String (perdus) + ") ni double (" + juce::String (doubles) + ") sur " + juce::String (tours) + " tours");
    verifier (debuts > 500 && fins >= debuts * 9 / 10, "notes vers le DAW : chacune s'arrete (" + juce::String (debuts) + " debuts, " + juce::String (fins) + " fins)");
}

/** La fiche d'une case, « Tel quel », Build qui baisse le kit, les layouts livres. */
void testInfluences()
{
    const auto tas = std::make_unique<PluginProcessor>();
    auto& p = *tas;
    regler (p.apvts, "seq_actif", 1.0f);
    p.accorder();
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto& seq = *p.seq;
    auto& g = dynamic_cast<PluginEditor*> (ed.get())->laVueSequences().laGrille();
    using S = SeqProcessor;
    const auto poser = [&] (const char* id, float v) { auto* q = seq.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    juce::AudioBuffer<float> b (std::max (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels()), 256);
    juce::MidiBuffer m;
    p.setRateAndBufferSizeDetails (48000.0, 256);
    p.prepareToPlay (48000.0, 256);
    for (const char* id : { "live_vivant", "live_energie" })
        regler (p.apvts, id, 90.0f);
    poser ("variation", 90.0f);
    poser ("arc", 2.0f);
    for (int i = 0; i < 4; ++i)
        poser (("var_" + juce::String (i + 1)).toRawUTF8(), 1.0f);
    for (int i = 0; i < 40; ++i)
        p.processBlock (b, m);
    int vues = 0, tetues = 0;
    std::map<uint32_t, std::pair<int, int>> parEffet;
    for (float st : { 0.0f, 9.0f, 20.0f })
    {
        poser ("style", st);
        for (int v = 0; v < 12; ++v)
            for (int s = 0; s < 16; ++s)
                for (const auto& q : g.ficheDe (v, s).influences)
                    if (q.retirable)
                    {
                        const auto f = g.ficheDe (v, s);
                        g.retirer (f, q);
                        ++vues;
                        ++parEffet[q.effet].first;
                        for (const auto& r : g.ficheDe (v, s).influences)
                            if (r.effet == q.effet)
                            {
                                ++tetues;
                                ++parEffet[q.effet].second;
                            }
                        seq.annuler();
                        break;
                    }
    }
    for (const auto& [effet, n] : parEffet)
        std::printf ("    effet %u : %d retires, %d tetus\n", (unsigned) effet, n.first, n.second);
    verifier (vues > 30 && tetues == 0, "fiche : une influence retiree n'a plus prise sur la case (" + juce::String (vues) + " essais, " + juce::String (tetues) + " tetues)");

    // « Tel quel » : ce qui part est la grille, rien de plus, rien de moins
    seq.suspendus = S::telQuel;
    const auto r = seq.reglages();
    dds::Motif A, B;
    const auto& edi = seq.editions();
    dds::generer (r, A, B, &edi);
    auto carte = std::make_unique<S::CarteJouee>();
    seq.carteJouee (*carte, 0);
    int ecarts = 0, coups = 0;
    for (int k = 0; k < 4; ++k)
        for (int v = 0; v < 12; ++v)
            for (int s = 0; s < r.pas; ++s)
            {
                const bool ecrit = (dds::partieDe (r.forme, k) == 'B' ? B : A).pistes[v].pas[s].on;
                coups += ecrit ? 1 : 0;
                ecarts += ecrit != (carte->vel[k][v][s] != 0) ? 1 : 0;
            }
    verifier (coups > 20 && ecarts == 0, "tel quel : la grille seule (" + juce::String (coups) + " coups, " + juce::String (ecarts) + " ecarts)");
    seq.suspendus = 0u;

    p.reglerBuild (0, 0);
    p.basculerBuild();
    for (int i = 0; i < 400; ++i)
        p.processBlock (b, m);
    const float bas = p.baisseBuild;
    p.reglerBuild (0, PluginProcessor::nbEtapes - 1);
    for (int i = 0; i < 400; ++i)
        p.processBlock (b, m);
    verifier (bas > 0.95f && p.baisseBuild < 0.02f, "build : le kit baisse au depart et revient a zero quand tout joue");
    p.basculerBuild();

    for (const auto& l : ddm::live::layoutsDroz)
    {
        bool ok = true;
        const auto t = juce::StringArray::fromTokens (l.texte, " ", "");
        for (int i = 0; i < 8; ++i)
            ok = ok && ddm::live::rangMacro (t[i].toRawUTF8()) >= 0 && ! ddm::live::retiree (ddm::live::rangMacro (t[i].toRawUTF8()));
        for (int i = 8; i < 12; ++i)
            ok = ok && ! ddm::live::padRetire (t[i].getIntValue());
        verifier (ok && t.size() == 13, juce::String ("layout livre : ") + l.nom);
    }
    p.editorBeingDeleted (ed.get());
}

void testEvolution()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    auto& a = p.seq->apvts;
    Banc h (p, 2048);
    h.t.bpm = 240.0;
    regler (a, "evolution", 25.0f);
    std::unique_ptr<PluginEditor> e (dynamic_cast<PluginEditor*> (p.createEditor()));
    auto& g = e->laVueSequences().laGrille();
    using Carte = SeqProcessor::CarteJouee;
    const auto ecart = [] (const Carte& x, const Carte& y) {
        int n = 0;
        for (int k = 0; k < 4; ++k)
            for (int v = 0; v < dds::maxPistes; ++v)
                for (int s = 0; s < dds::maxPas; ++s)
                    n += x.vel[k][v][s] != y.vel[k][v][s] ? 1 : 0;
        return n;
    };
    const auto coups = [] (const Carte& x) {
        int n = 0;
        for (const auto& k : x.vel)
            for (const auto& v : k)
                for (auto q : v)
                    n += q != 0;
        return n;
    };
    int figes = 0, cycles = 0, bouges = 0, faux = 0, cases = 0, pires = 0;
    double derive = 0.0;
    juce::String ou;
    const int styles = dds::donnees::nbStyles;
    for (int st = 0; st < styles; st += 3)
    {
        h.t.joue = false;
        h.avancer (0.1);
        p.seq->choisirGroove (st, 100u + (uint32_t) st * 7u, 3);
        h.avancer (0.1);
        regler (a, "evolution", 25.0f);
        h.t.joue = true;
        h.joues = 0;
        h.t.ppq = 0.0;
        auto avant = std::make_unique<Carte>(), ici = std::make_unique<Carte>(), depart = std::make_unique<Carte>();
        for (int cy = 0; cy < 6; ++cy)
        {
            h.avancer (2.0);
            p.seq->carteJouee (*ici, p.seq->mesureJouee.load());
            if (cy == 0)
                *depart = *ici;
            else
            {
                ++cycles;
                const int n = ecart (*avant, *ici);
                if (n == 0)
                {
                    ++figes;
                    ou << " " << st << ":" << cy;
                }
                pires = std::max (pires, n);
            }
            if (cy == 3)
            {
                regler (a, "evolution", 90.0f);
                h.avancer (1.0);
                p.seq->carteJouee (*avant, p.seq->mesureJouee.load());
                bouges += ecart (*avant, *ici) != 0;
                regler (a, "evolution", 25.0f);
                h.avancer (1.0);
            }
            else
                h.avancer (2.0);
            // la grille, case par case
            for (int v = 0; v < 12; ++v)
                for (int s = 0; s < dds::longueurPiste (p.seq->reglages(), v) && dds::longueurPiste (p.seq->reglages(), v) == p.seq->reglages().pas && cy == 5; ++s)
                {
                    const auto q = g.etatCase (v, s);
                    const bool sonne = ici->vel[g.mesureVue()][v][s] != 0;
                    ++cases;
                    faux += (q.first && ! q.second) != sonne ? 1 : 0;
                }
            *avant = *ici;
            h.avancer (12.0);
            h.joues = 0; // le DAW boucle sur 4 mesures
            h.t.ppq = 0.0;
        }
        derive += std::abs (coups (*ici) - coups (*depart)) / (double) std::max (1, coups (*depart));
        if (st == 0)
        {
            h.avancer (1.0);
            p.seq->oublierEvolution();
            h.avancer (1.0);
            p.seq->carteJouee (*ici, p.seq->mesureJouee.load());
            verifier (ecart (*ici, *depart) == 0, "evolution : le retour rend le pattern de depart");
        }
    }
    // suspendue ou remise a zero en pleine lecture
    regler (a, "evolution", 0.0f);
    h.avancer (1.0);
    const bool dite = p.seq->cycleEvolution() > 0 && (p.seq->effetsActifs() & SeqProcessor::eEvolution) != 0;
    p.seq->suspendus = SeqProcessor::telQuel;
    h.avancer (1.0);
    verifier (dite && p.seq->cycleEvolution() == 0, "evolution : ce qu'elle a fait se dit, et « Tel quel » l'arrete en lecture");
    regler (a, "fills", 1.0f);
    const auto avec = p.seq->notesExport ({}).size();
    regler (a, "fills", 0.0f);
    const auto sans = p.seq->notesExport ({}).size();
    verifier (avec == sans && sans > 0, "export MIDI : « Tel quel » laisse les fills dehors");
    p.seq->suspendus = 0u;
    // un depart loin dans le morceau ne doit pas figer le son
    regler (a, "evolution", 50.0f);
    h.t.joue = false;
    h.avancer (0.1);
    h.t.joue = true;
    h.t.ppq = 16.0 * 100;
    h.joues = 0;
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    h.avancer (0.02);
    std::printf ("    depart au cycle 100 : %.1f ms\n", juce::Time::getMillisecondCounterHiRes() - t0);
    const int nb = (styles + 2) / 3;
    verifier (figes == 0, "evolution : chaque cycle change quelque chose, meme en boucle (" + juce::String (figes) + " figes sur " + juce::String (cycles) + ou + "), au plus " + juce::String (pires) + " cases");
    verifier (bouges == 0, "evolution : tourner le reglage ne change pas le cycle qui joue (" + juce::String (bouges) + ")");
    verifier (derive / nb < 0.15, "evolution : autant de coups apres 6 cycles, a " + juce::String (100.0 * derive / nb, 1) + " % pres");
    verifier (faux * 100 < cases, "grille : elle montre ce qui sonne, " + juce::String (faux) + " cases fausses sur " + juce::String (cases));
}

/** Ce qu'on dessine dans la grille gagne sur les macros, les variations, l'evolution et la densite des pads. */
void testGrille()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    auto& a = p.seq->apvts;
    regler (a, "variation", 100.0f);
    regler (a, "evolution", 80.0f);
    for (int i = 1; i <= 4; ++i)
        regler (a, "var_" + juce::String (i), 1.0f);
    regler (p.apvts, "live_densite", 80.0f);
    regler (p.apvts, "live_complexite", 90.0f);
    p.accorder();
    Banc h (p, 512);
    h.avancer (0.5);
    h.t.joue = false;
    h.avancer (0.5);
    std::unique_ptr<PluginEditor> e (dynamic_cast<PluginEditor*> (p.createEditor()));
    auto& g = e->laVueSequences().laGrille();
    g.suivre = false;
    const auto souris = juce::Desktop::getInstance().getMainMouseSource();
    const auto evenement = [&] (juce::Point<int> o, juce::ModifierKeys m) {
        const auto t = juce::Time::getCurrentTime();
        return juce::MouseEvent (souris, o.toFloat(), m, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &g, &g, t, o.toFloat(), t, 1, false);
    };
    const auto clic = [&] (int v, int s, bool droit = false) {
        const auto q = evenement (g.centreCase (v, s), droit ? juce::ModifierKeys::rightButtonModifier : juce::ModifierKeys::leftButtonModifier);
        g.mouseDown (q);
        g.mouseUp (q);
    };
    int rates = 0, essais = 0, calques = 0;
    for (int source = 0; source < 2; ++source) // pattern du generateur, puis grille dessinee (les macros y retouchent les pas ecrits)
    {
        if (source == 1)
            p.seq->grilleVide();
        for (int mesure : { 2, 3, 0 }) // une autre page de la grille : le premier clic compte
        {
            g.mesureAffichee = mesure;
            g.voirFills = true;
            for (int v = 0; v < 12; v += 2)
                for (int s = 1; s < 16; s += 3)
                {
                    const bool avant = g.pasMontre (v, s).on;
                    calques += avant != p.seq->editions().pas[g.partieVue()][v][s].on ? 1 : 0;
                    clic (v, s);
                    rates += g.pasMontre (v, s).on == avant ? 1 : 0;
                    ++essais;
                }
        }
    }
    verifier (rates == 0 && calques > 10, "grille : un clic pose ou enleve ce qu'on voit, " + juce::String (rates) + " rates sur " + juce::String (essais) + " (" + juce::String (calques) + " sous un calque)");

    // Les macros bougent : le dessin reste
    g.mesureAffichee = 2;
    std::vector<bool> dessin;
    const auto lireDessin = [&] {
        std::vector<bool> r;
        for (int v = 0; v < 12; v += 2)
            for (int s = 1; s < 16; s += 3)
                r.push_back (g.pasMontre (v, s).on);
        return r;
    };
    dessin = lireDessin();
    bool pareil = true;
    for (float x : { -100.0f, -50.0f, 50.0f, 100.0f })
        for (const char* id : { "live_densite", "live_complexite", "live_energie", "live_vivant" })
        {
            regler (p.apvts, id, x);
            h.avancer (0.1);
            pareil = pareil && lireDessin() == dessin;
            regler (p.apvts, id, 0.0f);
        }
    verifier (pareil, "grille : les macros ne changent pas ce qu'on a dessine");
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    const auto tas_q = std::make_unique<PluginProcessor>();
    tas_q->setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (std::memcmp (tas_q->seq->editions().def, p.seq->editions().def, sizeof (p.seq->editions().def)) == 0, "grille : un projet relu garde ce qui est dessine");

    // Ctrl + D : la piste et son son remplacent celle du dessous, une seule annulation rend les deux
    const int de = 4;
    g.pasMontre (de, 0);
    const int vers = g.pisteDuDessous (de);
    const auto kit = p.modele();
    e->choisirPiste (de);
    regler (p.apvts, PluginProcessor::id (de, "m2"), 81.0f);
    regler (p.apvts, PluginProcessor::id (vers, "m2"), 13.0f);
    std::vector<bool> ligne, avantVers;
    for (int s = 0; s < 16; ++s)
    {
        ligne.push_back (g.pasMontre (de, s).on);
        avantVers.push_back (p.seq->editions().def[0][vers][s] != 0);
    }
    const bool prise = g.commandeClavier (juce::KeyPress ('d', juce::ModifierKeys::commandModifier, 0));
    int memes = 0;
    for (int s = 0; s < 16; ++s)
        memes += p.seq->editions().pas[0][vers][s].on == p.seq->editions().pas[0][de][s].on || p.seq->editions().def[0][de][s] == 0 ? 1 : 0;
    verifier (prise && vers >= 0 && memes == 16 && p.modele().r.pistes[(size_t) vers].machine == kit.r.pistes[(size_t) de].machine
                  && std::abs (lire (p.apvts, PluginProcessor::id (vers, "m2")) - 81.0f) < 0.1f
                  && p.modele().r.pistes[(size_t) vers].note == kit.r.pistes[(size_t) vers].note,
              "Ctrl + D : la piste du dessous joue les memes pas avec le meme son");
    p.seq->annuler();
    bool rendue = true;
    for (int s = 0; s < 16; ++s)
        rendue = rendue && (p.seq->editions().def[0][vers][s] != 0) == avantVers[(size_t) s];
    verifier (rendue && p.modele().extra[(size_t) vers].son == kit.extra[(size_t) vers].son && std::abs (lire (p.apvts, PluginProcessor::id (vers, "m2")) - 13.0f) < 0.1f,
              "Ctrl + D : une annulation rend la piste et son son");
    p.seq->retablir();
    verifier (p.modele().r.pistes[(size_t) vers].machine == kit.r.pistes[(size_t) de].machine && std::abs (lire (p.apvts, PluginProcessor::id (vers, "m2")) - 81.0f) < 0.1f, "Ctrl + D : retablir refait les deux");

    // Les exclusions suivent : la copie du hat ferme coupe le hat ouvert, l'annulation rend celles d'avant
    p.modifier ([] (Modele& m) {
        for (auto& x : m.r.pistes)
            x.coupePistes = 0;
        m.r.pistes[6].coupePistes = 1u << 4;
        m.r.pistes[7].coupePistes = 1u << 9;
    });
    p.seq->dupliquerPiste (4, 9);
    const auto exclus = [&p] (int v) { return (int) p.modele().r.pistes[(size_t) v].coupePistes; };
    const bool suivent = exclus (6) == ((1 << 4) | (1 << 9)) && exclus (7) == 0;
    p.seq->annuler();
    verifier (suivent && exclus (6) == 1 << 4 && exclus (7) == 1 << 9, "Ctrl + D : les exclusions suivent la copie, l'annulation les rend");
    // Une nouvelle action, puis l'annuler et la refaire : la copie abandonnee ne revient pas
    const auto son9 = p.modele().extra[9].son;
    p.seq->tirerPiste (2);
    p.seq->annuler();
    p.seq->retablir();
    verifier (p.modele().extra[9].son == son9, "Ctrl + D : une copie annulee puis abandonnee ne revient pas");
    // Un projet relu entre la copie et une annulation
    p.seq->dupliquerPiste (4, 9);
    p.getStateInformation (etat);
    p.setStateInformation (etat.getData(), (int) etat.getSize());
    const auto relu = p.modele().extra[9].son;
    for (int i = 0; i < 3; ++i)
        p.seq->tirerPiste (2);
    while (p.seq->annuler()) {}
    verifier (p.modele().extra[9].son == relu, "Ctrl + D : apres un projet relu, annuler ne rend pas un ancien son");
    // Une grille vide le reste, meme tres complexe ; un pas ecrit se copie sans etre retouche deux fois
    regler (a, "complexite", 100.0f);
    p.seq->grilleVide();
    p.accorder();
    int notes = 0;
    g.voirFills = false;
    for (int v = 0; v < 16; ++v)
        for (int s = 0; s < 16; ++s)
            notes += p.seq->phraseActuelle (0xffffu).a[v][s].on ? 1 : 0;
    verifier (notes == 0, "grille : vide, elle le reste avec Complexite a fond (" + juce::String (notes) + ")");
    // Le roll tenu se voit la ou il joue
    p.seq->rollPistes = 1u << 1 | 1u << 9;
    p.seq->rollTourne = false;
    p.seq->padRollX = 0.5f;
    const bool deux = g.pasMontre (1, 3).roll > 1 && g.pasMontre (9, 3).roll > 1 && ! g.pasMontre (4, 3).on;
    p.seq->rollTourne = true;
    const bool tour = g.pasMontre (1, 0).on != g.pasMontre (9, 0).on && g.pasMontre (1, 0).on != g.pasMontre (1, 4).on;
    p.seq->padRollX = -1.0f;
    verifier (deux && tour, "grille : le roll tenu se voit sur ses pistes");
}

/** Varier, developper... : a la prochaine mesure, et ce qu'on a choisi seulement. */
void testIdees()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    regler (p.seq->apvts, "bascule", 1.0f); // a la mesure
    p.accorder();
    Banc h (p);
    h.avancer (5.0);
    const auto kit = p.photoDuKit();
    const auto graine = [&p] { return p.seq->phraseActuelle (0xffffu); };
    const auto pareil = [] (const auto& x, const auto& y) {
        for (int v = 0; v < 16; ++v)
            for (int s = 0; s < std::max (x.pas, y.pas); ++s)
                if (x.a[v][s].on != y.a[v][s].on || x.a[v][s].vel != y.a[v][s].vel)
                    return false;
        return true;
    };
    const auto avant = graine();
    p.porteeVarier = PluginProcessor::pTout;
    p.transformer (PluginProcessor::gVarier, 5);
    h.avancer (1.0);
    verifier (p.photoDuKit() == kit && pareil (graine(), avant), "idee : rien ne bouge avant la mesure");
    h.avancer (3.0);
    verifier (p.photoDuKit() != kit && ! pareil (graine(), avant), "idee : pattern et sons a la mesure");
    const auto kit2 = p.photoDuKit();
    const auto g2 = graine();
    p.porteeVarier = PluginProcessor::pSons;
    p.transformer (PluginProcessor::gDepouiller, 6);
    h.avancer (4.0);
    verifier (p.photoDuKit() != kit2 && pareil (graine(), g2), "idee : les sons seulement");
    const auto kit3 = p.photoDuKit();
    p.porteeVarier = PluginProcessor::pPattern;
    p.transformer (PluginProcessor::gDepouiller, 6);
    h.avancer (4.0);
    verifier (p.photoDuKit() == kit3, "idee : le pattern seulement");
    for (int i = 0; i < 3; ++i)
    {
        p.avantLive();
        p.accorder();
    }
    verifier (p.photoDuKit() == kit && pareil (graine(), avant), "idee : trois fois Avant rend le pattern et le kit du debut");

    // Varier change toujours quelque chose dans la grille, meme avec un petit Amount
    h.t.joue = false;
    h.avancer (0.5);
    p.porteeVarier = PluginProcessor::pPattern;
    int sansEffet = 0;
    for (const float dose : { 1.0f, 2.0f, 3.0f, 4.0f })
    {
        regler (p.seq->apvts, "dose", dose);
        for (int i = 0; i < 40; ++i)
        {
            const auto x = graine();
            p.transformer (PluginProcessor::gVarier, 1 + i);
            sansEffet += pareil (graine(), x) ? 1 : 0;
        }
    }
    // Une phrase posee, donc ecrite pas a pas, change aussi
    for (int i = 0; i < 20; ++i)
    {
        p.seq->appliquerPhrase (0xffffu, p.seq->phraseDroz (i, 3u + (uint32_t) i, 3));
        const auto x = graine();
        p.transformer (PluginProcessor::gVarier, 1 + i);
        sansEffet += pareil (graine(), x) ? 1 : 0;
    }
    verifier (sansEffet == 0, "idee : 160 fois Varier, 160 grilles differentes");
}

/** La synthese coupee ; une memoire prise dans Sequences garde le kit qu'elle avait ; les macros retirees. */
void testInterrupteurs()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    regler (p.apvts, "son_actif", 0.0f);
    {
        Banc h (p);
        const auto n = notesDe (h, 8.0);
        const auto s = h.avancer (4.0);
        h.t.joue = false;
        h.avancer (0.5);
        verifier (crete (s) < 1.0e-4f && ! n.empty(), "synthese coupee : silence, le sequenceur continue");
    }
    regler (p.apvts, "son_actif", 1.0f);
    p.chargerKit (usine::kits()[2]);
    p.seq->rangerMemoire (4, false);
    verifier (p.seq->memoire (4).pleine && ! p.memoireAvecSons (4), "memoire prise dans Sequences : le pattern seul");
    p.seq->rangerMemoire (4);
    p.chargerKit (usine::kits()[9]);
    p.seq->rangerMemoire (4, false);
    p.porteeMemoire = PluginProcessor::pSons;
    p.seq->rappelerMemoire (4);
    verifier (p.memoireAvecSons (4) && p.modele().kit == juce::String (usine::kits()[2].id), "memoire reprise dans Sequences : son kit reste");

    // Un projet qui montrait une macro retiree ou un pad retire montre ce qui les remplace
    p.changerMontre ([] (live::Montre& m) {
        for (int i = 0; i < live::nbLive; ++i)
            if (live::retiree (i))
                m.m[0] = (int8_t) i;
        for (int i = 0; i < live::nbPadsLive; ++i)
            if (live::padRetire (i))
                m.p[0] = (int8_t) i;
    });
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    const auto tas_q = std::make_unique<PluginProcessor>();
    tas_q->setStateInformation (etat.getData(), (int) etat.getSize());
    bool bon = true;
    auto m = tas_q->montre();
    for (const auto x : m.m) bon = bon && ! live::retiree (x);
    for (const auto x : m.p) bon = bon && ! live::padRetire (x);
    std::sort (m.m.begin(), m.m.end());
    verifier (bon && std::adjacent_find (m.m.begin(), m.m.end()) == m.m.end(), "macros retirees : remplacees, sans doublon");
}

/** La bibliotheque de cartes : ranger, masquer, nommer, charger a la bascule ou tout de suite. */
/** Une piste qui montre des notes s'entend : le tirage d'un pattern ne l'eteint jamais tout entiere. */
void testTirage()
{
    using Cartes = ddm::ui::Cartes;
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* e = dynamic_cast<PluginEditor*> (ed.get());
    auto& c = e->lesCartes();
    c.ouvrir (false);
    c.montrer (Cartes::Genre::tout);
    int pistes = 0, avant = 0, apres = 0, parties = 0;
    Cartes::Carte muette {};
    int pisteMuette = -1;
    const auto tas_m = std::make_unique<std::array<dds::Motif, 2>>();
    auto& m = *tas_m;
    for (const auto& q : c.visibles())
    {
        auto r = p.seq->reglages();
        r.style = q.style;
        r.graine = q.graine;
        r.intensite = q.energie;
        dds::generer (r, m[0], m[1], &p.seq->editions()); // les quatre pistes ajoutees y sont
        const auto cq = p.seq->calques();
        for (int v = 0; v < dds::maxPistes; ++v)
        {
            bool vue = false, sans = false, avec = false;
            for (int partie = 0; partie < 2; ++partie) // export d'une partie seule
            {
                bool ecrit = false, sort = false;
                for (int b = 0; b < 4; ++b)
                    for (int s = 0; s < r.pas; ++s)
                    {
                        const auto& x = m[static_cast<size_t> (partie)].pistes[v].pas[(b * r.pas + s) % dds::longueurPiste (r, v)];
                        ecrit = ecrit || (x.on && x.cd == 0);
                        sort = sort || dds::pasTire (r, cq, false, m[0], m[1], b, s, v, x, partie);
                    }
                parties += ecrit && ! sort ? 1 : 0;
            }
            for (int b = 0; b < 4; ++b)
                for (int s = 0; s < r.pas; ++s)
                {
                    const auto& x = m[dds::partieDe (r.forme, b) == 'B' ? 1 : 0].pistes[v].pas[s % dds::longueurPiste (r, v)];
                    vue = vue || (x.on && x.cd == 0);
                    auto seul = r;
                    seul.leger = false;
                    sans = sans || dds::pasTire (seul, cq, true, m[0], m[1], b, s, v, x);
                    avec = avec || dds::pasTire (r, cq, true, m[0], m[1], b, s, v, x);
                }
            pistes += vue ? 1 : 0;
            avant += vue && ! sans ? 1 : 0;
            apres += vue && ! avec ? 1 : 0;
            if (vue && ! sans && pisteMuette < 0 && v >= 8)
            {
                muette = q;
                pisteMuette = v;
            }
        }
    }
    verifier (pistes > 2000 && apres == 0, "tirage : aucune piste muette, " + juce::String (avant) + " sur " + juce::String (pistes) + " sans la regle, " + juce::String (apres) + " avec");
    verifier (parties == 0, "tirage : aucune piste muette dans l'export d'une partie seule (" + juce::String (parties) + ")");

    // En lecture, et un pas dessine a 50 % : il tombe une fois sur deux, pas toujours pareil
    if (pisteMuette >= 0)
    {
        c.charger (muette);
        p.seq->apvts.getParameter ("fills")->setValueNotifyingHost (0.0f);
        regler (p.apvts, PluginProcessor::id (pisteMuette, "solo"), 1.0f);
        p.accorder();
        Banc h (p);
        const auto b = h.avancer (16.0);
        verifier (b.getMagnitude (0, b.getNumSamples()) > 0.001f, "tirage : " + muette.nom + ", piste " + juce::String (pisteMuette + 1) + ", s'entend");
        h.t.joue = false;
        h.avancer (0.5);
    }
    auto r = p.seq->reglages();
    auto cq = p.seq->calques();
    cq.aLaMain[0][5] = cq.aLaMain[1][5] = 1u << 2;
    auto x = dds::note (100);
    x.prob = 50;
    int oui = 0;
    for (int bar = 0; bar < 400; ++bar)
        oui += dds::pasTire (r, cq, true, m[0], m[1], bar, 2, 5, x) ? 1 : 0;
    verifier (oui > 160 && oui < 240, "tirage : un pas dessine a 50 % tombe une fois sur deux (" + juce::String (oui) + " sur 400)");
}

/** 02/01/2027 (Zomban) : plus de patterns a kick sur chaque temps, dans les styles ou il n'y en avait aucun. */
/** La snare de YoY : son ecran pose un coup fini sur la piste, garde par le projet meme si son fichier disparait. */
void testYoy()
{
    PluginProcessor::dossierSnares().deleteRecursively();
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    Banc banc (p);
    banc.t.joue = false;
    const auto e = std::make_unique<PluginEditor> (p);
    int snare = -1;
    for (int i = 0; i < nbPistes && snare < 0; ++i)
        if (p.modele().r.pistes[(size_t) i].machine == Machine::snare)
            snare = i;
    const auto coup = [&] {
        banc.avancer (4.0);
        p.ecouter (snare);
        return banc.avancer (1.0);
    };
    const auto niveau = [] (const juce::AudioBuffer<float>& b) { return b.getRMSLevel (0, 0, b.getNumSamples()); };
    const auto ecart = [] (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b) {
        float d = 0.0f;
        for (int i = 0; i < a.getNumSamples(); ++i)
            d = std::max (d, std::abs (a.getSample (0, i) - b.getSample (0, i)));
        return d;
    };
    p.figer();
    const auto avant = p.photo()->toString();
    e->choisirPiste (snare);
    e->montrer (PluginEditor::son);
    auto& ecran = e->lEcranSnare();
    ecran.ouvrir (snare);
    verifier (ecran.isVisible() && ecran.snare() != nullptr && p.modele().sampleSeul (snare) && p.modele().extra[(size_t) snare].yoy.isNotEmpty(), "snare de YoY : l'ecran s'ouvre, la piste joue son coup");
    bool tous = true;
    double pire = 0.0;
    juce::String niveaux;
    for (int k = 0; k < yoy::Snare::nbPresetsUsine(); ++k)
    {
        ecran.snare()->presetUsine (k);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        ecran.snare()->onEcouter();
        pire = std::max (pire, juce::Time::getMillisecondCounterHiRes() - t0);
        const float n = niveau (banc.avancer (1.0));
        niveaux << juce::String (juce::Decibels::gainToDecibels (n), 1) << " ";
        tous = tous && std::isfinite (n) && n > 0.003f;
        banc.avancer (4.0);
    }
    verifier (tous, "snare de YoY : ses " + juce::String (yoy::Snare::nbPresetsUsine()) + " presets sonnent, niveaux dB " + niveaux + ", pose en " + juce::String (pire, 0) + " ms au pire");
    // Les macros restent quand le son change sous la main
    auto* macro = p.parametre (snare, "m1");
    macro->setValueNotifyingHost (0.7f);
    ecran.snare()->presetUsine (2);
    ecran.snare()->onEcouter();
    verifier (std::abs (macro->getValue() - 0.7f) < 0.01f, "snare de YoY : la macro reglee reste la quand le son change");
    banc.avancer (4.0);
    const auto voulu = coup();
    const auto nom = p.modele().nom (snare);
    ecran.fermer();
    const juce::File fichier (p.modele().extra[(size_t) snare].sample);
    verifier (! ecran.isVisible() && fichier.existsAsFile(), "snare de YoY : fermee, son coup est ecrit (" + nom + ", " + juce::String (fichier.getSize() / 1024) + " ko, reglages " + juce::String (p.modele().extra[(size_t) snare].yoy.length() / 1024) + " ko)");

    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    for (const bool sansFichier : { false, true })
    {
        CoupsYoy::vider(); // un autre jour
        if (sansFichier)
            PluginProcessor::dossierSnares().deleteRecursively();
        const auto tas_q = std::make_unique<PluginProcessor>();
        tas_q->setStateInformation (etat.getData(), (int) etat.getSize());
        Banc autre (*tas_q);
        autre.t.joue = false;
        const bool muette = tas_q->modele().extra[(size_t) snare].audio == nullptr;
        tas_q->refaireSnaresYoy();
        autre.avancer (4.0);
        tas_q->ecouter (snare);
        const float d = ecart (voulu, autre.avancer (1.0));
        verifier (muette == sansFichier && d < 0.001f, juce::String (sansFichier ? "snare de YoY : fichier disparu, le coup se refait" : "snare de YoY : le projet se rouvre pareil") + ", ecart " + juce::String (d, 5));
    }
    // Rouvrir l'ecran ne change rien au son
    const auto memoire = p.photo()->toString();
    ecran.ouvrir (snare);
    ecran.tic();
    verifier (p.photo()->toString() == memoire, "snare de YoY : rouvrir l'ecran ne touche pas a la piste");
    // Annuler pendant que l'ecran est ouvert : il suit, et se ferme quand la piste n'est plus a lui
    p.figer();
    bool jamaisMuette = true;
    for (int k = 0; k < 40 && p.annuler(); ++k)
    {
        const auto x = p.modele().extra[(size_t) snare];
        jamaisMuette = jamaisMuette && (x.yoy.isEmpty() || x.audio != nullptr);
        ecran.tic();
    }
    ecran.tic();
    verifier (jamaisMuette, "snare de YoY : annuler ne laisse jamais la piste muette");
    verifier (! ecran.isVisible() && p.photo()->toString() == avant, "snare de YoY : annuler rend le son d'avant et ferme l'ecran");
    // Un autre son la remplace vraiment ; un nom ecrit a la main reste, aussi apres avoir rouvert l'ecran
    ecran.ouvrir (snare);
    ecran.fermer();
    const auto sien = p.modele().nom (snare);
    ecran.ouvrir (snare);
    ecran.snare()->presetUsine (3);
    ecran.snare()->onEcouter();
    const auto suivi = p.modele().nom (snare);
    p.modifier ([snare] (Modele& k) { droz::kit::copierNom (k.r.pistes[(size_t) snare].nom, "Ma snare"); });
    ecran.snare()->presetUsine (4);
    ecran.snare()->onEcouter();
    verifier (sien != suivi && p.modele().nom (snare) == "Ma snare", "snare de YoY : le nom suit le preset (" + sien + ", " + suivi + "), un nom ecrit a la main reste");
    ecran.fermer();
    for (const auto& s : usine::sons())
        if (s.machine == Machine::snare)
        {
            p.chargerSon (snare, s);
            break;
        }
    verifier (p.modele().extra[(size_t) snare].yoy.isEmpty(), "snare de YoY : un son d'usine prend la suite");
}

/** Le lien miroir avec Riff : un faux Riff parle et ecoute par Boson. */
void testMiroir()
{
    namespace bo = droz::boson;
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    Banc banc (p);
    bo::Lien zone;
    bo::Pistes noms;
    constexpr uint64_t riff = 0x3456789abcdeull;
    constexpr uint32_t bas = (uint32_t) (riff & 0xffffffu);
    noms.poser (riff, bo::Source::riff, "Basse acide", (uint64_t) juce::Time::getMillisecondCounter() + 1);
    auto lecture = zone.teteActuelle();
    std::vector<bo::LienMiroir> recus;
    const uint32_t machine = p.pourBoson();
    bool entendue = false;
    const auto tourner = [&] {
        for (int i = 0; i < 2; ++i)
        {
            zone.envoyer (bo::presence (bo::Source::riff, riff, 300));
            banc.avancer (2.2);
            p.seq->resoudreLiens();
            p.suivreMiroir();
        }
        bo::Evenement e;
        while (zone.recevoir (lecture, e))
        {
            bo::LienMiroir l;
            if (e.type == bo::TypeEvenement::presence && e.source == bo::Source::drumMachine)
                entendue = entendue || (uint32_t) ((uint64_t) e.positionNoires & 0xffffffu) == machine;
            if (bo::lireLien (e, l) && l.dest == bas && l.source == machine)
                recus.push_back (l);
        }
    };
    uint8_t numero = 0;
    const auto regler = [&] (bo::Partie voix, bo::Partie part, bo::Relation r, bool nousAdaptons) {
        zone.envoyer (bo::lienMiroir (bo::Source::riff, { bas, machine, voix, part, r, nousAdaptons, ++numero }));
        tourner();
    };
    const auto st = [&] { return p.seq->structure(); };
    tourner();
    verifier (entendue && p.seq->pistesDuLive().contains ("Basse acide"), "miroir : les deux se voient");
    recus.clear();
    regler (bo::Partie::voix1, bo::Partie::snare, bo::Relation::evite, false);
    verifier (st().lien[1] != 0 && juce::String (st().lienNom[1]) == "Basse acide" && st().relation[1] == dds::inter::evite && st().autreAdapte == 2 && st().lien[0] == 0 && dds::inter::relation (st(), 2) == dds::inter::ignore,
              "miroir : regle dans Riff, le lien se voit sur la snare, et c'est Riff qui s'adapte");
    verifier (recus.empty(), "miroir : ce qui arrive ne repart pas");
    p.seq->modifierStructure ([] (dds::Structure& s) { s.relation[1] = dds::inter::reponse; s.autreAdapte = 0; });
    tourner();
    verifier (recus.size() == 1 && recus[0].partDest == bo::Partie::voix1 && recus[0].partSource == bo::Partie::snare && recus[0].relation == bo::Relation::reponse && ! recus[0].destAdapte && recus[0].numero == 2 && recus[0].source == machine,
              "miroir : change ici, Riff l'apprend une fois");
    numero = 2;
    zone.envoyer (bo::lienMiroir (bo::Source::riff, { bas, machine, bo::Partie::voix1, bo::Partie::snare, bo::Relation::suit, true, 1 }));
    tourner();
    verifier (st().relation[1] == dds::inter::reponse, "miroir : un vieux message ne revient pas en arriere");
    recus.clear();
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    regler (bo::Partie::voix1, bo::Partie::snare, bo::Relation::ignore, false);
    verifier (st().lien[1] == 0 && st().relation[1] == 0 && recus.empty(), "miroir : retire dans Riff, retire ici");
    p.setStateInformation (etat.getData(), (int) etat.getSize());
    tourner();
    verifier (st().lien[1] != 0 && recus.empty(), "miroir : un projet rouvert garde son lien et n'envoie rien");
    numero = 200; // apres une rouverture, son numero est accepte quel qu'il soit
    regler (bo::Partie::voix1, bo::Partie::snare, bo::Relation::suit, true);
    verifier (st().relation[1] == dds::inter::suit && st().autreAdapte == 0, "miroir : apres une rouverture, ce qu'il dit compte");
    p.seq->modifierStructure ([] (dds::Structure& s) { s.lien[1] = 0; s.relation[1] = 0; });
    tourner();
    verifier (recus.size() == 1 && recus[0].relation == bo::Relation::ignore && recus[0].partSource == bo::Partie::snare, "miroir : retire ici, Riff l'apprend");
    recus.clear();
    // Toute la batterie : quatre roles d'un bloc
    numero = 10;
    regler (bo::Partie::voix2, bo::Partie::tout, bo::Relation::suit, true);
    bool quatre = st().lien[4] == 0;
    for (int i = 0; i < 4; ++i)
        quatre = quatre && st().lien[i] != 0 && st().relation[i] == dds::inter::suit;
    p.seq->modifierStructure ([] (dds::Structure& s) { s.relation[2] = dds::inter::unisson; });
    tourner();
    for (int i = 0; i < 4; ++i)
        quatre = quatre && st().relation[i] == dds::inter::unisson;
    verifier (quatre && recus.size() == 1 && recus[0].partSource == bo::Partie::tout && recus[0].partDest == bo::Partie::voix2 && recus[0].numero == 12, "miroir : toute la batterie change d'un bloc, en un message");
    recus.clear();
    // Un lien pose ici ; la piste change de nom
    p.seq->modifierStructure ([] (dds::Structure& s) { for (int i = 0; i < 4; ++i) s.lien[i] = 0; });
    tourner();
    recus.clear();
    p.seq->modifierStructure ([] (dds::Structure& s) { s.lien[0] = dds::inter::hashNom ("Basse acide"); s.relation[0] = dds::inter::evite; });
    tourner();
    verifier (recus.size() == 1 && recus[0].partSource == bo::Partie::kick && recus[0].partDest == bo::Partie::tout && recus[0].relation == bo::Relation::evite, "miroir : un lien pose ici part vers Riff");
    noms.poser (riff, bo::Source::riff, "Basse ronde", (uint64_t) juce::Time::getMillisecondCounter() + 1);
    tourner();
    verifier (juce::String (st().lienNom[0]) == "Basse ronde" && recus.size() == 1, "miroir : la piste change de nom, le lien reste");
    noms.quitter (riff);
}

void testDroits()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    const auto base = tas_p->seq->reglages();
    const auto tas_m = std::make_unique<std::array<dds::Motif, 2>>();
    auto& m = *tas_m;
    const auto quatre = [&] (const dds::Motif& x) {
        bool oui = true;
        for (int s = 0; s < 16; s += 4)
            oui = oui && x.pistes[0].pas[s].on && x.pistes[0].pas[s].prob >= 100;
        return oui;
    };
    for (int i = 0; i < dds::catalogue().nb; ++i)
    {
        const auto& st = dds::styleDuRang (i);
        if (st.nbDroits == 0)
            continue;
        int nb = 0, droits = 0, casses = 0, seul = 0;
        for (int g = 1; g <= 60; ++g)
            for (int e = 1; e <= 5; ++e)
            {
                auto r = base;
                r.style = i;
                r.graine = static_cast<decltype (r.graine)> (g * 7919);
                r.intensite = e;
                dds::generer (r, m[0], m[1]);
                const bool a = quatre (m[0]), b = quatre (m[1]);
                ++nb;
                droits += a ? 1 : 0;
                casses += a != b ? 1 : 0;
                r.leger = false;
                dds::generer (r, m[0], m[1]);
                seul += quatre (m[0]) ? 1 : 0;
            }
        const double part = static_cast<double> (droits) / nb;
        verifier (std::abs (part - st.partDroits) < 0.2 && casses * 20 <= nb && (st.quatre || seul * 10 <= nb),
                  "droits : " + juce::String::fromUTF8 (st.nom) + ", kick sur chaque temps " + juce::String (100.0 * part, 0) + " % (vise " + juce::String (100.0 * st.partDroits, 0)
                      + "), A et B differents " + juce::String (casses) + ", Drum Sequencer seul " + juce::String (seul));
    }

    // Le kick d'un style droit varie d'un pattern a l'autre, sans quitter les temps (le Psytrance reste nu).
    for (int i = 0; i < dds::catalogue().nb; ++i)
    {
        const auto& st = dds::styleDuRang (i);
        if (! st.quatre || st.kickFixe || std::strcmp (st.nom, "Psytrance") == 0)
            continue;
        std::set<uint32_t> dessins;
        bool temps = true;
        for (int g = 1; g <= 24; ++g)
        {
            auto r = base;
            r.style = i;
            r.graine = static_cast<decltype (r.graine)> (g * 7919);
            r.intensite = 1 + g % 5;
            dds::generer (r, m[0], m[1]);
            for (const auto& x : m)
            {
                uint32_t k = 0;
                for (int s = 0; s < 16; ++s)
                    k |= x.pistes[0].pas[s].on ? 1u << s : 0u;
                dessins.insert (k);
                temps = temps && quatre (x);
            }
        }
        verifier (temps && dessins.size() >= (std::strcmp (st.famille, "Trance / Psy") == 0 ? 2u : 4u), "droits : " + juce::String::fromUTF8 (st.nom) + ", " + juce::String ((int) dessins.size()) + " dessins de kick, toujours sur les temps");
    }
}

void testCartes()
{
    using Cartes = ddm::ui::Cartes;
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto& c = dynamic_cast<PluginEditor*> (ed.get())->lesCartes();
    c.ouvrir (false);
    c.montrer (Cartes::Genre::tout);
    std::set<juce::String> cles;
    for (const auto& q : c.visibles())
        cles.insert (q.cle);
    verifier (cles.size() == c.visibles().size() && cles.size() >= 12u * 40u, "cartes : une cle par idee");
    {
        std::map<juce::String, std::set<juce::String>> noms;
        size_t n = 0;
        for (const auto& q : c.visibles())
            n += noms[q.groupe].insert (q.nom).second ? 1 : 0;
        verifier (n == c.visibles().size(), "cartes : pas deux fois le meme nom dans un style");
    }

    // A l'arret : tout de suite
    auto carte = c.visibles()[40];
    c.charger (carte);
    p.accorder();
    auto r = p.seq->reglages();
    verifier (r.style == carte.style && r.graine == carte.graine && r.intensite == carte.energie && c.nomEnCours() == carte.nom, "cartes : a l'arret, le pattern arrive tout de suite");

    // En lecture : a la mesure
    regler (p.seq->apvts, "bascule", 1.0f);
    {
        Banc h (p);
        h.avancer (5.0);
        const auto autre = c.visibles()[200];
        c.charger (autre);
        h.avancer (1.0);
        verifier (p.seq->reglages().graine == carte.graine && p.seq->reglages().style == carte.style, "cartes : en lecture, rien avant la mesure");
        h.avancer (3.0);
        verifier (p.seq->reglages().graine == autre.graine && p.seq->reglages().style == autre.style, "cartes : en lecture, a la mesure");
        h.t.joue = false;
        h.avancer (0.5);
    }

    // Masquer, dossier, derniers : relus par une autre fenetre
    c.masquer (carte.cle, true);
    verifier (std::none_of (c.visibles().begin(), c.visibles().end(), [&] (const auto& q) { return q.cle == carte.cle; }), "cartes : une carte masquee disparait");
    c.montrer (Cartes::Genre::masques);
    verifier (c.visibles().size() == 1 && c.visibles()[0].cle == carte.cle, "cartes : elle est dans Masques");
    c.masquer (carte.cle, false);
    const auto dossier = juce::String::fromUTF8 ("Set d'été");
    c.deplacer (carte.cle, dossier);
    ddm::ui::Rangement relu ("patterns.xml");
    relu.lire();
    verifier (relu.dossiers.contains (dossier) && relu.dans[carte.cle] == dossier && relu.masques.empty() && relu.derniers.size() == 2, "cartes : le rangement se relit");

    // Ranger le pattern joue, le retrouver et le reprendre tel quel, meme apres un projet recharge
    const auto avant = p.seq->phraseActuelle (0xffffu);
    verifier (c.rangerEnCours ("Mon essai") && c.nomEnCours() == "Mon essai", "cartes : ranger le pattern joue");
    c.montrer (Cartes::Genre::miens);
    verifier (c.visibles().size() == 1, "cartes : il est dans Mes patterns");
    if (! c.visibles().empty())
    {
        const auto mien = c.visibles()[0];
        c.voisin (1);
        p.accorder();
        c.charger (mien);
        p.accorder();
        const auto apres = p.seq->phraseActuelle (0xffffu);
        bool pareil = apres.pas == avant.pas;
        for (int v = 0; v < 16; ++v)
            for (int s = 0; s < avant.pas; ++s)
                pareil = pareil && apres.a[v][s].on == avant.a[v][s].on && apres.b[v][s].on == avant.b[v][s].on;
        verifier (pareil && c.nomEnCours() == "Mon essai", "cartes : un pattern a soi revient tel quel");
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        const auto q = std::make_unique<PluginProcessor>();
        q->setStateInformation (etat.getData(), (int) etat.getSize());
        verifier (q->patternGarde().nom == "Mon essai", "cartes : son nom revient avec le projet");
    }

    // Les kits
    c.ouvrir (true);
    c.montrer (Cartes::Genre::tout);
    const auto kit = c.visibles()[5];
    c.charger (kit);
    p.accorder();
    verifier (kit.kit != nullptr && p.modele().kit == juce::String (kit.kit->id), "cartes : un kit se charge");
    verifier (c.rangerEnCours ("Kit essai"), "cartes : ranger le kit joue");
    c.montrer (Cartes::Genre::miens);
    verifier (c.visibles().size() == 1, "cartes : il est dans Mes kits");
}

/** Le placement se regle par role ; couper les roles ; l'Energie suit les gestes. */
void testRoles()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    using Coups = std::map<int, std::vector<int>>;
    const auto jouer = [&p] {
        Banc h (p);
        p.sortieMidi = true;
        Coups k;
        int blocs = 0;
        h.avancer (16.0, [&] {
            for (const auto m : h.midi)
                if (m.getMessage().isNoteOn())
                    k[m.getMessage().getNoteNumber()].push_back (blocs * 256 + m.samplePosition);
            ++blocs;
        });
        return k;
    };
    auto a = jouer();
    p.seq->reglerPlaceGroupe (4, 20); // l'accompagnement
    auto b = jouer();
    p.seq->reglerPlaceGroupe (4, 0);
    bool kick = ! a[36].empty() && a[36] == b[36], hats = a[42].size() > 8 && b[42].size() + 1 >= a[42].size(); // le dernier peut sortir de l'extrait
    for (size_t i = 0; hats && i < b[42].size(); ++i)
        hats = std::abs (b[42][i] - a[42][i] - 960) <= 2;
    verifier (kick, "roles : placer l'accompagnement ne deplace pas le kick");
    verifier (hats, "roles : l'accompagnement est 20 ms plus tard");
    verifier (jouer() == a, "roles : remis a zero, tout revient");

    regler (p.seq->apvts, "intensite_visee", 3.0f);
    const auto energie = [&p] { return juce::roundToInt (p.seq->apvts.getRawParameterValue ("intensite_visee")->load()); };
    p.transformer (PluginProcessor::gDevelopper, 5);
    p.accorder();
    const int haut = energie();
    p.transformer (PluginProcessor::gDepouiller, 5);
    p.accorder();
    verifier (haut == 4 && energie() == 3, "roles : l'Energie suit Developper et Depouiller");

    // A l'arret, Avant rend ce que chaque geste a change
    const auto val = [&p] (const char* id) { return p.seq->apvts.getRawParameterValue (id)->load(); };
    const std::array<float, 4> avant { val ("energie"), val ("densite"), val ("symetrie"), val ("complexite") };
    p.porteeVarier = PluginProcessor::pPattern;
    p.transformer (PluginProcessor::gContraster, 5);
    p.transformer (PluginProcessor::gDevelopper, 5);
    p.avantLive();
    p.avantLive();
    const std::array<float, 4> apres { val ("energie"), val ("densite"), val ("symetrie"), val ("complexite") };
    verifier (std::equal (avant.begin(), avant.end(), apres.begin(), [] (float x, float y) { return std::abs (x - y) < 0.01f; }), "roles : a l'arret, deux fois Avant defait deux gestes");

    // Pendant l'attente : une piste coupee et un pas ecrit restent, que l'idee change le pattern ou les sons
    regler (p.seq->apvts, "bascule", 1.0f);
    for (const int portee : { PluginProcessor::pPattern, PluginProcessor::pSons })
    {
        Banc h (p);
        h.t.ppq = 0.0;
        h.avancer (5.0);
        p.porteeVarier = portee;
        p.transformer (PluginProcessor::gVarier, 7);
        regler (p.apvts, "p5_coupe", 1.0f);
        h.avancer (6.0);
        verifier (p.seq->piste_muette (4) && p.apvts.getRawParameterValue ("p5_coupe")->load() > 0.5f, "roles : une piste coupee pendant l'attente le reste");
        regler (p.apvts, "p5_coupe", 0.0f);
        h.avancer (0.5);
    }

    // Un projet d'avant la 0.8 : le placement des hats va a l'accompagnement
    juce::MemoryBlock etat;
    p.seq->reglerPlaceGroupe (0, 0);
    p.seq->reglerPlaceGroupe (1, 12);
    p.getStateInformation (etat);
    auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize());
    xml->removeAttribute ("swing_par_role");
    juce::AudioProcessor::copyXmlToBinary (*xml, etat);
    const auto q = std::make_unique<PluginProcessor>();
    q->setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (q->seq->placeGroupe (4) == 12 && q->seq->placeGroupe (1) == 0, "roles : ancien projet, les hats gardent leur placement");
}

/** Ce que l'interface redessine : la part de la fenetre salie a chaque battement, et le temps des gestes. */
struct Salissure final : juce::CachedComponentImage
{
    explicit Salissure (juce::Component& q) : c (q) {}
    void paint (juce::Graphics& g) override { c.paintEntireComponent (g, false); }
    bool invalidateAll() override { zone = c.getLocalBounds(); tout++; return false; }
    bool invalidate (const juce::Rectangle<int>& r) override { zone.addWithoutMerging (r.getIntersection (c.getLocalBounds())); return false; }
    void releaseResources() override {}
    juce::Component& c;
    juce::RectangleList<int> zone;
    int tout = 0;
};

/** Un dessin qui note toute forme infinie, demesuree ou negative : la carte graphique, elle, s'y bloque. */
struct Garde final : juce::LowLevelGraphicsSoftwareRenderer
{
    using Base = juce::LowLevelGraphicsSoftwareRenderer;
    using Base::Base;
    static inline std::map<juce::String, int> vus;
    static inline juce::String ou;
    static inline int formes = 0, points = 0, pire = 0, couches = 0;
    static void noter (const char* quoi, float a, float b, float x, float y)
    {
        ++formes;
        const bool fini = std::isfinite (a) && std::isfinite (b) && std::isfinite (x) && std::isfinite (y);
        const char* mal = ! fini ? "infini" : std::max ({ std::abs (a), std::abs (b), std::abs (x), std::abs (y) }) > 20000.0f ? "demesure" : nullptr;
        if (mal != nullptr)
            ++vus[ou + " : " + quoi + " " + mal + " " + juce::String (a) + " " + juce::String (b) + " " + juce::String (x) + " " + juce::String (y)];
    }
    static void noter (const char* q, juce::Rectangle<float> r)
    {
        noter (q, r.getX(), r.getY(), r.getWidth(), r.getHeight());
        if (r.getWidth() < 0.0f || r.getHeight() < 0.0f)
            ++vus[ou + " : " + q + " negatif " + r.toString()];
    }
    void chemin (const char* q, const juce::Path& p)
    {
        const auto r = p.getBounds();
        noter (q, r.getX(), r.getY(), r.getWidth(), r.getHeight());
        int n = 0;
        for (juce::Path::Iterator i (p); i.next();)
        {
            ++n;
            if (i.elementType != juce::Path::Iterator::closePath && ! (std::isfinite (i.x1) && std::isfinite (i.y1)))
                ++vus[ou + " : point infini"];
        }
        points += n;
        pire = std::max (pire, n);
    }
    void fillRect (const juce::Rectangle<float>& r) override { noter ("rect", r); Base::fillRect (r); }
    void fillPath (const juce::Path& p, const juce::AffineTransform& t) override { chemin ("chemin", p); Base::fillPath (p, t); }
    void strokePath (const juce::Path& p, const juce::PathStrokeType& k, const juce::AffineTransform& t) override { chemin ("trait", p); Base::strokePath (p, k, t); }
    void drawRoundedRectangle (const juce::Rectangle<float>& r, float a, float b) override { noter ("cadre rond", r); noter ("coin", a, b, 0, 0); Base::drawRoundedRectangle (r, a, b); }
    void fillRoundedRectangle (const juce::Rectangle<float>& r, float a) override { noter ("rond", r); Base::fillRoundedRectangle (r, a); }
    void fillEllipse (const juce::Rectangle<float>& r) override { noter ("ellipse", r); Base::fillEllipse (r); }
    void drawEllipse (const juce::Rectangle<float>& r, float l) override { noter ("cercle", r); Base::drawEllipse (r, l); }
    void drawLine (const juce::Line<float>& l) override { noter ("ligne", l.getStartX(), l.getStartY(), l.getEndX(), l.getEndY()); Base::drawLine (l); }
    void drawLineWithThickness (const juce::Line<float>& l, float e) override { noter ("ligne", l.getStartX(), l.getStartY(), l.getEndX(), l.getEndY()); Base::drawLineWithThickness (l, e); }
    void beginTransparencyLayer (float o) override { ++couches; Base::beginTransparencyLayer (o); }
};

void testDessin()
{
    const auto tas_p = std::make_unique<PluginProcessor>();
    auto& p = *tas_p;
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
    auto* e = dynamic_cast<PluginEditor*> (ed.get());
    ed->setVisible (true);
    auto* s = new Salissure (*e);
    e->setCachedComponentImage (s);
    if (std::getenv ("DESSIN_GRAND") != nullptr)
        e->setSize (2920, 1900);
    const double aire = (double) e->getWidth() * e->getHeight();
    const auto ms = [] { return juce::Time::getMillisecondCounterHiRes(); };
    const auto chrono = [&] (const char* nom, const std::function<void()>& f) {
        const double t = ms();
        f();
        std::printf ("      %-38s %7.1f ms\n", nom, ms() - t);
    };
    Banc h (p);
    const auto page = [&] (const char* nom) {
        Garde::ou = nom;
        {
            juce::Image im (juce::Image::ARGB, e->getWidth(), e->getHeight(), true, juce::SoftwareImageType());
            Garde garde (im);
            juce::Graphics g (garde);
            Garde::formes = Garde::points = Garde::pire = Garde::couches = 0;
            e->paintEntireComponent (g, false);
            std::printf ("      %-24s %d formes, %d points, plus long chemin %d, %d couches\n", nom, Garde::formes, Garde::points, Garde::pire, Garde::couches);
        }
        juce::Image im (juce::Image::ARGB, e->getWidth(), e->getHeight(), true, juce::SoftwareImageType());
        double sale = 0.0, temps = 0.0, pire = 0.0, bat = 0.0;
        constexpr int n = 60;
        for (int i = 0; i < n + 30; ++i)
        {
            h.avancer (1.0 / 15.0);
            s->zone.clear();
            double t = ms();
            e->battre();
            e->laVueSequences().pourTests();
            const double b = ms() - t;
            const auto z = s->zone;
            if (i < 30) { juce::Graphics g (im); g.reduceClipRegion (z); e->paintEntireComponent (g, false); continue; }
            double a = 0.0;
            juce::RectangleList<int> uni (z);
            uni.consolidate();
            for (const auto& r : uni) a += (double) r.getWidth() * r.getHeight();
            sale += a / aire;
            t = ms();
            { juce::Graphics g (im); g.reduceClipRegion (uni); e->paintEntireComponent (g, false); }
            const double d = ms() - t;
            temps += d; bat += b; pire = std::max (pire, d + b);
        }
        std::printf ("      %-24s salit %5.1f %%, battement %6.2f ms, dessin %6.2f ms, pire %6.2f ms\n", nom, 100.0 * sale / n, bat / n, temps / n, pire);
    };
    e->ouvrir (PluginEditor::sequences); page ("sequences");
    e->ouvrir (PluginEditor::synthese); page ("synthese");
    e->ouvrir (PluginEditor::live); page ("live");
    auto& c = e->lesCartes();
    chrono ("ouvrir la bibliotheque", [&] { c.ouvrir (false); });
    page ("patterns");
    c.montrer (ddm::ui::Cartes::Genre::tout);
    page ("patterns, tout");
    chrono ("charger", [&] { c.charger (c.visibles()[60]); });
    page ("patterns, apres charger");
    chrono ("ouvrir les kits", [&] { c.ouvrir (true); });
    page ("kits");
    c.fermer();
    chrono ("pattern suivant", [&] { c.voisin (1); });
    p.porteeVarier = PluginProcessor::pTout;
    for (int i = 0; i < 3; ++i)
        chrono ("varier (tout)", [&] { p.transformer (PluginProcessor::gVarier, 3 + i); });
    chrono ("base", [&] { p.basculerBuild(); });
    e->ouvrir (PluginEditor::live); page ("live, base");
    chrono ("sauver l'etat", [&] { juce::MemoryBlock m; p.getStateInformation (m); std::printf ("%d octets\n", (int) m.getSize()); });
    for (int o = 0; o < PluginEditor::nbOnglets; ++o)
    {
        e->montrer (o);
        for (int v = 0; v < 16; ++v)
        {
            e->choisirPiste (v);
            e->battre();
            Garde::ou = "synthese " + juce::String (o) + " piste " + juce::String (v);
            juce::Image im (juce::Image::ARGB, e->getWidth(), e->getHeight(), true, juce::SoftwareImageType());
            Garde garde (im);
            juce::Graphics g (garde);
            e->paintEntireComponent (g, false);
        }
    }
    for (const auto& [t, n] : Garde::vus)
        std::printf ("      %s (x%d)\n", t.toRawUTF8(), n);
    verifier (Garde::vus.empty(), "aucune forme infinie, demesuree ou negative, sur aucune page");
    e->setCachedComponentImage (nullptr);
}
/** Le guet : un blocage du fil de l'interface s'ecrit, le reste du temps rien. */
void testGuet()
{
    const auto f = Guet::fichier();
    f.deleteFile();
    juce::SharedResourcePointer<Guet> g;
    g->noter ("un essai");
    juce::Thread::sleep (2600); // l'interface ne repond plus
    const auto t = f.loadFileAsString();
    verifier (g->nbBlocages() == 1 && t.contains ("un essai"), "guet : un blocage de 2,6 s est ecrit une fois, avec le dernier geste");
   #if JUCE_WINDOWS
    verifier (t.containsIgnoreCase ("ntdll.dll+0x"), "guet : la pile nomme les modules");
   #endif
}
} // namespace

/** Les matieres de base : finies, audibles, toujours les memes, et gardees dans l'etat. */
void testMatieres()
{
    int faux = 0;
    std::map<int, int> parPlace;
    const auto dossier = juce::File (juce::SystemStats::getEnvironmentVariable ("DROZ_MATIERES", {}));
    for (const auto& i : matieres::toutes())
    {
        const auto s = matieres::son (i);
        ++parPlace[(int) i.place];
        const float crete = s == nullptr ? 0.0f : s->audio.getMagnitude (0, s->audio.getNumSamples());
        const float fin = s == nullptr ? 1.0f : std::abs (s->audio.getSample (0, s->audio.getNumSamples() - 1));
        const bool bon = crete > 0.69f && crete < 0.71f && fin < 0.01f && std::isfinite (s->audio.getRMSLevel (0, 0, s->audio.getNumSamples())) && matieres::lire (matieres::cle (i)) == &i;
        faux += bon ? 0 : 1;
        if (juce::SystemStats::getEnvironmentVariable ("DROZ_MATIERES", {}).isNotEmpty() && s != nullptr)
        {
            auto f = dossier.getChildFile (juce::String (i.id) + ".wav");
            f.deleteFile();
            std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (new juce::FileOutputStream (f), s->frequence, 2, 24, {}, 0));
            if (w != nullptr)
                w->writeFromAudioSampleBuffer (s->audio, 0, s->audio.getNumSamples());
        }
    }
    verifier (faux == 0 && parPlace.size() == (size_t) matieres::Place::nb, "matieres : " + juce::String (matieres::toutes().size()) + " sons finis et audibles (" + juce::String (faux) + " faux)");

    const auto tas = std::make_unique<PluginProcessor>(), tas2 = std::make_unique<PluginProcessor>();
    auto &p = *tas, &q = *tas2;
    const auto& m = matieres::toutes().front();
    const auto avant = p.modele();
    p.poserMatiere (0, &m);
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    q.setStateInformation (etat.getData(), (int) etat.getSize());
    const auto k = q.modele();
    verifier (k.extra[0].sample == matieres::cle (m) && k.extra[0].audio == matieres::son (m) && ! k.sampleSeul (0), "matieres : gardee dans l'etat, la synthese du kick joue toujours");
    p.poserMatiere (0, nullptr);
    verifier (p.modele().extra[0].sample.isEmpty() && p.modele().r.pistes[0].trimDb == avant.r.pistes[0].trimDb, "matieres : « Aucune » rend le kick d'avant");
}

int testsFusion (const juce::String& seul)
{
    if (seul.endsWith (".wav"))
        return rendreDemo (juce::File::getCurrentWorkingDirectory().getChildFile (seul));
    struct T { const char* nom; void (*f)(); };
    static const T tests[] = { { "jeu", testJeu }, { "blocs", testBlocs }, { "etat", testEtatFusion }, { "relais", testRelais }, { "memoires", testMemoires }, { "muets", testMuets }, { "arret", testArret },
                               { "presnare", testPresnare }, { "courbes", testCourbes }, { "live", testLive }, { "tablette", testTablette }, { "pages", testPages }, { "tenir", testTenir }, { "export", testExport }, { "liens", testLiens }, { "pistes", testPistes }, { "charge", testCharge },
                               { "base", testBase }, { "leger", testLeger }, { "grille", testGrille }, { "boucle", testBoucle }, { "influences", testInfluences }, { "evolution", testEvolution }, { "forme", testForme }, { "raccourcis", testRaccourcis }, { "retouches", testRetouches }, { "idees", testIdees }, { "interrupteurs", testInterrupteurs }, { "cartes", testCartes }, { "tirage", testTirage }, { "droits", testDroits }, { "yoy", testYoy }, { "miroir", testMiroir }, { "roles", testRoles }, { "dessin", testDessin }, { "guet", testGuet }, { "matieres", testMatieres } };
    for (const auto& t : tests)
        if (seul.isEmpty() || seul == t.nom)
            t.f();
    return echecs;
}
