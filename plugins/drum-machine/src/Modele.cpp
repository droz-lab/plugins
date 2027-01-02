#include "Modele.h"
#include "Matieres.h"

#include <map>
#include <mutex>
#include <vector>

namespace ddm
{
namespace
{
struct Coups { std::mutex verrou; std::vector<std::pair<juce::String, SamplePtr>> l; };
Coups& coups() { static Coups c; return c; }
} // namespace

SamplePtr CoupsYoy::trouver (const juce::String& yoy)
{
    auto& c = coups();
    const std::lock_guard<std::mutex> g (c.verrou);
    for (auto i = c.l.begin(); i != c.l.end(); ++i)
        if (i->first == yoy)
        {
            std::rotate (i, i + 1, c.l.end()); // le dernier servi part en dernier
            return c.l.back().second;
        }
    return nullptr;
}

void CoupsYoy::garder (const juce::String& yoy, const SamplePtr& a)
{
    if (yoy.isEmpty() || a == nullptr || trouver (yoy) != nullptr)
        return;
    auto& c = coups();
    const std::lock_guard<std::mutex> g (c.verrou);
    if (c.l.size() >= 64)
        c.l.erase (c.l.begin());
    c.l.emplace_back (yoy, a);
}

void CoupsYoy::vider()
{
    auto& c = coups();
    const std::lock_guard<std::mutex> g (c.verrou);
    c.l.clear();
}

SamplePtr lireSample (const juce::File& f, bool rogner)
{
    if (! f.existsAsFile())
        return nullptr;
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    const std::unique_ptr<juce::AudioFormatReader> lecteur (formats.createReaderFor (f));
    if (lecteur == nullptr || lecteur->sampleRate < 8000.0 || lecteur->sampleRate > 400000.0 || lecteur->lengthInSamples < 2 || lecteur->numChannels < 1)
        return nullptr;
    int n = (int) std::min<juce::int64> (lecteur->lengthInSamples, (juce::int64) (secondesSample * lecteur->sampleRate));
    auto s = std::make_shared<Sample>();
    s->frequence = lecteur->sampleRate;
    s->audio.setSize (juce::jmin (2, (int) lecteur->numChannels), n);
    if (! lecteur->read (&s->audio, 0, n, 0, true, true))
        return nullptr;
    for (int c = 0; c < s->audio.getNumChannels(); ++c)
    {
        auto* x = s->audio.getWritePointer (c);
        for (int i = 0; i < n; ++i)
            if (! std::isfinite (x[i]))
                x[i] = 0.0f;
    }
    // Le silence du debut s'en va : le coup tombe sur le temps
    const float seuil = s->audio.getMagnitude (0, n) * 0.001f;
    int silence = 0;
    for (bool muet = rogner && seuil > 0.0f; muet && silence < n - 2;)
    {
        for (int c = 0; c < s->audio.getNumChannels(); ++c)
            muet = muet && std::abs (s->audio.getSample (c, silence)) < seuil;
        silence += muet ? 1 : 0;
    }
    if (silence > 0)
    {
        juce::AudioBuffer<float> reste (s->audio.getNumChannels(), n - silence);
        for (int c = 0; c < reste.getNumChannels(); ++c)
            reste.copyFrom (c, 0, s->audio, c, silence, n - silence);
        s->audio = std::move (reste);
    }
    n -= silence;
    for (int c = 0; c < s->audio.getNumChannels(); ++c)
    {
        auto* x = s->audio.getWritePointer (c);
        const int fondu = juce::jmin (64, n); // un fichier coupe net ne claque pas
        for (int i = 0; i < fondu; ++i)
            x[n - 1 - i] *= (float) i / (float) fondu;
    }
    return s;
}

namespace
{
juce::String nombre (float x) { return juce::String (x, 5); }

juce::String ecrireCourbe (const Courbe& c)
{
    juce::StringArray t;
    for (int i = 0; i < c.n; ++i)
        t.add (nombre (c.p[(size_t) i].x) + " " + nombre (c.p[(size_t) i].y) + " " + nombre (c.p[(size_t) i].courbure));
    return t.joinIntoString (";");
}

float nombre (const juce::String& t, float defaut, float a, float b)
{
    const auto v = t.getFloatValue();
    return std::isfinite (v) ? juce::jlimit (a, b, v) : defaut;
}

void lireCourbe (const juce::String& t, Courbe& c)
{
    Courbe r;
    for (const auto& m : juce::StringArray::fromTokens (t, ";", {}))
    {
        const auto v = juce::StringArray::fromTokens (m, " ", {});
        if (v.size() != 3 || r.n >= Courbe::maxPoints)
            continue;
        r.p[(size_t) r.n++] = { nombre (v[0], 0.0f, 0.0f, 1.0f), nombre (v[1], 0.0f, 0.0f, 1.0f), nombre (v[2], 0.0f, -1.0f, 1.0f) };
    }
    if (r.n < 2)
        return;
    r.ranger();
    c = r;
}

float reel (const juce::XmlElement& x, const char* cle, float defaut, float a, float b)
{
    const auto v = (float) x.getDoubleAttribute (cle, defaut);
    return std::isfinite (v) ? juce::jlimit (a, b, v) : defaut;
}
int entier (const juce::XmlElement& x, const char* cle, int defaut, int a, int b) { return juce::jlimit (a, b, x.getIntAttribute (cle, defaut)); }

const char* cleCouche[nbCouches] = { "sub", "corps", "click", "matiere" };

/** Un hat ouvert : ferme par le hat ferme et le hat pedale du kit, en plus des pistes dites. */
void fermerHatOuvert (Reglages& r, size_t piste, uint32_t aussi)
{
    auto& p = r.pistes[piste];
    for (size_t j = 0; j < nbPistes; ++j)
        if (j != piste && r.pistes[j].active != 0 && p.son == droz::kit::Son::hatOuvert
            && (r.pistes[j].son == droz::kit::Son::hatFerme || r.pistes[j].son == droz::kit::Son::hatPedale))
            aussi |= 1u << j;
    p.coupePistes = (uint16_t) (aussi & ~(1u << piste));
}
} // namespace

uint8_t noteLibre (const Reglages& r, int piste, int note) noexcept
{
    const auto prise = [&] (int n) {
        for (int j = 0; j < nbPistes; ++j)
            if (j != piste && r.pistes[(size_t) j].active != 0 && r.pistes[(size_t) j].note == n)
                return true;
        return false;
    };
    for (int essai = 60; prise (note) && essai < 100; ++essai)
        note = essai;
    return (uint8_t) note;
}

void accorderHats (Reglages& r, int piste, droz::kit::Son avant) noexcept
{
    using droz::kit::Son;
    const auto coupe = [] (Son s) { return s == Son::hatFerme || s == Son::hatPedale; };
    const auto i = (size_t) piste;
    const auto son = r.pistes[i].son;
    if (son == Son::hatOuvert && avant != Son::hatOuvert)
        fermerHatOuvert (r, i, r.pistes[i].coupePistes);
    if (coupe (son) != coupe (avant))
        for (size_t j = 0; j < nbPistes; ++j)
            if (j != i && r.pistes[j].active != 0 && r.pistes[j].son == Son::hatOuvert)
                r.pistes[j].coupePistes = (uint16_t) (coupe (son) ? r.pistes[j].coupePistes | (1u << i) : r.pistes[j].coupePistes & ~(1u << i));
}

float poidsSon (const Piste& p, const Macros& m, const juce::String& cle, const Piste* mere, const Macros* mMere)
{
    static juce::CriticalSection verrou;
    static std::map<juce::String, float> connus;
    const auto c = cle + "/" + droz::kit::info (p.son).id;
    const juce::ScopedLock l (verrou);
    if (const auto it = connus.find (c); it != connus.end())
        return it->second;
    Piste q = p;
    usine::peser (q, m, mere, mMere);
    return connus[c] = q.trimDb;
}

float envoiReverb (droz::kit::Son s, float force) noexcept
{
    using S = droz::kit::Son;
    float f = 0.7f;
    switch ((int) s)
    {
        case (int) S::kick: case (int) S::kickFantome: return 0.0f;
        case (int) S::snare: case (int) S::clap: case (int) S::glitch: f = 1.0f; break;
        case (int) S::rim: f = 0.85f; break;
        case (int) S::snareFantome: case (int) S::crash: case (int) S::peau: f = 0.55f; break;
        case (int) S::hatFerme: case (int) S::hatPedale: case (int) S::hatOuvert: case (int) S::ride: f = 0.25f; break;
        case (int) S::shaker: case (int) S::cabasa: case (int) S::tambourin: case (int) S::tom: case (int) S::tomBasse: case (int) S::tomAigu: f = 0.4f; break;
        default: break;
    }
    return std::sqrt (std::clamp (force * f, 0.0f, 1.0f));
}

float envoiDelai (droz::kit::Son s, float force) noexcept
{
    using S = droz::kit::Son;
    float f = 0.5f;
    switch ((int) s)
    {
        case (int) S::kick: case (int) S::kickFantome: case (int) S::crash: case (int) S::ride: case (int) S::hatPedale: case (int) S::hatOuvert: case (int) S::tomBasse: return 0.0f;
        case (int) S::rim: case (int) S::glitch: f = 1.0f; break;
        case (int) S::snare: case (int) S::snareFantome: case (int) S::hatFerme: case (int) S::peau: f = 0.25f; break;
        default: break;
    }
    return std::sqrt (std::clamp (force * f, 0.0f, 1.0f));
}

KitPret preparerKit (const usine::Kit& k)
{
    KitPret q;
    droz::kit::Kit depart;
    droz::kit::groupesDeDepart (depart);
    q.r.groupes = depart.groupes;
    for (int i = 0; i < nbPistes; ++i)
    {
        const auto* s = usine::trouverSon (k.sons[i]);
        if (s == nullptr)
            continue;
        auto& p = q.r.pistes[(size_t) i];
        p.son = usine::roleSon (i, s);
        q.macros[(size_t) i] = usine::poserSon (p, *s, false);
        for (int j = 0; j < i; ++j) // deux pistes du meme son : la seconde prend une note libre
            if (q.r.pistes[(size_t) j].active != 0 && q.r.pistes[(size_t) j].note == p.note)
            {
                static constexpr uint8_t libres[] = { 62, 64, 65, 66, 68, 71, 72, 73, 74, 77, 78, 79, 82, 83, 84 };
                for (uint8_t n : libres)
                {
                    bool prise = false;
                    for (int l = 0; l < i; ++l)
                        prise = prise || (q.r.pistes[(size_t) l].active != 0 && q.r.pistes[(size_t) l].note == n);
                    if (! prise) { p.note = n; break; }
                }
            }
        p.elan = usine::elanDuKit (k.id, i);
        q.niveaux[(size_t) i] = k.niveaux[i];
        q.reverbs[(size_t) i] = envoiReverb (p.son, k.reverb);
        q.delais[(size_t) i] = envoiDelai (p.son, k.delai);
    }
    auto lier = [&q] (int piste, int origine, Machine m) {
        auto& p = q.r.pistes[(size_t) piste];
        if (p.active != 0 && p.machine == m && q.r.pistes[(size_t) origine].active != 0)
            p.varianteDe = (int8_t) origine;
    };
    lier (1, 0, Machine::kickFantome);
    lier (3, 2, Machine::snareFantome);
    lier (12, 2, Machine::snareFantome);
    if (q.r.pistes[6].active != 0 && q.r.pistes[4].active != 0)
        fermerHatOuvert (q.r, 6, 1u << 4);
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& p = q.r.pistes[(size_t) i];
        if (p.active == 0)
            continue;
        const int m = p.varianteDe;
        const juce::String cle = juce::String (k.sons[i]) + (m >= 0 ? "+" + juce::String (k.sons[m]) : juce::String());
        p.trimDb = poidsSon (p, q.macros[(size_t) i], cle, m >= 0 ? &q.r.pistes[(size_t) m] : nullptr, m >= 0 ? &q.macros[(size_t) m] : nullptr);
    }
    return q;
}

const usine::Kit& kitDeDepart() { return usine::kits().front(); }
const KitPret& kitDeDepartPret()
{
    static const KitPret k = preparerKit (kitDeDepart());
    return k;
}

std::unique_ptr<juce::XmlElement> Modele::pisteVersXml (const Piste& p, const Extra& e)
{
    auto x = std::make_unique<juce::XmlElement> ("PISTE");
    x->setAttribute ("nom", juce::String::fromUTF8 (p.nom));
    x->setAttribute ("son", droz::kit::info (p.son).id);
    x->setAttribute ("machine", info (p.machine).id);
    x->setAttribute ("variante", (int) p.variante);
    x->setAttribute ("groupe", (int) p.groupe);
    x->setAttribute ("role", (int) p.role);
    x->setAttribute ("note", (int) p.note);
    x->setAttribute ("de", (int) p.varianteDe);
    x->setAttribute ("coupee_par_pistes", (int) p.coupePistes);
    x->setAttribute ("sortie", (int) p.sortie);
    x->setAttribute ("poids", nombre (p.trimDb));
    x->setAttribute ("usine", e.son);
    juce::StringArray m;
    for (float v : e.macros)
        m.add (nombre (v));
    x->setAttribute ("origine", m.joinIntoString (" "));
    if (e.sample.isNotEmpty())
    {
        x->setAttribute ("sample", e.sample);
        if (e.yoy.isNotEmpty())
            x->setAttribute ("snare_yoy", e.yoy);
        x->setAttribute ("s_rogne", e.rogne ? 1 : 0);
        x->setAttribute ("s_niveau", nombre (p.sample.niveauDb));
        x->setAttribute ("s_decalage", nombre (p.sample.decalageMs));
        x->setAttribute ("s_tons", nombre (p.sample.demiTons));
        x->setAttribute ("s_synthese", nombre (p.sample.synthese));
        x->setAttribute ("s_inverse", (int) p.sample.inverse);
    }
    if (p.elan.type != 0)
    {
        auto* a = x->createNewChildElement ("ELAN");
        a->setAttribute ("type", (int) p.elan.type);
        a->setAttribute ("longueur", (int) p.elan.longueur);
        a->setAttribute ("coups", (int) p.elan.coups);
        a->setAttribute ("note", (int) p.elan.note);
        a->setAttribute ("niveau", nombre (p.elan.niveauDb));
        a->setAttribute ("timbre", nombre (p.elan.timbre));
        a->setAttribute ("creux", nombre (p.elan.creuxMs));
        a->setAttribute ("presence", nombre (p.elan.presence));
    }
    if (p.machine == Machine::kick)
    {
        auto* k = x->createNewChildElement ("KICK");
        k->setAttribute ("hauteur", ecrireCourbe (p.kick.hauteur));
        k->setAttribute ("volume", ecrireCourbe (p.kick.volume));
        k->setAttribute ("etendue", nombre (p.kick.etendue));
        juce::StringArray h;
        for (float v : p.kick.harmoniques)
            h.add (nombre (v));
        k->setAttribute ("harmoniques", h.joinIntoString (" "));
        for (int c = 0; c < nbCouches; ++c)
        {
            const auto& q = p.kick.couches[(size_t) c];
            k->setAttribute (cleCouche[c], nombre (q.decalageMs) + " " + nombre (q.phase) + " " + nombre (q.niveauDb) + " " + juce::String ((int) q.muette));
        }
        k->setAttribute ("type_click", (int) p.kick.typeClick);
        k->setAttribute ("type_drive", (int) p.kick.typeDrive);
        k->setAttribute ("passe_bas", nombre (p.kick.passeBas));
        k->setAttribute ("passe_haut", nombre (p.kick.passeHaut));
        k->setAttribute ("resonance", nombre (p.kick.resonance));
        k->setAttribute ("plafond", nombre (p.kick.plafondDb));
        k->setAttribute ("tonalite", (int) p.kick.suitTonalite);
    }
    return x;
}

void Modele::pisteDepuisXml (const juce::XmlElement& x, Piste& p, Extra& e, bool avecPlace, const std::array<Extra, nbPistes>* connus)
{
    p.active = 1;
    for (int i = 0; i < nbMachines; ++i)
        if (x.getStringAttribute ("machine") == info ((Machine) i).id)
            p.machine = (Machine) i;
    p.variante = (uint8_t) entier (x, "variante", 0, 0, nbVariantes (p.machine) - 1);
    droz::kit::copierNom (p.nom, x.getStringAttribute ("nom", "Son").toRawUTF8());
    if (avecPlace)
    {
        for (int i = 0; i < droz::kit::nbSons; ++i)
            if (x.getStringAttribute ("son") == droz::kit::info ((droz::kit::Son) i).id)
                p.son = (droz::kit::Son) i;
        p.groupe = (uint8_t) entier (x, "groupe", 0, 0, droz::kit::maxGroupes - 1);
        p.role = (droz::kit::Role) entier (x, "role", 0, 0, 6);
        p.note = (uint8_t) entier (x, "note", 36, 0, 127);
        p.varianteDe = (int8_t) entier (x, "de", -1, -1, nbPistes - 1);
        p.coupePistes = (uint16_t) entier (x, "coupee_par_pistes", 0, 0, 0xffff);
        if (const int seule = entier (x, "coupee_par", -1, -1, nbPistes - 1); seule >= 0 && ! x.hasAttribute ("coupee_par_pistes")) // avant la 0.9 : une seule
            p.coupePistes = (uint16_t) (1u << seule);
        p.sortie = (uint8_t) entier (x, "sortie", 0, 0, nbSortiesSeparees);
    }
    p.trimDb = reel (x, "poids", 0.0f, -40.0f, 30.0f);
    e.son = x.getStringAttribute ("usine");
    const auto m = juce::StringArray::fromTokens (x.getStringAttribute ("origine"), " ", {});
    for (int i = 0; i < nbMacros; ++i)
        e.macros[(size_t) i] = i < m.size() ? nombre (m[i], 0.5f, 0.0f, 1.0f) : i < nbBase ? 0.5f : neutreMacro (i);
    p.sample.niveauDb = reel (x, "s_niveau", -6.0f, -60.0f, 12.0f);
    p.sample.decalageMs = reel (x, "s_decalage", 0.0f, -10.0f, 30.0f);
    p.sample.demiTons = reel (x, "s_tons", 0.0f, -24.0f, 24.0f);
    p.sample.synthese = reel (x, "s_synthese", 1.0f, 0.0f, 1.0f);
    p.sample.inverse = (uint8_t) entier (x, "s_inverse", 0, 0, 1);
    e.sample = x.getStringAttribute ("sample");
    e.yoy = e.sample.isNotEmpty() ? x.getStringAttribute ("snare_yoy") : juce::String();
    e.rogne = e.sample.isEmpty() || x.getIntAttribute ("s_rogne", 0) != 0;
    e.audio = nullptr;
    if (connus != nullptr && e.sample.isNotEmpty())
        for (const auto& c : *connus)
            if (c.audio != nullptr && c.sample == e.sample && c.rogne == e.rogne)
                e.audio = c.audio;
    if (e.audio == nullptr && e.yoy.isNotEmpty())
        e.audio = CoupsYoy::trouver (e.yoy);
    if (const auto* matiere = matieres::lire (e.sample))
        e.audio = matieres::son (*matiere);
    if (e.audio == nullptr && e.sample.isNotEmpty() && juce::File::isAbsolutePath (e.sample))
    {
        e.audio = lireSample (juce::File (e.sample), e.rogne);
        CoupsYoy::garder (e.yoy, e.audio);
    }

    if (avecPlace)
        p.elan = {}; // un son seul laisse l'elan de la piste, comme un son d'usine
    if (const auto* a = x.getChildByName ("ELAN"); a != nullptr && avecPlace)
    {
        p.elan.type = (uint8_t) entier (*a, "type", 0, 0, (int) TypeElan::nb - 1);
        p.elan.longueur = (uint8_t) entier (*a, "longueur", 4, 0, nbLongueursElan - 1);
        p.elan.coups = (uint8_t) entier (*a, "coups", 2, 1, 6);
        p.elan.note = (uint8_t) entier (*a, "note", 255, 0, 255);
        if (p.elan.note > 127)
            p.elan.note = 255;
        p.elan.niveauDb = reel (*a, "niveau", -6.0f, -30.0f, 6.0f);
        p.elan.timbre = reel (*a, "timbre", 0.5f, 0.0f, 1.0f);
        p.elan.creuxMs = reel (*a, "creux", 10.0f, 0.0f, 80.0f);
        p.elan.presence = reel (*a, "presence", 0.25f, 0.0f, 1.0f);
    }

    p.kick = Kick {};
    if (const auto* k = x.getChildByName ("KICK"))
    {
        lireCourbe (k->getStringAttribute ("hauteur"), p.kick.hauteur);
        lireCourbe (k->getStringAttribute ("volume"), p.kick.volume);
        p.kick.etendue = reel (*k, "etendue", 46.0f, 0.0f, 72.0f);
        const auto h = juce::StringArray::fromTokens (k->getStringAttribute ("harmoniques"), " ", {});
        for (int i = 0; i < (int) p.kick.harmoniques.size() && i < h.size(); ++i)
            p.kick.harmoniques[(size_t) i] = nombre (h[i], 0.0f, 0.0f, 1.0f);
        for (int c = 0; c < nbCouches; ++c)
        {
            const auto v = juce::StringArray::fromTokens (k->getStringAttribute (cleCouche[c]), " ", {});
            if (v.size() != 4)
                continue;
            auto& q = p.kick.couches[(size_t) c];
            q.decalageMs = nombre (v[0], 0.0f, -10.0f, 30.0f);
            q.phase = nombre (v[1], 0.0f, -180.0f, 180.0f);
            q.niveauDb = nombre (v[2], 0.0f, -60.0f, 12.0f);
            q.muette = v[3].getIntValue() != 0 ? 1 : 0;
        }
        p.kick.typeClick = (uint8_t) entier (*k, "type_click", 0, 0, 3);
        p.kick.typeDrive = (uint8_t) entier (*k, "type_drive", 0, 0, (int) Drive::nb - 1);
        p.kick.passeBas = reel (*k, "passe_bas", 20000.0f, 60.0f, 20000.0f);
        p.kick.passeHaut = reel (*k, "passe_haut", 20.0f, 10.0f, 1000.0f);
        p.kick.resonance = reel (*k, "resonance", 0.0f, 0.0f, 1.0f);
        p.kick.plafondDb = reel (*k, "plafond", 0.0f, -18.0f, 0.0f);
        p.kick.suitTonalite = (uint8_t) entier (*k, "tonalite", 0, 0, 1);
    }
}

void Modele::relierVariantes() noexcept
{
    for (int i = 0; i < nbPistes; ++i)
    {
        auto& p = r.pistes[(size_t) i];
        const bool kick = p.machine == Machine::kickFantome;
        if (p.active == 0 || (! kick && p.machine != Machine::snareFantome))
        {
            p.varianteDe = -1;
            continue;
        }
        const auto voulue = kick ? Machine::kick : Machine::snare;
        if (const auto* m = mere (i); m != nullptr && m->machine == voulue)
            continue;
        p.varianteDe = -1;
        for (int j = 0; j < nbPistes && p.varianteDe < 0; ++j)
            if (j != i && r.pistes[(size_t) j].active != 0 && r.pistes[(size_t) j].machine == voulue)
                p.varianteDe = (int8_t) j;
    }
}

bool Modele::sampleSeul (int i) const noexcept
{
    const auto& p = r.pistes[(size_t) i];
    if (extra[(size_t) i].sample.isEmpty())
        return false;
    if (p.machine != Machine::kick)
        return p.sample.synthese <= 0.0f;
    const auto& c = p.kick.couches;
    return c[(size_t) Couche::sub].muette != 0 && c[(size_t) Couche::corps].muette != 0 && c[(size_t) Couche::click].muette != 0;
}

namespace
{
/** Pose la synthese qui attend derriere un sample, eteinte. Rend ses macros. */
Macros habiller (Piste& p, const SamplePret& s)
{
    const auto tonalite = p.kick.suitTonalite;
    auto m = usine::poserSon (p, *s.proche, true);
    droz::kit::copierNom (p.nom, s.nom.toRawUTF8());
    p.sample.niveauDb = 0.0f;
    p.sample.synthese = 0.0f;
    if (s.proche->machine == Machine::kick)
    {
        p.kick.suitTonalite = tonalite;
        for (auto c : { Couche::sub, Couche::corps, Couche::click })
            p.kick.couches[(size_t) c].muette = 1;
        // Le sample sort tel quel : ni saturation ni filtre du kick d'usine
        p.kick.typeDrive = 0;
        p.kick.plafondDb = 0.0f;
        p.kick.passeBas = 20000.0f;
        p.kick.passeHaut = 20.0f;
        m[5] = 0.0f;
    }
    return m;
}
} // namespace

SamplePret preparerAudio (SamplePtr audio, Machine famille, const timbre::Empreinte& e, const juce::String& chemin, const juce::String& nom)
{
    const juce::ScopedNoDenormals sansDenormaux;
    SamplePret r;
    r.chemin = chemin;
    r.nom = nom;
    // Un fantome suit une autre piste : un sample, non
    const auto machine = famille == Machine::kickFantome ? Machine::kick : famille == Machine::snareFantome ? Machine::snare : famille;
    float mieux = 1.0e9f;
    for (const auto& q : timbre::carte())
        if (const float d = timbre::distance (e, q.e); q.son->machine == machine && d < mieux)
        {
            mieux = d;
            r.proche = q.son;
        }
    if (r.proche == nullptr || audio == nullptr)
        return r;
    r.audio = std::move (audio);
    Piste p;
    const auto m = habiller (p, r);
    r.pesee = usine::mesurerPoids (p, m, nullptr, nullptr, r.audio->vue());
    return r;
}

SamplePret preparerSample (const SampleChoisi& s)
{
    auto r = preparerAudio (lireSample (s.fichier), s.famille, s.e, s.fichier.getFullPathName(), s.nom);
    r.taille = s.fichier.getSize();
    r.date = s.fichier.getLastModificationTime().toMilliseconds();
    return r;
}

bool Modele::poserSample (int i, const SamplePret& s, Macros& m)
{
    if (i < 0 || i >= nbPistes || s.audio == nullptr || s.proche == nullptr)
        return false;
    auto& p = r.pistes[(size_t) i];
    auto& e = extra[(size_t) i];
    m = habiller (p, s);
    const bool ferme = e.cadenas;
    e = {};
    e.cadenas = ferme;
    e.sample = s.chemin;
    e.audio = s.audio;
    e.macros = m;
    relierVariantes();
    p.trimDb = usine::trimPour (p.son, p.machine, s.pesee);
    return true;
}

std::array<int, nbPistes> Modele::cases() const
{
    constexpr int nbColonnes = nbPistes / 2;
    std::array<int, nbPistes> c;
    c.fill (-1);
    std::vector<int> reste; // par groupe, puis par numero
    for (int g = 0; g < droz::kit::maxGroupes; ++g)
        for (int i = 0; i < nbPistes; ++i)
            if (r.pistes[(size_t) i].active != 0 && r.pistes[(size_t) i].groupe == g)
                reste.push_back (i);
    std::erase_if (reste, [&] (int i) {
        const int q = places[(size_t) i];
        if (q < 0 || q >= nbPistes || c[(size_t) q] >= 0)
            return false;
        c[(size_t) q] = i;
        return true;
    });
    const auto son = [this] (int i) { return r.pistes[(size_t) i].son; };
    using S = droz::kit::Son;
    // Qui va sous qui, du plus evident au moins evident
    static constexpr std::pair<S, S> sous[] = {
        { S::kickFantome, S::kick }, { S::snareFantome, S::snare }, { S::rim, S::clap }, { S::rim, S::snare }, { S::clap, S::snare }, { S::hatPedale, S::hatFerme },
        { S::shaker, S::hatOuvert }, { S::cabasa, S::hatOuvert }, { S::tambourin, S::hatOuvert }, { S::hatOuvert, S::hatFerme }, { S::cabasa, S::shaker }, { S::tambourin, S::shaker },
        { S::crash, S::ride }, { S::clocheRide, S::ride }, { S::tomBasse, S::tom }, { S::tom, S::tomAigu }, { S::peau, S::conga }, { S::triangle, S::cloche }, { S::clave, S::woodblock },
    };
    if (std::any_of (c.begin(), c.end(), [] (int i) { return i >= 0; }))
    {
        // Rangement fait a la main : une piste arrivee depuis va sous la sienne, sinon dans la premiere case libre
        for (int i : reste)
        {
            int ou = -1;
            for (const auto& [bas, haut] : sous)
                for (int k = 0; k < nbColonnes && ou < 0; ++k)
                    if (son (i) == bas && c[(size_t) k] >= 0 && son (c[(size_t) k]) == haut && c[(size_t) (k + nbColonnes)] < 0)
                        ou = k + nbColonnes;
            for (int k = 0; k < nbPistes && ou < 0; ++k)
                if (c[(size_t) k] < 0)
                    ou = k;
            c[(size_t) ou] = i;
        }
        return c;
    }
    struct Colonne { int haut, bas; };
    std::vector<Colonne> cols;
    for (int i : reste)
        cols.push_back ({ i, -1 });
    const auto unir = [&cols] (size_t haut, size_t bas) {
        cols[haut].bas = cols[bas].haut;
        cols.erase (cols.begin() + (std::ptrdiff_t) bas);
    };
    const auto paire = [&] (auto&& va) { // la premiere paire de pistes encore seules qui convient
        for (size_t a = 0; a < cols.size(); ++a)
            for (size_t b = 0; b < cols.size(); ++b)
                if (a != b && cols[a].bas < 0 && cols[b].bas < 0 && va (cols[a].haut, cols[b].haut))
                {
                    unir (a, b);
                    return true;
                }
        return false;
    };
    while (paire ([this] (int a, int b) { return r.pistes[(size_t) b].varianteDe == a && r.pistes[(size_t) a].varianteDe < 0; })) {}
    for (const auto& [bas, haut] : sous)
        while (paire ([&, b1 = bas, h1 = haut] (int a, int b) { return son (a) == h1 && son (b) == b1; })) {}
    while ((int) cols.size() > nbColonnes
           && (paire ([this] (int a, int b) { return a < b && r.pistes[(size_t) a].groupe == r.pistes[(size_t) b].groupe; }) || paire ([] (int, int) { return true; }))) {}
    for (size_t k = 0; k < cols.size() && k < (size_t) nbColonnes; ++k)
    {
        c[k] = cols[k].haut;
        c[k + (size_t) nbColonnes] = cols[k].bas;
    }
    return c;
}

void Modele::echangerCases (int a, int b)
{
    if (a < 0 || b < 0 || a >= nbPistes || b >= nbPistes)
        return;
    auto c = cases();
    std::swap (c[(size_t) a], c[(size_t) b]);
    places = sansPlaces();
    for (int k = 0; k < nbPistes; ++k)
        if (c[(size_t) k] >= 0)
            places[(size_t) c[(size_t) k]] = (int8_t) k;
}

std::unique_ptr<juce::XmlElement> Modele::versXml() const
{
    auto x = std::make_unique<juce::XmlElement> ("KIT");
    x->setAttribute ("version", 1);
    x->setAttribute ("id", kit);
    x->setAttribute ("nom", nomKit);
    for (int g = 0; g < droz::kit::maxGroupes; ++g)
    {
        const auto& q = r.groupes[(size_t) g];
        if (q.actif == 0)
            continue;
        auto* e = x->createNewChildElement ("GROUPE");
        e->setAttribute ("numero", g);
        e->setAttribute ("nom", juce::String::fromUTF8 (q.nom));
        e->setAttribute ("couleur", (int) q.couleur);
    }
    for (int i = 0; i < nbPistes; ++i)
        if (r.pistes[(size_t) i].active != 0)
        {
            auto e = pisteVersXml (r.pistes[(size_t) i], extra[(size_t) i]);
            e->setAttribute ("numero", i);
            if (places[(size_t) i] >= 0)
                e->setAttribute ("place", (int) places[(size_t) i]);
            if (extra[(size_t) i].cadenas)
                e->setAttribute ("cadenas", 1);
            x->addChildElement (e.release());
        }
    return x;
}

void Modele::depuisXml (const juce::XmlElement& x)
{
    Modele m;
    m.kit = x.getStringAttribute ("id");
    m.nomKit = x.getStringAttribute ("nom", "Kit");
    for (const auto* e : x.getChildWithTagNameIterator ("GROUPE"))
    {
        auto& g = m.r.groupes[(size_t) entier (*e, "numero", 0, 0, droz::kit::maxGroupes - 1)];
        g.actif = 1;
        g.couleur = (uint8_t) entier (*e, "couleur", 0, 0, 7);
        droz::kit::copierNom (g.nom, e->getStringAttribute ("nom", "Groupe").toRawUTF8());
    }
    for (const auto* e : x.getChildWithTagNameIterator ("PISTE"))
    {
        const auto i = (size_t) entier (*e, "numero", 0, 0, nbPistes - 1);
        pisteDepuisXml (*e, m.r.pistes[i], m.extra[i], true, &extra);
        m.extra[i].cadenas = e->getBoolAttribute ("cadenas");
        m.places[i] = (int8_t) entier (*e, "place", -1, -1, nbPistes - 1);
    }
    for (const auto* e : x.getChildWithTagNameIterator ("PISTE")) // avant la 0.9, la pedale fermait aussi le hat ouvert sans le dire
        if (const auto i = (size_t) entier (*e, "numero", 0, 0, nbPistes - 1); ! e->hasAttribute ("coupee_par_pistes") && m.r.pistes[i].coupePistes != 0)
            fermerHatOuvert (m.r, i, m.r.pistes[i].coupePistes);
    for (auto& p : m.r.pistes) // une piste a toujours un groupe qui existe
        if (p.active != 0 && m.r.groupes[p.groupe].actif == 0)
        {
            auto& g = m.r.groupes[p.groupe];
            g.actif = 1;
            g.couleur = p.groupe;
            droz::kit::copierNom (g.nom, droz::kit::nomGroupe (p.groupe));
        }
    *this = std::move (m);
}
} // namespace ddm
