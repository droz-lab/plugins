// Droz Snare : tests du plugin entier.
//   - l'ecran (apercu) et l'export sonnent exactement comme le coup joue par l'hote ;
//   - un projet se rouvre alors que le fichier d'origine du sample a ete efface ;
//   - charge : 7 layers + master, doubles-croches rapides ;
//   - avec un dossier en argument : ecrit les rendus WAV des trois exemples (sec et traite).
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "modele/Apercu.h"

#include <chrono>
#include <cstdio>

namespace
{
int echecs = 0;

void verifier (bool ok, const char* quoi, const juce::String& detail = {})
{
    std::printf ("  %s  %s %s\n", ok ? "OK    " : "ECHEC ", quoi, detail.toRawUTF8());
    if (! ok)
        ++echecs;
}

double dB (double x) { return 20.0 * std::log10 (std::max (1.0e-12, x)); }

/** Joue une note a `offset` et rend `n` echantillons par blocs de `bloc`. */
juce::AudioBuffer<float> jouer (PluginProcessor& p, int n, int bloc, int offset = 0, float vel = 1.0f)
{
    juce::AudioBuffer<float> sortie (2, n), b (2, bloc);
    for (int pos = 0; pos < n; pos += bloc)
    {
        const int k = std::min (bloc, n - pos);
        b.setSize (2, k, false, false, true);
        juce::MidiBuffer midi;
        if (offset >= pos && offset < pos + k)
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, vel), offset - pos);
        p.processBlock (b, midi);
        for (int c = 0; c < 2; ++c)
            sortie.copyFrom (c, pos, b, c, 0, k);
    }
    return sortie;
}

double ecartMax (const juce::AudioBuffer<float>& a, int debutA, const juce::AudioBuffer<float>& b, int debutB, int n)
{
    double m = 0.0;
    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < n; ++i)
            if (debutA + i < a.getNumSamples() && debutB + i < b.getNumSamples())
                m = std::max (m, (double) std::abs (a.getSample (c, debutA + i) - b.getSample (c, debutB + i)));
    return m;
}

int premierNonNul (const juce::AudioBuffer<float>& b)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
        if (std::abs (b.getSample (0, i)) > 1.0e-4f || std::abs (b.getSample (1, i)) > 1.0e-4f)
            return i;
    return -1;
}

void ecrireWav (const juce::File& f, const juce::AudioBuffer<float>& b, double sr)
{
    f.deleteFile();
    juce::WavAudioFormat wav;
    auto flux = std::make_unique<juce::FileOutputStream> (f);
    if (! flux->openedOk())
        return;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (flux.get(), sr, 2, 24, {}, 0));
    if (w == nullptr)
        return;
    flux.release();
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
}

std::unique_ptr<PluginProcessor> nouveau (double sr = 48000.0, int bloc = 512)
{
    auto p = std::make_unique<PluginProcessor>();
    p->setPlayConfigDetails (0, 2, sr, bloc);
    p->prepareToPlay (sr, bloc);
    return p;
}
} // namespace

/** Captures de l'ecran : 3 tailles x 4 onglets du visuel (+ les pages), pour les regarder. */
int captures (const juce::File& dossier)
{
    dossier.createDirectory();
    struct Taille { const char* nom; int w, h; };
    const Taille tailles[] { { "min", PluginProcessor::largeurMin, PluginProcessor::hauteurMin }, { "defaut", 1180, 820 }, { "grand", 1800, 1100 } };
    const char* onglets[] { "son", "volume", "pitch", "filtre", "fx", "master" };
    for (const auto& t : tailles)
        for (int o = 0; o < 6; ++o)
        {
            auto p = nouveau();
            p->modele->chargerExemple (2);
            p->editorWidth = t.w;
            p->editorHeight = t.h;
            std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
            auto& vue = dynamic_cast<PluginEditor&> (*ed).vue();
            vue.choisirLayer (o == 2 ? snare::idxSynth : 1);
            vue.montrerPage (o == 1 ? 1 : 0);
            if (std::string (t.nom) == "defaut" && o == 3)
                vue.montrerPage (2);
            vue.montrerOnglet (o);
            for (int i = 0; i < 40; ++i)
                juce::Thread::sleep (5);
            p->modele->demanderApercu();
            juce::Thread::sleep (100);
            const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            const auto f = dossier.getChildFile (juce::String (t.nom) + "-" + onglets[o] + ".png");
            f.deleteFile();
            juce::FileOutputStream s (f);
            juce::PNGImageFormat().writeImageToStream (img, s);
            std::printf ("%s\n", f.getFullPathName().toRawUTF8());
            if (std::string (t.nom) == "defaut" && o == 0)
            {
                // l'explorateur de presets ouvert
                vue.montrerExplorateur();
                const auto ie = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                const auto fe = dossier.getChildFile ("defaut-presets.png");
                fe.deleteFile();
                juce::FileOutputStream se (fe);
                juce::PNGImageFormat().writeImageToStream (ie, se);
            }
        }
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juce;
    if (argc > 2 && std::string (argv[1]) == "captures")
        return captures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
    const double sr = 48000.0;
    const juce::File dossierRendus = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File();
    if (dossierRendus != juce::File())
        dossierRendus.createDirectory();
    const char* nomsFichiers[] { "1-bout-a-bout", "2-superpose", "3-mixte" };

    std::printf ("Ecran et export = son joue\n");
    for (int k = 0; k < 3; ++k)
    {
        auto p = nouveau (sr, 333);
        p->modele->chargerExemple (k);
        p->modele->setApercuActif (true);
        p->modele->demanderApercu();

        // coup joue par l'hote, decale dans un bloc de taille bizarre
        const int offset = 1000;
        const auto joue = jouer (*p, static_cast<int> (sr * 3.0), 333, offset);
        const int debut = premierNonNul (joue);

        // export : le meme coup, rendu hors temps reel
        const auto exporte = p->modele->rendreExport();
        const int debutExport = premierNonNul (exporte);
        const int n = std::min (exporte.getNumSamples() - debutExport, joue.getNumSamples() - debut);
        const double e1 = ecartMax (joue, debut, exporte, debutExport, n);
        verifier (debut >= offset && e1 < 1.0e-4, nomsFichiers[k],
                  "export : " + juce::String (exporte.getNumSamples() / sr, 2) + " s, ecart " + juce::String (dB (e1), 1) + " dB");

        // ecran : attendre l'apercu (calcule dans un autre fil)
        std::shared_ptr<const snare::ResultatApercu> a;
        for (int t = 0; t < 400 && (a == nullptr || a->mix.empty()); ++t)
        {
            juce::Thread::sleep (5);
            a = p->modele->apercu();
        }
        double e2 = 1.0;
        if (a != nullptr && ! a->mix.empty())
        {
            e2 = 0.0;
            // le son joue arrive avec la latence annoncee (limiteur a anticipation) ; l'ecran est deja recale
            const int o = offset + p->getLatencySamples();
            for (size_t i = 0; i < a->mix.size() && o + (int) i < joue.getNumSamples(); ++i)
                e2 = std::max (e2, (double) std::abs (a->mix[i] - 0.5f * (joue.getSample (0, o + (int) i) + joue.getSample (1, o + (int) i))));
        }
        verifier (e2 < 1.0e-4, "  ecran (forme d'onde du resultat)", "ecart " + juce::String (dB (e2), 1) + " dB");

        if (dossierRendus != juce::File())
        {
            const auto prm = p->modele->lireParams();
            auto m = p->modele->construire();
            if (prm.parts)
                snare::Moteur::mesurerRho (prm, m, sr);
            auto sec = snare::rendreSnare (prm, m, p->modele->lireMaster(), sr, 0, true, false);
            snare::retirerSilenceDebut (sec);
            ecrireWav (dossierRendus.getChildFile (juce::String (nomsFichiers[k]) + "-sec.wav"), sec, sr);
            ecrireWav (dossierRendus.getChildFile (juce::String (nomsFichiers[k]) + "-traite.wav"), exporte, sr);
        }
    }

    std::printf ("Premier coup = coups suivants (l'export rend toujours un premier coup)\n");
    for (int k = 0; k < 3; ++k)
    {
        auto q = nouveau();
        q->modele->chargerExemple (k);
        const auto a1 = jouer (*q, 48000, 512, 0);
        jouer (*q, 144000, 512, -1);
        const auto a2 = jouer (*q, 48000, 512, 0);
        const double e = ecartMax (a1, 0, a2, 0, 48000);
        verifier (e < 1.0e-5, nomsFichiers[k], "ecart " + juce::String (dB (e), 1) + " dB");
    }

    std::printf ("Taille de bloc\n");
    {
        juce::AudioBuffer<float> ref;
        bool memes = true;
        for (int bloc : { 16, 17, 64, 333, 2048 })
        {
            auto p = nouveau (sr, bloc);
            p->modele->chargerExemple (2);
            p->apvts.getParameter ("jeu_var")->setValueNotifyingHost (1.0f);
            p->apvts.getParameter ("l1_vvol")->setValueNotifyingHost (0.5f);
            p->apvts.getParameter ("l2_vpitch")->setValueNotifyingHost (0.5f);
            const auto b = jouer (*p, 48000, bloc, 777, 0.8f);
            if (ref.getNumSamples() == 0)
                ref = b;
            else
                memes = memes && ecartMax (ref, 0, b, 0, 48000) == 0.0;
        }
        verifier (memes, "blocs de 16 a 2048, micro-variations allumees : rendu identique au bit pres");
    }

    std::printf ("Projet rouvert sans le fichier d'origine\n");
    {
        // un sample "utilisateur" fabrique ici, ecrit dans un fichier temporaire puis efface
        const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("droz-snare-test-source.wav");
        {
            juce::AudioBuffer<float> b (2, 24000);
            juce::Random r (7);
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const float env = std::exp (-i / 2400.0f);
                const float v = env * (0.6f * std::sin (i * 0.04f) + 0.3f * (r.nextFloat() * 2.0f - 1.0f));
                b.setSample (0, i, i < 200 ? 0.0f : v);
                b.setSample (1, i, i < 200 ? 0.0f : 0.9f * v);
            }
            ecrireWav (f, b, 44100.0);
        }
        auto p = nouveau();
        const bool charge = p->modele->chargerFichier (1, f);
        const auto avant = jouer (*p, 48000, 512, 10);
        juce::MemoryBlock etat;
        p->getStateInformation (etat);
        f.deleteFile();

        auto q = nouveau();
        q->setStateInformation (etat.getData(), (int) etat.getSize());
        const auto apres = jouer (*q, 48000, 512, 10);
        const double e = ecartMax (avant, 0, apres, 0, 48000);
        verifier (charge && ! f.existsAsFile() && e < 1.0e-5, "le son est identique apres reouverture",
                  "(etat " + juce::String ((int) etat.getSize() / 1024) + " Ko, ecart " + juce::String (dB (e), 1) + " dB)");

        // etat illisible : rien ne casse
        const char n[] = "pas un etat";
        q->setStateInformation (n, sizeof (n));
        const auto encore = jouer (*q, 4800, 512, 10);
        verifier (premierNonNul (encore) >= 0, "etat illisible ignore, le plugin joue toujours");
    }

    std::printf ("Modele : annuler, A/B, presets, des, aligner\n");
    {
        auto p = nouveau();
        auto& m = *p->modele;
        // un geste = une etape
        m.toucher();
        m.setParam ("l1_vol", -12.0f);
        m.modifier ([] (snare::EtatUi& x) { x.l[0].defil = 240; }, true);
        m.annuler();
        verifier (std::abs (m.param ("l1_vol")) < 0.01f && m.etat().l[0].defil == 0, "annuler remet le volume et le defilement");
        m.retablir();
        verifier (std::abs (m.param ("l1_vol") + 12.0f) < 0.01f && m.etat().l[0].defil == 240, "retablir");
        // 30 etapes au moins
        for (int i = 0; i < 35; ++i)
            m.modifier ([i] (snare::EtatUi& x) { x.l[0].defil = i + 1; }, true);
        int n = 0;
        while (m.peutAnnuler() && n < 100)
        {
            m.annuler();
            ++n;
        }
        verifier (n >= 30, "au moins 30 etapes d'annulation", "(" + juce::String (n) + ")");

        // A / B
        m.basculerAB();
        m.setParam ("l1_pitch", 5.0f);
        m.valider();
        m.basculerAB();
        const float enA = m.param ("l1_pitch");
        m.basculerAB();
        verifier (std::abs (enA) < 0.01f && std::abs (m.param ("l1_pitch") - 5.0f) < 0.01f, "A / B garde deux versions");

        // preset : enregistrer, recharger, supprimer (avec ses samples)
        const juce::String nom = "zz-test-droz-snare";
        m.chargerExemple (1);
        const auto avant = jouer (*p, 24000, 512, 0);
        const bool ok = m.sauverPreset (nom);
        m.chargerExemple (0);
        const int i = m.nomsPresets().indexOf (nom);
        m.chargerPreset (i);
        jouer (*p, 96000, 512, -1); // la queue du coup precedent s'eteint
        const auto apres = jouer (*p, 24000, 512, 0);
        const double e = ecartMax (avant, 0, apres, 0, 24000);
        const bool supprime = m.supprimerPreset();
        verifier (ok && i >= 0 && e < 1.0e-5 && supprime, "preset enregistre, recharge a l'identique, supprime",
                  "(ecart " + juce::String (dB (e), 1) + " dB)");

        // preset illisible : message clair, rien ne casse
        const auto f = snare::Bibliotheque::dossierPresets().getChildFile ("zz-casse.drozsnare");
        f.replaceWithText ("pas un preset");
        m.chargerPreset (m.nomsPresets().indexOf ("zz-casse"));
        verifier (m.message().isNotEmpty() && premierNonNul (jouer (*p, 4800, 512, 10)) >= 0, "preset illisible ignore",
                  "(" + m.message() + ")");
        f.deleteFile();

        // des : rien ne bouge sur un layer verrouille, la sortie et le limiteur ne sont jamais tires
        m.chargerExemple (2);
        m.modifier ([] (snare::EtatUi& x) { x.verrouLayer[1] = true; x.hasardReglages = true; x.doseHasard = 1.0f; }, true);
        const auto s2 = m.etat().l[1].ech;
        const float sortie = m.param ("fx_sortie");
        for (int t = 0; t < 5; ++t)
            m.tirerTout();
        verifier (m.etat().l[1].ech == s2 && m.param ("fx_sortie") == sortie, "les des respectent les verrous et la sortie");

        // aligner : rien d'absurde, annulable
        m.chargerExemple (1);
        m.toucher();
        m.aligner (-1);
        bool raisonnable = true;
        for (int k = 0; k < snare::nbSamples; ++k)
            raisonnable = raisonnable && std::abs (m.etat().l[k].alignMs) <= 5.0f;
        m.annuler();
        bool remis = true;
        for (int k = 0; k < snare::nbSamples; ++k)
            remis = remis && m.etat().l[k].alignMs == 0.0f;
        verifier (raisonnable && remis, "aligner : quelques ms au plus, et annulable", "(" + m.message() + ")");
    }

    std::printf ("Master env : ecraser des points en forcant, Annuler\n");
    {
        auto p = nouveau();
        p->modele->chargerExemple (0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        auto& vue = dynamic_cast<PluginEditor&> (*ed).vue();
        vue.montrerOnglet (5);
        auto& m = *p->modele;
        m.modifier ([] (snare::EtatUi& x) {
            x.envMaster.vider();
            for (float t : { 0.0f, 40.0f, 60.0f, 80.0f, 200.0f })
                x.envMaster.ajouter (t, t < 100.0f ? 0.8f : 0.0f);
        }, true);
        auto& vis = vue.visuelPourTests();
        vis.montrerTout();
        auto souris = [&vis] (juce::Point<float> pos, juce::Point<float> depart, bool glisse) {
            return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), pos, {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &vis,
                                     &vis, juce::Time::getCurrentTime(), depart, juce::Time::getCurrentTime(), 1, glisse);
        };
        const auto p1 = vis.positionPoint (1), p2 = vis.positionPoint (2), p3 = vis.positionPoint (3);
        // le point a 40 ms pousse juste contre son voisin : butee
        vis.mouseDown (souris (p1, p1, false));
        vis.mouseDrag (souris ({ p2.x + 6.0f, p1.y }, p1, true));
        const bool butee = m.etat().envMaster.n == 5 && std::abs (m.etat().envMaster.p[1].t - 60.0f) < 0.01f;
        // en forcant au-dela de 80 ms : les points 60 et 80 sont ecrases ; puis on recule : ils reviennent
        vis.mouseDrag (souris ({ p3.x + 40.0f, p1.y }, p1, true));
        const bool ecrase = m.etat().envMaster.n == 3;
        vis.mouseDrag (souris ({ p1.x + 2.0f, p1.y }, p1, true));
        const bool revenus = m.etat().envMaster.n == 5;
        vis.mouseDrag (souris ({ p3.x + 40.0f, p1.y }, p1, true));
        vis.mouseUp (souris ({ p3.x + 40.0f, p1.y }, p1, true));
        const bool lache = m.etat().envMaster.n == 3 && m.etat().envMaster.p[0].t == 0.0f;
        m.annuler();
        const bool annule = m.etat().envMaster.n == 5;
        verifier (butee && ecrase && revenus && lache && annule, "points : butee, puis on passe en forcant ; ils reviennent si on recule ; Annuler",
                  juce::String (butee ? "1" : "0") + (ecrase ? "1" : "0") + (revenus ? "1" : "0") + (lache ? "1" : "0") + (annule ? "1" : "0"));
        // clic droit, Vider : le son part et les reglages repartent de zero, en un seul Annuler
        m.toucher();
        m.setParam ("l1_vol", -9.0f);
        m.valider();
        m.reglagesParDefaut (0, true);
        const bool vide = m.etat().l[0].ech == nullptr && m.param ("l1_vol") == 0.0f;
        m.annuler();
        verifier (vide && m.etat().l[0].ech != nullptr && std::abs (m.param ("l1_vol") + 9.0f) < 0.01f,
                  "vider un layer : son et reglages, un seul Annuler");
    }

    std::printf ("Interface\n");
    {
        auto p = nouveau();
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        auto& vue = dynamic_cast<PluginEditor&> (*ed).vue();
        for (int k = 0; k < snare::nbLayers; ++k)
            for (int o = 0; o < 6; ++o)
            {
                vue.choisirLayer (k);
                vue.montrerOnglet (o);
                vue.montrerPage (o % 3);
                juce::Image img (juce::Image::ARGB, ed->getWidth(), ed->getHeight(), true);
                juce::Graphics g (img);
                ed->paintEntireComponent (g, false);
            }
        // raccourcis : 3 choisit S3, Suppr le vide, Ctrl+Z le remet
        p->modele->chargerExemple (2);
        vue.keyPressed (juce::KeyPress ('3'));
        vue.keyPressed (juce::KeyPress (juce::KeyPress::deleteKey));
        const bool vide = p->modele->etat().l[2].ech == nullptr;
        vue.keyPressed (juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0));
        verifier (vide && p->modele->etat().l[2].ech != nullptr, "touches 1-7, Suppr et Ctrl+Z");
        // une touche inconnue va a l'hote
        verifier (! vue.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey)), "la barre d'espace reste a Ableton");
        // export : le fichier existe, WAV 24 bits, sans silence au debut
        juce::StringArray fichiers;
        bool deplacer = true;
        juce::DragAndDropTarget::SourceDetails d ("export", nullptr, {});
        const bool fait = vue.shouldDropFilesWhenDraggedExternally (d, fichiers, deplacer);
        std::unique_ptr<juce::AudioFormatReader> r;
        if (fait && ! fichiers.isEmpty())
        {
            juce::AudioFormatManager fm;
            fm.registerBasicFormats();
            r.reset (fm.createReaderFor (juce::File (fichiers[0])));
        }
        bool debut = false;
        if (r != nullptr)
        {
            juce::AudioBuffer<float> b (2, 64);
            r->read (&b, 0, 64, 0, true, true);
            debut = std::abs (b.getSample (0, 0)) + std::abs (b.getSample (0, 1)) + std::abs (b.getSample (0, 2)) > 0.0f
                 || std::abs (b.getSample (0, 3)) > 1.0e-4f;
        }
        verifier (r != nullptr && r->bitsPerSample == 24 && r->sampleRate == 48000.0 && debut && ! deplacer,
                  "glisser l'export : WAV 24 bits a la frequence du projet, qui commence tout de suite");
        // deuxieme glisser, le premier fichier encore ouvert (comme dans Ableton) et le son change :
        // un autre fichier, et le premier garde son son
        juce::MemoryBlock avant;
        juce::File (fichiers[0]).loadFileAsData (avant);
        p->modele->toucher();
        p->modele->setParam ("l1_vol", -6.0f);
        p->modele->valider();
        juce::StringArray fichiers2;
        const bool fait2 = vue.shouldDropFilesWhenDraggedExternally (d, fichiers2, deplacer);
        juce::MemoryBlock apres;
        juce::File (fichiers[0]).loadFileAsData (apres);
        verifier (fait2 && fichiers2.size() == 1 && fichiers2[0] != fichiers[0] && avant == apres
                      && juce::File (fichiers2[0]).getParentDirectory() == snare::ModeleSnare::dossierExports(),
                  "glisser l'export une 2e fois : un nouveau fichier, le premier intact",
                  juce::File (fichiers2.isEmpty() ? juce::String() : fichiers2[0]).getFileName());
        r.reset();
        for (const auto& f : { fichiers[0], fichiers2.isEmpty() ? juce::String() : fichiers2[0] })
            if (f.isNotEmpty())
                juce::File (f).deleteFile();
    }

    std::printf ("Nouveautes 0.2.0 : ecoute d'un layer, EQ de la reverb, Master env sauvee\n");
    {
        auto p = nouveau (sr, 256);
        auto& m = *p->modele;
        m.chargerExemple (0);
        auto regler = [&p] (const char* id, float v) {
            auto* q = p->apvts.getParameter (id);
            q->setValueNotifyingHost (q->convertTo0to1 (v));
        };
        // ecoute d'un layer : SYNTH coupe s'entend quand meme, un layer vide ne donne rien
        m.toucher();
        m.viderLayer (5);
        m.valider();
        const auto synth = m.rendreLayerSeul (snare::idxSynth);
        const auto vide = m.rendreLayerSeul (5);
        const auto s1 = m.rendreLayerSeul (0);
        verifier (m.param ("syn_mute") > 0.5f && synth != nullptr && synth->taille() > 100 && vide == nullptr && s1 != nullptr
                      && s1->stereo(),
                  "ecoute d'un layer : SYNTH coupe s'entend, un layer vide ne joue rien");
        // EQ de la reverb : reverb a 0 %, l'EQ ne change rien ; reverb a 50 %, il change la queue
        const auto a0 = m.rendreExport();
        regler ("fx_reveq_lc", 3000.0f);
        const auto a1 = m.rendreExport();
        const double sansRev = ecartMax (a0, 0, a1, 0, std::min (a0.getNumSamples(), a1.getNumSamples()));
        regler ("fx_reveq_lc", 20.0f);
        regler ("fx_rev_mix", 50.0f);
        const auto b0 = m.rendreExport();
        regler ("fx_reveq_lc", 3000.0f);
        const auto b1 = m.rendreExport();
        const double avecRev = ecartMax (b0, 0, b1, 0, std::min (b0.getNumSamples(), b1.getNumSamples()));
        regler ("fx_reveq_on", 0.0f);
        const auto b2 = m.rendreExport();
        const double eqEteint = ecartMax (b0, 0, b2, 0, std::min (b0.getNumSamples(), b2.getNumSamples()));
        // (l'EQ du CCB Rack eteint laisse une trace a -45 dB, comme le module EQ : voir FICHE)
        verifier (sansRev == 0.0 && dB (avecRev) > -40.0 && dB (eqEteint) < -40.0,
                  "EQ de la reverb : seulement sur la reverb, s'eteint",
                  "sans reverb " + juce::String (dB (sansRev), 0) + " dB, avec " + juce::String (dB (avecRev), 1) + " dB, eteint "
                      + juce::String (dB (eqEteint), 0) + " dB");
        regler ("fx_reveq_on", 1.0f);
        regler ("fx_reveq_lc", 20.0f);
        regler ("fx_rev_mix", 0.0f);
        // Master env : courbe gardee dans l'etat, et le son raccourci
        const auto plein = m.rendreExport();
        m.modifier ([] (snare::EtatUi& x) {
            x.envMaster.vider();
            x.envMaster.ajouter (0.0f, 1.0f);
            x.envMaster.ajouter (30.0f, 1.0f);
            x.envMaster.ajouter (50.0f, 0.0f);
        }, true);
        const auto court = m.rendreExport();
        juce::MemoryBlock etat;
        p->getStateInformation (etat);
        auto q = nouveau (sr, 256);
        q->setStateInformation (etat.getData(), (int) etat.getSize());
        const auto& em = q->modele->etat().envMaster;
        auto energieApres = [&] (const juce::AudioBuffer<float>& b, double t) {
            double e = 0.0;
            for (int i = (int) (t * sr); i < b.getNumSamples(); ++i)
                e += b.getSample (0, i) * b.getSample (0, i);
            return e;
        };
        // (l'export commence au transitoire : 60 ms laissent de la marge ; la reverb est a 0 %)
        verifier (energieApres (plein, 0.06) > 1.0 && energieApres (court, 0.06) < 1.0e-6 && em.n == 3 && std::abs (em.p[2].t - 50.0f) < 0.01f,
                  "Master env : le coup s'arrete a 50 ms, la courbe rouverte avec le projet",
                  juce::String (energieApres (plein, 0.06), 2) + " -> " + juce::String (energieApres (court, 0.06), 8));
        // Pitch master, Haas et Width : nouveaux reglages, automatisables, avec leurs valeurs de depart
        const bool ok = m.param ("pitch_master") == 0.0f && m.param ("l1_haas") == 0.0f && m.param ("syn_haas") == 0.0f
                        && m.param ("l3_width") == 100.0f && p->apvts.getParameter ("syn_width") == nullptr;
        verifier (ok, "Pitch master, Haas (SYNTH compris) et Width (sans SYNTH) a leur valeur de depart");
    }

    std::printf ("Onglet FX : chaque module s'entend, et s'eteint\n");
    {
        auto p = nouveau (sr, 256);
        p->modele->chargerExemple (0);
        auto regler = [&p] (const char* id, float v) {
            auto* q = p->apvts.getParameter (id);
            q->setValueNotifyingHost (q->convertTo0to1 (v));
        };
        const auto neutre = p->modele->rendreExport();
        const int n0 = neutre.getNumSamples();
        // un reglage par module, comme quand on tire un point de son ecran ; puis le meme module eteint
        const std::tuple<const char*, const char*, float> cas[] {
            { "fx_ts_on", "fx_ts_att", 80.0f }, { "fx_eq_on", "fx_eq_b1g", 9.0f }, { "fx_cmp_on", "fx_cmp_ratio", 8.0f },
            { "fx_ott_on", "fx_ott_mix", 80.0f }, { "fx_sat_on", "fx_sat_drive", 18.0f }, { "fx_rev_on", "fx_rev_mix", 40.0f },
            { "fx_haas_on", "fx_haas_ret", 8.0f }, { "fx_clp_on", "fx_clp_in", 12.0f }, { "fx_tilt_on", "fx_tilt", 5.0f },
            { "fx_lim_on", "fx_lim_seuil", -9.0f } };
        bool toutEntendu = true, toutEteint = true;
        juce::String detail;
        for (auto [on, id, v] : cas)
        {
            regler (on, 1.0f);
            regler (id, v);
            const auto avec = p->modele->rendreExport();
            const int n = std::min (n0, avec.getNumSamples());
            const double e = ecartMax (neutre, 0, avec, 0, n);
            regler (on, 0.0f);
            const auto eteint = p->modele->rendreExport();
            const double e0 = ecartMax (neutre, 0, eteint, 0, std::min (n0, eteint.getNumSamples()));
            regler (on, p->apvts.getParameter (on)->getDefaultValue() > 0.5f ? 1.0f : 0.0f);
            regler (id, p->apvts.getParameter (id)->convertFrom0to1 (p->apvts.getParameter (id)->getDefaultValue()));
            detail << id << " " << juce::String (dB (e), 0) << " ";
            toutEntendu = toutEntendu && dB (e) > -30.0;
            // limiteur eteint : il reste une securite a 0 dBFS au lieu du plafond a -0,3 dB, le son peut differer
            // l'EQ du CCB Rack, meme a plat, colore a peine (-45 dB) : tolerance -40 dB
            if (juce::String (on) != "fx_lim_on" && e0 >= 1.0e-2)
            {
                toutEteint = false;
                detail << "(eteint : " << juce::String (dB (e0), 0) << ") ";
            }
        }
        verifier (toutEntendu, "chaque module change le son exporte", detail);
        verifier (toutEteint, "module eteint = son d'origine");
        // l'ordre des modules change le son (saturation avant / apres la reverb) et revient avec Annuler
        regler ("fx_sat_drive", 18.0f);
        regler ("fx_rev_mix", 40.0f);
        const auto a = p->modele->rendreExport();
        p->modele->toucher();
        p->modele->setOrdreFx (snare::fx::faireOrdre ({ 0, 1, 2, 3, 5, 4, 8, 6, 7 }));
        const auto b = p->modele->rendreExport();
        const double eo = ecartMax (a, 0, b, 0, std::min (a.getNumSamples(), b.getNumSamples()));
        p->modele->annuler();
        verifier (dB (eo) > -40.0 && p->modele->ordreFx() == snare::fx::ordreDefaut, "deplacer un module change le son, et s'annule",
                  "ecart " + juce::String (dB (eo), 1) + " dB");
    }

    std::printf ("Hasard puis Annuler : retour exact a l'etat d'avant\n");
    {
        auto p = nouveau (sr, 256);
        auto& m = *p->modele;
        m.chargerExemple (2);
        m.valider();
        // empreinte : tous les parametres, et pour chaque layer son son et sa decoupe
        auto empreinte = [&] {
            juce::String t;
            for (auto* q : p->getParameters())
                if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (q))
                    t << r->getParameterID() << "=" << juce::String (r->getValue(), 6) << ";";
            for (int k = 0; k < snare::nbLayers; ++k)
            {
                const auto& l = m.etat().l[k];
                t << "|" << l.source << "," << (juce::int64) l.defil << "," << l.duree << "," << l.alignMs;
                for (int e = 0; e < 3; ++e)
                    for (int i = 0; i < l.env[e].n; ++i)
                        t << "," << l.env[e].p[i].t << ":" << l.env[e].p[i].v;
            }
            return t;
        };
        const auto avant = empreinte();
        const auto sonAvant = m.rendreExport();
        bool ok = true;
        juce::String rate;
        auto essai = [&] (const char* nom, std::function<void()> f) {
            // le hasard peut retomber sur le meme son : on retire jusqu'a un vrai changement (un tirage identique
            // laisse un pas d'annulation egal a l'etat d'avant, le retour reste donc exact)
            bool change = false;
            for (int n = 0; n < 12 && ! change; ++n)
            {
                m.toucher();
                f();
                change = empreinte() != avant;
            }
            m.annuler();
            const bool revient = empreinte() == avant;
            if (! change || ! revient)
            {
                ok = false;
                rate << nom << (change ? " (pas revenu) " : " (rien tire) ");
            }
        };
        essai ("tout", [&] { m.tirerTout(); });
        essai ("S1", [&] { m.tirerLayer (0); });
        essai ("SYNTH", [&] { m.tirerLayer (snare::idxSynth); });
        essai ("Corps", [&] { m.tirerPartie (snare::Role::corps); });
        const auto sonApres = m.rendreExport();
        const double ecart = ecartMax (sonAvant, 0, sonApres, 0, std::min (sonAvant.getNumSamples(), sonApres.getNumSamples()));
        verifier (ok && ecart < 1.0e-6 && sonAvant.getNumSamples() == sonApres.getNumSamples(),
                  "tirer (tout, un layer, SYNTH, une partie) puis Annuler : meme etat, meme son", rate + "ecart " + juce::String (dB (ecart), 1) + " dB");
    }

    std::printf ("Etat de la 0.1.0 (chaine master mst_) converti\n");
    {
        auto p = nouveau (sr, 256);
        auto etat = p->apvts.copyState();
        etat.setProperty ("version_etat", 1, nullptr);
        for (auto [id, v] : { std::pair { "mst_cmp_on", 1.0f }, { "mst_cmp_ratio", 6.0f }, { "mst_out", -4.0f }, { "mst_rev_on", 0.0f },
                              { "mst_rev_mix", 50.0f } })
        {
            juce::ValueTree c ("PARAM");
            c.setProperty ("id", id, nullptr);
            c.setProperty ("value", v, nullptr);
            etat.appendChild (c, nullptr);
        }
        juce::MemoryBlock mb;
        juce::AudioProcessor::copyXmlToBinary (*etat.createXml(), mb);
        p->setStateInformation (mb.getData(), static_cast<int> (mb.getSize()));
        verifier (std::abs (p->modele->param ("fx_cmp_ratio") - 6.0f) < 0.01f && std::abs (p->modele->param ("fx_sortie") + 4.0f) < 0.01f
                      && p->modele->param ("fx_rev_mix") < 0.01f,
                  "compresseur allume et sortie repris, reverb eteinte laissee neutre");
    }

    std::printf ("Banque d'usine embarquee : chaque son se lit\n");
    {
        auto p = nouveau (sr, 256);
        const int n = snare::Bibliotheque::nbIntegres();
        int lus = 0, bruits = 0, claps = 0;
        juce::String rates;
        for (int i = 0; i < n; ++i)
        {
            const auto c = snare::Bibliotheque::chargerIntegre (i, p->modele->decodeur);
            if (c.ech != nullptr && c.ech->taille() > 0)
                ++lus;
            else
                rates << snare::Bibliotheque::nomIntegre (i) << " ";
            bruits += snare::Bibliotheque::nomIntegre (i).containsIgnoreCase ("noise") ? 1 : 0;
            claps += snare::Bibliotheque::nomIntegre (i).containsIgnoreCase ("clap") ? 1 : 0;
        }
        verifier (n >= 27 && lus == n && bruits == 2 && claps == 6, "snares, claps et bruits de yoy lus",
                  juce::String (lus) + " / " + juce::String (n) + " " + rates);
    }

    std::printf ("Bruit charge : raccourci, avec un fondu (pas de coupure nette)\n");
    {
        auto p = nouveau (sr, 256);
        auto& m = *p->modele;
        for (int k = 0; k < snare::nbSamples; ++k)
            m.viderLayer (k);
        m.chargerEch (0, snare::Bibliotheque::chargerIntegre (snare::Bibliotheque::indexIntegre ("White-noise.wav"), m.decodeur).ech,
                      "usine:White-noise.wav");
        m.valider();
        const auto b = m.rendreExport();
        auto rms = [&] (double t0, double t1) {
            const int i0 = (int) (t0 * sr), i1 = std::min (b.getNumSamples(), (int) (t1 * sr));
            double e = 0.0;
            for (int i = i0; i < i1; ++i)
                e += b.getSample (0, i) * b.getSample (0, i);
            return i1 > i0 ? std::sqrt (e / (i1 - i0)) : 0.0;
        };
        const double debut = rms (0.0, 0.03), fin = rms (0.27, 0.295), apres = rms (0.31, 0.5);
        verifier (std::abs (m.etat().l[0].duree - snare::dureeBruitMs) < 0.01f && m.param ("l1_fout") > 200.0f
                      && fin < debut * 0.1 && apres < 1.0e-4,
                  "300 ms, fondu de 250 ms, fini en silence",
                  "debut " + juce::String (dB (debut), 1) + " dB, fin " + juce::String (dB (fin), 1) + " dB, apres "
                      + juce::String (dB (apres), 1) + " dB");
    }

    std::printf ("Presets d'usine ranges par categorie\n");
    {
        auto p = nouveau (sr, 256);
        auto& m = *p->modele;
        const auto l = m.listePresets();
        bool ok = true;
        juce::String detail;
        for (int c = 0; c < 4; ++c)
        {
            int n = 0;
            for (const auto& i : l)
                n += i.categorie == snare::ModeleSnare::categoriesPresets()[c] && i.usine >= 0 ? 1 : 0;
            ok = ok && n >= 2;
            detail << snare::ModeleSnare::categoriesPresets()[c] << " " << n << " ";
        }
        // chaque preset d'usine se charge avec ses sons
        for (int k = 0; k < snare::ModeleSnare::nbExemples(); ++k)
        {
            m.chargerExemple (k);
            ok = ok && m.etat().l[0].ech != nullptr && m.indexPreset() >= 0;
        }
        verifier (ok, "au moins 2 presets par categorie, tous charges", detail);
        // un preset enregistre dans Clap y apparait
        const juce::String nom ("zz-test-clap");
        m.chargerExemple (7);
        const bool sauve = m.sauverPreset (nom, "Clap");
        bool range = false;
        for (const auto& i : m.listePresets())
            range = range || (i.nom == nom && i.categorie == "Clap");
        snare::Bibliotheque::dossierPresets().getChildFile ("Clap").getChildFile (nom + ".drozsnare").deleteFile();
        verifier (sauve && range, "preset enregistre dans la categorie Clap");
    }

    std::printf ("Bouton Parts : S1, S2, S3 deviennent Attaque, Corps, Queue\n");
    {
        auto p = nouveau (sr, 256);
        for (int k = 0; k < 2; ++k)
            p->modele->chargerEch (k, snare::Bibliotheque::chargerIntegre (k, p->modele->decodeur).ech, "test");
        p->modele->setParam ("prt_on", 1.0f);
        p->modele->preparerParts();
        auto role = [&] (int k) { return (int) std::lround (p->modele->param (snare::prefixe (k) + "role")); };
        verifier (role (0) == 1 && role (1) == 2 && role (2) == 3, "roles poses",
                  juce::String (role (0)) + " " + juce::String (role (1)) + " " + juce::String (role (2)));
        // des roles existent : un second clic ne les change pas
        p->modele->setRole (0, snare::Role::queue);
        p->modele->preparerParts();
        verifier (role (0) == 3, "roles existants gardes");
    }

    std::printf ("Charge\n");
    {
        auto p = nouveau (sr, 128);
        p->modele->chargerExemple (2);
        for (int k = 0; k < snare::nbSamples; ++k)
            if (p->modele->etat().l[k].ech == nullptr)
                p->modele->chargerEch (k, snare::Bibliotheque::chargerIntegre (k, p->modele->decodeur).ech, "test");
        // toute la chaine FX au travail (modules allumes par defaut, ici sortis du neutre)
        for (auto [id, v] : std::initializer_list<std::pair<const char*, float>> {
                 { "jeu_queues", 1.0f }, { "fx_ts_att", 40.0f }, { "fx_eq_b1g", 4.0f }, { "fx_cmp_ratio", 4.0f },
                 { "fx_ott_on", 1.0f }, { "fx_ott_mix", 60.0f }, { "fx_clp_on", 1.0f }, { "fx_sat_drive", 12.0f }, { "fx_rev_mix", 25.0f }, { "fx_haas_ret", 3.0f },
                 { "fx_tilt", 2.0f }, { "fx_clp_in", 6.0f }, { "fx_lim_seuil", -3.0f } })
        {
            auto* q = p->apvts.getParameter (id);
            q->setValueNotifyingHost (q->convertTo0to1 (v));
        }
        // doubles-croches a 180 BPM pendant 10 s, blocs de 128
        const int n = static_cast<int> (sr * 10.0), bloc = 128, pas = static_cast<int> (sr * 60.0 / 180.0 / 4.0);
        juce::AudioBuffer<float> b (2, bloc);
        const auto t0 = std::chrono::steady_clock::now();
        float crete = 0.0f;
        bool fini = true;
        for (int pos = 0; pos < n; pos += bloc)
        {
            juce::MidiBuffer midi;
            for (int i = 0; i < bloc; ++i)
                if ((pos + i) % pas == 0)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.4f + 0.6f * (((pos + i) / pas) % 4 == 0)), i);
            p->processBlock (b, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < bloc; ++i)
                {
                    fini = fini && std::isfinite (b.getSample (c, i));
                    crete = std::max (crete, std::abs (b.getSample (c, i)));
                }
        }
        const double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
        verifier (fini && crete <= 0.97f && s / 10.0 < 0.25, "7 layers + master, doubles-croches a 180 BPM",
                  juce::String (100.0 * s / 10.0, 2) + " % d'un coeur, crete " + juce::String (dB (crete), 1) + " dBFS");
    }

    std::printf ("%d echec(s)\n", echecs);
    return echecs == 0 ? 0 : 1;
}
