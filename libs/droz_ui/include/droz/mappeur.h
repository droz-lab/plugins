// Mappeur (12/12) : branche un plugin Droz sur le looper de Cosmogony (voir droz/mappage.h).
//  - ce que la main touche (geste d'interface : debut, valeurs, fin) part en evenement Boson « geste » ;
//  - ce que Cosmogony rejoue (zone Reglages, lignes de cette instance) regle les parametres, comme une automation ;
//  - le plugin s'inscrit dans l'annuaire (son nom, les noms de ses parametres).
// A declarer dans le processeur APRES l'APVTS. Garder instance() dans l'etat et la rendre avec poserInstance().
// Rien ici ne tourne sur le fil audio, sauf parameterValueChanged quand l'hote automatise (on n'envoie alors rien,
// sauf pendant « Preparer la suite » de Cosmogony : un controleur mappe dans l'hote doit aussi etre note).
// 22/12 : le debut d'un geste part aussi (avec la valeur de depart), pour que Cosmogony sache ou revenir.
// 25/12 : telecommande (droz/telecommande.h) : la tablette TouchOSC lit et regle tous les parametres, par Cosmogony. Ce
// qu'elle touche est un vrai geste (beginChangeGesture) : le looper de Cosmogony l'enregistre, l'hote le voit.
#pragma once

#include <droz/mappage.h>
#include <droz/facade.h>
#include <droz/telecommande.h>
#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>
#include <cmath>
#include <functional>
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
        zoneTele = std::make_unique<tele::Zone>();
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
        demandesVues = std::make_unique<uint32_t[]> ((size_t) juce::jmax (1, nb));
        touchesMs = std::make_unique<uint64_t[]> ((size_t) juce::jmax (1, nb)); // 0 = la tablette n'y touche pas
        publies = std::make_unique<float[]> ((size_t) juce::jmax (1, nb));
        inscrire();
        startTimerHz (30);
    }

    ~Mappeur() override
    {
        stopTimer();
        const auto& ps = proc.getParameters();
        for (int i = 0; i < nb && i < (int) ps.size(); ++i)
            ps[i]->removeListener (this);
        tele::Zone::quitter (maCase, cleTele);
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
        if (maCase != nullptr)
            tele::Zone::ecrire (maCase->nom, n.toRawUTF8());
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

    /** Telecommande (25/12). surCommande recoit une note de la carte commune (droz/gestes.h), sur le fil de l'interface :
        faire la meme chose que si elle arrivait sur le canal des commandes. presence : l'instance de « Qui ecoute »,
        pour que la tablette retrouve les memoires (scenes.h) et la piste (boson2.h). textes (4 fois par seconde, meme
        fil) : remettre a jour les etiquettes. A appeler une fois. */
    void telecommander (uint64_t presence, std::function<void (int)> surCommande, std::function<void()> textes = {})
    {
        textesTele = std::move (textes);
        presenceTele = presence & 0xffffffffffffull;
        commandeTele = std::move (surCommande);
        if (maCase != nullptr)
            maCase->presence.store (presenceTele, std::memory_order_release);
    }

    /** Un texte du plugin pour la tablette (nom d'une piste, d'une macro). Fil de l'interface ; ecrit seulement s'il change. */
    void etiqueter (int i, const juce::String& texte)
    {
        if (i < 0 || i >= tele::maxEtiquettes)
            return;
        while (etiquettes.size() <= i)
            etiquettes.add ({});
        etiquettes.set (i, texte);
        if (maCase != nullptr)
            tele::Zone::ecrire (maCase->etiquettes[(size_t) i], texte.toRawUTF8());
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
        if (maCase != nullptr)
            maCase->identite.store (i, std::memory_order_release);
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
        prendreCaseTele (maintenant());
    }

    //==== Telecommande ===============================================================================================
    static int nbValeursDe (const juce::AudioProcessorParameter& p)
    {
        const int n = p.getNumSteps();
        return p.isDiscrete() || p.isBoolean() || (n > 1 && n <= 1024) ? juce::jlimit (0, 65535, n) : 0;
    }

    void publierParam (int i)
    {
        const auto* p = proc.getParameters()[i];
        const auto* id = dynamic_cast<const juce::AudioProcessorParameterWithID*> (p);
        publies[(size_t) i] = p->getValue();
        auto texte = p->getCurrentValueAsText();
        if (const auto u = p->getLabel(); u.isNotEmpty() && ! texte.endsWith (u))
            texte << " " << u;
        tele::Zone::ecrire (maCase->params[(size_t) i], id != nullptr ? id->paramID.toRawUTF8() : "", publies[(size_t) i], nbValeursDe (*p), texte.toRawUTF8());
    }

    void prendreCaseTele (uint64_t ms)
    {
        auto* c = zoneTele->prendre (cleTele, source, ms);
        if (c == maCase)
            return;
        maCase = c;
        if (c == nullptr)
            return;
        c->presence.store (presenceTele, std::memory_order_release);
        c->identite.store (instance_.load(), std::memory_order_release);
        tele::Zone::ecrire (c->nom, (nomFacade.isNotEmpty() ? nomFacade : nom).toRawUTF8());
        for (int i = 0; i < etiquettes.size(); ++i)
            tele::Zone::ecrire (c->etiquettes[(size_t) i], etiquettes[i].toRawUTF8());
        // ce qui a ete demande avant notre arrivee ne nous concerne pas
        commandesLues = c->teteCommandes.load (std::memory_order_acquire);
        for (int i = 0; i < nb; ++i)
        {
            demandesVues[(size_t) i] = (uint32_t) (c->demandes[(size_t) i].load (std::memory_order_acquire) >> 32);
            publierParam (i);
        }
        c->nbParams.store ((uint32_t) nb, std::memory_order_release);
    }

    void suivreTele (uint64_t ms)
    {
        if (maCase == nullptr || maCase->instance.load (std::memory_order_acquire) != cleTele)
        {
            maCase = nullptr;
            prendreCaseTele (ms);
            if (maCase == nullptr)
                return;
        }
        maCase->vuMs.store (ms, std::memory_order_release);
        const auto& ps = proc.getParameters();
        for (int i = 0; i < nb; ++i)
        {
            const auto k = (size_t) i;
            float v = 0.0f;
            if (tele::Zone::demande (*maCase, i, demandesVues[k], v) && (touchesMs[k] != 0 || ! tenus[k].load()))
            {
                if (touchesMs[k] == 0)
                    ps[i]->beginChangeGesture();
                touchesMs[k] = ms;
                ps[i]->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, v));
                ++nbAppliques;
            }
            else if (touchesMs[k] != 0 && (ms > touchesMs[k] + 300 || ms < touchesMs[k]))
            {
                touchesMs[k] = 0;
                ps[i]->endChangeGesture();
            }
        }
        if (textesTele && (ms > textesMs + 250 || ms < textesMs))
        {
            textesMs = ms;
            textesTele();
        }
        for (int note = 0; tele::Zone::commande (*maCase, commandesLues, note);)
            if (commandeTele)
                commandeTele (note);
        for (int i = 0; i < nb; ++i)
            if (publies[(size_t) i] != ps[i]->getValue())
                publierParam (i);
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
            copierUtf8 (g.nom, ps[i]->getName (64).toRawUTF8(), tailleChoix);
            copierUtf8 (g.texte, ps[i]->getCurrentValueAsText().toRawUTF8(), tailleChoix);
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (ps[i]))
            {
                g.nbChoix = (uint8_t) juce::jmin (c->choices.size(), maxChoixGrand);
                for (int k = 0; k < g.nbChoix; ++k)
                    copierUtf8 (g.choix[k], c->choices[k].toRawUTF8(), tailleChoix);
            }
            else if (auto* b = dynamic_cast<juce::AudioParameterBool*> (ps[i]))
            {
                g.nbChoix = 2;
                copierUtf8 (g.choix[0], static_cast<juce::AudioProcessorParameter*> (b)->getText (0.0f, 64).toRawUTF8(), tailleChoix);
                copierUtf8 (g.choix[1], static_cast<juce::AudioProcessorParameter*> (b)->getText (1.0f, 64).toRawUTF8(), tailleChoix);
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
        suivreTele (ms);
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
            facadeMs = 0; // republier la facade au prochain passage : Cosmogony voit la nouvelle valeur tout de suite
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
    std::unique_ptr<tele::Zone> zoneTele;
    // tiree a chaque ouverture, jamais gardee : une piste dupliquee dans l'hote a le meme instance_ que l'original
    const uint64_t cleTele = instance48 ((uint64_t) juce::Random::getSystemRandom().nextInt64());
    tele::Case* maCase = nullptr;
    uint64_t presenceTele = 0;
    std::function<void (int)> commandeTele;
    std::function<void()> textesTele;
    uint64_t textesMs = 0;
    juce::StringArray etiquettes;
    std::unique_ptr<uint32_t[]> demandesVues;
    std::unique_ptr<uint64_t[]> touchesMs;
    std::unique_ptr<float[]> publies;
    uint32_t commandesLues = 0;
    bool enApplication = false;
    int nbAppliques = 0;
};
} // namespace droz::boson
