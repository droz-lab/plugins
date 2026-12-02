// Tests du plugin entier, lances par ctest (compost_routage) : ce que l'essai dans Live suppose deja acquis.
#include "PluginProcessor.h"
#include "Savoir.h"

#include "compost/recette.h"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <vector>

namespace
{
int echecs = 0;

void verifier (bool condition, const char* nom, const juce::String& detail = {})
{
    std::printf ("  %s  %s %s\n", condition ? "OK   " : "ECHEC", nom, detail.toRawUTF8());
    if (! condition)
        ++echecs;
}

struct Tete final : juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo info;
        info.setBpm (bpm);
        info.setTimeSignature (TimeSignature { 4, 4 });
        info.setPpqPosition (ppq);
        info.setIsPlaying (lecture);
        return info;
    }
    double bpm = 140.0, ppq = 0.0;
    bool lecture = true;
};

struct Evenement
{
    juce::int64 echantillon;
    int canal, hauteur;
    bool on;
    bool operator== (const Evenement& o) const
    {
        return echantillon == o.echantillon && canal == o.canal && hauteur == o.hauteur && on == o.on;
    }
};

/** Fait tourner le plugin comme un hote et ramasse le MIDI qu'il produit. */
struct Banc
{
    explicit Banc (int bloc = 512, double sr = 48000.0) : tailleBloc (bloc), frequence (sr)
    {
        plugin = std::make_unique<PluginProcessor>();
        plugin->setPlayHead (&tete);
        plugin->setRateAndBufferSizeDetails (sr, bloc);
        plugin->prepareToPlay (sr, bloc);
    }

    void regler (const char* id, float valeur)
    {
        auto* p = plugin->apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (valeur));
    }

    void bloc()
    {
        juce::AudioBuffer<float> audio (2, tailleBloc);
        juce::MidiBuffer midi;
        tete.ppq = static_cast<double> (position) / frequence * tete.bpm / 60.0 + decalagePpq;
        plugin->processBlock (audio, midi);
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            if (m.isNoteOn() || m.isNoteOff())
                evenements.push_back ({ total + meta.samplePosition, m.getChannel(), m.getNoteNumber(), m.isNoteOn() });
        }
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < tailleBloc; ++i)
                crete = std::max (crete, std::abs (audio.getSample (c, i)));
        if (tete.lecture)
            position += tailleBloc;
        total += tailleBloc;
    }

    void secondes (double s)
    {
        const auto fin = total + static_cast<juce::int64> (s * frequence);
        while (total < fin)
            bloc();
    }

    int tenues() const
    {
        std::vector<Evenement> ouvertes;
        for (const auto& e : evenements)
        {
            if (e.on)
                ouvertes.push_back (e);
            else
                for (size_t i = 0; i < ouvertes.size(); ++i)
                    if (ouvertes[i].canal == e.canal && ouvertes[i].hauteur == e.hauteur)
                    {
                        ouvertes.erase (ouvertes.begin() + static_cast<std::ptrdiff_t> (i));
                        break;
                    }
        }
        return static_cast<int> (ouvertes.size());
    }

    std::unique_ptr<PluginProcessor> plugin;
    Tete tete;
    int tailleBloc;
    double frequence;
    double decalagePpq = 0.0;
    juce::int64 position = 0, total = 0;
    std::vector<Evenement> evenements;
    float crete = 0.0f;
};
std::string lireFichier (const std::filesystem::path& p)
{
    std::ifstream f (p, std::ios::binary);
    std::ostringstream t;
    t << f.rdbuf();
    return t.str();
}

/** Base embarquee (palier 2, etape 1) : la meme que sur disque, et les memes compositions que la ligne de commande. */
void baseEmbarquee()
{
    const auto debut = std::chrono::steady_clock::now();
    const auto& base = compost_plugin::baseEmbarquee();
    const auto ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - debut).count();
    juce::String erreurs;
    for (const auto& e : base.erreurs)
        erreurs << e << " ; ";
    verifier (base.valide() && ! base.regles.empty(), "base embarquee : valide", erreurs + juce::String (juce::roundToInt (ms)) + " ms");
    verifier (&base == &compost_plugin::baseEmbarquee(), "base embarquee : lue une fois par processus");

    // Chaque fichier JSON de savoir/ est embarque, octet pour octet.
    const std::filesystem::path disque (COMPOST_SAVOIR_DISQUE);
    const auto fichiers = compost_plugin::fichiersEmbarques();
    int surDisque = 0;
    bool memes = true;
    for (const auto& e : std::filesystem::recursive_directory_iterator (disque))
        if (e.is_regular_file() && e.path().extension() == ".json")
        {
            ++surDisque;
            const auto nom = std::filesystem::relative (e.path(), disque).generic_string();
            bool trouve = false;
            for (const auto& f : fichiers)
                if (f.nom == nom)
                    trouve = std::string (f.contenu) == lireFichier (e.path());
            memes = memes && trouve;
        }
    verifier (memes && surDisque == static_cast<int> (fichiers.size()), "base embarquee : tous les fichiers de savoir/, a l'octet",
              juce::String (static_cast<int> (fichiers.size())) + " fichiers");

    const auto sienne = compost::chargerBase (disque);
    bool pareil = sienne.valide() && sienne.regles.size() == base.regles.size() && sienne.modes.size() == base.modes.size()
                  && sienne.tables.size() == base.tables.size() && sienne.profils.size() == base.profils.size();
    for (size_t i = 0; pareil && i < base.regles.size(); ++i)
        pareil = sienne.regles[i].id == base.regles[i].id;
    verifier (pareil, "base embarquee : meme base que sur disque");

    // Memes recettes, memes fichiers que la ligne de commande (recettes/reference, a l'octet).
    const std::filesystem::path recettes (COMPOST_RECETTES);
    int comparees = 0;
    bool identiques = true;
    juce::String ecart;
    for (const char* nom : { "classique-savante", "rock-pop-folk", "jazz-funk-hiphop", "electro", "perso" })
    {
        const auto lu = compost::lireRecette (base, lireFichier (recettes / (std::string (nom) + ".json")));
        const auto c = lu ? compost::composer (base, *lu.valeur) : compost::Composition {};
        const auto midi = compost::exporterMidi (base, c);
        const bool ok = ! midi.empty() && std::string (midi.begin(), midi.end()) == lireFichier (recettes / "reference" / (std::string (nom) + ".mid"))
                        && compost::exporterMusicXml (base, c) == lireFichier (recettes / "reference" / (std::string (nom) + ".musicxml"));
        if (! ok && ecart.isEmpty())
            ecart = nom;
        identiques = identiques && ok;
        ++comparees;
    }
    verifier (identiques && comparees == 5, "base embarquee : les cinq recettes du depot redonnent leurs fichiers de reference", ecart);
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    std::printf ("Compost : tests de routage\n");

    baseEmbarquee();
    verifier (PluginProcessor().baseValide, "processeur : base embarquee lue a la construction");

    {
        Banc b;
        b.regler ("sortie", 1.0f);
        b.secondes (8.0);
        int ons = 0;
        bool canaux[5] = {};
        for (const auto& e : b.evenements)
            if (e.on)
            {
                ++ons;
                if (e.canal >= 1 && e.canal <= 4)
                    canaux[e.canal] = true;
            }
        verifier (ons > 150, "tous les roles : des notes sortent", juce::String (ons) + " note-on en 8 s");
        verifier (canaux[1] && canaux[2] && canaux[3] && canaux[4], "tous les roles : canaux 1 a 4 utilises");
        verifier (b.crete < 1.0e-9f, "temoin a zero : sortie audio muette");

        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0, "arret : chaque note-on a recu son note-off");
        const auto avant = b.evenements.size();
        b.secondes (1.0);
        verifier (b.evenements.size() == avant, "arret : plus rien ne sort");
    }

    {
        Banc petit (32), grand (512), irregulier (441);
        for (auto* b : { &petit, &grand, &irregulier })
        {
            b->regler ("sortie", 1.0f);
            b->secondes (6.0);
        }
        const auto debut = [] (const Banc& b, juce::int64 limite)
        {
            std::vector<Evenement> v;
            for (const auto& e : b.evenements)
                if (e.echantillon < limite)
                    v.push_back (e);
            std::stable_sort (v.begin(), v.end(), [] (const Evenement& x, const Evenement& y)
            {
                if (x.echantillon != y.echantillon) return x.echantillon < y.echantillon;
                if (x.canal != y.canal) return x.canal < y.canal;
                if (x.hauteur != y.hauteur) return x.hauteur < y.hauteur;
                return x.on < y.on;
            });
            return v;
        };
        const juce::int64 limite = 5 * 48000;
        verifier (debut (petit, limite) == debut (grand, limite), "memes notes aux memes echantillons : blocs de 32 et de 512");
        verifier (debut (irregulier, limite) == debut (grand, limite), "memes notes aux memes echantillons : blocs de 441 et de 512");
    }

    {
        Banc b;
        b.regler ("role", 1.0f); // accords : notes longues, en cours au moment du saut
        b.secondes (1.0);
        const int tenuesAvant = b.tenues();
        b.decalagePpq = -2.0; // la position recule de deux noires, comme a un point de boucle
        b.bloc();
        bool offAuDebut = false;
        for (const auto& e : b.evenements)
            if (! e.on && e.echantillon == b.total - b.tailleBloc)
                offAuDebut = true;
        verifier (tenuesAvant == 3 && offAuDebut, "saut : les notes tenues sont coupees au debut du bloc");
        b.secondes (4.0);
        b.tete.lecture = false;
        b.bloc();
        verifier (b.tenues() == 0, "saut puis arret : aucune note pendue");
    }

    {
        Banc chef, pupitre;
        chef.regler ("mode", 0.0f);
        chef.regler ("tonique", 0.0f); // do
        pupitre.regler ("mode", 1.0f);
        pupitre.regler ("tonique", 9.0f); // la, ignoree tant qu'un chef est la
        chef.secondes (0.5);
        pupitre.secondes (0.5);
        bool enDo = ! pupitre.evenements.empty();
        for (const auto& e : pupitre.evenements)
            if (e.on && e.echantillon < 20000 && e.hauteur != 24)
                enDo = false;
        verifier (enDo && pupitre.plugin->vuChefPresent.load(), "chef et pupitre : le pupitre joue la tonique du chef");
        verifier (partage().instances.load() == 2 && partage().chefs.load() == 1, "registre : 2 instances, 1 chef");

        chef.plugin.reset();
        pupitre.evenements.clear();
        const auto depuis = pupitre.total;
        pupitre.secondes (4.0);
        bool enLa = false;
        for (const auto& e : pupitre.evenements)
            if (e.on && e.echantillon > depuis + 24000 && e.hauteur == 33)
                enLa = true;
        verifier (enLa && ! pupitre.plugin->vuChefPresent.load(), "chef retire : le pupitre reprend sa tonique");
        verifier (partage().chefs.load() == 0, "registre : plus de chef");
    }

    {
        Banc b;
        b.regler ("temoin", 100.0f);
        b.regler ("sortie", 1.0f);
        b.secondes (4.0);
        verifier (b.crete > 0.05f && b.crete <= 1.0f, "temoin : audible et borne", juce::String (b.crete, 3));
    }

    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
