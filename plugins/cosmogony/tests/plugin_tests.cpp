// Tests du plugin entier : commandes MIDI, OSC (UDP local), etat (snapshots, bus, geste). ctest : cosmogony_plugin.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "LienCompost.h"
#include <map>
#include <limits>
#include <droz/mappeur.h>
#include <thread>

#include <cstdio>
#include <cstdlib>
#include <memory>

namespace
{
int echecs = 0;
void verifier (bool ok, const char* nom)
{
    std::printf ("  %s  %s\n", ok ? "OK   " : "ECHEC", nom);
    if (! ok)
        ++echecs;
}

void blocs (PluginProcessor& p, int n, juce::MidiBuffer* midi = nullptr)
{
    juce::AudioBuffer<float> b (2, 512);
    juce::MidiBuffer vide;
    for (int i = 0; i < n; ++i)
    {
        p.processBlock (b, (i == 0 && midi != nullptr) ? *midi : vide);
        juce::Thread::sleep (1);
    }
}
} // namespace

/** 0.10 : un faux generateur (comme le DS) qui publie son style par la facade. */
struct FauxGenerateur final : public juce::AudioProcessor
{
    FauxGenerateur()
    {
        addParameter (style = new juce::AudioParameterChoice (juce::ParameterID { "style", 1 }, "Style", juce::StringArray { "House", "Techno", "Drill UK" }, 0));
        addParameter (energie = new juce::AudioParameterFloat (juce::ParameterID { "energie", 1 }, "Energie", 0.0f, 100.0f, 50.0f));
    }
    juce::AudioParameterChoice* style = nullptr;
    juce::AudioParameterFloat* energie = nullptr;
    const juce::String getName() const override { return "Faux"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    double getTailLengthSeconds() const override { return 0.0; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

/** Tous les VST depuis la tablette (Tablette.h). Un faux Orbiter, tenu ici, joue le role du plugin d'en face. */
static uint64_t maintenantMs() { return (uint64_t) juce::Time::getMillisecondCounter() + 1; }

static void testerTablette (PluginProcessor& p, juce::DatagramSocket& tablette)
{
    namespace tele = droz::boson::tele;
    tele::Zone zone;
    if (! zone.partage())
        return;
    constexpr uint64_t moi = 0x7e57ab1e0001ull, projet = 0x7e57ab1e0002ull;
    auto* c = zone.prendre (moi, droz::boson::Source::orbiter, maintenantMs());
    verifier (c != nullptr, "tablette : le faux Orbiter a une case");
    if (c == nullptr)
        return;
    c->identite.store (projet);
    tele::Zone::ecrire (c->nom, "Basse d'essai");
    tele::Zone::ecrire (c->params[0], "role", 0.5f, 3, "Lead");
    tele::Zone::ecrire (c->params[1], "vie", 0.25f, 0, "25 %");
    tele::Zone::ecrire (c->params[2], "freeze", 0.0f, 2, "Non");
    tele::Zone::ecrire (c->etiquettes[0], "Acid du soir");
    c->nbParams.store (3);

    std::map<juce::String, juce::String> recu; // adresse -> arguments
    const auto envoyer = [&] (juce::DatagramSocket& de, const juce::String& adresse, const char* type = "", float v = 0.0f, const juce::String& t = {})
    {
        droz::osc::Message m (adresse.toRawUTF8());
        if (*type == 'f') m.f (v);
        else if (*type == 'i') m.i ((int) v);
        else if (*type == 's') m.s (t.toRawUTF8());
        de.write ("127.0.0.1", p.portOsc(), m.donnees(), m.tailleOctets());
    };
    const auto ecouter = [&] (juce::DatagramSocket& s, int ms, auto&& fini)
    {
        char tampon[droz::osc::tailleMax];
        const auto fin = maintenantMs() + (uint64_t) ms;
        while (maintenantMs() < fin)
        {
            if (fini())
                return true;
            zone.prendre (moi, droz::boson::Source::orbiter, maintenantMs()); // toujours vivant
            if (s.waitUntilReady (true, 20) <= 0)
                continue;
            const int n = s.read (tampon, (int) sizeof (tampon), false);
            droz::osc::Lecteur l (tampon, n);
            if (! l.valide())
                continue;
            juce::StringArray a;
            for (const char* t = l.types(); *t != 0; ++t)
                a.add (*t == 'f' ? juce::String (l.flottant(), 3) : *t == 'i' ? juce::String (l.entier()) : juce::String::fromUTF8 (l.texte()));
            recu[l.adresse()] = a.joinIntoString ("|");
        }
        return false;
    };

    // La place : la premiere d'Orbiter encore libre
    envoyer (tablette, "/droz/bonjour", "s", 0, "cosmo");
    juce::String place;
    verifier (ecouter (tablette, 3000, [&]
    {
        for (const auto& [a, v] : recu)
            if (v == "Basse d'essai|Lead|1")
                place = a.fromFirstOccurrenceOf ("/droz/", false, false).upToFirstOccurrenceOf ("/", false, false);
        return place.isNotEmpty();
    }), "tablette : le plugin ouvert est annonce (nom, role, ouvert)");
    if (place.isEmpty())
        return;
    const auto racine = "/droz/" + place + "/";
    verifier (recu.count (racine + "vie") == 0, "tablette : rien d'une page qu'elle ne montre pas");
    verifier (ecouter (tablette, 2000, [&] { return recu.count ("/droz/cosmo/energie") != 0; }), "tablette : les reglages de Cosmogony");

    envoyer (tablette, "/droz/bonjour", "s", 0, "cosmo," + place);
    verifier (ecouter (tablette, 2000, [&] { return recu[racine + "vie"] == "0.250|25 %" && recu[racine + "etiquette/0"] == "Acid du soir"; }),
              "tablette : valeurs, textes et etiquettes de la page montree");

    // Regler : direct, pas, bascule, choix
    uint32_t vues[3] = {};
    float v = -1.0f;
    for (int i = 0; i < 3; ++i) // la zone survit sous Linux : ce qu'un essai precedent a demande ne compte pas
        tele::Zone::demande (*c, i, vues[i], v);
    const auto demande = [&] (int i, float attendu)
    {
        return ecouter (tablette, 2000, [&] { return tele::Zone::demande (*c, i, vues[i], v) && std::abs (v - attendu) < 1e-4f; });
    };
    envoyer (tablette, racine + "vie", "f", 0.75f);
    verifier (demande (1, 0.75f), "tablette : regler un parametre");
    envoyer (tablette, racine + "vie", "f", std::numeric_limits<float>::quiet_NaN());
    envoyer (tablette, racine + "role/pas", "f", 1.0f);
    verifier (demande (0, 1.0f), "tablette : choix suivant");
    envoyer (tablette, racine + "role/choix", "i", 1.0f);
    verifier (demande (0, 0.5f), "tablette : choix direct");
    envoyer (tablette, racine + "freeze/bascule");
    verifier (demande (2, 1.0f), "tablette : bascule");
    verifier (! tele::Zone::demande (*c, 1, vues[1], v), "tablette : une valeur impossible est ignoree");

    uint32_t lues = c->teteCommandes.load();
    int note = -1;
    envoyer (tablette, racine + "cmd/memoire", "i", 3.0f);
    verifier (ecouter (tablette, 2000, [&] { return tele::Zone::commande (*c, lues, note); }) && note == droz::gestes::notePremiereMemoire + 2,
              "tablette : rappeler la memoire 3");

    // Cosmogony lui-meme
    envoyer (tablette, "/droz/cosmo/energie", "f", 0.4f);
    auto* energie = p.apvts.getParameter ("energie");
    struct Attente : juce::Timer // le reglage passe par le fil de l'interface : on le laisse tourner une fois
    {
        void timerCallback() override
        {
            if (fini() || --reste <= 0)
                juce::MessageManager::getInstance()->stopDispatchLoop();
        }
        std::function<bool()> fini;
        int reste = 200;
    } attente;
    attente.fini = [&] { return std::abs (energie->getValue() - 0.4f) < 0.01f; };
    attente.startTimer (10);
    juce::MessageManager::getInstance()->runDispatchLoop();
    attente.stopTimer();
    verifier (attente.fini(), "tablette : regler Cosmogony");

    // Le looper du bandeau : REC, un reglage bouge, sa boucle revient avec son nom ; un preset touche n'en fait pas
    const auto laisser = [&] (std::function<bool()> fini)
    {
        for (int i = 0; i < 50 && ! fini(); ++i)
        {
            blocs (p, 1);
            juce::Thread::sleep (10);
        }
        return fini();
    };
    const auto prises = [&p]
    {
        int n = 0;
        for (const auto& x : p.prisesVues)
            n += x.utilisee.load() ? 1 : 0;
        return n;
    };
    droz::boson::Lien lien;
    const auto bouger = [&] (int numero, float valeur, bool fin) { lien.envoyer (droz::boson::geste (droz::boson::Source::orbiter, projet, numero, valeur, fin)); };
    blocs (p, 200); // l'energie reglee juste avant n'est plus sous la main
    juce::Thread::sleep (650); // ni la memoire rappelee plus haut, trop recente pour REC
    envoyer (tablette, "/droz/looper/vider");
    p.envoyer ({ PluginProcessor::Ordre::longueurGeste, 1 });
    envoyer (tablette, "/droz/looper/rec", "i", 1.0f);
    verifier (laisser ([&] { return p.recLooper.load() && prises() == 0; }), "tablette : REC allume");
    recu.clear();
    verifier (ecouter (tablette, 2000, [&] { return recu["/droz/live/looper"].startsWith ("1|"); }), "tablette : elle voit REC");
    envoyer (tablette, racine + "role/pas", "f", -1.0f);
    laisser ([&] { return tele::Zone::demande (*c, 0, vues[0], v); });
    bouger (0, 0.5f, false);
    bouger (0, 0.5f, true);
    blocs (p, 2);
    verifier (prises() == 0, "tablette : un menu change pendant REC ne devient pas une boucle");
    bouger (1, 0.3f, false);
    blocs (p, 2);
    verifier (prises() == 1, "tablette : un reglage bouge pendant REC fait sa boucle");
    envoyer (tablette, "/droz/looper/annuler");
    verifier (laisser ([&] { return prises() == 0; }), "tablette : enlever la derniere prise");
    bouger (1, 0.4f, false);
    blocs (p, 2);
    verifier (prises() == 0, "tablette : la main encore posee ne la refait pas");
    bouger (1, 0.4f, true);
    bouger (1, 0.3f, false);
    bouger (1, 0.3f, true);
    blocs (p, 420); // plus de deux mesures a 120 : attendre la barre, puis enregistrer
    envoyer (tablette, "/droz/looper/rec");
    verifier (laisser ([&] { return ! p.recLooper.load(); }) && prises() == 1, "tablette : REC s'eteint, la boucle reste");
    recu.clear();
    verifier (ecouter (tablette, 2000, [&] { return recu["/droz/live/prise/1"].endsWith ("|3"); }), "tablette : la boucle qui tourne s'affiche dans le bandeau");
    envoyer (tablette, "/droz/looper/prise/1/effacer");
    verifier (laisser ([&] { return prises() == 0; }), "tablette : effacer la boucle");

    // Deux tablettes, chacune sa page (deux adresses de la boucle locale ; absent de macOS)
    juce::DatagramSocket autre;
    if (autre.bindToPort (Recepteur::portRetour, "127.0.0.2"))
    {
        recu.clear();
        envoyer (autre, "/droz/bonjour", "s", 0, place);
        verifier (ecouter (autre, 2000, [&] { return recu.count (racine + "vie") != 0; }), "deux tablettes : la seconde recoit sa page");
        verifier (recu.count ("/droz/cosmo/energie") == 0, "deux tablettes : pas la page de l'autre");
        recu.clear();
        tele::Zone::ecrire (c->params[1], "vie", 0.9f, 0, "90 %");
        verifier (ecouter (tablette, 2000, [&] { return recu[racine + "vie"] == "0.900|90 %"; }), "deux tablettes : la premiere suit toujours");
    }

    // La place est gardee dans le projet : apres une fermeture, le plugin retrouve la sienne
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    auto q = std::make_unique<PluginProcessor>();
    q->setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (q->tablette.places().contains (place + "=" + juce::String::toHexString ((juce::int64) projet)), "tablette : la place est dans le projet");
    tele::Zone::quitter (c, moi);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Plugin Cosmogony (processeur %zu octets, looper %zu)\n", sizeof (PluginProcessor), sizeof (cosmo::looper::Looper));

    auto pTas = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo

    auto& p = *pTas;
    p.prepareToPlay (48000.0, 512);
    blocs (p, 2);

    { // Program Change : programme = case (meme Galaxy : armee tout de suite) ; Bank Select vers une autre Galaxy = demande
        p.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, 5 });
        blocs (p, 1);
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::programChange (1, 5), 0);
        blocs (p, 1, &m);
        verifier (p.snapshotArme.load() == 5 || p.snapshotCourant.load() == 5, "program change : case 6 rappelee");
        juce::MidiBuffer m2;
        m2.addEvent (juce::MidiMessage::controllerEvent (1, 0, 3), 0);
        m2.addEvent (juce::MidiMessage::programChange (1, 2), 1);
        blocs (p, 1, &m2);
        verifier (p.galaxieDemandee.load() == 3 && p.caseDemandee.load() == 2, "program change : Galaxy 4 demandee, case 3 en attente");
        p.galaxieDemandee = -1;
        p.caseDemandee = -1;
        p.galaxiePC = -1;
    }
    { // 24/12 : carte commune, canal 16. Note 53 = drop, second appui = annuler ; un autre canal ne lance rien
        juce::MidiBuffer x;
        x.addEvent (juce::MidiMessage::noteOn (1, 53, (juce::uint8) 100), 0);
        blocs (p, 1, &x);
        verifier (p.phaseDrop.load() == 0, "note 53 sur le canal 1 : ignoree (canal des commandes = 16)");
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (16, 53, (juce::uint8) 100), 0);
        blocs (p, 1, &m);
        verifier (p.phaseDrop.load() != 0, "note 53 : drop lance");
        juce::MidiBuffer a;
        a.addEvent (juce::MidiMessage::noteOn (16, 53, (juce::uint8) 100), 0);
        blocs (p, 1, &a);
        verifier (p.phaseDrop.load() == 0, "note 53 encore : drop annule");
        juce::MidiBuffer v;
        v.addEvent (juce::MidiMessage::noteOn (16, 52, (juce::uint8) 100), 0);
        blocs (p, 1, &v);
        verifier (p.gesteMidi.load() == 0, "note 52 : Varier demande (joue par la minuterie)");
        p.gesteMidi = -1;
    }
    { // Partie lancee depuis l'interface (transport arrete : elle tombe tout de suite), journal, etat recharge
        p.poserNomPartie (juce::String::fromUTF8 ("Forêt"));
        p.envoyer ({ PluginProcessor::Ordre::armerPartie, 1 });
        blocs (p, 2);
        const auto vp = p.vuePartie();
        verifier (vp.courante.type == 1 && juce::String::fromUTF8 (vp.courante.nom) == juce::String::fromUTF8 ("Forêt"), "partie lancee avec son nom");
        const auto j = p.journal();
        verifier (! j.empty() && PluginProcessor::texteEntree (j.back()).contains ("Intro"), "partie ecrite au journal");
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        auto qTas = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo
        auto& q = *qTas;
        q.prepareToPlay (48000.0, 512);
        q.setStateInformation (etat.getData(), (int) etat.getSize());
        blocs (q, 2);
        verifier (q.vuePartie().courante.type == 1 && q.journal().size() == j.size(), "partie et journal recharges");
    }
    { // Tempo : publie dans la zone de jeu et envoye au script Bitwig (OSC local 9102) seulement quand Cosmogony le mene
        juce::DatagramSocket script (false);
        const bool portLibre = script.bindToPort (PluginProcessor::portTempo);
        const auto regler = [&] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        regler ("tempo", 133.0f);
        regler ("tempo_rampe", 3.0f); // 4 mesures
        blocs (p, 4);
        droz::boson::LienJeu lj;
        droz::boson::Jeu j;
        verifier (lj.lire (j) && j.tempoCible == 0.0f, "tempo non pilote : aucune demande");
        regler ("tempo_pilote", 1.0f);
        blocs (p, 4);
        verifier (lj.lire (j) && std::abs (j.tempoCible - 133.0f) < 0.05f && j.rampeMesures == 4.0f, "tempo pilote : 133 BPM sur 4 mesures publie");
        if (portLibre && p.portOsc() != 0)
        {
            char t[256];
            const int n = script.waitUntilReady (true, 1500) > 0 ? script.read (t, (int) sizeof (t), false) : 0;
            droz::osc::Lecteur l (t, n);
            verifier (n > 0 && l.valide() && juce::String (l.adresse()) == "/cosmo/tempo", "tempo envoye au script Bitwig");
        }
        else
            std::printf ("  (port 9100 ou 9102 pris : envoi au script non teste)\n");
        regler ("tempo_pilote", 0.0f);
        blocs (p, 2);
    }
    { // Grille generee par le moteur de Compost : meme graine, memes accords ; depart sur la tonique
        const auto a = cosmo::compostlien::generer (0, 0, 8, false, 0.5, 7, 16);
        const auto b2 = cosmo::compostlien::generer (0, 0, 8, false, 0.5, 7, 16);
        std::printf ("  (Compost, pop rock, majeur, graine 7 :");
        for (const auto& c : a.chiffrages) std::printf (" %s", c.c_str());
        std::printf (")%s\n", a.erreur.c_str());
        verifier (a.erreur.empty() && ! a.accords.empty() && a.accords[0].degre == 1, "Compost : grille generee, depart sur I");
        bool pareil = a.accords.size() == b2.accords.size();
        for (size_t i = 0; pareil && i < a.accords.size(); ++i)
            pareil = a.accords[i].degre == b2.accords[i].degre && a.accords[i].duree == b2.accords[i].duree;
        verifier (pareil, "Compost : meme graine, memes accords");
        int total = 0;
        for (const auto& c : a.accords) total += c.duree;
        verifier (total == 8 * 16, "Compost : les accords tenus s'allongent, la grille garde sa longueur");
        bool tous = true;
        for (int st = 0; st < cosmo::compostlien::nbStyles; ++st)
            for (int m = 0; m < 8; ++m)
            {
                const auto g = cosmo::compostlien::generer (st, m, 4, st % 2 == 1, 0.7, (uint64_t) (st * 8 + m + 1), 16);
                if (! g.erreur.empty())
                {
                    std::printf ("  style %d mode %d : %s\n", st, m, g.erreur.c_str());
                    tous = false;
                }
            }
        verifier (tous, "Compost : les 12 styles dans les 8 modes donnent une grille lisible");
    }
    { // Saisie au clavier : un accord joue (do mi sol en la mineur) devient le pas III de la grille
        p.saisieClavier = true;
        juce::MidiBuffer m;
        for (int n : { 60, 64, 67 }) m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        blocs (p, 1, &m);
        juce::MidiBuffer r;
        for (int n : { 60, 64, 67 }) r.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        r.addEvent (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100), 10);
        r.addEvent (juce::MidiMessage::noteOff (1, 62), 20);
        blocs (p, 1, &r);
        blocs (p, 1);
        auto g = p.grilles();
        verifier (g[0].nb == 4 && g[0].pas[0].degre == 3 && g[0].pas[1].degre == 4 && g[0].pas[2].degre == 0 && g[0].pas[0].duree == 48,
                  "saisie : III puis iv dans les 2 premieres mesures de la grille 1");
        juce::MidiBuffer d;
        d.addEvent (juce::MidiMessage::noteOn (1, 36, (juce::uint8) 100), 0);
        d.addEvent (juce::MidiMessage::noteOff (1, 36), 5);
        blocs (p, 1, &d);
        blocs (p, 1);
        verifier (p.phaseDrop.load() == 0 && p.grilles()[0].pas[2].degre != 0, "saisie : la note 36 remplit la mesure 3, ne lance pas de drop");
        auto g1 = p.grilles();
        g1[0].pas[2].degre = 0;
        p.poserGrilles (g1);
        p.envoyer ({ PluginProcessor::Ordre::choisirGrille, 0 });
        blocs (p, 1);
        p.saisieClavier = false;
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        auto qTas = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo
        auto& q = *qTas;
        q.prepareToPlay (48000.0, 512);
        q.setStateInformation (etat.getData(), (int) etat.getSize());
        blocs (q, 2);
        verifier (q.grilles()[0].nb == 4 && q.grilles()[0].pas[1].degre == 4 && q.grilles()[0].pas[2].degre == 0, "grilles rechargees");
        if (const char* chemin = std::getenv ("COSMO_CAPTURE"))
        {
            // Capture de l'interface avec une grille (pour les retours de Zomban)
            auto gr = q.grilles();
            // I sur 2 mesures (tenu), vi, vi rejoue, bVII en 3 temps de mesure divisee... : de quoi voir chaque cas
            namespace ge = cosmo::edition;
            gr[0] = ge::neuve();
            auto acc = [] (int deg, int qual = 0, int alt = 0, int aj = 0) { droz::boson::Accord a; a.degre = (int8_t) deg; a.qualite = (uint8_t) qual;
                                                                       a.alteration = (int8_t) alt; a.ajouts = (uint8_t) aj; return a; };
            ge::poser (gr[0], 0, 96, acc (1));
            ge::poser (gr[0], 96, 144, acc (6, 1));
            ge::poser (gr[0], 144, 192, acc (6, 1));
            for (int k = 0; k < 4; ++k) ge::insererMesure (gr[0], 99);
            ge::diviser (gr[0], 4, 3);
            ge::poser (gr[0], 192, 208, acc (4));
            ge::poser (gr[0], 208, 224, acc (7, 0, -1));
            ge::poser (gr[0], 224, 240, acc (5, 0, 0, 1));
            ge::diviser (gr[0], 5, 2);
            ge::poser (gr[0], 240, 264, acc (2, 1));
            ge::poser (gr[0], 264, 288, acc (5, 0, 0, 1));
            ge::poser (gr[0], 288, 384, acc (1));
            gr[2].nb = 1; gr[2].pas[0].degre = 4;
            q.poserGrilles (gr);
            q.poserNomPartie ("Nuit");
            q.envoyer ({ PluginProcessor::Ordre::armerPartie, 2 });
            q.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, 0, 1 });
            q.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, 1, 2, 4 });
            q.envoyer ({ PluginProcessor::Ordre::nouvellePrise, 0, 2 });
            q.envoyer ({ PluginProcessor::Ordre::nouvellePrise, 6, 4 });
            q.envoyer ({ PluginProcessor::Ordre::choisirGrille, 0 });
            blocs (q, 400);
            std::unique_ptr<juce::AudioProcessorEditor> ed (q.createEditor());
            ed->setSize (PluginProcessor::baseWidth, PluginProcessor::baseHeight);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
            juce::File f (chemin);
            f.deleteFile();
            juce::FileOutputStream o (f);
            juce::PNGImageFormat().writeImageToStream (img, o);
        }
    }
    { // Galaxies : chacune garde ses snapshots, ses grilles et sa tonalite ; etat et dossier de live
        auto dossier = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("cosmo-tests-univers");
        dossier.deleteRecursively();
       #if JUCE_WINDOWS
        _putenv_s ("DROZ_DONNEES", dossier.getFullPathName().toRawUTF8());
       #else
        setenv ("DROZ_DONNEES", dossier.getFullPathName().toRawUTF8(), 1);
       #endif
        auto gTas = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo
        auto& g = *gTas;
        g.prepareToPlay (48000.0, 512);
        blocs (g, 1);
        g.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, 0 });
        auto gr = g.grilles();
        gr[0].pas[0].degre = 4;
        g.poserGrilles (gr);
        blocs (g, 2);
        const int n = g.nouvelleGalaxie ("Nuit", false);
        blocs (g, 2);
        verifier (n == 1 && g.galaxieCourante() == 1 && g.nomsGalaxies()[1] == "Nuit", "Galaxy : nouvelle, et on y passe");
        verifier ((g.snapshotsPleins.load() & 1u) == 0 && g.grilles()[0].pas[0].degre == 0, "Galaxy neuve : snapshots et grilles vides");
        g.changerGalaxie (0);
        blocs (g, 2);
        verifier ((g.snapshotsPleins.load() & 1u) != 0 && g.grilles()[0].pas[0].degre == 4, "retour en Galaxy 1 : snapshot et grille retrouves");
        juce::MemoryBlock etat;
        g.getStateInformation (etat);
        auto hTas = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo
        auto& h = *hTas;
        h.prepareToPlay (48000.0, 512);
        h.setStateInformation (etat.getData(), (int) etat.getSize());
        blocs (h, 2);
        verifier (h.nomsGalaxies().size() == 2 && h.galaxieCourante() == 0 && h.grilles()[0].pas[0].degre == 4, "Galaxies gardees dans l'etat");
        juce::String err;
        verifier (g.ouvrirLive ("Live test", err) && g.dossierLiveCosmogony().getChildFile ("galaxies.xml").existsAsFile(),
                  "dossier de live : Galaxies enregistrees");
        auto kTas = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo
        auto& k = *kTas;
        k.prepareToPlay (48000.0, 512);
        verifier (k.ouvrirLive ("Live test", err) && k.nomsGalaxies().size() == 2 && k.nomsGalaxies()[1] == "Nuit", "dossier de live : rouvert ailleurs");
        blocs (k, 2);
        verifier (k.grilles()[0].pas[0].degre == 4, "dossier de live : grilles retrouvees");
        verifier (g.supprimerGalaxie (1) && g.nomsGalaxies().size() == 1, "Galaxy supprimee");
        dossier.deleteRecursively();
    }
    { // Snapshot garde depuis l'interface puis rappele par note 50 (case 3)
        p.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, 2 });
        blocs (p, 2);
        verifier ((p.snapshotsPleins.load() >> 2) & 1u, "snapshot 3 garde");
        droz::boson::Lien ecoute;
        uint32_t curseur = ecoute.teteActuelle();
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (16, 38, (juce::uint8) 100), 0);
        blocs (p, 1, &m);
        verifier (p.snapshotCourant.load() == 2, "note 38 : snapshot 3 rappele");
        bool arme = false, tombe = false;
        droz::boson::Evenement e;
        while (ecoute.recevoir (curseur, e))
            if (e.type == droz::boson::TypeEvenement::commande && (int) e.extra == 2)
                arme = arme || e.note == (uint8_t) droz::boson::Commande::snapshotArme,
                tombe = tombe || e.note == (uint8_t) droz::boson::Commande::snapshotTombe;
        verifier (arme && tombe, "Boson : snapshot 3 arme puis tombe, envoye aux ecouteurs");
    }
    { // OSC
        if (p.portOsc() > 0)
        {
            juce::DatagramSocket s;
            droz::osc::Message drop ("/cosmo/drop");
            drop.f (1.0f);
            s.write ("127.0.0.1", p.portOsc(), drop.donnees(), drop.tailleOctets());
            droz::osc::Message bus ("/cosmo/bus/2");
            bus.f (0.25f);
            s.write ("127.0.0.1", p.portOsc(), bus.donnees(), bus.tailleOctets());
            for (int i = 0; i < 100 && p.messagesOsc() < 2; ++i)
                juce::Thread::sleep (10);
            blocs (p, 2);
            verifier (p.phaseDrop.load() != 0, "OSC /cosmo/drop");
            verifier (p.busVerrou[1].load() && std::abs (p.busValeur[1].load() - 0.25f) < 1e-6f, "OSC /cosmo/bus/2 0.25 : bus verrouille");

            { // 0.9 : grille et partie suivante, armees (rien ne change avant la quantification)
                const int recus = (int) p.messagesOsc();
                const auto avant = p.vuePartie();
                droz::osc::Message suite ("/cosmo/partie/suivante");
                suite.s ("Pont").i (3);
                s.write ("127.0.0.1", p.portOsc(), suite.donnees(), suite.tailleOctets());
                droz::osc::Message grille ("/cosmo/grille");
                grille.i (3);
                s.write ("127.0.0.1", p.portOsc(), grille.donnees(), grille.tailleOctets());
                for (int i = 0; i < 100 && (int) p.messagesOsc() < recus + 2; ++i)
                    juce::Thread::sleep (10);
                blocs (p, 2); // le deuxieme bloc recopie la partie armee pour l'interface
                const auto vp = p.vuePartie();
                const bool armee = vp.enAttente && std::strcmp (vp.armee.nom, "Pont") == 0 && vp.armee.type == 3 && vp.courante == avant.courante;
                verifier (armee || (std::strcmp (vp.courante.nom, "Pont") == 0 && vp.courante.type == 3), "OSC /cosmo/partie/suivante : nom et type armes");
                verifier (p.grilleArmeeVue.load() == 2 || p.grilleVue.load() == 2, "OSC /cosmo/grille 3 : la grille 3 est armee");
            }

            // Retours vers la tablette (port 9101 de la machine qui a parle)
            juce::DatagramSocket tablette;
            if (tablette.bindToPort (Recepteur::portRetour))
            {
                droz::osc::Message coucou ("/cosmo/rien");
                tablette.write ("127.0.0.1", p.portOsc(), coucou.donnees(), coucou.tailleOctets());
                bool vu = false;
                char tampon[droz::osc::tailleMax];
                for (int i = 0; i < 1000 && ! vu; ++i) // une centaine de messages par tour : pistes, scenes, musiciens
                {
                    if (i % 100 == 99)
                        tablette.write ("127.0.0.1", p.portOsc(), coucou.donnees(), coucou.tailleOctets());
                    if (tablette.waitUntilReady (true, 20) <= 0)
                        continue;
                    const int n = tablette.read (tampon, (int) sizeof (tampon), false);
                    droz::osc::Lecteur l (tampon, n);
                    vu = l.estAdresse ("/cosmo/etat/drop") && l.entier() != 0;
                }
                verifier (vu, "retour OSC /cosmo/etat/drop vers la tablette");
                testerTablette (p, tablette);
            }
        }
        else
            std::printf ("  (port OSC %d pris sur cette machine : tests OSC sautes)\n", PluginProcessor::portOscDefaut);
    }
    { // Launchpad Mini : page master, voyants
        auto lTas = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo
        auto& l = *lTas;
        l.prepareToPlay (48000.0, 512);
        l.launchpad = true;
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer m;
        l.processBlock (b, m);
        bool sysex = false, voyantDrop = false;
        for (const auto e : m)
        {
            const auto msg = e.getMessage();
            sysex = sysex || msg.isSysEx();
            voyantDrop = voyantDrop || (msg.isNoteOn() && msg.getNoteNumber() == 81 && msg.getVelocity() == 5);
        }
        verifier (sysex && voyantDrop, "Launchpad : mode Programmer et voyant du Drop envoyes");
        // Garder tenu + pad 11 = garder le snapshot 1, puis pad 11 = rappel
        m.clear();
        m.addEvent (juce::MidiMessage::controllerEvent (1, 19, 127), 0);
        m.addEvent (juce::MidiMessage::noteOn (1, 11, (juce::uint8) 127), 1);
        m.addEvent (juce::MidiMessage::controllerEvent (1, 19, 0), 2);
        l.processBlock (b, m);
        m.clear();
        l.processBlock (b, m);
        verifier ((l.snapshotsPleins.load() & 1u) != 0, "Launchpad : Garder + pad 11 garde le snapshot 1");
        m.clear();
        m.addEvent (juce::MidiMessage::noteOn (1, 11, (juce::uint8) 127), 0);
        l.processBlock (b, m);
        verifier (l.snapshotCourant.load() == 0, "Launchpad : pad 11 rappelle le snapshot 1");
        bool voyantCourant = false;
        for (const auto e : m)
        {
            const auto msg = e.getMessage();
            voyantCourant = voyantCourant || (msg.isNoteOn() && msg.getNoteNumber() == 11 && msg.getVelocity() == 13);
        }
        verifier (voyantCourant, "Launchpad : voyant jaune sur le snapshot en cours");
        m.clear();
        m.addEvent (juce::MidiMessage::noteOn (1, 33, (juce::uint8) 127), 0);
        l.processBlock (b, m);
        verifier (l.busVerrou[2].load(), "Launchpad : pad 33 verrouille le bus 3");
        m.clear();
        m.addEvent (juce::MidiMessage::noteOn (1, 81, (juce::uint8) 127), 0);
        l.processBlock (b, m);
        verifier (l.phaseDrop.load() != 0, "Launchpad : pad 81 lance le drop");
    }
    { // Arc et style general : publies dans la zone de jeu, l'arc pousse l'energie publiee
        const auto regler = [&] (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
        regler ("style_general", 5.0f);
        regler ("arc", 2.0f);            // 16 mesures
        regler ("arc_profondeur", 3.0f); // +- 50 %
        p.envoyer ({ PluginProcessor::Ordre::annulerDrop }); // celui d'un essai plus haut pousse aussi l'energie
        blocs (p, 6);
        droz::boson::LienJeu lj;
        droz::boson::Jeu j;
        verifier (lj.lire (j) && droz::boson::styleGeneral (j) == 4, "style general publie pour tous les generateurs");
        verifier (lj.lire (j) && j.arcMesures == 16.0f && std::abs (j.arcValeur - p.arcValeurVue.load()) < 1e-6f && p.arcValeurVue.load() != 0.0f,
                  "arc 16 mesures publie avec sa valeur");
        droz::boson::Lien lien;
        droz::boson::Etat e;
        const float main = p.apvts.getRawParameterValue ("energie")->load() * 0.01f;
        verifier (lien.lire (e) && std::abs (e.energie - juce::jlimit (0.0f, 1.0f, main + p.arcValeurVue.load())) < 0.03f,
                  "l'arc pousse l'energie publiee");
        verifier (std::abs (PluginProcessor::arcA (0, 3, 16, 0) + 0.4f) < 1e-6f && PluginProcessor::arcA (0, 3, 16, 15) > 0.35f,
                  "arc montee : de -40 % a +40 %");
        regler ("arc", 0.0f);
        regler ("style_general", 0.0f);
        blocs (p, 3);
        verifier (lj.lire (j) && j.arcMesures == 0.0f && droz::boson::styleGeneral (j) < 0, "arc et style general coupes");
    }
    { // Looper en mode mapping : Rec allume, un reglage touche dans un autre plugin devient une prise nommee, puis rejouee
        droz::boson::Lien lien;
        droz::boson::Annuaire annuaire;
        const uint64_t inst = 0x123456789aull;
        const char* noms[] = { "Energie", "Densite", "Cutoff du filtre" };
        annuaire.inscrire (inst, droz::boson::Source::drumSequencer, "Drum Sequencer", noms, 3, (uint64_t) juce::Time::getMillisecondCounter() + 1);
        p.envoyer ({ PluginProcessor::Ordre::toutSupprimerPrises });
        p.envoyer ({ PluginProcessor::Ordre::longueurGeste, 1 });
        p.envoyer ({ PluginProcessor::Ordre::recLooper, 1 });
        blocs (p, 2);
        int trouvee = -1;
        for (int k = 0; k < 420; ++k) // un peu plus de 2 mesures a 120 : le geste bouge tout du long
        {
            if (k == 60) // doigt leve et repose pendant l'enregistrement : c'est encore la meme prise (0.13.1)
                lien.envoyer (droz::boson::geste (droz::boson::Source::drumSequencer, inst, 2, 0.5f, true));
            lien.envoyer (droz::boson::geste (droz::boson::Source::drumSequencer, inst, 2, 0.2f + 0.6f * (float) (k % 100) / 100.0f, false));
            blocs (p, 1);
            if (trouvee < 0)
                for (int i = 0; i < cosmo::looper::nbPrises; ++i)
                    if (p.prisesVues[(size_t) i].utilisee.load() && p.prisesVues[(size_t) i].cible.load() == (int) cosmo::looper::Cible::externe)
                        trouvee = i;
        }
        lien.envoyer (droz::boson::geste (droz::boson::Source::drumSequencer, inst, 2, 0.5f, true));
        int nbPourCeGeste = 0;
        for (const auto& x : p.prisesVues)
            nbPourCeGeste += x.utilisee.load() && x.cible.load() == (int) cosmo::looper::Cible::externe ? 1 : 0;
        verifier (nbPourCeGeste == 1, "Rec : un geste plus long que la boucle ne fait qu'une prise");
        verifier (trouvee >= 0 && p.prisesVues[(size_t) trouvee].numero.load() == 2 && p.prisesVues[(size_t) trouvee].instance.load() == inst,
                  "Rec : un reglage touche dans un autre plugin cree sa prise");
        verifier (trouvee >= 0 && p.nomPrise (trouvee) == juce::String::fromUTF8 ("Drum Sequencer · Cutoff du filtre")
                      && p.tagsPrise (trouvee).contains ("Drum Sequencer") && p.tagsPrise (trouvee).contains ("Filtre"),
                  "prise nommee par l'annuaire, avec ses tags (plugin, Filtre)");
        verifier (trouvee >= 0 && p.prisesVues[(size_t) trouvee].heureMs.load() > 0, "prise horodatee");
        p.envoyer ({ PluginProcessor::Ordre::recLooper, 0 });
        blocs (p, 300);
        droz::boson::Reglages reglages;
        bool rejoue = false;
        for (int i = 0; i < droz::boson::maxReglages && ! rejoue; ++i)
        {
            uint64_t in = 0; int num = -1; float v = 0.0f; uint32_t ver = 0;
            rejoue = reglages.lire (i, in, num, v, ver) && in == inst && num == 2;
        }
        verifier (rejoue, "la prise boucle : le reglage est rejoue par la ligne de reglages");
        p.envoyer ({ PluginProcessor::Ordre::toutSupprimerPrises });
        blocs (p, 2);
    }
    { // Ctrl+Z : un reglage change a la main se defait, puis se refait
        auto* prm = p.apvts.getParameter ("complexite");
        p.suivreHistorique();
        const float avant = prm->getValue();
        prm->setValueNotifyingHost (0.9f);
        p.suivreHistorique();
        juce::Thread::sleep (450);
        p.suivreHistorique();
        verifier (p.peutAnnuler() && p.annuler() && std::abs (prm->getValue() - avant) < 1e-4f, "Ctrl+Z : la complexite revient");
        verifier (p.peutRefaire() && p.refaire() && std::abs (prm->getValue() - 0.9f) < 1e-4f, "Ctrl+Maj+Z : elle repart");
        prm->setValueNotifyingHost (0.3f);
        p.suivreHistorique();
        juce::Thread::sleep (450);
        p.suivreHistorique();
        const auto h = p.historique();
        verifier (h.size() >= 1 && h[0].contains (juce::String::fromUTF8 ("Complexité")), "historique : le dernier changement est nomme");
    }
    { // 0.7.1 (Zomban) : clave du morceau imposee, publiee par Boson, gardee par une scene
        auto* c = p.apvts.getParameter ("clave_morceau");
        c->setValueNotifyingHost (c->convertTo0to1 (6.0f)); // Son 3-2
        blocs (p, 2);
        p.publierClave();
        droz::boson::Clave k;
        verifier (p.claveDuMorceau (k) && k.impose == 1 && k.accents[0] == cosmo::clave::masque (6), "clave : Son 3-2 impose a tout le live");
        p.envoyer ({ PluginProcessor::Ordre::sauverSnapshot, 9 });
        blocs (p, 2);
        c->setValueNotifyingHost (c->convertTo0to1 (0.0f));
        blocs (p, 2);
        verifier (p.claveEffective.load() == 0, "clave : Suivre le DS, plus rien d'impose");
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (16, 45, (juce::uint8) 100), 0); // note 36 + 9 = scene 10, canal 16
        blocs (p, 1, &m);
        for (int i = 0; i < 600 && p.snapshotCourant.load() != 9; ++i)
            blocs (p, 1); // la scene tombe a la quantification
        blocs (p, 1);
        verifier (p.snapshots()[9].jeu.clave == 6 && p.claveEffective.load() == 6, "clave : la scene 10 ramene sa clave");
        c->setValueNotifyingHost (c->convertTo0to1 (1.0f));
        blocs (p, 2);
        c->setValueNotifyingHost (c->convertTo0to1 (0.0f));
        blocs (p, 2);
    }
    { // 0.10 (Zomban, 24/12) : style lu et change dans les deux sens, journal des actions
        auto pTas10 = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo
        auto& p = *pTas10;
        p.prepareToPlay (48000.0, 512);
        auto genTas = std::make_unique<FauxGenerateur>();
        auto& gen = *genTas;
        droz::boson::Mappeur m (gen, droz::boson::Source::drumSequencer, "Drum Sequencer");
        m.declarerGrands ({ { "style", droz::boson::Grand::style }, { "energie", droz::boson::Grand::energie }, { "inconnu", droz::boson::Grand::vie } });
        m.nommer ("Batterie");
        // Cosmogony devient meneur (lui seul relie les generateurs) ; un Cosmogony d'un test precedent peut l'etre encore
        for (int essai = 0; essai < 40 && ! p.meneur.load(); ++essai)
        {
            blocs (p, 4);
            if (! p.meneur.load())
                std::this_thread::sleep_for (std::chrono::milliseconds (100));
        }
        m.traiter(); // un vrai generateur bat 30 fois par seconde ; muet pendant toute cette attente (2 a 3 s), sa facade expirait a 3 s, au milieu du test
        p.suivreGenerateurs();
        const auto gs = p.generateurs();
        const auto it = std::find_if (gs.begin(), gs.end(), [&] (const auto& g) { return g.instance == m.instance(); });
        verifier (p.meneur.load(), "facade : Cosmogony meneur");
        verifier (it != gs.end() && it->nom == "Batterie" && it->grands.size() == 2 && it->grands[0].nbChoix == 3
                  && juce::String (it->grands[0].choix[1]) == "Techno", "facade : le generateur, ses 2 grands reglages et les choix du style");
        const int techno = PluginProcessor::nomsStylesDS().indexOf ("Techno") + 1;
        p.reglerValeur ("style_general", (float) techno);
        p.suivreGenerateurs();
        m.traiter();
        verifier (gen.style->getIndex() == 1, "facade : un style choisi dans Cosmogony passe au generateur");
        std::this_thread::sleep_for (std::chrono::milliseconds (300));
        m.traiter(); // le generateur republie
        p.suivreGenerateurs(); // rien ne bouge : pas de ping-pong
        gen.style->beginChangeGesture();
        *gen.style = 0; // House, change dans le generateur
        gen.style->endChangeGesture();
        std::this_thread::sleep_for (std::chrono::milliseconds (300));
        m.traiter();
        p.suivreGenerateurs();
        const int house = PluginProcessor::nomsStylesDS().indexOf ("House") + 1;
        const int sg = juce::roundToInt (p.apvts.getRawParameterValue ("style_general")->load());
        verifier (sg == house, "facade : un style change dans le generateur passe dans Cosmogony");
        const auto as = p.actions();
        verifier (! as.empty() && as.back().texte.contains ("House") && as.back().texte.contains ("Batterie"), "journal des actions : le style venu de la Batterie");
        { // le generateur n'a pas encore applique : sa facade montre l'ancien style, Cosmogony ne revient pas en arriere
            const int drill = PluginProcessor::nomsStylesDS().indexOf ("Drill UK") + 1;
            p.reglerValeur ("style_general", (float) drill);
            p.suivreGenerateurs();
            p.suivreGenerateurs();
            verifier (juce::roundToInt (p.apvts.getRawParameterValue ("style_general")->load()) == drill, "facade : pas de ping-pong avant que le generateur applique");
            m.traiter();
            verifier (gen.style->getIndex() == 2, "facade : puis le generateur prend Drill UK");
        }
        const auto e = it->grands[1];
        p.reglerGenerateur (m.instance(), e.numero, 0.8f, "Energie de la Batterie");
        m.traiter();
        verifier (std::abs (gen.energie->get() - 80.0f) < 0.5f, "facade : Cosmogony regle un grand reglage du generateur");
        p.gesteDeveloppement (1);
        const auto as2 = p.actions();
        verifier (! as2.empty() && as2.back().texte.startsWith (juce::String::fromUTF8 ("Développer")) && as2.back().texte.contains (juce::String::fromUTF8 ("→")),
                  "journal des actions : Developper dit ce qu'il change");
        p.releaseResources();
    }

    { // 0.8 (Zomban, 22/12) : Preparer la suite. Ce qu'on touche ne joue pas, puis tout bascule d'un bloc.
        auto* prep = p.apvts.getParameter ("preparer");
        auto* dens = p.apvts.getParameter ("densite");
        dens->setValueNotifyingHost (0.3f);
        blocs (p, 3);
        const float avant = p.densiteEntendue.load();
        prep->setValueNotifyingHost (1.0f);
        blocs (p, 2);
        dens->setValueNotifyingHost (0.9f);
        // un autre plugin Droz (Drum Sequencer) touche un reglage pendant la preparation
        droz::boson::Lien autre;
        const uint64_t instDS = 0x123456789aull;
        autre.envoyer (droz::boson::geste (droz::boson::Source::drumSequencer, instDS, 7, 0.20f, false)); // debut du geste
        autre.envoyer (droz::boson::geste (droz::boson::Source::drumSequencer, instDS, 7, 0.75f, false));
        autre.envoyer (droz::boson::geste (droz::boson::Source::drumSequencer, instDS, 7, 0.80f, true));
        blocs (p, 4);
        auto& pr = p.preparation();
        verifier (pr.etat() == cosmo::prepa::Etat::capture && std::abs (p.densiteEntendue.load() - avant) < 1e-3f,
                  "preparer : la densite touchee ne joue pas encore");
        const int kd = p.idsPrepa.indexOf ("densite");
        verifier (kd >= 0 && pr.differe (kd), "preparer : la densite devient une pastille");
        verifier (pr.distants[0].instance.load() == instDS && pr.distants[0].depart.load() == 0.20f && pr.distants[0].cible.load() == 0.80f,
                  "preparer : le reglage du DS est note (depart 20 %, voulu 80 %)");
        droz::boson::Reglages lignes;
        uint64_t li = 0; int ln = 0; float lv = 0.0f; uint32_t ver = 0;
        verifier (lignes.lire (cosmo::prepa::premiereLigne, li, ln, lv, ver) && li == instDS && ln == 7 && std::abs (lv - 0.20f) < 1e-5f,
                  "preparer : au relache, le DS est remis a son depart");
        p.apvts.getParameter ("prepa_garder")->setValueNotifyingHost (1.0f);
        const int bascules = p.basculesVues.load();
        prep->setValueNotifyingHost (0.0f); // transport arrete : la suite tombe tout de suite
        blocs (p, 3);
        verifier (p.basculesVues.load() == bascules + 1 && pr.etat() == cosmo::prepa::Etat::aucun && std::abs (p.densiteEntendue.load() - 0.9f) < 1e-3f,
                  "preparer : au relache, tout bascule (la densite joue)");
        verifier (lignes.lire (cosmo::prepa::premiereLigne, li, ln, lv, ver) && li == instDS && std::abs (lv - 0.80f) < 1e-5f,
                  "preparer : a la bascule, le DS recoit sa valeur voulue");
        verifier (p.avantsPleins.load() >= 1, "preparer : la bascule entre dans Avant");
        const auto sn = p.snapshots();
        int idee = -1;
        for (int i = 0; i < cosmo::nbSnapshots; ++i)
            if (sn[(size_t) i].plein && sn[(size_t) i].conduitePleine && std::abs (sn[(size_t) i].jeu.densite - 0.9f) < 0.01f)
                idee = i;
        verifier (idee >= 0 && sn[(size_t) idee].grille >= 0, "preparer : Garder range la suite en carte Idee (avec sa grille)");
        p.apvts.getParameter ("prepa_garder")->setValueNotifyingHost (0.0f);

        // Gestes : Developper monte d'un cran et arme tout seul
        const float e0 = p.apvts.getRawParameterValue ("energie")->load();
        p.gesteDeveloppement (1);
        blocs (p, 3);
        verifier (p.apvts.getRawParameterValue ("energie")->load() > e0 + 10.0f && p.basculesVues.load() == bascules + 2,
                  "geste : Developper prepare +15 % d'energie et bascule");
        // Avant : revenir a la bascule d'avant
        p.reprendreAvant (1);
        blocs (p, 3);
        verifier (std::abs (p.apvts.getRawParameterValue ("energie")->load() - e0) < 0.5f, "Avant : la bascule d'avant revient");

        // Mes preparations : un ecart garde, puis repris
        prep->setValueNotifyingHost (1.0f);
        blocs (p, 2);
        auto* reg = p.apvts.getParameter ("registre");
        reg->setValueNotifyingHost (reg->convertTo0to1 (70.0f));
        blocs (p, 1);
        p.garderPreparation ("Plus aigu");
        p.retirerPastille (p.idsPrepa.indexOf ("registre"));
        blocs (p, 1);
        verifier (std::abs (p.apvts.getRawParameterValue ("registre")->load() - 50.0f) < 0.5f, "pastille retiree : le registre revient");
        p.reprendrePreparation (0);
        verifier (p.mesPreparations().size() == 1 && std::abs (p.apvts.getRawParameterValue ("registre")->load() - 70.0f) < 0.5f,
                  "Mes preparations : +20 de registre repris");
        prep->setValueNotifyingHost (0.0f);
        blocs (p, 3);
        droz::boson::LienConduite lc;
        droz::boson::Conduite c;
        verifier (lc.lire (c) && std::abs (c.registre - 0.7f) < 0.01f, "conduite : le registre part par Boson");
        reg->setValueNotifyingHost (reg->convertTo0to1 (50.0f));
        dens->setValueNotifyingHost (0.5f);
        blocs (p, 3);
    }
    { // 0.6.1 (Zomban) : verrouiller une piste garde ce qu'elle joue, au lieu de tout remettre a 50 %
        p.apvts.getParameter ("densite")->setValueNotifyingHost (0.8f);
        blocs (p, 20);
        const float e = p.energieEntendue.load(), d = p.densiteEntendue.load();
        p.envoyer ({ PluginProcessor::Ordre::verrouBus, 3, 1, 0, -1.0f });
        blocs (p, 2);
        verifier (p.busVerrou[3].load() && std::abs (p.busValeur[3].load() - e) < 0.02f && std::abs (p.densiteBus[3].load() - d) < 0.02f
                  && d > 0.7f, "verrou : le bus garde son energie et sa densite actuelles");
        p.envoyer ({ PluginProcessor::Ordre::verrouBus, 3, 0, 0, -1.0f });
        blocs (p, 2);
    }
    { // Etat : snapshots, bus et verrous retrouves dans une autre instance
        p.envoyer ({ PluginProcessor::Ordre::verrouBus, 5, 1, 0, 0.8f });
        blocs (p, 2);
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        auto qTas = std::make_unique<PluginProcessor>(); // sur le tas : ~400 Ko, la pile Windows fait 1 Mo
        auto& q = *qTas;
        q.prepareToPlay (48000.0, 512);
        q.setStateInformation (etat.getData(), (int) etat.getSize());
        blocs (q, 2);
        verifier ((q.snapshotsPleins.load() >> 2) & 1u, "etat : snapshot 3 retrouve");
        // 0.7 : options d'une scene gardee (clic droit) sans toucher a son contenu
        p.envoyer ({ PluginProcessor::Ordre::optionsSnapshot, 2, 3, 4 });
        blocs (p, 2);
        const auto sn = p.snapshots();
        verifier (sn[2].avecTonalite && sn[2].avecPartie && sn[2].fondu == 4, "scenes : options de la case 3 (tonalite, partie, glisse 4)");
        verifier (q.busVerrou[5].load() && std::abs (q.busValeur[5].load() - 0.8f) < 1e-4f, "etat : verrou du bus 6 retrouve");
    }

    { // 18/12 : bibliotheque de progressions (Choisir), de la plus courante a la plus rare
        const auto b = cosmo::compostlien::bibliotheque (7, 1, 4, false, 50, 48);
        bool ordre = ! b.liste.empty();
        for (size_t i = 1; i < b.liste.size(); ++i)
            ordre = ordre && b.liste[i - 1].part >= b.liste[i].part - 1e-12;
        verifier (b.erreur.empty() && b.liste.size() >= 10 && ordre, "bibliotheque : Electro mineur, 4 accords, triee");
        int familles = 0;
        for (const auto& pr : b.liste)
            familles += pr.familles != 0 ? 1 : 0;
        verifier (familles > 0, "bibliotheque : familles de fonctions lues");
    }
    { // 18/12 : interface (en-tete replie garde, notes des Orbiters, drop anime, bibliotheque) ; captures si COSMO_CAPTURES
        const auto dossier = juce::SystemStats::getEnvironmentVariable ("COSMO_CAPTURES", {});
        const auto capturer = [&] (juce::Component& c, const char* nom)
        {
            if (dossier.isEmpty())
                return;
            const auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f);
            juce::File f = juce::File (dossier).getChildFile (nom);
            f.deleteFile();
            juce::FileOutputStream st (f);
            juce::PNGImageFormat().writeImageToStream (img, st);
        };
        p.generauxOuverts = false;
        juce::MemoryBlock etat;
        p.getStateInformation (etat);
        auto q = std::make_unique<PluginProcessor>();
        q->setStateInformation (etat.getData(), (int) etat.getSize());
        verifier (! q->generauxOuverts.load(), "etat : en-tete replie retrouve");
        p.generauxOuverts = true;

        droz::boson::Lien lien;
        const uint64_t inst = droz::boson::instance48 (0x5151515151ull), inst2 = droz::boson::instance48 (0x7272727272ull);
        droz::boson::Pistes pistes;
        pistes.poser (inst, droz::boson::Source::orbiter, "Basse acide", (uint64_t) juce::Time::getMillisecondCounter());
        pistes.poser (inst2, droz::boson::Source::orbiter, "Arpège Virus", (uint64_t) juce::Time::getMillisecondCounter());
        // une grille, pour que la ligne des accords montre quelque chose
        {
            const auto b = cosmo::compostlien::bibliotheque (7, 1, 4, false, 5, 48);
            if (! b.liste.empty())
            {
                auto gs = p.grilles();
                gs[0] = cosmo::Grille {};
                for (const auto& a : b.liste[0].accords)
                    gs[0].pas[(size_t) gs[0].nb++] = a;
                p.poserGrilles (gs);
            }
        }
        blocs (p, 400);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        auto* contenu = dynamic_cast<Contenu*> (ed->getChildComponent (0));
        verifier (contenu != nullptr, "interface : contenu");
        if (contenu != nullptr)
        {
            const double t0 = p.positionVue.load();
            lien.envoyer (droz::boson::presence (droz::boson::Source::orbiter, inst, JucePlugin_VersionCode));
            lien.envoyer (droz::boson::presence (droz::boson::Source::orbiter, inst2, JucePlugin_VersionCode));
            juce::Random r (7);
            for (int k = 0; k < 28; ++k)
            {
                const double d = t0 - 7.5 + k * 0.25;
                const int n = 33 + (k % 4 == 0 ? 0 : (k % 3 == 0 ? 12 : (k % 5 == 0 ? 7 : 3)));
                lien.envoyer (droz::boson::noteJouee (droz::boson::Source::orbiter, inst, n, 80 + r.nextInt (40), d));
                lien.envoyer (droz::boson::noteJouee (droz::boson::Source::orbiter, inst, n, 0, d + 0.2));
                if (k % 2 == 0)
                {
                    const int n2 = 57 + (k * 5) % 12;
                    lien.envoyer (droz::boson::noteJouee (droz::boson::Source::orbiter, inst2, n2, 70, d));
                    lien.envoyer (droz::boson::noteJouee (droz::boson::Source::orbiter, inst2, n2, 0, d + 0.45));
                }
            }
            { // 0.6 : deux musiciens (Oreilles) dans la ligne Musiciens, et une proposition de tonalite
                namespace ec = droz::boson::ecoute;
                ec::Zone zone;
                ec::Mesures voix, guitare;
                voix.jeuDeduit = ec::Jeu::melodique;
                guitare.jeuDeduit = ec::Jeu::harmonique;
                for (int n : { 2, 5, 9 }) guitare.chroma[(size_t) n] = 1.0f; // re mineur
                guitare.chroma[0] = guitare.chroma[4] = guitare.chroma[7] = 0.35f;
                guitare.certitudeChroma = 1.0f;
                for (int k = 0; k < 60; ++k)
                {
                    const auto ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
                    voix.numero = guitare.numero = (uint32_t) k;
                    voix.silence = (k % 20) > 15 ? 1 : 0;
                    voix.energie = 0.4f + 0.3f * std::sin ((float) k * 0.3f);
                    voix.note = (uint8_t) (62 + (k / 4) % 5);
                    voix.attaques = (uint32_t) (k / 3);
                    voix.attaquesParTemps = 1.5f;
                    guitare.silence = 0;
                    guitare.energie = 0.75f + 0.1f * std::sin ((float) k * 0.7f);
                    guitare.attaques = (uint32_t) k;
                    guitare.attaquesParTemps = 2.0f;
                    zone.publier (0x11aa, "Voix", voix, ms);
                    zone.publier (0x22bb, "Guitare", guitare, ms);
                    blocs (p, 4);
                    p.suivreMusiciens();
                    contenu->rafraichirMaintenant();
                }
                std::array<ec::VueMusicien, ec::maxMusiciens> vus {};
                int nosMusiciens = 0; // la zone est partagee : d'autres tests peuvent y publier en meme temps
                for (int i = 0, n = p.musiciensVus (vus); i < n; ++i)
                    nosMusiciens += vus[(size_t) i].instance == 0x11aa || vus[(size_t) i].instance == 0x22bb;
                verifier (nosMusiciens == 2 && p.musiciensActifs.load() >= 1, "Oreilles : deux musiciens vus");
                verifier (p.propositionVue[0].load() == 2 + 12, "Oreilles : propose re mineur apres 8 s");
                p.validerProposition (0);
                zone.quitter (0x11aa);
                zone.quitter (0x22bb);
                verifier (p.propositionArmee[0].load(), "Oreilles : validee, attend la mesure");
                contenu->rafraichirMaintenant();
            }
            contenu->rafraichirMaintenant();
            p.envoyer ({ PluginProcessor::Ordre::drop });
            {
                auto* c = p.apvts.getParameter ("clave_morceau");
                c->setValueNotifyingHost (c->convertTo0to1 (4.0f)); // Tresillo, pour la capture
            }
            blocs (p, 60);
            p.publierClave();
            { // 0.7.2 : la batterie du Drum Sequencer (kick, snare, hats, percus) dans la ligne Batterie
                const auto ds = droz::boson::Source::drumSequencer;
                const double fin = std::floor (p.positionVue.load() * 4.0) / 4.0;
                for (int k = 0; k < 40; ++k)
                {
                    const double d = fin - 10.0 + k * 0.25;
                    const int pas = k % 16;
                    if (pas % 4 == 0) lien.envoyer (droz::boson::noteJouee (ds, 0x0D5, 36, 110, d));
                    if (pas == 4 || pas == 12) lien.envoyer (droz::boson::noteJouee (ds, 0x0D5, 38, 100, d));
                    lien.envoyer (droz::boson::noteJouee (ds, 0x0D5, 42, pas % 2 == 0 ? 90 : 50, d));
                    if (pas == 3 || pas == 10 || pas == 14) lien.envoyer (droz::boson::noteJouee (ds, 0x0D5, 75, 80, d));
                }
                blocs (p, 2);
            }
            contenu->rafraichirMaintenant();
            verifier (p.phaseDrop.load() == 1, "drop : montee en cours");
            capturer (*ed, "cosmogony-0.8.png");
            for (int k = 0; k < 200 && p.propositionArmee[0].load(); ++k)
            {
                blocs (p, 4);
                p.suivreMusiciens();
            }
            verifier (juce::roundToInt (p.apvts.getRawParameterValue ("tonique")->load()) == 2, "Oreilles : la tonalite validee tombe (re)");
            contenu->bibliotheque().ouvrir (7, 1, 4, false, 48);
            contenu->bibliotheque().setVisible (true);
            contenu->bibliotheque().montrer (cosmo::compostlien::bibliotheque (7, 1, 4, false, 300, 48)); // sans attendre le fil
            capturer (*ed, "cosmogony-0.4-choisir.png");
            { // Mes grilles : Garder met la grille qui joue dans la bibliotheque de presets (Motifs > Harmonie), Choisir la relit
                auto& bib = contenu->bibliotheque();
                verifier (bib.garderGrille(), "Choisir : Garder enregistre la grille");
                bib.voirSource (cosmoui::PanneauChoisir::Source::mesGrilles);
                verifier (bib.nbVisibles() >= 1, "Choisir : Mes grilles montre la grille gardee");
                capturer (*ed, "cosmogony-0.5-mes-grilles.png");
                bib.voirSource (cosmoui::PanneauChoisir::Source::compost);
                verifier (bib.nbVisibles() > 0, "Choisir : retour au catalogue de Compost sans le recalculer");
            }
            contenu->bibliotheque().setVisible (false);
            { // Boson v2 : 12 generateurs inscrits (au-dela des 8 bus), pilotes depuis le panneau Pistes
                namespace v2 = droz::boson::v2;
                auto gen = std::make_unique<v2::Live>();
                const uint64_t base = droz::boson::instance48 (0x5151515151515151ull);
                const uint64_t ms = (uint64_t) juce::Time::getMillisecondCounter() + 1;
                static const char* noms[] = { "Sub", "Basse acide", "Drone", "Pad Forêt", "Accords", "Arpège Virus", "Lead", "Contrechant",
                                              "Acid 303", "Percs synthé", "Ear candy", "Transitions" };
                for (int k = 0; k < 12; ++k)
                {
                    v2::Identite id;
                    id.source = droz::boson::Source::orbiter;
                    id.role = (v2::Role) (k + 1);
                    id.bus = v2::busDuRole (id.role);
                    std::snprintf (id.nom, sizeof (id.nom), "%s", noms[k]);
                    gen->inscrire (base + (uint64_t) k, id, ms);
                }
                auto& pv = contenu->pistesVue();
                pv.setVisible (true);
                verifier (pv.rafraichir (ms + 10) >= 12, "Pistes : 12 generateurs vus (au-dela des 8 bus)");
                int ligne = -1;
                for (int i = 0; i < pv.nombre(); ++i)
                    if (pv.vue (i).instance == base + 1)
                        ligne = i;
                verifier (ligne >= 0, "Pistes : la basse est listee");
                pv.toucher (ligne, 0, 0.85f);
                pv.basculer (ligne, 2);
                v2::Pilotage lu;
                verifier (gen->pilotage (base + 1, lu) && lu.verrou == 1 && std::abs (lu.energie - 0.85f) < 1.0e-4f && lu.solo == 1,
                          "Pistes : energie propre et solo envoyes a la piste");
                v2::SuiviOrdres suivi;
                suivi.nouveau (lu);
                pv.basculer (ligne, 4);
                verifier (gen->pilotage (base + 1, lu) && suivi.nouveau (lu) && lu.ordre == v2::Ordre::regenerer, "Pistes : R regenere la piste");
                // 0.9 OSC : par nom de piste (casse ignoree) ou par ligne du panneau
                verifier (p.piloterPiste (-1, juce::String::fromUTF8 ("pad forêt"), "coupe", true) == 1 && gen->pilotage (base + 3, lu) && lu.coupee == 1,
                          "OSC piste/coupe : par nom");
                verifier (p.piloterPiste (-1, juce::String::fromUTF8 ("Pad Forêt"), "coupe", false) == 1 && gen->pilotage (base + 3, lu) && lu.coupee == 0,
                          "OSC piste/coupe 0 : la piste revient");
                verifier (p.piloterPiste (ligne, {}, "fige", true) == 1 && gen->pilotage (base + 1, lu) && lu.figee == 1 && lu.solo == 1,
                          "OSC piste/N/fige : par ligne, sans toucher au reste");
                verifier (p.piloterPiste (-1, "Inconnue", "coupe", true) == 0 && p.piloterPiste (ligne, {}, "nimporte", true) == 0, "OSC piste : nom ou action inconnus ignores");
                pv.rafraichir (ms + 15);
                pv.basculer (ligne + 2 < pv.nombre() ? ligne + 2 : 0, 1);
                pv.rafraichir (ms + 20);
                capturer (*ed, "cosmogony-0.5-pistes.png");
                pv.basculer (ligne, 2);
                pv.setVisible (false);
                for (int k = 0; k < 12; ++k)
                    gen->quitter (base + (uint64_t) k);
                v2::TableauParties tp;
                verifier (gen->lireParties (tp), "Parties : tableau lisible");
            }
            p.envoyer ({ PluginProcessor::Ordre::armerPartie, 2 });
            blocs (p, 20);
            contenu->journalVue().rafraichir();
            contenu->journalVue().setVisible (true);
            capturer (*ed, "cosmogony-0.4-journal.png");
            contenu->journalVue().setVisible (false);

            // 21/12 : grille des scenes (memoires publiees par les ecouteurs)
            // Sur le tas : une zone Scenes garde une copie locale de 260 Ko (pile de 1 Mo sous Windows).
            auto zonePtr = std::make_unique<droz::boson::Scenes>();
            auto& zone = *zonePtr;
            auto m1 = std::make_unique<droz::boson::MemoiresPubliees>();
            const int gal = p.galaxieCourante();
            m1->poser (gal, 0, true, "Intro");
            m1->poser (gal, 1, true, "Montée");
            m1->poser (gal, 4, true, "Drop");
            auto m2 = std::make_unique<droz::boson::MemoiresPubliees>();
            m2->poser (gal, 0, true, "Nappe");
            m2->poser (gal, 4, true, "Arp vif");
            zone.publier (inst, droz::boson::Source::orbiter, *m1, (uint64_t) juce::Time::getMillisecondCounter());
            zone.publier (inst2, droz::boson::Source::orbiter, *m2, (uint64_t) juce::Time::getMillisecondCounter());
            auto& ps = contenu->scenesVue();
            ps.setVisible (true);
            verifier (ps.caseSous ({ ps.getWidth() - 40, 110 }).second == 15, "scenes : la derniere colonne est la case 16");
            capturer (*ed, "cosmogony-scenes.png");
            ps.setVisible (false);
            zone.quitter (inst);
            zone.quitter (inst2);
        }
        ed.reset();
        p.generauxOuverts = false;
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (p.createEditor());
        capturer (*ed2, "cosmogony-0.4-replie.png");
        if (auto* c2 = dynamic_cast<Contenu*> (ed2->getChildComponent (0)))
        { // 0.6.1 : grille seule (scenes et cadres du bas replies), gardee dans l'etat
            c2->basculerGrilleSeule();
            c2->rafraichirMaintenant();
            capturer (*ed2, "cosmogony-0.8-grille-seule.png");
            verifier (p.grilleSeule.load(), "interface : grille seule");
            c2->basculerGrilleSeule();
            c2->montrerAideTest();
            capturer (*ed2, "cosmogony-0.8-aide.png");
        }
        ed2.reset();
        p.generauxOuverts = true;
        { // 0.10 : fenetres au choix. Preparer a droite, Jeu en bas ; puis tout replie ; garde dans l'etat
            p.poserDisposition ("b=0;d=1;rb=0;rd=0"); // Jeu en bas, Preparer a droite
            std::unique_ptr<juce::AudioProcessorEditor> ed3 (p.createEditor());
            capturer (*ed3, "cosmogony-0.10-preparer-droite.png");
            ed3.reset();
            p.poserDisposition ("b=4;d=0;rb=1;rd=1");
            ed3.reset (p.createEditor());
            capturer (*ed3, "cosmogony-0.10-replie.png");
            ed3.reset();
            juce::MemoryBlock etat;
            p.getStateInformation (etat);
            p.poserDisposition (juce::String());
            p.setStateInformation (etat.getData(), (int) etat.getSize());
            verifier (p.disposition() == "b=4;d=0;rb=1;rd=1", "fenetres : la disposition est gardee dans l'etat");
            p.poserDisposition ("b=4;d=0;rb=0;rd=0"); // par defaut : Memoires en bas, Jeu a droite
            ed3.reset (p.createEditor());
            capturer (*ed3, "cosmogony-0.10.png");
        }
    }

    std::printf ("%s\n", echecs == 0 ? "cosmogony plugin : tout passe" : "cosmogony plugin : ECHEC");
    return echecs == 0 ? 0 : 1;
}
