// Tests de Canopee dans le plugin : le role devine, les presets, « Avant », la piste de retour, le kick recu par Boson, l'etat.
// Les effets eux-memes sont verifies dans plugins/humus/tests/canopee_tests.cpp. Lances par ctest : canopee_plugin.
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <cstdio>
#include <memory>
#include <string>

namespace
{
int echecs = 0;
void verifier (bool condition, const std::string& quoi, double mesure = 0.0)
{
    std::printf ("%s  %s (%.4g)\n", condition ? "ok   " : "ECHEC", quoi.c_str(), mesure);
    if (! condition)
        ++echecs;
}

float valeur (PluginProcessor& p, const char* id) { return p.apvts.getRawParameterValue (id)->load(); }
void regler (PluginProcessor& p, const char* id, float v)
{
    auto* parametre = p.apvts.getParameter (id);
    parametre->setValueNotifyingHost (parametre->convertTo0to1 (v));
}
int numero (const char* id)
{
    for (int n = 1; n <= humus::nombreDePresets; ++n)
        if (juce::String (humus::preset (n).id) == id)
            return n;
    return 0;
}

struct Hote final : public juce::AudioPlayHead
{
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (120.0);
        i.setPpqPosition (noires);
        i.setIsPlaying (true);
        return i;
    }
    double noires = 0.0;
};

constexpr int taille = 512;
constexpr double sr = 48000.0;

/** Un bloc de son continu a 440 Hz, qui avance l'hote. Rend la crete de sortie. */
float bloc (PluginProcessor& p, Hote& h, float niveau, int canaux = 2)
{
    juce::AudioBuffer<float> b (canaux, taille);
    for (int i = 0; i < taille; ++i)
        for (int c = 0; c < canaux; ++c)
            b.setSample (c, i, niveau * (float) std::sin (juce::MathConstants<double>::twoPi * 440.0 * (h.noires * 0.5 + i / sr)));
    juce::MidiBuffer midi;
    p.processBlock (b, midi);
    h.noires += taille * 120.0 / (60.0 * sr);
    return b.getMagnitude (0, taille);
}

void testerLesRoles()
{
    using R = canopee::Role;
    const auto devine = [] (const char* nom, R r) {
        verifier (PluginProcessor::roleDuNom (juce::String::fromUTF8 (nom)) == r, std::string ("role de la piste « ") + nom + " »");
    };
    devine ("3-Basse acide", R::basse);
    devine ("SUB BASS", R::basse);
    devine ("Contrebasse", R::basse);
    devine ("Contrechant", R::contrechant);
    devine ("Arpège 2", R::arpege);
    devine ("Mélodie", R::melodie);
    devine ("Lead", R::melodie);
    devine ("Pad large", R::nappe);
    devine ("Drum Rack", R::batterie);
    devine ("Accords dub", R::accords);
    devine ("FX", R::fx);
    devine ("4-Humus", R::libre);
}

void testerLesPresets()
{
    const auto tasP = std::make_unique<PluginProcessor>(); // sur le tas : la pile de Windows ne fait que 1 Mo
    auto& p = *tasP;
    verifier (p.presetCourant() == 0 && ! p.presetModifie() && ! p.peutRevenir(), "tout neuf : aucun preset");
    regler (p, "role", 1.0f); // Accords
    p.poserPreset (numero ("dub"));
    const auto dub = canopee::dosage ("dub", canopee::Role::accords);
    verifier (std::abs (valeur (p, "saule_dose") - 100.0f * dub.saule.dose) < 0.11f, "Dub : le saule des accords", valeur (p, "saule_dose"));
    verifier (! p.presetModifie(), "pose, il n'est pas « modifie »");
    p.roleChoisi (canopee::Role::accords); // rien n'a change de role
    regler (p, "role", 4.0f);
    p.roleChoisi (canopee::Role::accords);
    verifier (valeur (p, "saule_dose") < 0.01f && ! p.presetModifie(), "role Nappe : le preset suit", valeur (p, "saule_dose"));
    regler (p, "sequoia_dose", 77.0f);
    verifier (p.presetModifie(), "un potard tourne : « modifie »");
    regler (p, "role", 1.0f);
    p.roleChoisi (canopee::Role::nappe);
    verifier (std::abs (valeur (p, "sequoia_dose") - 77.0f) < 0.11f, "retouche : un changement de role n'ecrase rien", valeur (p, "sequoia_dose"));
    regler (p, "m_espace", 80.0f);
    p.poserPreset (numero ("techno"));
    verifier (std::abs (valeur (p, "m_espace") - 80.0f) < 0.11f && juce::roundToInt (valeur (p, "role")) == 1, "un preset laisse Espace et le role");
    p.revenir();
    verifier (std::abs (valeur (p, "sequoia_dose") - 77.0f) < 0.11f && p.presetCourant() == numero ("dub"), "« Avant » rend la retouche", valeur (p, "sequoia_dose"));
    p.revenir();
    verifier (p.presetCourant() == numero ("techno") && ! p.presetModifie(), "un second « Avant » revient");

    // L'etat : preset, role fixe, reglages.
    juce::MemoryBlock etat;
    p.getStateInformation (etat);
    const auto tasQ = std::make_unique<PluginProcessor>();
    auto& q = *tasQ;
    q.setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (q.presetCourant() == numero ("techno") && ! q.presetModifie() && juce::roundToInt (valeur (q, "role")) == 1, "projet rouvert : meme preset, meme role");
    p.setStateInformation (etat.getData(), (int) etat.getSize());
    verifier (! p.peutRevenir(), "un etat charge rend « Avant » caduc");
    p.poserPreset (numero ("dub"));
    verifier (p.peutRevenir(), "... jusqu'au preset suivant");
    int connus = 0;
    for (int n = 1; n <= humus::nombreDePresets; ++n)
        for (int r = 0; r < PluginProcessor::nombreDeRoles; ++r)
        {
            const auto e = canopee::dosage (humus::preset (n).id, static_cast<canopee::Role> (r));
            connus += e.sequoia.dose <= 1.0f && e.saule.retours < 0.7f ? 1 : 0;
        }
    verifier (connus == humus::nombreDePresets * PluginProcessor::nombreDeRoles, "chaque preset dose chaque role", connus);
}

/** Desactive pendant une longue reverbe : le son passe tel quel, et la queue ne ressort pas au reveil. */
void testerLaDesactivation()
{
    const auto tasP = std::make_unique<PluginProcessor>();
    auto& p = *tasP;
    p.prepareToPlay (sr, taille);
    regler (p, "sequoia_dose", 100.0f);
    regler (p, "saule_dose", 100.0f);
    Hote h;
    p.setPlayHead (&h);
    for (int i = 0; i < 40; ++i)
        bloc (p, h, 0.5f);
    const float queue = bloc (p, h, 0.0f);
    juce::AudioBuffer<float> b (2, taille);
    juce::MidiBuffer midi;
    bool telQuel = true;
    for (int i = 0; i < 3000; ++i)
    {
        for (int c = 0; c < 2; ++c)
            juce::FloatVectorOperations::fill (b.getWritePointer (c), 0.25f, taille);
        p.processBlockBypassed (b, midi);
        telQuel = telQuel && juce::exactlyEqual (b.getMagnitude (0, taille), 0.25f);
    }
    const float reveil = bloc (p, h, 0.0f);
    verifier (telQuel, "desactive : le son passe tel quel");
    verifier (queue > 0.01f && reveil < 1.0e-4f, "desactive : la queue ne ressort pas au reveil", reveil);
    p.setPlayHead (nullptr);
}

/** Le nom de la piste arrive par le fil de l'interface. A lancer en dernier : la boucle des messages ne repart pas. */
void testerLeNomDeLaPiste()
{
    const auto tasA = std::make_unique<PluginProcessor>(), tasB = std::make_unique<PluginProcessor>();
    regler (*tasB, "role", 4.0f); // par l'hote : personne n'a clique
    juce::AudioProcessor::TrackProperties piste;
    piste.name = juce::String ("Basse acide");
    tasA->updateTrackProperties (piste);
    tasB->updateTrackProperties (piste);
    juce::MessageManager::callAsync ([] { juce::MessageManager::getInstance()->stopDispatchLoop(); });
    juce::MessageManager::getInstance()->runDispatchLoop();
    verifier (juce::roundToInt (valeur (*tasA, "role")) == 0, "piste « Basse acide » : role Basse", valeur (*tasA, "role"));
    verifier (juce::roundToInt (valeur (*tasB, "role")) == 4, "un role pose par l'hote n'est pas ecrase par le nom", valeur (*tasB, "role"));
}

void testerLeSon()
{
    for (const int canaux : { 1, 2 })
    {
        const auto tasP = std::make_unique<PluginProcessor>();
        auto& p = *tasP;
        const auto voies = canaux == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
        p.setBusesLayout ({ { voies }, { voies } });
        p.apvts.getRawParameterValue ("volume")->store (-1.34110451e-06f); // 0 dB, tel qu'il arrive sur certaines machines
        p.prepareToPlay (sr, taille);
        juce::AudioBuffer<float> b (canaux, taille), avant;
        juce::Random hasard (3);
        for (int c = 0; c < canaux; ++c)
            for (int i = 0; i < taille; ++i)
                b.setSample (c, i, hasard.nextFloat() * 2.0f - 1.0f);
        avant.makeCopyOf (b);
        juce::MidiBuffer midi;
        p.processBlock (b, midi);
        bool pareil = true;
        for (int c = 0; c < canaux; ++c)
            for (int i = 0; i < taille; ++i)
                pareil = pareil && juce::exactlyEqual (b.getSample (c, i), avant.getSample (c, i));
        verifier (pareil, canaux == 1 ? "sans reglage, le son ressort au bit pres (mono)" : "sans reglage, le son ressort au bit pres (stereo)");
    }

    // Une piste de retour : pas de son direct, seulement les queues.
    Hote h;
    const auto tasP = std::make_unique<PluginProcessor>();
    auto& p = *tasP;
    p.setPlayHead (&h);
    regler (p, "sortie", 1.0f);
    p.prepareToPlay (sr, taille);
    float crete = 0.0f;
    for (int i = 0; i < 20; ++i)
        crete = juce::jmax (crete, bloc (p, h, 0.5f));
    verifier (crete < 1.0e-6f, "queues seules, doses a zero : silence", crete);
    regler (p, "sequoia_dose", 80.0f);
    for (int i = 0; i < 60; ++i)
        crete = bloc (p, h, 0.5f);
    verifier (crete > 0.01f && crete < 0.5f, "queues seules : la reverbe sort", crete);
    // Retour au son complet : ni saut, ni perte.
    regler (p, "sequoia_dose", 0.0f);
    regler (p, "sortie", 0.0f);
    for (int i = 0; i < 1500; ++i)
        crete = bloc (p, h, 0.5f);
    verifier (std::abs (crete - 0.5f) < 0.002f, "son et queues : le son direct revient entier", crete);
    p.setPlayHead (nullptr);
}

void testerLeKick()
{
    Hote h;
    const auto tasP = std::make_unique<PluginProcessor>();
    auto& p = *tasP;
    p.setPlayHead (&h);
    regler (p, "pompe_dose", 100.0f);
    regler (p, "pompe_cible", 1.0f);
    p.prepareToPlay (sr, taille);
    droz::boson::Lien lien;
    const auto jouer = [&] (droz::boson::Source source, bool frapper) {
        float mini = 1.0f;
        for (int i = 0; i < 24; ++i)
        {
            if (frapper && i == 0)
            {
                droz::boson::Evenement e;
                e.type = droz::boson::TypeEvenement::frappe;
                e.source = source;
                e.note = 36;
                e.valeur = 110;
                e.positionNoires = h.noires;
                lien.envoyer (e);
            }
            bloc (p, h, 0.3f);
            mini = juce::jmin (mini, p.ouverturePompe.load());
        }
        return mini;
    };
    float mini = jouer (droz::boson::Source::drumSequencer, false);
    verifier (mini > 0.99f, "sans kick, pas de pompe", mini);
    mini = jouer (droz::boson::Source::drumSequencer, true);
    verifier (mini < 0.4f && p.sourceDuKick.load() == canopee::Live::drumSequencer, "le kick du Drum Sequencer fait pomper", mini);
    mini = jouer (droz::boson::Source::compost, true);
    verifier (mini < 0.4f && p.sourceDuKick.load() == canopee::Live::compost, "celui de Compost aussi", mini);
    mini = jouer (droz::boson::Source::drumSequencer, true);
    verifier (mini > 0.99f, "Compost joue : le Drum Sequencer ne compte plus", mini);
    p.setPlayHead (nullptr);
}

/** L'ecran : les anneaux se remplissent seulement fenetre ouverte, et chaque arbre montre ce qu'il ajoute. */
void testerLEcran()
{
    Hote h;
    const auto tasP = std::make_unique<PluginProcessor>();
    auto& p = *tasP;
    p.setPlayHead (&h);
    regler (p, "chene_dose", 60.0f);
    p.prepareToPlay (sr, taille);
    bloc (p, h, 0.5f);
    verifier (p.teteEcoute.load() == 0, "fenetre fermee : rien ne s'ecrit pour l'ecran");
    {
        std::unique_ptr<juce::AudioProcessorEditor> fenetre (p.createEditor());
        for (int i = 0; i < 10; ++i)
            bloc (p, h, 0.5f);
        const auto crete = [&p] (size_t arbre) {
            float c = 0.0f;
            for (const auto& x : p.ecoute[arbre][0])
                c = juce::jmax (c, std::abs (x.load()));
            return c;
        };
        verifier (crete (canopee::Prises::chene) > 0.001f && crete (canopee::Prises::tremble) < 1.0e-6f && crete (canopee::Prises::sequoia) < 1.0e-6f, "le chene seul s'eclaire", crete (0));
    }
    verifier (p.ecoutes.load() == 0, "fenetre fermee : l'ecoute s'arrete");
    p.setPlayHead (nullptr);
}

/** Le mode Mix dans le plugin, et un projet de la 0.1.0. */
void testerLeMix()
{
    Hote h;
    const auto tasP = std::make_unique<PluginProcessor>();
    auto& p = *tasP;
    p.setPlayHead (&h);
    regler (p, "chene_dose", 60.0f); // le mode Piste n'a rien a dire ici
    regler (p, "sortie", 1.0f);
    regler (p, "mode", 1.0f);
    p.prepareToPlay (sr, taille);
    float crete = 0.0f;
    for (int i = 0; i < 20; ++i)
        crete = bloc (p, h, 0.5f);
    verifier (std::abs (crete - 0.5f) < 1.0e-4f, "Mix au repos : le morceau passe, meme si la piste sature ou n'envoie que ses queues", crete);
    regler (p, "volume_compense", 0.0f);
    regler (p, "tenir_hetre", 1.0f);
    for (int i = 0; i < 40; ++i)
        crete = bloc (p, h, 0.5f);
    verifier (std::abs (crete - 0.5f) > 0.1f && juce::exactlyEqual (valeur (p, "mix_hetre"), 0.0f), "« Tenir » joue sans toucher au potard", crete);
    regler (p, "tenir_hetre", 0.0f);
    regler (p, "mix_hetre", -100.0f);
    regler (p, "mix_pompe", 50.0f);
    for (int i = 0; i < 40; ++i)
        crete = bloc (p, h, 0.5f);
    verifier (crete < 0.1f, "le hetre a fond a gauche retire 440 Hz", crete);
    regler (p, "relacher", 1.0f);
    for (int i = 0; i < 40; ++i)
        crete = bloc (p, h, 0.5f);
    verifier (std::abs (crete - 0.5f) < 1.0e-4f && valeur (p, "mix_hetre") < -99.0f, "« Tout relacher » rend le son avant meme que les potards bougent", crete);
    p.toutRelacher();
    verifier (valeur (p, "relacher") < 0.5f, "... et le bouton remonte seul");
    regler (p, "mix_hetre", -100.0f);
    for (int i = 0; i < 40; ++i)
        crete = bloc (p, h, 0.5f);
    verifier (crete < 0.1f, "... les potards rejouent aussitot", crete);
    p.toutRelacher();
    verifier (juce::exactlyEqual (valeur (p, "mix_hetre"), 0.0f) && juce::exactlyEqual (valeur (p, "mix_pompe"), 0.0f) && std::abs (valeur (p, "chene_dose") - 60.0f) < 0.1f,
              "« Tout relacher » remet les gestes a zero, pas le mode Piste");
    p.setPlayHead (nullptr);

    // Un projet de la 0.1.0 ne connait que vingt-quatre reglages : les autres reviennent a leur depart, meme si on y a touche.
    const auto tasV = std::make_unique<PluginProcessor>(), tasQ = std::make_unique<PluginProcessor>();
    regler (*tasV, "saule_dose", 42.0f);
    juce::MemoryBlock etat;
    tasV->getStateInformation (etat);
    auto xml = juce::AudioProcessor::getXmlFromBinary (etat.getData(), (int) etat.getSize());
    xml->setAttribute ("version_etat", 1);
    static const char* const nes[] = { "erable", "hetre", "bouleau", "ginkgo", "mix_", "tenir_", "mode", "relacher", "grave_", "volume_c" };
    for (auto* e = xml->getFirstChildElement(); e != nullptr;)
    {
        auto* suite = e->getNextElement();
        for (const auto* debut : nes)
            if (e->getStringAttribute ("id").startsWith (debut))
            {
                xml->removeChildElement (e, true);
                break;
            }
        e = suite;
    }
    verifier (xml->getNumChildElements() == 24, "un etat de la 0.1.0", xml->getNumChildElements());
    regler (*tasQ, "bouleau_dose", 80.0f);
    regler (*tasQ, "mode", 1.0f);
    juce::MemoryBlock ancien;
    juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
    tasQ->setStateInformation (ancien.getData(), (int) ancien.getSize());
    verifier (std::abs (valeur (*tasQ, "saule_dose") - 42.0f) < 0.1f && valeur (*tasQ, "bouleau_dose") < 0.01f && ! tasQ->enMix() && valeur (*tasQ, "grave_protege") > 0.5f,
              "... se rouvre pareil, jeunes arbres a zero, en mode Piste", valeur (*tasQ, "bouleau_dose"));
}

/** canopee_plugin captures <dossier> : l'ecran en train de jouer, et la grille ouverte. Pour regarder, pas un test. */
void capturer (const juce::File& dossier)
{
    Hote h;
    const auto tasP = std::make_unique<PluginProcessor>();
    auto& p = *tasP;
    p.setPlayHead (&h);
    regler (p, "role", 1.0f);
    p.poserPreset (numero ("dub-techno"));
    regler (p, "chene_dose", 40.0f);
    regler (p, "tremble_dose", 50.0f);
    p.prepareToPlay (sr, taille);
    std::unique_ptr<juce::AudioProcessorEditor> fenetre (p.createEditor());
    const auto capture = [&] (const char* nom) {
        const auto image = fenetre->createComponentSnapshot (fenetre->getLocalBounds(), true, 2.0f);
        const auto fichier = dossier.getChildFile (nom);
        fichier.deleteFile();
        juce::FileOutputStream sortie (fichier);
        juce::PNGImageFormat().writeImageToStream (image, sortie);
    };
    capture ("repos.png");
    const auto jouer = [&] (int blocs) {
    for (int i = 0; i < blocs; ++i)
    {
        juce::AudioBuffer<float> b (2, taille);
        const float force = i % 23 < 6 ? 0.25f : 0.0f; // un accord bref, a la noire
        for (int k = 0; k < taille; ++k)
            for (int c = 0; c < 2; ++c)
            {
                float x = 0.0f;
                for (const double f : { 220.0, 261.6, 329.6, 392.0 })
                    x += (float) (2.0 * std::fmod ((i * taille + k) * f * (1.0 + 0.002 * c) / sr, 1.0) - 1.0) * force * 0.4f;
                b.setSample (c, k, x);
            }
        juce::MidiBuffer midi;
        p.processBlock (b, midi);
        h.noires += taille * 120.0 / (60.0 * sr);
        if (i % 3 == 0)
            dynamic_cast<PluginEditor&> (*fenetre).rafraichir();
    }
    };
    jouer (400);
    capture ("joue.png");
    for (auto* enfant : fenetre->getChildren())
        for (auto* petit : enfant->getChildren())
            if (dynamic_cast<Grille*> (petit) != nullptr)
                petit->setVisible (true);
    capture ("grille.png");
    fenetre.reset();
    // Le bouleau choisi, puis le mode Mix.
    regler (p, "bouleau_dose", 70.0f);
    regler (p, "bouleau_type", 1.0f);
    fenetre.reset (p.createEditor());
    for (auto* enfant : fenetre->getChildren())
        for (auto* petit : enfant->getChildren())
            if (auto* a = dynamic_cast<Arbre*> (petit); a != nullptr && a->getBounds().getCentreX() == 673)
                a->quandClic();
    capture ("bouleau.png");
    regler (p, "mode", 1.0f);
    regler (p, "mix_hetre", -45.0f);
    regler (p, "mix_saule", 60.0f);
    regler (p, "tenir_ginkgo", 1.0f);
    fenetre.reset (p.createEditor());
    jouer (300);
    capture ("mix.png");
    fenetre.reset();
    p.setPlayHead (nullptr);
}
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "captures")
    {
        capturer (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        return 0;
    }
    testerLesRoles();
    testerLesPresets();
    testerLeSon();
    testerLeKick();
    testerLEcran();
    testerLeMix();
    testerLaDesactivation();
    testerLeNomDeLaPiste();
    std::printf (echecs == 0 ? "Tous les tests passent.\n" : "%d echec(s).\n", echecs);
    return echecs == 0 ? 0 : 1;
}
