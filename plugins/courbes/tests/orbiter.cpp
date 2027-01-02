// 0.14 : Biocycles suit l'Orbiter de sa piste (zone Liens, retrouve par le nom de piste) : son energie ouvre ou
// referme les courbes, et son drop relance les courbes a l'impact.
//   cmake --build build-tests --target orbiter && ./build-tests/orbiter
#include "PluginProcessor.h"
#include <cstdio>

namespace bo = droz::boson;

struct Tete final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setBpm (120.0); i.setTimeSignature (TimeSignature { 4, 4 }); i.setPpqPosition (ppq); i.setIsPlaying (true);
        return i;
    }
    double ppq = 0.0;
};

static uint64_t ms() { return (uint64_t) juce::Time::getMillisecondCounter() + 1; }

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    int echecs = 0;
    const auto verifier = [&] (bool ok, const char* quoi) { std::printf ("%s %s\n", ok ? "ok  " : "ECHEC", quoi); echecs += ok ? 0 : 1; };

    const auto nom = "Essai orbiter " + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64());
    const uint64_t orb = 0x0B1B17ull + (uint64_t) (juce::Random::getSystemRandom().nextInt() & 0xffff);
    bo::Pistes pistes;
    bo::Liens liens;
    pistes.poser (orb, bo::Source::orbiter, nom.toRawUTF8(), ms());
    auto* c = liens.prendre (orb, ms());
    verifier (c != nullptr, "case d'Orbiter prise");
    if (c == nullptr)
        return 1;
    c->cycleNoires.store (32.0f);

    const auto moyenne = [&] (float energie, bool suivre, bool& lie)
    {
        c->energie.store (energie);
        c->vuMeneurMs.store (ms());
        PluginProcessor p; Tete t; p.setPlayHead (&t); p.prepareToPlay (48000.0, 512);
        p.suitOrbiter = suivre;
        juce::AudioProcessor::TrackProperties tp; tp.name = nom; p.updateTrackProperties (tp);
        p.chercherOrbiter();
        lie = p.orbiterLie.load();
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        double somme = 0; int n = 0;
        for (int k = 0; k < 400; ++k)
        {
            if (k % 40 == 0) { c->vuMeneurMs.store (ms()); p.chercherOrbiter(); }
            m.clear(); p.processBlock (b, m); t.ppq += 512.0 / 24000.0;
            if (k > 40) { somme += std::abs (p.valeurAffichee[0].load() - p.valeurPotard (0)); ++n; }
        }
        return (float) (somme / n);
    };
    bool lie = false;
    const float sans = moyenne (1.0f, false, lie);
    verifier (! lie, "Suivre Orbiter eteint : pas de lien");
    const float haut = moyenne (1.0f, true, lie);
    verifier (lie && c->suiveur.load() != 0 && bo::vivant (c->vuSuiveurMs.load(), ms()), "Biocycles retrouve l'Orbiter de sa piste et y signe");
    const float bas = moyenne (0.0f, true, lie);
    std::printf ("  sans %.3f  haut %.3f  bas %.3f\n", sans, haut, bas);
    verifier (haut > sans + 0.02f && bas < sans - 0.02f, "l'energie d'Orbiter ouvre et referme les courbes");

    {   // grille : l'evolution par mesures se cale sur la grille d'Orbiter ; drop : les courbes repartent a l'impact
        c->vuMeneurMs.store (ms());
        PluginProcessor p; Tete t; p.setPlayHead (&t); p.prepareToPlay (48000.0, 512);
        juce::AudioProcessor::TrackProperties tp; tp.name = nom; p.updateTrackProperties (tp);
        p.suitOrbiter = true; // eteint par defaut depuis la 0.14.2
        p.chercherOrbiter();
        auto* r = p.apvts.getParameter ("evol_rythme");
        r->setValueNotifyingHost (1.0f);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        for (int k = 0; k < 1200; ++k) { if (k % 40 == 0) { c->vuMeneurMs.store (ms()); p.chercherOrbiter(); } m.clear(); p.processBlock (b, m); t.ppq += 512.0 / 24000.0; }
        verifier (std::abs (p.dureeGeneration (0) - 32.0) < 1.0e-6, "evolution calee sur la grille d'Orbiter (8 mesures)");
        const double avant = p.tempsAffiche.load();
        c->impactNoires.store (t.ppq + 1.0);
        c->numeroImpact.fetch_add (1);
        c->vuMeneurMs.store (ms());
        for (int k = 0; k < 80; ++k) { if (k % 40 == 0) { c->vuMeneurMs.store (ms()); p.chercherOrbiter(); } m.clear(); p.processBlock (b, m); t.ppq += 512.0 / 24000.0; }
        const double apres = p.tempsAffiche.load();
        std::printf ("  horloge avant %.2f, apres l'impact %.2f noires\n", avant, apres);
        verifier (avant > 20.0 && apres < 4.0, "le drop d'Orbiter relance les courbes a l'impact");
    }
    {   // 0.17 : courbes partagees. Orbiter ouvert avant : Biocycles reprend ses courbes ; puis l'inverse
        c->vuMeneurMs.store (ms());
        PluginProcessor p; p.prepareToPlay (48000.0, 512);
        juce::AudioProcessor::TrackProperties tp; tp.name = nom; p.updateTrackProperties (tp);
        p.chercherOrbiter(); // Suivre Orbiter eteint : le partage des courbes suffit a se lier
        verifier (p.orbiterPartage.load() && ! p.orbiterLie.load() && c->suiveur.load() != 0, "courbes partagees : lie sans Suivre Orbiter");
        bo::CourbesPartagees zone;
        auto* e = zone.ensemble (orb, true, ms());
        bo::SynchroCourbes so (bo::SynchroCourbes::Cote::orbiter, orb, 1);
        auto jo = std::make_unique<bo::JeuCourbes>();
        jo->nb = 3;
        for (int k = 0; k < 3; ++k)
        {
            auto& o = jo->c[(size_t) k];
            o.cc = 40 + k; o.famille = 2; o.membre = k; o.longueurNoires = 16.0f; o.bas = 0.1f; o.haut = 0.6f;
            courbes::Courbe f; courbes::generer (2, courbes::membre (2, k), f); bo::ecrirePoints (f, o);
        }
        int repris = 0;
        const auto remplirO = [&] (bo::JeuCourbes& j) { j = *jo; };
        const auto appliquerO = [&] (const bo::JeuCourbes& j) { *jo = j; ++repris; };
        p.synchroniserCourbes();
        so.pas (*e, ms(), remplirO, appliquerO); // Orbiter (le plus ancien) publie
        p.synchroniserCourbes();
        const auto v = [&] (int t, const char* x) { return p.apvts.getRawParameterValue (PluginProcessor::id (t, x))->load(); };
        verifier (p.getNbCourbes() == 3 && (int) v (1, "cc") == 41 && p.getFamille (2) == 2 && p.getMembre (2) == 2
                      && std::abs (p.plageAbsolue (0).first - 0.1f) < 0.002f && std::abs (p.plageAbsolue (0).second - 0.6f) < 0.002f && v (0, "sortie_cc") > 0.5f
                      && PluginProcessor::longueurs()[(size_t) v (0, "longueur")].mesures == 4.0,
                  "courbes partagees : Biocycles ouvert apres Orbiter reprend ses courbes");
        p.apvts.getParameter (PluginProcessor::id (2, "cc"))->setValueNotifyingHost (p.apvts.getParameter (PluginProcessor::id (2, "cc"))->convertTo0to1 (90.0f));
        p.synchroniserCourbes();
        verifier (so.pas (*e, ms(), remplirO, appliquerO) == bo::SynchroCourbes::Fait::repris && jo->c[2].cc == 90 && repris == 1,
                  "courbes partagees : une courbe changee dans Biocycles passe dans Orbiter");
        p.synchroniserCourbes();
        verifier (so.pas (*e, ms(), remplirO, appliquerO) == bo::SynchroCourbes::Fait::rien, "courbes partagees : pas de renvoi en boucle");
        zone.quitter (orb);
    }
    liens.quitter (orb);
    pistes.quitter (orb);
    std::printf (echecs == 0 ? "Biocycles suit Orbiter : ok\n" : "%d ECHEC(S)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
