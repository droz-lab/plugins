// Ce fichier est dans son propre dossier, et compile avec les dossiers de Droz Snare en tete (plugin.cmake) :
// « moteur/Types.h » y designe celui de la snare, jamais celui de la Drum Machine.
#include "SnareYoy.h"

#include "modele/ModeleSnare.h"
#include "vue/VueSnare.h"

#include <cmath>

namespace yoy
{
namespace
{
/** Porte les parametres de Droz Snare. Il ne joue rien et l'hote ne le voit pas. */
struct Porteur final : juce::AudioProcessor
{
    Porteur() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "ETAT", snare::creerLayout()) {}
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&) override { b.clear(); }
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "Snare"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
    juce::AudioProcessorValueTreeState apvts;
};

struct SnareDroz final : Snare, private snare::Hote
{
    SnareDroz() : modele (porteur.apvts, *this) {}

    uint32_t version() const override { return compte; }
    juce::AudioBuffer<float> rendre() const override
    {
        const juce::ScopedNoDenormals sansDenormaux;
        return modele.rendreExport();
    }
    juce::String etat() const override
    {
        auto t = const_cast<Porteur&> (porteur).apvts.copyState();
        auto m = modele.versArbre (true);
        for (auto c : m)
            if (c.hasType ("SAMPLE") && c.getProperty ("chemin").toString().startsWith ("usine:"))
                c.removeProperty ("flac", nullptr); // il est dans le plugin
        t.appendChild (m, nullptr);
        t.setProperty ("nom_droz", nom(), nullptr);
        juce::MemoryOutputStream brut;
        {
            juce::GZIPCompressorOutputStream z (brut, 6);
            t.writeToStream (z);
        }
        return juce::Base64::toBase64 (brut.getData(), brut.getDataSize());
    }
    bool poser (const juce::String& texte) override
    {
        juce::MemoryOutputStream brut;
        if (texte.isEmpty() || ! juce::Base64::convertFromBase64 (brut, texte))
            return false;
        juce::MemoryBlock clair;
        {
            juce::MemoryInputStream lu (brut.getData(), brut.getDataSize(), false);
            juce::GZIPDecompressorInputStream z (lu);
            z.readIntoMemoryBlock (clair, 64 << 20); // un etat piege ne remplit pas la memoire
        }
        auto t = juce::ValueTree::readFromData (clair.getData(), clair.getSize());
        const auto m = t.getChildWithName ("MODELE").createCopy();
        if (! t.hasType (porteur.apvts.state.getType()) || ! m.isValid())
            return false;
        t.removeChild (t.getChildWithName ("MODELE"), nullptr);
        for (auto q : t)
            if (q.hasProperty ("value") && ! std::isfinite ((double) q.getProperty ("value")))
                return false;
        nomLu = t.getProperty ("nom_droz").toString();
        t.removeProperty ("nom_droz", nullptr);
        porteur.apvts.replaceState (t);
        juce::String erreur;
        const bool oui = modele.depuisArbre (m, erreur);
        if (erreur.isNotEmpty())
            modele.dire (erreur);
        return oui;
    }
    juce::String nom() const override { return modele.nomPreset() == "Nouveau" || modele.nomPreset().isEmpty() ? nomLu : modele.nomPreset(); }
    void presetUsine (int k) override { modele.chargerExemple (k); }
    std::unique_ptr<juce::Component> ecran() override { return std::make_unique<snare::vue::VueSnare> (modele); }

private:
    // Ce que le modele demande a celui qui joue
    void publier (const snare::Modele&) override { ++compte; }
    double frequence() const override { return yoy::frequence; }
    std::uint64_t generationVue() const override { return std::numeric_limits<std::uint64_t>::max(); } // personne d'autre ne lit ses samples
    void ecouter() override
    {
        depart = juce::Time::getMillisecondCounterHiRes();
        if (onEcouter)
            onEcouter();
    }
    void auditionner (snare::EchPtr e) override
    {
        if (! onEssayer)
            return;
        if (e == nullptr || e->taille() < 2)
            return onEssayer (nullptr, 0.0);
        auto b = std::make_shared<juce::AudioBuffer<float>> (2, e->taille());
        b->copyFrom (0, 0, e->g.data(), e->taille());
        b->copyFrom (1, 0, e->stereo() ? e->d.data() : e->g.data(), e->taille());
        onEssayer (std::move (b), e->sr);
    }
    void auditionnerSansFx (snare::EchPtr e) override { auditionner (std::move (e)); }
    double positionCoup() const override
    {
        const double t = (juce::Time::getMillisecondCounterHiRes() - depart) * 0.001;
        return t < 3.0 ? t : -1.0;
    }
    float reductionLimiteur() const override { return 0.0f; }

    uint32_t compte = 0;
    juce::String nomLu; // du projet rouvert : le modele de la snare ne garde pas le nom de son preset
    double depart = -1.0e9;
    Porteur porteur;
    snare::ModeleSnare modele;
};
} // namespace

std::unique_ptr<Snare> Snare::creer() { return std::make_unique<SnareDroz>(); }
int Snare::nbPresetsUsine() { return snare::ModeleSnare::nbExemples(); }
} // namespace yoy
