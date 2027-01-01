// Banc d'essai : l'hote. Un Compost chef qui joue tous les roles, huit Humus (un par role), un transport.
// Les deux plugins sont ceux du depot, compiles tels quels (src/ sans la fenetre) : ce fichier joue le role de Live.
#include "Processeurs.h"

#include <cmath>
#include <cstring>
#include <emscripten/emscripten.h>
#include <memory>

namespace banc
{
void avancerFils();
void avancerMinuteries (double ms);
}

namespace
{
constexpr int nbVoix = 8, bloc = 128;
// Dans l'ordre des roles de Compost (idsPortees) : le canal ou Compost les joue, et le role de Humus.
struct Voix { const char* id; const char* nom; int canal; humus::Role role; };
constexpr Voix lesVoix[nbVoix] = {
    { "basse", "Basse", 1, humus::Role::basse },
    { "accords", "Accords", 2, humus::Role::accords },
    { "arpege", "Arpège", 3, humus::Role::arpege },
    { "melodie", "Mélodie", 4, humus::Role::melodie },
    { "batterie", "Batterie", 10, humus::Role::batterie },
    { "nappe", "Nappe", 5, humus::Role::nappe },
    { "contrechant", "Contrechant", 6, humus::Role::contrechant },
    { "fx", "FX", 8, humus::Role::fx },
};

struct Transport final : juce::AudioPlayHead
{
    double bpm = 120.0, ppq = 0.0;
    int num = 4, den = 4;
    bool lecture = false;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        const double mesure = 4.0 * num / den;
        p.setBpm (bpm);
        p.setTimeSignature (TimeSignature { num, den });
        p.setPpqPosition (ppq);
        p.setPpqPositionOfLastBarStart (std::floor (ppq / mesure) * mesure);
        p.setBarCount ((juce::int64) std::floor (ppq / mesure));
        p.setIsPlaying (lecture);
        return p;
    }
};

struct Banc
{
    double frequence = 48000.0;
    Transport transport;
    std::unique_ptr<CompostProcesseur> compost;
    std::unique_ptr<HumusProcesseur> humus[nbVoix];
    juce::AudioBuffer<float> muetCompost { 2, bloc }, son { 2, bloc };
    juce::MidiBuffer midi, parVoix[nbVoix];
    float gain[nbVoix], gainCourant[nbVoix], crete[nbVoix] {};
    int notes[nbVoix] {};
    std::vector<float> sortie;
    unsigned solo = ~0u; // une voix absente n'est pas calculee du tout (mesures d'un seul son)
    std::vector<float> pistes; // une voix par piste (mesurer.js) ; vide : la page n'en a pas besoin
    juce::String texte; // la derniere reponse, lue par le JavaScript
    juce::StringArray journal; // notes et controleurs jouees, pour les essais
    bool noter = false;
};
std::unique_ptr<Banc> b;

const char* repondre (const juce::var& v)
{
    b->texte = juce::JSON::toString (v, true);
    return b->texte.toRawUTF8();
}

juce::AudioProcessorValueTreeState& reglages (int qui) { return qui < 0 ? b->compost->apvts : b->humus[qui]->apvts; }

juce::var decrire (juce::RangedAudioParameter& p)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("id", p.getParameterID());
    o->setProperty ("nom", p.getName (64));
    o->setProperty ("v", p.getValue());
    o->setProperty ("defaut", p.getDefaultValue());
    o->setProperty ("texte", p.getCurrentValueAsText());
    o->setProperty ("unite", p.getLabel());
    if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (&p))
        o->setProperty ("choix", juce::var (c->choices));
    else if (p.isDiscrete())
        o->setProperty ("crans", p.getNumSteps());
    return juce::var (o);
}

// Rend a une voix le son qu'elle a charge, sans ce que la page a bouge. poserSon repose le son avec son Espace et son
// Mouvement, mais ni les autres macros ni le volume : on les remet a part.
void remettreSon (int voix)
{
    for (auto* p : b->humus[voix]->getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (r->getParameterID().startsWith ("m_") || r->getParameterID() == "volume")
                r->setValueNotifyingHost (r->getDefaultValue());
    if (const int rang = b->humus[voix]->sonVoulu(); rang >= 0)
        b->humus[voix]->poserSon (rang);
}

// Ce que font les fils et les minuteries dans un vrai hote pendant `ms` millisecondes de son.
void vivre (double ms)
{
    banc::avancerMinuteries (ms);
    banc::avancerFils();
}
}

extern "C"
{
EMSCRIPTEN_KEEPALIVE void banc_creer (double frequence)
{
    juce::MessageManager::getInstance(); // ce fil est le fil de message
    b.reset();
    b = std::make_unique<Banc>();
    b->frequence = frequence;
    b->compost = std::make_unique<CompostProcesseur>();
    b->compost->setPlayHead (&b->transport);
    if (auto* p = b->compost->apvts.getParameter ("sortie"))
        p->setValueNotifyingHost (1.0f); // Tous les roles
    b->compost->setPlayConfigDetails (0, 2, frequence, bloc);
    b->compost->prepareToPlay (frequence, bloc);
    for (int i = 0; i < nbVoix; ++i)
    {
        b->gain[i] = b->gainCourant[i] = 1.0f;
        auto& h = b->humus[i] = std::make_unique<HumusProcesseur>();
        h->setPlayHead (&b->transport);
        auto* role = h->apvts.getParameter ("role");
        role->setValueNotifyingHost (role->convertTo0to1 ((float) (int) lesVoix[i].role));
        h->setPlayConfigDetails (0, 2, frequence, bloc);
        h->prepareToPlay (frequence, bloc);
    }
    for (int i = 0; i < 20; ++i)
        vivre (30.0);
}

EMSCRIPTEN_KEEPALIVE float* banc_tampon (int echantillons)
{
    b->sortie.assign ((size_t) echantillons * 2, 0.0f);
    return b->sortie.data();
}

/** Range aussi chaque voix a part a chaque banc_rendre : voix 0 gauche, voix 0 droite, voix 1 gauche... Apres banc_tampon. */
EMSCRIPTEN_KEEPALIVE float* banc_pistes()
{
    b->pistes.assign (b->sortie.size() * nbVoix, 0.0f);
    return b->pistes.data();
}

/** Calcule la suite : `echantillons` (multiple de 128) dans le tampon, le canal gauche puis le droit. */
EMSCRIPTEN_KEEPALIVE void banc_rendre (int echantillons)
{
    auto& s = b->sortie;
    std::fill (s.begin(), s.end(), 0.0f);
    float* const gauche = s.data();
    float* const droite = s.data() + echantillons;
    std::fill (std::begin (b->crete), std::end (b->crete), 0.0f);
    for (int debut = 0; debut + bloc <= echantillons; debut += bloc)
    {
        b->midi.clear();
        b->compost->processBlock (b->muetCompost, b->midi);
        for (auto& m : b->parVoix)
            m.clear();
        for (const auto meta : b->midi)
        {
            const auto m = meta.getMessage();
            for (int i = 0; i < nbVoix; ++i)
                if (m.getChannel() == lesVoix[i].canal)
                {
                    b->parVoix[i].addEvent (m, meta.samplePosition);
                    if (m.isNoteOn())
                        ++b->notes[i];
                }
            if (b->noter)
                b->journal.add (juce::String (b->transport.ppq + meta.samplePosition * b->transport.bpm / (60.0 * b->frequence), 3) + " c"
                                + juce::String (m.getChannel()) + " " + m.getDescription());
        }
        for (int i = 0; i < nbVoix; ++i)
        {
            if ((b->solo & (1u << i)) == 0)
                continue;
            b->son.clear();
            b->humus[i]->processBlock (b->son, b->parVoix[i]);
            // Couper ou isoler une voix : le synthe continue, seul son niveau de sortie glisse (10 ms).
            const float pas = 1.0f / (0.01f * (float) b->frequence);
            const float* g = b->son.getReadPointer (0);
            const float* d = b->son.getReadPointer (1);
            for (int k = 0; k < bloc; ++k)
            {
                auto& c = b->gainCourant[i];
                c = b->gain[i] > c ? juce::jmin (b->gain[i], c + pas) : juce::jmax (b->gain[i], c - pas);
                gauche[debut + k] += g[k] * c;
                droite[debut + k] += d[k] * c;
                b->crete[i] = juce::jmax (b->crete[i], std::abs (g[k] * c), std::abs (d[k] * c));
                if (! b->pistes.empty())
                {
                    float* const piste = b->pistes.data() + (size_t) (2 * i * echantillons + debut + k);
                    piste[0] = g[k] * c;
                    piste[echantillons] = d[k] * c;
                }
            }
        }
        if (b->transport.lecture)
            b->transport.ppq += bloc * b->transport.bpm / (60.0 * b->frequence);
        vivre (1000.0 * bloc / b->frequence);
    }
}

EMSCRIPTEN_KEEPALIVE void banc_lecture (int oui, int auDebut)
{
    b->transport.lecture = oui != 0;
    if (auDebut)
        b->transport.ppq = 0.0;
}
EMSCRIPTEN_KEEPALIVE void banc_tempo (double bpm) { b->transport.bpm = juce::jlimit (20.0, 400.0, bpm); }
/** Ne calcule que les voix de ce masque (bit 0 = voix 0) ; -1 : toutes. Une mesure sur un son va huit fois plus vite. A poser lecture arretee. */
EMSCRIPTEN_KEEPALIVE void banc_solo (int masque) { b->solo = (unsigned) masque; }
EMSCRIPTEN_KEEPALIVE void banc_gain (int voix, float g) { b->gain[voix] = g; }

/** Pose un preset de la banque sur tout le morceau (voix = -1) ou sur une seule voix, comme les menus de Compost. */
EMSCRIPTEN_KEEPALIVE const char* banc_preset (int voix, int indice)
{
    // Avant, pas apres : Compost n'envoie rien a Humus quand le son demande est deja le bon.
    for (int i = 0; i < nbVoix; ++i)
        if (voix < 0 || voix == i)
            remettreSon (i);
    juce::String erreur;
    if (voix < 0)
    {
        if (b->compost->poserPrincipal (indice, erreur))
        {
            const auto& p = CompostProcesseur::banquePrincipale()[(size_t) indice];
            b->transport.bpm = p.tempo; // dans Live, c'est la personne qui regle le tempo conseille
            b->transport.num = p.mesure.upToFirstOccurrenceOf ("/", false, false).getIntValue();
            b->transport.den = p.mesure.fromFirstOccurrenceOf ("/", false, false).getIntValue();
        }
    }
    else
        b->compost->poserPrincipalVoix (voix, indice, erreur);
    b->texte = erreur;
    return b->texte.toRawUTF8();
}

EMSCRIPTEN_KEEPALIVE void banc_rendre_son (int voix)
{
    remettreSon (voix);
}

EMSCRIPTEN_KEEPALIVE const char* banc_catalogue()
{
    juce::Array<juce::var> presets, familles, voix;
    for (const auto& p : CompostProcesseur::banquePrincipale())
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("id", p.id);
        o->setProperty ("nom", p.nom);
        o->setProperty ("famille", p.famille);
        o->setProperty ("tempo", p.tempo);
        o->setProperty ("mesure", p.mesure);
        o->setProperty ("numero", p.numero);
        presets.add (juce::var (o));
    }
    for (const auto& f : CompostProcesseur::famillesPrincipales())
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("id", f.id);
        o->setProperty ("nom", f.nom);
        familles.add (juce::var (o));
    }
    for (const auto& v : lesVoix)
    {
        auto* o = new juce::DynamicObject();
        o->setProperty ("id", v.id);
        o->setProperty ("nom", juce::String::fromUTF8 (v.nom));
        voix.add (juce::var (o));
    }
    auto* o = new juce::DynamicObject();
    o->setProperty ("presets", presets);
    o->setProperty ("familles", familles);
    o->setProperty ("voix", voix);
    return repondre (juce::var (o));
}

/** Tous les reglages d'un plugin : -1 Compost, 0 a 7 le Humus d'une voix. */
EMSCRIPTEN_KEEPALIVE const char* banc_reglages (int qui)
{
    juce::Array<juce::var> liste;
    for (auto* p : (qui < 0 ? static_cast<juce::AudioProcessor&> (*b->compost) : *b->humus[qui]).getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
            liste.add (decrire (*r));
    return repondre (liste);
}

EMSCRIPTEN_KEEPALIVE const char* banc_regler (int qui, const char* id, float valeur)
{
    if (auto* p = reglages (qui).getParameter (juce::String::fromUTF8 (id)))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, valeur));
        p->endChangeGesture();
        return repondre (decrire (*p));
    }
    return "null";
}

/** L'etat d'un plugin tel qu'un hote l'enregistre dans un projet, en base64 (-1 Compost, 0 a 7 le Humus d'une voix) :
    plugins/compost/m4l/fabriquer_set.py en fait le Set Live pret a jouer. */
EMSCRIPTEN_KEEPALIVE const char* banc_enregistrer (int qui)
{
    juce::MemoryBlock m;
    (qui < 0 ? static_cast<juce::AudioProcessor&> (*b->compost) : *b->humus[qui]).getStateInformation (m);
    b->texte = juce::Base64::toBase64 (m.getData(), m.getSize());
    return b->texte.toRawUTF8();
}

/** Ce que la page montre pendant la lecture. */
EMSCRIPTEN_KEEPALIVE const char* banc_etat()
{
    b->compost->rafraichirTableAffichee(); // ce que la fenetre de Compost fait a chaque image
    auto* o = new juce::DynamicObject();
    o->setProperty ("ppq", b->transport.ppq);
    o->setProperty ("bpm", b->transport.bpm);
    o->setProperty ("num", b->transport.num);
    o->setProperty ("den", b->transport.den);
    o->setProperty ("lecture", b->transport.lecture);
    o->setProperty ("grille", b->compost->grilleTexte());
    o->setProperty ("preset", b->compost->principalCourant());
    juce::Array<juce::var> voix;
    for (int i = 0; i < nbVoix; ++i)
    {
        auto* v = new juce::DynamicObject();
        const int rang = b->humus[i]->sonVoulu();
        v->setProperty ("son", rang >= 0 ? juce::String::fromUTF8 (humus::sonsDUsine()[(size_t) rang].nom) : juce::String());
        v->setProperty ("sonId", rang >= 0 ? juce::String (humus::sonsDUsine()[(size_t) rang].id) : juce::String());
        v->setProperty ("modifie", b->humus[i]->sonModifie());
        v->setProperty ("jeu", b->compost->texteMenuVoix (i));
        v->setProperty ("preset", b->compost->principalDeVoix (i));
        auto* muet = b->compost->apvts.getParameter (juce::String ("muet_") + lesVoix[i].id);
        v->setProperty ("muet", muet != nullptr && muet->getValue() > 0.5f);
        v->setProperty ("crete", b->crete[i]);
        v->setProperty ("notes", b->notes[i]);
        voix.add (juce::var (v));
    }
    o->setProperty ("voix", voix);
    return repondre (juce::var (o));
}

/** Pour les essais : commence (1) ou rend et vide (0) la liste des messages MIDI joues par Compost. */
EMSCRIPTEN_KEEPALIVE const char* banc_journal (int noter)
{
    b->noter = noter != 0;
    b->texte = b->journal.joinIntoString ("\n");
    b->journal.clear();
    return b->texte.toRawUTF8();
}
}
