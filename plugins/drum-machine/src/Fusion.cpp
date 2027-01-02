// La Drum Machine et son sequenceur : les coups, les courbes et les memoires passent d'un moteur a l'autre sans MIDI.
// La page Live s'ajoute aux reglages des deux (Live.h).
#include "Fusion.h"
#include "De.h"
#include "Relais.h"

using namespace ddm;

namespace
{
juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }

/** Le reglage du sequenceur que vise une macro. */
constexpr int valeurDuJeu[] = { dds::vDensite, dds::vComplexite, dds::vSymetrie, dds::vEnergie, dds::vVariation, dds::vSwing, dds::vHumain, dds::vEvolution, dds::nbValeurs };
static_assert (std::size (valeurDuJeu) == (size_t) live::nbJeu);

constexpr auto estRaccourci = [] {
    std::array<bool, (size_t) live::nbLive> t {};
    for (int i = 0; i < live::nbLive; ++i)
        t[(size_t) i] = live::raccourci (i) != nullptr;
    return t;
}();

/** Reglages du sequenceur sans objet ici : ils ne sont pas montres a l'hote. */
bool inutileIci (const juce::String& id) { return id == "canal" || id == "canal_commandes" || id == "ecoute" || id == "volume_ecoute" || id == "dialogue" || id == "dose"; }
} // namespace

//==============================================================================
// Mise en place (fil des messages)

void PluginProcessor::creerSequenceur()
{
    pSeq = apvts.getRawParameterValue ("seq_actif");
    pSon = apvts.getRawParameterValue ("son_actif");
    for (int i = 0; i < live::nbLive; ++i)
        pLive[(size_t) i] = apvts.getRawParameterValue (idLive (i));
    pDropMacro = apvts.getRawParameterValue ("live_drop_macro");
    pDropDose = apvts.getRawParameterValue ("live_drop_dose");
    pFillMacro = apvts.getRawParameterValue ("live_fill_macro");
    pFillDose = apvts.getRawParameterValue ("live_fill_dose");
    pretsAudio = std::make_unique<Prets>();
    pont = std::make_unique<Pont> (*this);
    seq = std::make_unique<SeqProcessor>();
    seq->integrer (pont.get());
    pDropIntensite = seq->apvts.getRawParameterValue ("drop_intensite");
    for (int k = 0; k < live::nbRaccourcis; ++k)
        pRaccourci[(size_t) k] = (live::raccourcis[k].sequences ? seq->apvts : apvts).getRawParameterValue (live::raccourcis[k].reglage);
    accorderRaccourcis();
    if (horsLigne)
        seq->isoler();
    seq->veiller (horsLigne);
    for (auto* q : seq->getParameters())
        if (auto* s = dynamic_cast<juce::RangedAudioParameter*> (q); s != nullptr && ! inutileIci (s->paramID))
        {
            auto* r = new Relais (*s);
            addParameter (r);
            relais.push_back (r);
        }
}

void PluginProcessor::detacherSequenceur()
{
    for (auto* r : relais)
        r->detacher();
    relais.clear();
}

void PluginProcessor::accorder()
{
    const auto vue = sonsPoses.load();
    if (! seqActif() && ! seq->hostPlaying.load() && seq->memoireArmee() >= 0) // eteint avant qu'elle tombe : tout de suite
        seq->tomberMaintenant();
    if (seq->memoireArmee() == SeqProcessor::caseIdee) // une piste coupee pendant l'attente le reste au premier coup d'apres
    {
        uint32_t muets = 0, solos = 0;
        for (int v = 0; v < dds::maxPistes; ++v)
        {
            muets |= (uint32_t) seq->piste_muette (v) << v;
            solos |= (uint32_t) (seq->reglagePiste (v, SeqProcessor::ChampPiste::solo) != 0) << v;
        }
        muetsAttendus = (uint64_t) solos << 32 | muets;
    }
    if (++tourDuBuild % 6 == 0) // le kit ou le pattern a pu changer
    {
        if (auto vu = seq->baseMasque.load(); vu != 0)
            if (const auto b = masqueDuBuild(); b != vu)
                seq->baseMasque.compare_exchange_strong (vu, b); // un drop a pu l'eteindre entre-temps
        accorderRolls();
    }
    seq->veiller (horsLigne || ! seqActif());
    if (auto* q = seq->apvts.getParameter ("canal_commandes"); q != nullptr && juce::roundToInt (q->convertFrom0to1 (q->getValue())) != canalCommandes.load())
        q->setValueNotifyingHost (q->convertTo0to1 ((float) canalCommandes.load()));
    if (const auto r = revision.load(); r != revisionSeq || seq->kitOublie())
    {
        revisionSeq = r;
        seq->suivreKit (kitPartage(), false);
    }
    // Un seul Muet et un seul Solo par piste, sur toutes les pages : le dernier qui a bouge a raison
    using C = SeqProcessor::ChampPiste;
    const int n = std::min (seq->nbPistesActives(), nbPistes);
    for (int i = 0; i < n; ++i)
        for (const bool solo : { false, true })
        {
            auto& vu = solo ? soloVu[(size_t) i] : muetVu[(size_t) i];
            const auto& lien = liens[(size_t) i];
            const bool ici = (solo ? lien.solo : lien.coupe)->load() > 0.5f, la = solo ? seq->reglagePiste (i, C::solo) != 0 : seq->piste_muette (i);
            if (ici != la)
            {
                if (muetConnu && ici == vu) // il a change dans le sequenceur
                {
                    if (auto* q = parametre (i, solo ? "solo" : "coupe"))
                        q->setValueNotifyingHost (la ? 1.0f : 0.0f);
                    vu = la;
                    continue;
                }
                if (solo) // projet qui s'ouvre, ou change ici
                    seq->reglerPiste (i, C::solo, ici ? 1 : 0);
                else
                    seq->basculerMuet (i);
            }
            vu = ici;
        }
    muetConnu = true;
    muetsPoses.store (vue, std::memory_order_release);
    accorderRaccourcis();
}

juce::RangedAudioParameter* PluginProcessor::reglageDuRaccourci (int k)
{
    const auto& r = live::raccourcis[k];
    return (r.sequences ? seq->apvts : apvts).getParameter (r.reglage);
}

void PluginProcessor::accorderRaccourcis()
{
    const auto poser = [] (juce::RangedAudioParameter* q, float v) {
        if (const float n = q->convertTo0to1 (v); std::abs (n - q->getValue()) > 1.0e-4f)
            q->setValueNotifyingHost (n);
    };
    for (int k = 0; k < live::nbRaccourcis; ++k)
    {
        const auto& r = live::raccourcis[k];
        const int m = live::rangMacro (r.id);
        auto *ici = apvts.getParameter (idLive (m)), *la = reglageDuRaccourci (k);
        const auto lire = [] (juce::RangedAudioParameter* q) { return q->convertFrom0to1 (q->getValue()); };
        const float v = lire (ici), x = lire (la);
        if (! raccourcisConnus || std::abs (x - reglageVu[(size_t) k]) > 0.01f) // projet qui s'ouvre, ou tourne sur sa page
            poser (ici, live::position (r, live::versReglage (r, x)));
        else if (std::abs (v - liveVu[(size_t) k]) > 0.01f)
            poser (la, live::versReglage (r, live::lu (r, v)));
        liveVu[(size_t) k] = lire (ici);
        reglageVu[(size_t) k] = lire (la);
    }
    raccourcisConnus = true;
}

/** La cible d'un raccourci : le reglage qu'il montre, et combien vaut son unite dans ce reglage. */
static constexpr struct { live::But but; float unite; } visee[] = { { live::jDensite, 1.0f }, { live::jComplexite, 1.0f }, { live::jSymetrie, 1.0f }, { live::jSwing, 1.0f }, { live::kLargeur, 100.0f } };
static_assert (std::size (visee) == (size_t) live::nbRaccourcis);

void PluginProcessor::convertirRaccourcis()
{
    for (int k = 0; k < live::nbRaccourcis; ++k)
    {
        const int m = live::rangMacro (live::raccourcis[k].id);
        const float v = pLive[(size_t) m]->load() * 0.01f;
        for (const auto& c : live::macros[m].cibles)
            if (c.but == visee[k].but && std::abs (v) > 0.001f)
            {
                auto* q = reglageDuRaccourci (k);
                const float x = pRaccourci[(size_t) k]->load() + std::abs (v) * (v > 0.0f ? c.plus : c.moins) * visee[k].unite;
                q->setValueNotifyingHost (q->convertTo0to1 (juce::jlimit (q->getNormalisableRange().start, q->getNormalisableRange().end, x)));
            }
    }
}

/** Le texte d'un kit et de ses macros, sans y toucher : la photo d'ici avec celles-la. */
juce::String PluginProcessor::texteDe (const Modele& m, const std::array<Macros, nbPistes>& mac) const
{
    auto x = photo();
    const auto k = m.versXml();
    for (int i = 0; i < x->getNumAttributes(); ++i)
        if (const auto nom = x->getAttributeName (i); ! k->hasAttribute (nom))
            k->setAttribute (nom, x->getAttributeValue (i));
    for (int i = 0; i < nbPistes; ++i)
        for (int j = 0; j < nbMacros; ++j)
            k->setAttribute (id (i, "m") + juce::String (j + 1), juce::String (mac[(size_t) i][(size_t) j] * 100.0f, 3));
    return k->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
}

juce::String PluginProcessor::photoDe (const usine::Kit& k) const
{
    const auto pret = preparerKit (k);
    auto m = modele();
    poserKit (m, k, pret);
    auto x = juce::parseXML (texteDe (m, pret.macros));
    for (int i = 0; i < nbPistes; ++i)
    {
        x->setAttribute (id (i, "niveau"), pret.niveaux[(size_t) i]);
        x->setAttribute (id (i, "pan"), 0);
        x->setAttribute (id (i, "delai"), juce::roundToInt (pret.delais[(size_t) i] * 100.0f));
        x->setAttribute (id (i, "reverb"), juce::roundToInt (pret.reverbs[(size_t) i] * 100.0f));
    }
    x->setAttribute ("reverb_taille", k.taille * 100.0f);
    x->setAttribute ("reverb_ton", k.ton * 100.0f);
    return x->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
}

juce::String PluginProcessor::photoDe (const droz::biblio::Preset& p) const
{
    const auto x = p.format == formatKit ? juce::parseXML (juce::String (p.contenu)) : nullptr;
    return x != nullptr && x->hasTagName ("KIT") ? juce::String (p.contenu) : juce::String();
}

/** Le kit qui joue (ou celui qui attend deja), change par un geste. Les gestes restent legers : chaque son bouge un peu,
    aucun ne disparait. Vide : tout est au cadenas. */
juce::String PluginProcessor::kitTransforme (Geste g, juce::int64 graine) const
{
    auto k = modele();
    std::array<Macros, nbPistes> mac {};
    std::unique_ptr<juce::XmlElement> attendu;
    if (kitPropose.isNotEmpty() && seq->memoireArmee() == SeqProcessor::caseIdee)
        attendu = juce::parseXML (kitPropose);
    if (attendu != nullptr)
        k.depuisXml (*attendu);
    for (int i = 0; i < nbPistes; ++i)
    {
        mac[(size_t) i] = macros (i);
        for (int j = 0; attendu != nullptr && j < nbMacros; ++j)
            mac[(size_t) i][(size_t) j] = juce::jlimit (0.0f, 1.0f, (float) attendu->getDoubleAttribute (id (i, "m") + juce::String (j + 1), neutreMacro (j) * 100.0f) * 0.01f);
    }
    std::vector<int> changees;
    if (g == gVarier)
    {
        std::vector<int> toutes;
        for (int i = 0; i < nbPistes; ++i)
            toutes.push_back (i);
        if (! tirer (toutes, graine, k, mac, changees))
            return {};
    }
    else
    {
        for (int i = 0; i < nbPistes; ++i)
        {
            if (! de::libre (k, i))
                continue;
            const auto machine = k.r.pistes[(size_t) i].machine;
            const auto clair = live::macroClarte (machine);
            auto& c = mac[(size_t) i][(size_t) clair.macro];
            auto& l = mac[(size_t) i][(size_t) live::macroLongueur (machine)];
            const float s = (float) clair.sens;
            if (g == gDevelopper) { c += 0.09f * s; l += 0.08f; }
            else if (g == gDepouiller) { c -= 0.08f * s; l -= 0.11f; }
            else { c += c >= 0.5f ? -0.24f : 0.24f; l += l >= 0.5f ? -0.12f : 0.12f; } // la couleur d'en face
            c = juce::jlimit (0.02f, 0.98f, c);
            l = juce::jlimit (0.04f, 0.98f, l);
            changees.push_back (i);
        }
        if (changees.empty())
            return {};
        for (const bool meres : { true, false }) // le poids d'un fantome se mesure sur son origine
            for (int i : changees)
                if (const auto* mere = k.mere (i); (mere == nullptr) == meres && k.extra[(size_t) i].sample.isEmpty())
                    usine::peser (k.r.pistes[(size_t) i], mac[(size_t) i], mere, mere != nullptr ? &mac[(size_t) k.r.pistes[(size_t) i].varianteDe] : nullptr);
    }
    auto texte = texteDe (k, mac);
    if (attendu != nullptr) // niveaux et envois : ceux du kit qui attend
        if (auto x = juce::parseXML (texte))
        {
            for (int i = 0; i < nbPistes; ++i)
                for (const char* s : { "niveau", "pan", "delai", "reverb" })
                    if (attendu->hasAttribute (id (i, s)))
                        x->setAttribute (id (i, s), attendu->getStringAttribute (id (i, s)));
            texte = x->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
        }
    return texte;
}

bool PluginProcessor::arriver (const std::function<void()>& pattern, const juce::String& kitTexte)
{
    if (pattern == nullptr && kitTexte.isEmpty())
        return false;
    const int portee = pattern == nullptr ? pSons : kitTexte.isEmpty() ? pPattern : pTout;
    // Une idee cliquee pendant que la precedente attend la complete : elles tombent ensemble, Avant les rend ensemble
    if (seq->memoireArmee() == SeqProcessor::caseIdee && ! porteesLive.empty())
        porteesLive.back() = porteesLive.back() == portee ? portee : (int) pTout;
    else
        porteesLive.push_back (portee);
    if (porteesLive.size() > 40)
        porteesLive.erase (porteesLive.begin());
    if (seq->memoireArmee() != SeqProcessor::caseIdee)
        kitPropose.clear();
    if (kitTexte.isNotEmpty())
        kitPropose = kitTexte;
    figer();
    seq->changerALaBascule (pattern);
    if (! seq->hostPlaying.load())
        figer();
    return true;
}

bool PluginProcessor::transformer (Geste g, juce::int64 graine)
{
    const int portee = porteeVarier.load();
    std::function<void()> f;
    if (portee != pSons)
        f = [this, g] { if (g == gVarier) seq->muter(); else seq->geste ((int) g); };
    return arriver (f, portee == pPattern ? juce::String() : kitTransforme (g, graine != 0 ? graine : juce::Random::getSystemRandom().nextInt64()));
}

//==============================================================================
// Build : cinq chemins, cinq etapes. Une etape garde toujours ce que la precedente jouait ; la derniere joue tout, sauf les crashs.
namespace
{
enum Element : uint8_t { eKick = 1, eSnare = 2, eHat = 4, eHats = 8, ePercs = 16, eClave = 32, eTout = 64 };
struct Chemin
{
    const char* nom;
    struct { const char* nom; uint8_t quoi; } etapes[PluginProcessor::nbEtapes];
};
constexpr Chemin chemins[PluginProcessor::nbChemins] = {
    { "Classique", { { "Kick snare", eKick | eSnare }, { "+ hat", eKick | eSnare | eHat }, { "+ tous les hats", eKick | eSnare | eHat | eHats },
                     { "+ percus", eKick | eSnare | eHat | eHats | ePercs }, { "Tout", eTout } } },
    { "Tribal", { { "Kick percus", eKick | ePercs }, { "+ hat", eKick | ePercs | eHat }, { "+ snare clave", eKick | ePercs | eHat | eSnare | eClave },
                  { "+ tous les hats", eKick | ePercs | eHat | eSnare | eClave | eHats }, { "Tout", eTout } } },
    { "Techno", { { "Kick", eKick }, { "+ hat", eKick | eHat }, { "+ tous les hats", eKick | eHat | eHats }, { "+ snare", eKick | eHat | eHats | eSnare }, { "Tout", eTout } } },
    { "Clave", { { "Kick clave", eKick | eClave }, { "+ hat", eKick | eClave | eHat }, { "+ percus", eKick | eClave | eHat | ePercs },
                 { "+ snare", eKick | eClave | eHat | ePercs | eSnare }, { "Tout", eTout } } },
    { "Kick en dernier", { { "Hat", eHat }, { "+ percus", eHat | ePercs }, { "+ tous les hats", eHat | ePercs | eHats }, { "+ snare", eHat | ePercs | eHats | eSnare }, { "Tout", eTout } } },
};
} // namespace

const char* PluginProcessor::nomChemin (int c) noexcept { return chemins[juce::jlimit (0, nbChemins - 1, c)].nom; }
const char* PluginProcessor::nomEtape (int c, int e) noexcept { return chemins[juce::jlimit (0, nbChemins - 1, c)].etapes[juce::jlimit (0, nbEtapes - 1, e)].nom; }

bool PluginProcessor::buildActif() const noexcept { return seq->baseMasque.load() != 0; }

void PluginProcessor::basculerBuild()
{
    seq->baseMasque = buildActif() ? 0u : masqueDuBuild();
}

void PluginProcessor::reglerBuild (int chemin, int etape)
{
    cheminBuild = juce::jlimit (0, nbChemins - 1, chemin);
    etapeBuild = juce::jlimit (0, nbEtapes - 1, etape);
    // Un drop peut l'eteindre au meme moment (fil audio) : on ne remplace que ce qu'on a lu
    if (auto vu = seq->baseMasque.load(); vu != 0)
        seq->baseMasque.compare_exchange_strong (vu, masqueDuBuild());
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

void PluginProcessor::reglerNbRolls (int n)
{
    nbRolls = juce::jlimit (2, 6, n);
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

void PluginProcessor::reglerRouleur (int r)
{
    rouleur = juce::jlimit (0, (int) nbRouleurs - 1, r);
    accorderRolls();
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

/** Snare : la premiere piste qui joue parmi snare, clap et rim. Hat : pareil parmi hat ferme, pedale, shaker et ride, du haut
    vers le bas de la liste. Une piste qui ne joue rien ne prend pas la place d'une autre. */
PluginProcessor::Elements PluginProcessor::elements() const
{
    using S = droz::kit::Son;
    using namespace droz::kit;
    const auto m = modele();
    const auto ph = seq->phraseActuelle (0xffffu);
    auto joue = [&] (int v) { for (int s = 0; s < ph.pas; ++s) if (ph.a[v][s].on) return true; return false; };
    auto premiere = [&] (std::initializer_list<S> sons) {
        for (const bool vide : { false, true }) // vide : faute de mieux, une piste sans coup
            for (const auto s : sons)
                for (int v = 0; v < nbPistes; ++v)
                    if (m.r.pistes[(size_t) v].active != 0 && m.r.pistes[(size_t) v].son == s && (vide || joue (v)))
                        return 1u << v;
        return 0u;
    };
    Elements e {};
    for (int v = 0; v < nbPistes; ++v)
        if (const auto& q = m.r.pistes[(size_t) v]; q.active != 0 && q.son != S::crash)
        {
            const uint32_t b = 1u << v;
            e.tout |= b;
            if (q.groupe == gHats || q.groupe == gCymbales)
                e.hats |= b;
            else if (q.groupe != gKick && q.groupe != gSnare)
                e.percs |= b;
        }
    e.kick = premiere ({ S::kick });
    e.snare = premiere ({ S::snare, S::clap, S::rim });
    e.hat = premiere ({ S::hatFerme, S::hatPedale, S::shaker, S::ride });
    e.clave = seq->pistesDuRole (dds::roles::clave) & e.tout;
    if ((e.percs & ~e.clave) != 0) // la clave a sa propre entree, sauf si elle est la seule percussion
        e.percs &= ~e.clave;
    return e;
}

uint32_t PluginProcessor::masqueDuBuild() const
{
    const auto e = elements();
    const int quoi = chemins[juce::jlimit (0, nbChemins - 1, cheminBuild.load())].etapes[juce::jlimit (0, nbEtapes - 1, etapeBuild.load())].quoi;
    uint32_t b = 0;
    for (auto [bit, pistes] : { std::pair { eKick, e.kick }, { eSnare, e.snare }, { eHat, e.hat }, { eHats, e.hats }, { ePercs, e.percs }, { eClave, e.clave }, { eTout, e.tout } })
        if ((quoi & bit) != 0)
            b |= pistes;
    return b != 0 ? b : e.tout != 0 ? e.tout : 1u;
}

void PluginProcessor::accorderRolls()
{
    const auto e = elements();
    const int r = rouleur.load();
    uint32_t b = r == rSnare ? e.snare : r == rKick ? e.kick : r == rPercs ? (e.percs != 0 ? e.percs : e.clave) : r == rSnareHat ? e.snare | e.hat
               : r == rTourne ? e.snare | e.hat | e.percs : e.hat;
    seq->rollTourne = r == rPercs || r == rTourne;
    seq->rollPistes = b != 0 ? b : e.hat;
}

PluginProcessor::PatternGarde PluginProcessor::patternGarde() const
{
    const auto r = seq->reglages();
    const juce::ScopedLock l (verrou);
    const auto g = std::find_if (gardes.rbegin(), gardes.rend(), [&] (const auto& q) { return q.style == r.style && q.graine == r.graine; });
    return g != gardes.rend() ? *g : PatternGarde {};
}

void PluginProcessor::garderPattern (const PatternGarde& g)
{
    const juce::ScopedLock l (verrou);
    gardes.erase (std::remove_if (gardes.begin(), gardes.end(), [&] (const auto& q) { return q.style == g.style && q.graine == g.graine; }), gardes.end());
    gardes.push_back (g);
    if (gardes.size() > 100)
        gardes.erase (gardes.begin());
}

void PluginProcessor::changerMontre (const std::function<void (live::Montre&)>& f)
{
    {
        const juce::ScopedLock l (verrou);
        f (vueLive);
    }
    updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}

void PluginProcessor::montrerMacro (int place, int macro)
{
    if (place < 0 || place >= live::Montre::nbM || macro < 0 || macro >= live::nbLive)
        return;
    changerMontre ([=] (live::Montre& v) {
        for (auto& autre : v.m)
            if (autre == macro)
                autre = v.m[(size_t) place];
        v.m[(size_t) place] = (int8_t) macro;
    });
}

void PluginProcessor::couperGroupes (uint32_t groupes)
{
    std::vector<juce::RangedAudioParameter*> vus;
    bool toutes = true;
    {
        const auto m = modele();
        for (int i = 0; i < nbPistes; ++i)
            if (const auto& p = m.r.pistes[(size_t) i]; p.active != 0 && p.groupe < 32 && (groupes >> p.groupe & 1u) != 0)
            {
                vus.push_back (parametre (i, "coupe"));
                toutes = toutes && vus.back()->getValue() > 0.5f;
            }
    }
    const float v = toutes ? 0.0f : 1.0f;
    for (auto* p : vus)
        if (! juce::exactlyEqual (p->getValue(), v))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (v);
            p->endChangeGesture();
        }
}

bool PluginProcessor::avantLive()
{
    if (seq->memoireArmee() == SeqProcessor::caseIdee) // elle n'est pas encore tombee : on l'oublie
    {
        kitPropose.clear();
        memoirePreparee = -1;
        if (! porteesLive.empty())
            porteesLive.pop_back();
        return seq->desarmer();
    }
    const int q = porteesLive.empty() ? porteeVarier.load() : porteesLive.back();
    if (! porteesLive.empty())
        porteesLive.pop_back();
    const bool a = q != pSons && seq->annuler(), b = q != pPattern && annuler();
    return a || b;
}

void PluginProcessor::neutreLive()
{
    for (int i = 0; i < live::nbLive; ++i)
        if (auto* q = apvts.getParameter (idLive (i)); q != nullptr && i != live::rangMacro ("swing") && // le swing vient du style
            ! juce::exactlyEqual (q->getValue(), q->getDefaultValue()))
        {
            q->beginChangeGesture();
            q->setValueNotifyingHost (q->getDefaultValue());
            q->endChangeGesture();
        }
}

//==============================================================================
// Etat

void PluginProcessor::ecrireFusion (juce::XmlElement& etat)
{
    const auto garde = patternGarde();
    etat.deleteAllChildElementsWithTagName ("SEQUENCEUR");
    etat.deleteAllChildElementsWithTagName ("MEMOIRES_SONS");
    juce::MemoryBlock b;
    seq->getStateInformation (b);
    auto* s = etat.createNewChildElement ("SEQUENCEUR");
    s->setAttribute ("etat", b.toBase64Encoding());
    const juce::ScopedLock l (verrou);
    auto* m = etat.createNewChildElement ("MEMOIRES_SONS");
    for (const auto& [i, texte] : memoiresSons)
        if (auto k = juce::parseXML (texte))
        {
            auto* e = m->createNewChildElement ("SONS");
            e->setAttribute ("rang", i);
            e->addChildElement (k.release());
        }
    for (const auto& [i, v] : memoiresMacros)
    {
        auto* e = m->createNewChildElement ("MACROS");
        e->setAttribute ("rang", i);
        for (int k = 0; k < live::nbLive; ++k)
            if (std::abs (v[(size_t) k]) > 0.001f)
                e->setAttribute (live::macros[k].id, juce::String (v[(size_t) k], 2));
    }
    juce::StringArray t;
    for (const int i : vueLive.m)
        t.add (i >= 0 ? live::macros[i].id : "-");
    etat.setAttribute ("live_macros", t.joinIntoString (" "));
    t.clear();
    for (const int i : vueLive.p)
        t.add (juce::String (i));
    etat.setAttribute ("live_pads", t.joinIntoString (" "));
    etat.setAttribute ("live_ressort", vueLive.ressort);
    etat.setAttribute ("live_build", juce::String (cheminBuild.load()) + " " + juce::String (etapeBuild.load()));
    etat.setAttribute ("live_roll", rouleur.load());
    etat.setAttribute ("live_roll_coups", nbRolls.load());
    etat.setAttribute ("swing_par_role", true); // depuis la 0.8
    etat.setAttribute ("pattern_cle", garde.cle);
    etat.setAttribute ("pattern_nom", garde.nom);
    etat.setAttribute ("pattern_style", garde.style);
    etat.setAttribute ("pattern_graine", (int) garde.graine);
}

bool PluginProcessor::lireFusion (juce::XmlElement& etat)
{
    const auto* s = etat.getChildByName ("SEQUENCEUR");
    const bool ici = s != nullptr;
    if (ici)
    {
        juce::MemoryBlock b;
        if (b.fromBase64Encoding (s->getStringAttribute ("etat")) && b.getSize() > 0)
        {
            seq->setStateInformation (b.getData(), (int) b.getSize());
            if (! etat.getBoolAttribute ("swing_par_role", false))
                seq->groupesEnRoles();
        }
    }
    std::map<int, juce::String> lues;
    if (const auto* m = etat.getChildByName ("MEMOIRES_SONS"))
        for (const auto* e : m->getChildWithTagNameIterator ("SONS"))
            if (const auto* k = e->getChildByName ("KIT"); k != nullptr)
                if (const int i = e->getIntAttribute ("rang", -1); i >= 0 && i < SeqProcessor::nbMemoires)
                    lues[i] = k->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader());
    std::map<int, MacrosLive> macrosLues;
    if (const auto* m = etat.getChildByName ("MEMOIRES_SONS"))
        for (const auto* e : m->getChildWithTagNameIterator ("MACROS"))
            if (const int i = e->getIntAttribute ("rang", -1); i >= 0 && i < SeqProcessor::nbMemoires)
                for (int k = 0; k < live::nbLive; ++k)
                {
                    const auto x = (float) e->getDoubleAttribute (live::macros[k].id, 0.0);
                    macrosLues[i][(size_t) k] = std::isfinite (x) ? juce::jlimit (-100.0f, 100.0f, x) : 0.0f;
                }
    {
        const juce::ScopedLock l (verrou);
        gardes.clear();
    }
    garderPattern ({ etat.getStringAttribute ("pattern_cle"), etat.getStringAttribute ("pattern_nom"), etat.getIntAttribute ("pattern_style", -1), (uint32_t) juce::jmax (0, etat.getIntAttribute ("pattern_graine")) });
    live::Montre v;
    if (const auto t = juce::StringArray::fromTokens (etat.getStringAttribute ("live_macros"), " ", ""); t.size() == live::Montre::nbM)
        for (int i = 0; i < live::Montre::nbM; ++i)
            if (const int r = live::rangMacro (t[i].toRawUTF8()); r >= 0)
                v.m[(size_t) i] = (int8_t) live::macroActuelle (r);
    if (const auto t = juce::StringArray::fromTokens (etat.getStringAttribute ("live_pads"), " ", ""); t.size() == live::Montre::nbP)
        for (int i = 0; i < live::Montre::nbP; ++i)
            v.p[(size_t) i] = live::padActuel[juce::jlimit (0, live::nbPadsLive - 1, t[i].getIntValue())];
    // Deux doublons retires peuvent mener a la meme macro : la seconde place prend la premiere du menu qui n'est pas montree
    for (size_t i = 0; i < v.m.size(); ++i)
        while (std::find (v.m.begin(), v.m.begin() + (int) i, v.m[i]) != v.m.begin() + (int) i)
            v.m[i] = (int8_t) live::macroVoisine (v.m[i], 1);
    v.ressort = etat.getBoolAttribute ("live_ressort", false);
    {
        const juce::ScopedLock l (verrou);
        memoiresSons = std::move (lues);
        memoiresMacros = std::move (macrosLues);
        vueLive = v;
    }
    const auto build = juce::StringArray::fromTokens (etat.getStringAttribute ("live_build"), " ", "");
    cheminBuild = juce::jlimit (0, nbChemins - 1, build[0].getIntValue());
    etapeBuild = juce::jlimit (0, nbEtapes - 1, build[1].getIntValue());
    rouleur = juce::jlimit (0, (int) nbRouleurs - 1, etat.getIntAttribute ("live_roll", 0));
    nbRolls = juce::jlimit (2, 6, etat.getIntAttribute ("live_roll_coups", 4));
    seq->baseMasque = 0;
    sortieMidi = etat.getBoolAttribute ("sortie_midi", false);
    porteeMemoire = juce::jlimit (0, 2, etat.getIntAttribute ("portee_memoire", 0));
    rappelMacros = etat.getBoolAttribute ("rappel_macros", true);
    porteeVarier = porteeMemoire.load(); // depuis la 0.8, un seul « Agit sur » a l'ecran
    etat.deleteAllChildElementsWithTagName ("SEQUENCEUR");
    etat.deleteAllChildElementsWithTagName ("MEMOIRES_SONS");
    return ici;
}

//==============================================================================
// Audio

void PluginProcessor::calculerLive (double ppq, int n, bool joue) noexcept
{
    std::array<float, (size_t) live::nbLive> v;
    for (size_t i = 0; i < v.size(); ++i)
        v[i] = estRaccourci[i] ? 0.0f : (macrosForcees ? macrosMemoire[i] : pLive[i]->load()) * 0.01f; // un raccourci agit par son reglage
    if ((seq->suspendus.load (std::memory_order_relaxed) & SeqProcessor::eMacros) != 0)
        v.fill (0.0f);
    const bool sequence = seqActif() && joue;
    // Le drop pousse sa macro pendant la montee, la lache a l'impact ; chaque fill dose la sienne un peu autrement
    const int phase = sequence ? seq->dropPhase.load() : 0;
    const float montee = phase == 1 ? juce::jlimit (0.0f, 1.0f, seq->dropProgression.load()) : phase == 2 ? 1.0f : 0.0f;
    const bool fill = sequence && phase == 0 && seq->fillEnCours.load();
    if (fill && ! dansUnFill)
    {
        const auto g = (uint32_t) (int64_t) std::floor (ppq / 4.0) * 2654435761u;
        doseDuFill = 0.45f + 0.55f * (float) (g >> 24) / 255.0f;
    }
    dansUnFill = fill;
    auto suivre = [&] (float& x, float cible, double secondes) {
        x += (cible - x) * (1.0f - (float) std::exp (-n / (secondes * getSampleRate())));
        if (std::abs (x - cible) < 1.0e-3f)
            x = cible;
    };
    suivre (niveauDrop, montee, montee < niveauDrop ? 0.004 : 0.05);
    suivre (niveauFill, fill ? doseDuFill : 0.0f, 0.03);
    if (const int m = juce::roundToInt (pDropMacro->load()) - 1; m >= 0 && niveauDrop > 0.0f)
    {
        // Un drop leger pousse peu : la dose choisie est celle de l'intensite 5
        static constexpr float parIntensite[] = { 0.2f, 0.45f, 0.65f, 0.85f, 1.0f };
        const int I = juce::jlimit (1, 5, juce::roundToInt (pDropIntensite->load()));
        v[(size_t) juce::jmin (m, live::nbLive - 1)] += niveauDrop * pDropDose->load() * 0.01f * parIntensite[I - 1];
    }
    if (const int m = juce::roundToInt (pFillMacro->load()) - 1; m >= 0 && niveauFill > 0.0f)
        v[(size_t) juce::jmin (m, live::nbLive - 1)] += niveauFill * pFillDose->load() * 0.01f;
    effets = live::calculer (v);
    {
        // 02/01/2027 (Zomban) : Build baisse un peu le kit ; il remonte a chaque etape, et revient a zero quand tout joue
        const uint32_t sans = seq->suspendus.load (std::memory_order_relaxed);
        const bool build = seq->baseMasque.load (std::memory_order_relaxed) != 0 && (sans & SeqProcessor::eBuild) == 0;
        const float viseBuild = build ? 1.0f - (float) etapeBuild.load (std::memory_order_relaxed) / (float) (nbEtapes - 1) : 0.0f;
        if (baisseBuild < 0.0f)
            baisseBuild = viseBuild;
        suivre (baisseBuild, viseBuild, 0.25);
        if (baisseBuild > 0.0f)
        {
            const auto piece = [&] (live::But b, float x) { effets.piece[(size_t) (b - live::nbJeu)] += x * baisseBuild; };
            const auto son = [&] (live::But b, float x) { for (auto& q : effets.son[(size_t) (b - live::finPiece)]) q += x * baisseBuild; };
            piece (live::kFiltre, -0.22f);
            piece (live::kPunch, -0.15f);
            piece (live::kLargeur, -0.35f);
            piece (live::kVolume, -1.0f);
            son (live::sClarte, -0.12f);
            son (live::sLongueur, -0.1f);
        }
    }
    // Un raccourci automatise, avant que le fil de l'interface l'ait pose sur son reglage (export hors ligne, surtout)
    for (size_t k = 0; k < pRaccourci.size() && ! macrosForcees; ++k)
    {
        static constexpr auto rangs = [] {
            std::array<size_t, (size_t) live::nbRaccourcis> t {};
            for (size_t i = 0; i < t.size(); ++i)
                t[i] = (size_t) live::rangMacro (live::raccourcis[i].id);
            return t;
        }();
        const float x = pLive[rangs[k]]->load();
        if (std::abs (x - liveVu[k].load()) <= 0.01f)
            continue;
        const auto& r = live::raccourcis[k];
        const float ecart = live::versReglage (r, live::lu (r, x)) - pRaccourci[k]->load();
        if (visee[k].but < live::nbJeu)
            effets.jeu[(size_t) visee[k].but] += ecart;
        else
            effets.piece[(size_t) (visee[k].but - live::nbJeu)] += ecart / visee[k].unite;
    }
    for (size_t i = 0; i < v.size(); ++i)
        valeursLive[i].store (juce::jlimit (-1.0f, 1.0f, v[i]), std::memory_order_relaxed);
    for (size_t i = 0; i < effets.jeu.size(); ++i) // par crans : le sequenceur ne refait son motif que quand il change
        decalagesJeu[i].store (std::round (effets.jeu[i]), std::memory_order_relaxed);
    for (size_t i = 0; i < effets.piece.size(); ++i)
        decalagesPiece[i].store (effets.piece[i], std::memory_order_relaxed);
}

void PluginProcessor::lireParametres() noexcept
{
    std::array<ParamsPiste, nbPistes> p {};
    std::array<float, nbPistes> plusClair {}, plusLong {}, plusFort {};
    std::array<float, nbPistes> cote {}, envoi {};
    std::array<std::array<float, nbMacros>, nbPistes> plus {};
    for (const auto& c : (seq->suspendus.load (std::memory_order_relaxed) & SeqProcessor::eCourbes) != 0 ? decltype (courbesSon) {} : courbesSon)
    {
        if (c.date < ppqBloc - 1.5 || c.date > ppqBloc + 64.0)
            continue; // plus personne ne la tient : le son revient a ses reglages
        const float milieu = (c.valeur - 64.0f) / 127.0f;
        for (int i = 0; i < nbPistes; ++i)
        {
            if ((c.pistes >> i & 1) == 0)
                continue;
            const auto k = (size_t) i;
            switch (c.parametre)
            {
                case dds::courbes::filtre: plusClair[k] += milieu; break;
                case dds::courbes::decay: plusLong[k] += milieu; break;
                case dds::courbes::volume: plusFort[k] += (c.valeur - 127.0f) / 127.0f * 24.0f; break;
                case dds::courbes::pan: cote[k] += 2.0f * milieu; break;
                case dds::courbes::effet: envoi[k] += c.valeur / 127.0f; break;
                case dds::courbes::ccLibre: plus[k][(size_t) (c.cc % nbMacros)] += milieu; break;
                default: break; // la hauteur passe par les coups
            }
        }
    }
    auto borne = [] (float x) { return juce::jlimit (0.0f, 1.0f, x); };
    std::array<int, live::nbFamilles> rangFamille {};
    for (int i = 0; i < nbPistes; ++i)
    {
        const auto k = (size_t) i;
        const auto& l = liens[k];
        auto& q = p[k];
        const auto machine = moteur.piste (i).machine;
        const auto f = live::famille (machine);
        float niveau, pan;
        if (sonsForces) // une memoire vient de basculer : ses reglages, avant que l'interface les ait poses
        {
            q.macros = pretsAudio->macros[k];
            niveau = pretsAudio->niveau[k];
            pan = pretsAudio->pan[k];
            q.delai = pretsAudio->delai[k];
            q.reverb = pretsAudio->reverb[k];
        }
        else
        {
            for (int m = 0; m < nbMacros; ++m)
                q.macros[(size_t) m] = l.m[(size_t) m]->load() * 0.01f;
            niveau = l.niveau->load();
            pan = l.pan->load() * 0.01f;
            q.delai = l.delai->load() * 0.01f;
            q.reverb = l.reverb->load() * 0.01f;
        }
        for (int m = 0; m < nbMacros; ++m)
            q.macros[(size_t) m] = borne (q.macros[(size_t) m] + plus[k][(size_t) m]);
        const auto clair = live::macroClarte (machine);
        auto& mc = q.macros[(size_t) clair.macro];
        mc = borne (mc + (float) clair.sens * (plusClair[k] + effets.deSon (live::sClarte, f)));
        auto& ml = q.macros[(size_t) live::macroLongueur (machine)];
        ml = borne (ml + plusLong[k] + effets.deSon (live::sLongueur, f));
        const float db = plusFort[k] + effets.deSon (live::sNiveau, f);
        q.niveau = droz::dbToGain (niveau, -59.9f) * (db < -59.0f ? 0.0f : juce::exactlyEqual (db, 0.0f) ? 1.0f : dbGain (juce::jmin (db, 12.0f)));
        // Largeur : une piste sur deux de la famille d'un cote, l'autre en face
        const float ecart = effets.deSon (live::sEcart, f) * ((rangFamille[f]++ & 1) == 0 ? -1.0f : 1.0f);
        q.pan = juce::jlimit (-1.0f, 1.0f, pan + cote[k] + ecart * (1.0f - std::abs (pan)));
        q.delai = borne (q.delai + effets.deSon (live::sDelai, f));
        q.reverb = borne (q.reverb + envoi[k] + effets.deSon (live::sReverb, f));
        q.muette = muetsForces ? (muetsMemoire >> i & 1) != 0 : l.coupe->load() > 0.5f;
        q.solo = muetsForces ? (muetsMemoire >> (32 + i) & 1) != 0 : l.solo->load() > 0.5f;
        vivantLive[k] = juce::jlimit (0.0f, 1.0f, effets.deSon (live::sVivant, f)) * (f == live::fKick ? 0.45f : 1.0f);
        tonsLive[k] = std::round (effets.deSon (live::sHauteur, f));
    }
    ParamsKit k;
    auto piece = [this] (const std::atomic<float>* q, live::But b, float a, float z) { return juce::jlimit (a, z, q->load() * 0.01f + effets.dePiece (b)); };
    k.filtre = piece (pFiltre, live::kFiltre, -1.0f, 1.0f);
    k.disto = piece (pDisto, live::kDisto, 0.0f, 1.0f);
    k.clipper = piece (pClipper, live::kClipper, 0.0f, 1.0f);
    k.punch = piece (pPunch, live::kPunch, -1.0f, 1.0f);
    k.grave = piece (pGrave, live::kGrave, -1.0f, 1.0f);
    k.court = piece (pCourt, live::kCourt, 0.0f, 1.0f);
    k.sale = piece (pSale, live::kSale, 0.0f, 1.0f);
    k.loin = piece (pLoin, live::kLoin, 0.0f, 1.0f);
    k.largeur = piece (pLargeur, live::kLargeur, 0.0f, 2.0f);
    k.basse = pBasse->load() * 0.01f;
    k.volume = ! sonActif() ? 0.0f : droz::dbToGain (pVolume->load() + effets.dePiece (live::kVolume), -59.9f);
    k.taille = borne ((sonsForces ? pretsAudio->taille : pTaille->load() * 0.01f) + effets.dePiece (live::kTaille));
    k.ton = sonsForces ? pretsAudio->ton : pTon->load() * 0.01f;
    k.retour = piece (pRetour, live::kRetour, 0.0f, 0.9f);
    k.secondesDelai = noiresDuDelai (juce::roundToInt (pTemps->load())) * 60.0 / tempo;
    k.tonique = tonique.load();
    moteur.regler (p, k);
}

double PluginProcessor::noiresDuDelai (int choix) noexcept
{
    static constexpr double t[] = { 0.25, 0.375, 0.5, 1.0 / 3.0, 0.75, 1.0 };
    return t[(size_t) juce::jlimit (0, 5, choix)];
}

void PluginProcessor::jouerPiste (int piste, float force, float tons, float duree, double position) noexcept
{
    if (piste < 0 || piste >= nbPistes)
        return;
    annonces.arrivee (128 + piste, position);
    afficherCoup (piste, force, position);
    if (! sonActif())
        return;
    // Vivant : force, hauteur et longueur bougent un peu a chaque coup, tirees de sa place (l'export sonne pareil)
    if (const float v = vivantLive[(size_t) piste]; v > 0.0f)
    {
        const auto place = (int64_t) std::llround (position * 48.0);
        auto tirer = [&] (int k) { return (float) (2.0 * dds::hash (place, piste, 2801 + k) - 1.0); };
        force = juce::jlimit (0.02f, 1.0f, force * (1.0f + 0.32f * v * tirer (0)));
        tons += 0.7f * v * tirer (1);
        duree *= std::pow (2.0f, 0.55f * v * tirer (2));
    }
    moteur.jouer (piste, force, tons + tonsLive[(size_t) piste], duree);
}

void PluginProcessor::Pont::coup (int echantillon, int piste, int velocite, int demiTons, float decay, double noires) noexcept
{
    if (p.nbEvsSeq >= (int) p.evsSeq.size())
        return;
    auto& e = p.evsSeq[(size_t) p.nbEvsSeq++];
    e = {};
    e.quand = echantillon;
    e.piste = piste;
    e.force = (float) velocite / 127.0f;
    e.tons = (float) juce::jlimit (-36, 36, demiTons);
    e.duree = juce::exactlyEqual (decay, 0.5f) ? 1.0f : std::pow (2.0f, (juce::jlimit (0.0f, 1.0f, decay) - 0.5f) * 3.0f);
    e.noires = noires;
}

void PluginProcessor::Pont::annonce (int piste, int velocite, bool finDePhrase, float place, double noires) noexcept
{
    if (piste < 0 || piste >= nbPistes)
        return;
    p.annonces.noter (128 + piste, (float) velocite / 127.0f, finDePhrase, place, noires);
    if (velocite == 0 && std::abs (p.elanVers[(size_t) piste] - noires) < 0.04) // le coup ne viendra plus
    {
        p.moteur.couperElan (piste);
        p.elanVers[(size_t) piste] = -1.0e18;
    }
}

void PluginProcessor::Pont::courbe (int echantillon, int numero, int parametre, int cc, uint32_t pistes, int valeur) noexcept
{
    if (numero < 0 || numero >= (int) p.courbesSon.size() || parametre == dds::courbes::pitch || p.nbEvsSeq >= (int) p.evsSeq.size())
        return;
    auto& e = p.evsSeq[(size_t) p.nbEvsSeq++];
    e = {};
    e.type = EvSeq::courbe;
    e.quand = echantillon;
    e.piste = numero;
    e.parametre = parametre;
    e.cc = cc;
    e.pistes = pistes;
    e.valeur = valeur;
    e.noires = p.ppqBloc + echantillon * p.tempo / (60.0 * p.getSampleRate());
}

void PluginProcessor::Pont::bascule (int echantillon, int memoire) noexcept
{
    p.numeroBascule.fetch_add (1);
    p.basculeA = echantillon;
    p.basculeVers = memoire;
}

float PluginProcessor::Pont::decalage (int valeur) const noexcept
{
    for (size_t i = 0; i < std::size (valeurDuJeu); ++i)
        if (valeurDuJeu[i] == valeur)
            return p.decalagesJeu[i].load (std::memory_order_relaxed);
    return 0.0f;
}

juce::String PluginProcessor::Pont::macrosPoussees (bool jeuSeul) const
{
    juce::StringArray l;
    for (int i = 0; i < live::nbLive; ++i)
    {
        const auto& m = live::macros[i];
        if (estRaccourci[(size_t) i] || std::abs (p.pLive[(size_t) i]->load()) < 0.5f)
            continue;
        bool jeu = ! jeuSeul;
        for (const auto& q : m.cibles)
            jeu = jeu || q.but < live::nbJeu;
        if (jeu)
            l.add (juce::String::fromUTF8 (m.nom));
    }
    return l.joinIntoString (", ");
}

juce::String PluginProcessor::Pont::texteBuild() const
{
    if (! p.buildActif())
        return {};
    const int e = p.etapeBuild.load();
    return "Build " + juce::String (e + 1) + "/" + juce::String (nbEtapes) + juce::String::fromUTF8 (" · ") + juce::String::fromUTF8 (nomEtape (p.cheminBuild.load(), e));
}

//==============================================================================
// Memoires : le pattern est range par le sequenceur, le kit ici, au meme rang (fil des messages)

void PluginProcessor::Pont::memoireRangee (int i, bool avecSons)
{
    if (! avecSons)
        return;
    const auto t = p.texteDuKit();
    MacrosLive v {};
    for (size_t k = 0; k < v.size(); ++k)
        v[k] = p.pLive[k]->load();
    const juce::ScopedLock l (p.verrou);
    p.memoiresSons[i] = t;
    p.memoiresMacros[i] = v;
}

void PluginProcessor::Pont::memoireVidee (int i)
{
    const juce::ScopedLock l (p.verrou);
    p.memoiresSons.erase (i);
    p.memoiresMacros.erase (i);
}

void PluginProcessor::Pont::banqueRetiree (int banque, int)
{
    const juce::ScopedLock l (p.verrou);
    std::map<int, juce::String> m;
    for (auto& [i, t] : p.memoiresSons)
        if (i / 16 != banque)
            m[i / 16 > banque ? i - 16 : i] = std::move (t);
    p.memoiresSons = std::move (m);
    std::map<int, MacrosLive> n;
    for (const auto& [i, v] : p.memoiresMacros)
        if (i / 16 != banque)
            n[i / 16 > banque ? i - 16 : i] = v;
    p.memoiresMacros = std::move (n);
}

/** Le kit prepare s'en va : ses samples restent en vie jusqu'a ce que l'audio soit passe a un kit envoye apres. Verrou pris. */
void PluginProcessor::lacherPret()
{
    if (modelePret != nullptr)
        for (const auto& e : modelePret->extra)
            if (e.audio != nullptr)
                retires.push_back ({ e.audio, generation + 1 });
    modelePret.reset();
}

bool PluginProcessor::Pont::memoirePrete (int i)
{
    const int portee = p.porteeMemoire.load();
    juce::String texte;
    const bool idee = i == SeqProcessor::caseIdee;
    if (! idee && p.seq->memoireArmee() == SeqProcessor::caseIdee && ! p.porteesLive.empty())
        p.porteesLive.pop_back(); // l'idee qui attendait ne tombera pas : Avant ne la cherche plus
    if (idee)
        texte = p.kitPropose;
    else if (portee != pPattern)
    {
        const juce::ScopedLock l (p.verrou);
        if (const auto it = p.memoiresSons.find (i); it != p.memoiresSons.end())
            texte = it->second;
    }
    auto x = texte.isNotEmpty() ? juce::parseXML (texte) : nullptr;
    p.memoirePreparee = p.macrosPreparees = -1;
    Prets q;
    if (! idee && p.rappelMacros.load())
    {
        const juce::ScopedLock l (p.verrou);
        if (const auto it = p.memoiresMacros.find (i); it != p.memoiresMacros.end())
        {
            q.macrosLive = p.macrosPretes = it->second;
            q.memoireLive = p.macrosPreparees = i;
        }
    }
    if (x != nullptr)
    {
        // Tout est lu et charge maintenant ; l'audio n'aura qu'a changer de kit au bon echantillon
        auto m = std::make_unique<Modele> (p.modele());
        const auto avant = m->r;
        m->depuisXml (*x);
        for (int k = 0; k < nbPistes; ++k) // les sorties vont avec le projet
            m->r.pistes[(size_t) k].sortie = avant.pistes[(size_t) k].sortie;
        auto lire = [&] (int piste, const char* s, float defaut) {
            const auto v = (float) x->getDoubleAttribute (id (piste, s), defaut);
            return std::isfinite (v) ? v : defaut;
        };
        for (int k = 0; k < nbPistes; ++k)
        {
            for (int j = 0; j < nbMacros; ++j)
                q.macros[(size_t) k][(size_t) j] = juce::jlimit (0.0f, 1.0f, lire (k, ("m" + juce::String (j + 1)).toRawUTF8(), neutreMacro (j) * 100.0f) * 0.01f);
            q.niveau[(size_t) k] = juce::jlimit (-60.0f, 12.0f, lire (k, "niveau", 0.0f));
            q.pan[(size_t) k] = juce::jlimit (-1.0f, 1.0f, lire (k, "pan", 0.0f) * 0.01f);
            q.delai[(size_t) k] = juce::jlimit (0.0f, 1.0f, lire (k, "delai", 0.0f) * 0.01f);
            q.reverb[(size_t) k] = juce::jlimit (0.0f, 1.0f, lire (k, "reverb", 0.0f) * 0.01f);
        }
        q.taille = juce::jlimit (0.0f, 1.0f, (float) x->getDoubleAttribute ("reverb_taille", 55.0) * 0.01f);
        q.ton = juce::jlimit (0.0f, 1.0f, (float) x->getDoubleAttribute ("reverb_ton", 22.0) * 0.01f);
        const juce::ScopedLock l (p.verrou);
        q.memoire = i;
        q.kit.r = m->r;
        q.kit.generation = ++p.generation;
        for (int k = 0; k < nbPistes; ++k)
            if (const auto& s = m->extra[(size_t) k].audio; s != nullptr)
                q.kit.s[(size_t) k] = s->vue();
        p.lacherPret();
        p.modelePret = std::move (m);
        p.photoPrete = std::move (x);
        p.memoirePreparee = i;
    }
    {
        const juce::SpinLock::ScopedLockType l (p.verrouAudio);
        p.prets = q;
        ++p.versionPrets;
    }
    return idee || portee != pSons;
}

void PluginProcessor::Pont::memoireAppliquee (int i)
{
    const auto numero = p.numeroBascule.load();
    p.kitPropose.clear();
    if (p.macrosPreparees == i && i >= 0)
    {
        for (int k = 0; k < live::nbLive; ++k)
            if (const auto* r = live::raccourci (k); r != nullptr && r->sequences)
                continue; // il fait partie du pattern : la memoire du sequenceur s'en occupe
            else if (auto* q = p.apvts.getParameter (idLive (k)))
                if (const float v = q->convertTo0to1 (p.macrosPretes[(size_t) k]); ! juce::exactlyEqual (v, q->getValue()))
                    q->setValueNotifyingHost (v);
        p.macrosPreparees = -1;
        const juce::SpinLock::ScopedLockType l (p.verrouAudio); // appliquees a l'arret : l'audio ne doit pas les rejouer plus tard
        p.prets.memoireLive = -1;
        ++p.versionPrets;
    }
    if (p.memoirePreparee != i || p.modelePret == nullptr)
    {
        p.sonsPoses.store (numero, std::memory_order_release);
        return;
    }
    p.memoirePreparee = -1;
    {
        // Appliquee a l'arret : l'audio ne doit pas la rejouer plus tard
        const juce::SpinLock::ScopedLockType l (p.verrouAudio);
        p.prets.memoire = -1;
        ++p.versionPrets;
    }
    p.modifier ([this] (Modele& m) { m = *p.modelePret; });
    p.poserPhoto (*p.photoPrete);
    {
        const juce::ScopedLock l (p.verrou);
        p.lacherPret();
    }
    p.photoPrete.reset();
    p.sonsPoses.store (numero, std::memory_order_release);
}

//==============================================================================
// Pistes, vues depuis la grille du sequenceur (fil des messages)

juce::String PluginProcessor::Pont::nomPiste (int v) const
{
    const juce::ScopedLock l (p.verrou);
    if (v < 0 || v >= nbPistes || p.kit.r.pistes[(size_t) v].active == 0)
        return fr ("(libre)");
    return fr (droz::kit::info (p.kit.r.pistes[(size_t) v].son).nom); // le nom du son est ecrit dessous
}

void PluginProcessor::Pont::choisirSon (int v, int son)
{
    if (v < 0 || v >= nbPistes || son < 0 || son >= droz::kit::nbSons)
        return;
    const auto s = (droz::kit::Son) son;
    const auto& depart = usine::sonDeDepart (s);
    const auto ici = p.modele().r.pistes[(size_t) v];
    if (ici.active == 0)
        return p.ajouterPiste (v, s, droz::kit::groupeParDefaut (s), depart);
    p.modifier ([&] (Modele& m) {
        auto& q = m.r.pistes[(size_t) v];
        const auto avant = q.son;
        q.son = s;
        accorderHats (m.r, v, avant);
        q.note = droz::kit::info (s).note;
        q.groupe = droz::kit::groupeParDefaut (s);
        auto& g = m.r.groupes[q.groupe];
        if (g.actif == 0)
        {
            g.actif = 1;
            g.couleur = q.groupe;
            droz::kit::copierNom (g.nom, droz::kit::nomGroupe (q.groupe));
        }
    });
    if (ici.machine != depart.machine) // un clap ne se tire pas d'une snare : il prend un son a lui
        p.chargerSon (v, depart);
}

void PluginProcessor::Pont::choisirGroupe (int v, int groupe)
{
    if (v < 0 || v >= nbPistes || groupe < -1 || groupe >= droz::kit::maxGroupes)
        return;
    p.modifier ([=] (Modele& m) {
        auto& q = m.r.pistes[(size_t) v];
        q.groupe = groupe < 0 ? droz::kit::groupeParDefaut (q.son) : (uint8_t) groupe;
        auto& g = m.r.groupes[q.groupe];
        if (g.actif == 0)
        {
            g.actif = 1;
            g.couleur = q.groupe;
            droz::kit::copierNom (g.nom, droz::kit::nomGroupe (q.groupe));
        }
    });
}

void PluginProcessor::Pont::changerGroupe (int g, const droz::kit::Groupe& groupe)
{
    if (g >= 0 && g < droz::kit::maxGroupes)
        p.modifier ([=] (Modele& m) { m.r.groupes[(size_t) g] = groupe; });
}

void PluginProcessor::Pont::ajouterPiste()
{
    const auto m = p.modele();
    for (int i = 0; i < nbPistes; ++i)
        if (m.r.pistes[(size_t) i].active == 0)
            return p.ajouterPiste (i, droz::kit::Son::conga, droz::kit::gPercs1, usine::sonDeDepart (droz::kit::Son::conga));
}

void PluginProcessor::Pont::retirerPiste (int v)
{
    if (p.modele().nbActives() > 1)
        p.retirerPiste (v);
}

static const char* const reglagesCopies[] = { "m1", "m2", "m3", "m4", "m5", "m6", "m7", "m8", "m9", "m10", "m11", "m12", "niveau", "pan", "delai", "reverb" };

bool PluginProcessor::Pont::copiePossible (int de, int vers) const
{
    const juce::ScopedLock l (p.verrou);
    return de >= 0 && de < nbPistes && vers >= 0 && vers < nbPistes && p.kit.r.pistes[(size_t) de].active != 0 && ! p.kit.extra[(size_t) vers].cadenas;
}

void PluginProcessor::Pont::copierSon (int de, int vers)
{
    p.modifier ([=] (Modele& m) {
        const auto ici = m.r.pistes[(size_t) vers];
        auto& q = m.r.pistes[(size_t) vers];
        q = m.r.pistes[(size_t) de];
        q.sortie = ici.sortie;
        if (ici.active != 0)
            q.note = ici.note; // deux pistes ne partagent pas une note
        else
            q.note = noteLibre (m.r, vers, q.note);
        for (int j = 0; j < nbPistes; ++j) // elle coupe ce que son modele coupe
            if (auto& c = m.r.pistes[(size_t) j].coupePistes; j != vers)
                c = (uint16_t) (j != de && (c >> de & 1) != 0 ? c | (1u << vers) : c & ~(1u << vers));
        q.coupePistes = (uint16_t) (q.coupePistes & ~(1u << vers));
        if (q.varianteDe == vers)
            q.varianteDe = -1;
        m.extra[(size_t) vers] = m.extra[(size_t) de];
        m.extra[(size_t) vers].cadenas = false;
        m.relierVariantes();
    });
    for (const char* s : reglagesCopies)
        if (auto *a = p.parametre (de, s), *b = p.parametre (vers, s); a != nullptr && b != nullptr)
            b->setValueNotifyingHost (a->getValue());
}

void PluginProcessor::Pont::copier (int de, int vers, int marque)
{
    static_assert (std::size (reglagesCopies) == (size_t) nbReglages);
    std::erase_if (copies, [marque] (const Copie& c) { return c.marque >= marque; });
    if (copies.size() >= 16)
        copies.erase (copies.begin());
    Copie c { marque, de, p.garder (vers), {}, 0, false };
    const auto m = p.modele();
    for (int j = 0; j < nbPistes; ++j)
        c.coupees |= (m.r.pistes[(size_t) j].coupePistes >> vers & 1u) << j;
    for (size_t i = 0; i < c.reglages.size(); ++i)
        if (auto* q = p.parametre (vers, reglagesCopies[i]))
            c.reglages[i] = q->getValue();
    copies.push_back (std::move (c));
    copierSon (de, vers);
}

void PluginProcessor::Pont::copieDefaite (int marque)
{
    for (auto& c : copies)
        if (c.marque == marque && ! c.defaite)
        {
            c.defaite = true;
            p.rendre (c.avant);
            p.modifier ([&c] (Modele& m) {
                for (int j = 0; j < nbPistes; ++j)
                    if (auto& x = m.r.pistes[(size_t) j].coupePistes; j != c.avant.piste)
                        x = (uint16_t) ((c.coupees >> j & 1) != 0 ? x | (1u << c.avant.piste) : x & ~(1u << c.avant.piste));
            });
            for (size_t i = 0; i < c.reglages.size(); ++i)
                if (auto* q = p.parametre (c.avant.piste, reglagesCopies[i]))
                    q->setValueNotifyingHost (c.reglages[i]);
        }
}

void PluginProcessor::Pont::copieRefaite (int marque)
{
    for (auto& c : copies)
        if (c.marque == marque && c.defaite)
        {
            c.defaite = false;
            copierSon (c.de, c.avant.piste);
        }
}
