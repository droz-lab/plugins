// Mappeur (12/12) : branche un plugin Droz sur le looper de Cosmogony (voir droz/mappage.h).
//  - ce que la main touche (geste d'interface : debut, valeurs, fin) part en evenement Boson « geste » ;
//  - ce que Cosmogony rejoue (zone Reglages, lignes de cette instance) regle les parametres, comme une automation ;
//  - le plugin s'inscrit dans l'annuaire (son nom, les noms de ses parametres).
// A declarer dans le processeur APRES l'APVTS. Garder instance() dans l'etat et la rendre avec poserInstance().
// Rien ici ne tourne sur le fil audio, sauf parameterValueChanged quand l'hote automatise (on n'envoie alors rien).
#pragma once

#include <droz/mappage.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace droz::boson
{
class Mappeur final : private juce::AudioProcessorParameter::Listener, private juce::Timer
{
public:
    Mappeur (juce::AudioProcessor& p, Source s, const char* nomPlugin)
        : proc (p), source (s), nom (juce::String::fromUTF8 (nomPlugin)),
          instance_ (instance48 ((uint64_t) juce::Random::getSystemRandom().nextInt64()))
    {
        lien = std::make_unique<Lien>();
        annuaire = std::make_unique<Annuaire>();
        reglages = std::make_unique<Reglages>();
        const auto& ps = proc.getParameters();
        nb = juce::jmin ((int) ps.size(), maxParamsAnnonces);
        tenus = std::make_unique<std::atomic<bool>[]> ((size_t) juce::jmax (1, nb));
        for (int i = 0; i < nb; ++i)
        {
            tenus[(size_t) i] = false;
            ps[i]->addListener (this);
        }
        versions.fill (0);
        inscrire();
        startTimerHz (30);
    }

    ~Mappeur() override
    {
        stopTimer();
        const auto& ps = proc.getParameters();
        for (int i = 0; i < nb && i < (int) ps.size(); ++i)
            ps[i]->removeListener (this);
        annuaire->quitter (instance_);
    }

    uint64_t instance() const noexcept { return instance_.load(); }

    /** L'identifiant relu dans l'etat du projet : les prises de Cosmogony retrouvent ce plugin. */
    void poserInstance (uint64_t i)
    {
        i = instance48 (i);
        if (i == instance_.load())
            return;
        annuaire->quitter (instance_.load());
        instance_ = i;
        inscrire();
    }

    /** Lignes de Cosmogony appliquees depuis l'ouverture (pour les tests). */
    int appliques() const noexcept { return nbAppliques; }

    /** Pour les tests : traite tout de suite (sinon 30 fois par seconde). */
    void traiter() { timerCallback(); }

private:
    static uint64_t maintenant() noexcept { return (uint64_t) juce::Time::getMillisecondCounter() + 1; }

    void inscrire()
    {
        std::vector<juce::String> noms;
        std::vector<std::string> utf8;
        std::vector<const char*> ptrs;
        const auto& ps = proc.getParameters();
        for (int i = 0; i < nb; ++i)
            utf8.push_back (ps[i]->getName (64).toStdString());
        for (auto& s : utf8)
            ptrs.push_back (s.c_str());
        annuaire->inscrire (instance_.load(), source, nom.toRawUTF8(), ptrs.data(), nb, maintenant());
        inscritMs = maintenant();
    }

    void parameterGestureChanged (int i, bool debut) override
    {
        if (i < 0 || i >= nb)
            return;
        tenus[(size_t) i] = debut;
        if (! debut && lien->meneurVivant (maintenant()))
            lien->envoyer (geste (source, instance_.load(), i, proc.getParameters()[i]->getValue(), true));
    }

    void parameterValueChanged (int i, float v) override
    {
        // seulement la main (un geste d'interface est en cours), jamais l'automation de l'hote ni ce que l'on rejoue
        if (i < 0 || i >= nb || ! tenus[(size_t) i].load() || enApplication)
            return;
        if (lien->meneurVivant (maintenant()))
            lien->envoyer (geste (source, instance_.load(), i, v, false));
    }

    void timerCallback() override
    {
        const auto ms = maintenant();
        if (ms > inscritMs + 1000 || ms < inscritMs)
        {
            Fiche f;
            if (annuaire->lire (instance_.load(), f))
                annuaire->battre (instance_.load(), ms);
            else
                inscrire(); // case reprise par un autre (ou annuaire neuf)
            inscritMs = ms;
        }
        const auto& ps = proc.getParameters();
        const uint64_t moi = instance_.load();
        for (int l = 0; l < maxReglages; ++l)
        {
            uint64_t inst = 0;
            int numero = 0;
            float v = 0.0f;
            uint32_t ver = 0;
            if (! reglages->lire (l, inst, numero, v, ver) || inst != moi || ver == versions[(size_t) l])
                continue;
            versions[(size_t) l] = ver;
            if (numero < 0 || numero >= nb || tenus[(size_t) numero].load())
                continue; // la main a la priorite
            enApplication = true;
            ps[numero]->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
            enApplication = false;
            ++nbAppliques;
        }
    }

    juce::AudioProcessor& proc;
    Source source;
    juce::String nom;
    std::atomic<uint64_t> instance_;
    int nb = 0;
    std::unique_ptr<std::atomic<bool>[]> tenus;
    std::array<uint32_t, maxReglages> versions {};
    std::unique_ptr<Lien> lien;
    std::unique_ptr<Annuaire> annuaire;
    std::unique_ptr<Reglages> reglages;
    uint64_t inscritMs = 0;
    bool enApplication = false;
    int nbAppliques = 0;
};
} // namespace droz::boson
