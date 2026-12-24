// Mappeur (12/12) : branche un plugin Droz sur le looper de Cosmogony (voir droz/mappage.h).
//  - ce que la main touche (geste d'interface : debut, valeurs, fin) part en evenement Boson « geste » ;
//  - ce que Cosmogony rejoue (zone Reglages, lignes de cette instance) regle les parametres, comme une automation ;
//  - le plugin s'inscrit dans l'annuaire (son nom, les noms de ses parametres).
// A declarer dans le processeur APRES l'APVTS. Garder instance() dans l'etat et la rendre avec poserInstance().
// Rien ici ne tourne sur le fil audio, sauf parameterValueChanged quand l'hote automatise (on n'envoie alors rien,
// sauf pendant « Preparer la suite » de Cosmogony : un controleur mappe dans l'hote doit aussi etre note).
// 22/12 : le debut d'un geste part aussi (avec la valeur de depart), pour que Cosmogony sache ou revenir.
#pragma once

#include <droz/mappage.h>
#include <droz/facade.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <cmath>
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
        envoyes = std::make_unique<std::atomic<float>[]> ((size_t) juce::jmax (1, nb));
        lienJeu = std::make_unique<LienJeu>();
        for (int i = 0; i < nb; ++i)
        {
            tenus[(size_t) i] = false;
            envoyes[(size_t) i] = -1.0f;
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
        if (facade != nullptr)
            facade->quitter (instance_);
    }

    /** Facade (24/12) : les grands reglages que Cosmogony affiche et change (style, clave, energie...). A appeler une
        fois, apres la creation des parametres. Un identifiant inconnu est ignore. */
    /** Le nom que Cosmogony affiche pour ce plugin dans la facade (nom de la piste de l'hote). Fil de l'interface. */
    void nommer (const juce::String& n)
    {
        if (n.isEmpty() || n == nomFacade)
            return;
        nomFacade = n;
        publierFacade (maintenant());
    }

    void declarerGrands (std::initializer_list<std::pair<const char*, Grand>> liste)
    {
        grands.clear();
        const auto& ps = proc.getParameters();
        for (const auto& [id, role] : liste)
            for (int i = 0; i < nb; ++i)
                if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (ps[i]); w != nullptr && w->paramID == id)
                {
                    if ((int) grands.size() < maxGrands)
                        grands.push_back ({ i, role });
                    break;
                }
        if (! grands.empty() && facade == nullptr)
        {
            facade = std::make_unique<LienFacade>();
            tampon = std::make_unique<std::array<GrandReglage, maxGrands>>();
        }
        publierFacade (maintenant());
    }

    uint64_t instance() const noexcept { return instance_.load(); }

    /** L'identifiant relu dans l'etat du projet : les prises de Cosmogony retrouvent ce plugin. */
    void poserInstance (uint64_t i)
    {
        i = instance48 (i);
        if (i == instance_.load())
            return;
        annuaire->quitter (instance_.load());
        if (facade != nullptr)
            facade->quitter (instance_.load());
        instance_ = i;
        inscrire();
        publierFacade (maintenant());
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

    void publierFacade (uint64_t ms)
    {
        if (facade == nullptr || tampon == nullptr)
            return;
        const auto& ps = proc.getParameters();
        auto& t = *tampon;
        int n = 0;
        for (const auto& [i, role] : grands)
        {
            auto& g = t[(size_t) n];
            g = GrandReglage {};
            g.numero = (int16_t) i;
            g.role = role;
            g.valeur = ps[i]->getValue();
            std::strncpy (g.nom, ps[i]->getName (tailleChoix - 1).toRawUTF8(), tailleChoix - 1);
            std::strncpy (g.texte, ps[i]->getCurrentValueAsText().substring (0, tailleChoix - 1).toRawUTF8(), tailleChoix - 1);
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (ps[i]))
            {
                g.nbChoix = (uint8_t) juce::jmin (c->choices.size(), maxChoixGrand);
                for (int k = 0; k < g.nbChoix; ++k)
                    std::strncpy (g.choix[k], c->choices[k].substring (0, tailleChoix - 1).toRawUTF8(), tailleChoix - 1);
            }
            else if (auto* b = dynamic_cast<juce::AudioParameterBool*> (ps[i]))
            {
                g.nbChoix = 2;
                std::strncpy (g.choix[0], static_cast<juce::AudioProcessorParameter*> (b)->getText (0.0f, tailleChoix - 1).toRawUTF8(), tailleChoix - 1);
                std::strncpy (g.choix[1], static_cast<juce::AudioProcessorParameter*> (b)->getText (1.0f, tailleChoix - 1).toRawUTF8(), tailleChoix - 1);
            }
            ++n;
        }
        facade->publier (instance_.load(), source, (nomFacade.isNotEmpty() ? nomFacade : nom).toRawUTF8(), t.data(), n, ms);
        facadeMs = ms;
    }

    void parameterGestureChanged (int i, bool debut) override
    {
        if (i < 0 || i >= nb)
            return;
        tenus[(size_t) i] = debut;
        if (lien->meneurVivant (maintenant()))
            lien->envoyer (geste (source, instance_.load(), i, proc.getParameters()[i]->getValue(), ! debut));
    }

    void parameterValueChanged (int i, float v) override
    {
        // seulement la main (un geste d'interface est en cours), jamais ce que l'on rejoue ; l'automation de l'hote
        // seulement pendant que Cosmogony prepare (un controleur mappe dans l'hote), au plus tous les 1/256
        if (i < 0 || i >= nb || enApplication)
            return;
        if (! tenus[(size_t) i].load())
        {
            if (! prepare.load (std::memory_order_relaxed) || std::abs (envoyes[(size_t) i].load (std::memory_order_relaxed) - v) < 1.0f / 256.0f)
                return;
            envoyes[(size_t) i].store (v, std::memory_order_relaxed);
        }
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
        if (facade != nullptr && (ms > facadeMs + 250 || ms < facadeMs))
            publierFacade (ms);
        {
            Jeu j;
            const bool p = lienJeu->lire (j) && lien->meneurVivant (ms) && j.preparer > 0.5f && j.preparer < 1.5f;
            if (p && ! prepare.load())
                for (int i = 0; i < nb; ++i)
                    envoyes[(size_t) i] = proc.getParameters()[i]->getValue(); // n'envoyer que ce qui bouge ensuite
            prepare = p;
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
    std::unique_ptr<std::atomic<float>[]> envoyes; // derniere valeur d'automation envoyee pendant Preparer
    std::unique_ptr<LienJeu> lienJeu;
    std::atomic<bool> prepare { false };
    std::array<uint32_t, maxReglages> versions {};
    std::unique_ptr<Lien> lien;
    std::unique_ptr<Annuaire> annuaire;
    std::unique_ptr<Reglages> reglages;
    uint64_t inscritMs = 0;
    std::vector<std::pair<int, Grand>> grands;
    std::unique_ptr<LienFacade> facade;
    std::unique_ptr<std::array<GrandReglage, maxGrands>> tampon;
    uint64_t facadeMs = 0;
    juce::String nomFacade;
    bool enApplication = false;
    int nbAppliques = 0;
};
} // namespace droz::boson
