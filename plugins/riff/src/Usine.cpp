#include "Usine.h"

#include "moteur/Algos.h"

namespace riff::usine
{
namespace
{
juce::String u (const char* s) { return juce::String::fromUTF8 (s); }
}

// type : 0 Analog, 1 FM, 2 Wavetable, 3 String, 4 Mallet. filter : 0 Ladder, 1 Diode, 2 Scream, 3 Vowel. sat : 0 Tube, 1 Diode, 2 Fuzz, 3 Fold.
// `level` est regle par `DrozRiff_plugin_tests niveaux` : tous les sons arrivent a la meme force.
const std::vector<Son>& sons()
{
    static const std::vector<Son> l {
        // Acid : plein et chaud d'abord, le mordant ensuite
        { "Acid velours", "type=0 wave=0.08 sub=0.35 length=0.8 filter=0 cut=4.4 res=0.72 env=2.3 decay=0.22 accent=0.5 glide=0.05 sat_type=0 drive=0.42 warmth=0.55 keep_low=0.6 keep_attack=0.2 comp_type=0 comp_force=0.45 level=-1.5" },
        { "Acid braise", "type=0 wave=0.18 sub=0.3 length=0.8 filter=1 cut=4.3 res=0.74 env=2.7 decay=0.18 accent=0.6 glide=0.05 sat_type=1 drive=0.55 warmth=0.5 keep_low=0.6 keep_attack=0.25 comp_type=1 comp_force=0.55 level=-7.5" },
        { "Acid caoutchouc", "type=0 wave=0.5 sub=0.25 length=0.6 filter=0 cut=4.2 res=0.8 env=2.4 decay=0.12 accent=0.55 glide=0.07 sat_type=0 drive=0.5 warmth=0.45 keep_low=0.5 comp_type=1 comp_force=0.5 level=-6.5" },
        { "Acid hurlant", "type=0 wave=0.04 sub=0.3 length=0.8 filter=2 cut=4.4 res=0.78 env=2.5 decay=0.2 accent=0.7 glide=0.04 sat_type=2 drive=0.5 warmth=0.55 keep_low=0.7 keep_attack=0.3 comp_type=2 comp_force=0.55 level=-4.5" },
        { "Acid large", "type=0 wave=0.1 sub=0.5 unison=3 detune=0.22 length=1 filter=1 cut=4.7 res=0.62 env=2.5 decay=0.24 accent=0.5 glide=0.05 sat_type=3 drive=0.4 warmth=0.4 keep_low=0.75 comp_type=1 comp_force=0.6 level=-7.5" },
        // Lourds
        { "Mur saturé", "type=0 wave=0.25 sub=0.5 unison=3 detune=0.3 length=1 filter=0 cut=5 res=0.4 env=1.8 decay=0.3 accent=0.5 sat_type=2 drive=0.62 warmth=0.55 keep_low=0.6 keep_attack=0.4 eq2=1 eq2_f1=320 eq2_g1=-3 eq2_f2=1800 eq2_g2=2 comp_type=2 comp_force=0.65 sidechain=0.3 level=-7.5" },
        { "Basse qui plie", "type=0 wave=0.45 sub=0.6 length=0.7 filter=0 cut=4.6 res=0.35 env=1.6 decay=0.25 accent=0.4 sat_type=3 drive=0.5 warmth=0.6 keep_low=0.8 keep_attack=0.3 comp_type=1 comp_force=0.5 level=-6" },
        { "Reese sourde", "type=0 wave=0.02 sub=0.45 unison=5 detune=0.42 length=1.4 filter=0 cut=4.5 res=0.15 env=0.5 decay=0.4 accent=0.3 sat_type=0 drive=0.45 warmth=0.6 keep_low=0.8 comp_type=0 comp_force=0.4 level=-7" },
        // Wavetable
        { "Voix de machine", "type=2 table=1 position=0.3 warp=0.1 unison=1 length=0.5 filter=0 cut=6.6 res=0.2 env=1.2 decay=0.2 accent=0.4 sat_type=1 drive=0.35 warmth=0.45 comp_type=1 comp_force=0.4 level=-6.5" },
        { "Robot large", "type=2 table=1 position=0.62 warp=0.25 unison=5 detune=0.25 length=0.7 filter=3 cut=5.8 res=0.45 env=1 decay=0.25 accent=0.4 sat_type=2 drive=0.35 warmth=0.5 comp_type=2 comp_force=0.5 level=-9" },
        { "Verre numérique", "type=2 voix=1 table=2 position=0.4 warp=0 unison=3 detune=0.15 length=0.4 filter=0 cut=6.4 res=0.1 env=1 decay=0.16 accent=0.4 sat_type=0 drive=0.15 warmth=0.5 comp_type=0 comp_force=0.25 level=-5.5" },
        // FM
        { "FM ronde", "type=1 fm_type=0 ratio=2 amount=1.6 fm_decay=0.12 length=0.3 filter=0 cut=6.6 res=0.15 env=0.8 decay=0.12 sat_type=0 drive=0.2 warmth=0.45 comp_type=0 comp_force=0.2 level=-8.5" },
        { "FM métal", "type=1 fm_type=2 ratio=3.51 amount=1.9 fm_decay=0.09 length=0.25 filter=0 cut=6.2 res=0.2 env=1 decay=0.1 sat_type=0 drive=0.22 warmth=0.5 comp_type=1 comp_force=0.3 level=-10.5" },
        { "Cloche mate", "type=1 fm_type=1 ratio=2 amount=1.3 fm_decay=0.3 length=0.7 filter=0 cut=6.1 res=0.08 env=0.8 decay=0.3 sat_type=0 drive=0.1 warmth=0.55 comp_type=0 comp_force=0.2 level=-11" },
        { "Orgue sale", "type=1 fm_type=0 ratio=1 amount=1.1 feedback=0.5 fm_decay=0.5 length=0.5 filter=0 cut=6 res=0.15 env=0.8 decay=0.3 sat_type=1 drive=0.35 warmth=0.5 comp_type=1 comp_force=0.4 level=-11" },
        // Accords
        { "Stab électrique", "type=1 fm_type=0 ratio=1 amount=1.5 fm_decay=0.25 length=0.5 filter=0 cut=6 res=0.12 env=0.9 decay=0.3 sat_type=0 drive=0.35 warmth=0.55 comp_type=0 comp_force=0.4 level=-11" },
        { "Stab soie", "type=0 voix=1 wave=0.02 sub=0.1 unison=3 detune=0.28 length=0.3 filter=0 cut=4.9 res=0.28 env=1.8 decay=0.18 accent=0.4 sat_type=0 drive=0.25 warmth=0.55 comp_type=0 comp_force=0.35 level=-5" },
        { "Stab brume", "type=2 voix=1 table=0 position=0.55 unison=5 detune=0.3 length=0.55 filter=0 cut=5.1 res=0.2 env=1.2 decay=0.35 accent=0.3 sat_type=0 drive=0.2 warmth=0.6 comp_type=0 comp_force=0.35 level=-8" },
        // Cordes
        { "Guitare étouffée", "type=3 corde=0 finger=0.65 pick=0.6 mute=0.62 body=0.4 snap=0 length=0.25 filter=0 cut=6.8 res=0.1 env=0.6 decay=0.12 sat_type=0 drive=0.35 warmth=0.45 keep_attack=0.4 comp_type=1 comp_force=0.45 level=-8" },
        { "Guitare saturée", "type=3 corde=0 finger=0.75 pick=0.65 mute=0.15 body=0.3 snap=0.1 length=1.1 filter=0 cut=7 res=0.1 env=0.4 decay=0.3 sat_type=2 drive=0.62 warmth=0.6 keep_low=0.4 keep_attack=0.3 eq1=1 eq1_low=110 comp_type=1 comp_force=0.6 level=-12.5" },
        { "Cello pizz", "type=3 corde=3 finger=0.3 pick=0.35 mute=0.15 body=0.65 snap=0.05 section=0.1 length=0.8 filter=0 cut=7.6 res=0.05 env=0.4 decay=0.3 sat_type=0 drive=0.1 warmth=0.35 keep_attack=0.6 comp_type=0 comp_force=0.25 level=-9.7" },
        { "Violon pizz", "type=3 corde=1 finger=0.35 pick=0.4 mute=0.1 body=0.6 section=0.15 length=0.5 filter=0 cut=7.8 res=0.05 env=0.4 decay=0.2 sat_type=0 drive=0.08 warmth=0.4 keep_attack=0.6 comp_type=0 comp_force=0.2 level=-5.5" },
        { "Pupitre pizz", "type=3 corde=2 finger=0.3 pick=0.35 mute=0.1 body=0.6 section=0.7 length=0.6 filter=0 cut=7.4 res=0.05 env=0.4 decay=0.3 sat_type=0 drive=0.08 warmth=0.4 keep_attack=0.6 comp_type=0 comp_force=0.25 level=-9.2" },
        // Lames
        { "Balafon", "type=4 matiere=0 hardness=0.42 ring=0.3 tone=0.5 tube=0.55 length=0.5 filter=0 cut=7.2 res=0.05 env=0.5 decay=0.12 sat_type=0 drive=0.22 warmth=0.45 keep_attack=0.5 comp_type=0 comp_force=0.3 level=-11" },
        { "Bois sec", "type=4 matiere=0 hardness=0.6 ring=0.12 tone=0.6 tube=0.1 length=0.2 filter=0 cut=7 res=0.1 env=0.5 decay=0.1 sat_type=1 drive=0.2 warmth=0.45 keep_attack=0.5 comp_type=1 comp_force=0.3 level=-8" },
        { "Métal lointain", "type=4 matiere=1 hardness=0.35 ring=0.55 tone=0.35 tube=0.35 length=1 filter=0 cut=6.6 res=0.05 env=0.4 decay=0.3 sat_type=0 drive=0.08 warmth=0.6 comp_type=0 comp_force=0.2 level=-13.5" },
        { "Gouttes de verre", "type=4 matiere=2 hardness=0.4 ring=0.35 tone=0.4 tube=0 length=0.6 filter=0 cut=6.9 res=0.05 env=0.4 decay=0.2 sat_type=0 drive=0.06 warmth=0.55 comp_type=0 comp_force=0.2 level=-12" },
    };
    return l;
}

const std::vector<Chaine>& effets()
{
    static const std::vector<Chaine> l {
        { "Petite salle", "reverb_on=1 reverb_decay=1.1 reverb_size=0.3 reverb_predelay=8 reverb_damping=5500 reverb_send1=0.1 reverb_send2=0.14" },
        { "Sec et large", "reverb_on=0 stereo=1 stereo_type=0 stereo_width=0.55 stereo_mix=0.55" },
        { "Profondeur", "reverb_on=1 reverb_decay=3.2 reverb_size=0.65 reverb_predelay=28 reverb_damping=4200 reverb_lowcut=260 reverb_duck=0.45 reverb_send1=0.16 reverb_send2=0.26" },
        { "Dub", "delay=1 delay_mode=1 delay_time=12 delay_feedback=0.55 delay_tone=-0.45 delay_age=0.55 delay_duck=0.35 delay_send1=0.3 delay_send2=0.12 reverb_on=1 reverb_type=1 reverb_decay=2.6 reverb_damping=3800 reverb_lowcut=300 reverb_send1=0.18 reverb_send2=0.16" },
        { "Écho discret", "delay=1 delay_mode=1 delay_time=10 delay_feedback=0.32 delay_tone=-0.3 delay_age=0.3 delay_duck=0.55 delay_send1=0.06 delay_send2=0.2 reverb_on=1 reverb_decay=1.6 reverb_send1=0.08 reverb_send2=0.14" },
        { "Ampli", "conv=1 conv_type=0 conv_size=0.5 conv_tone=0.5 conv_mix=0.6 reverb_on=1 reverb_decay=0.9 reverb_size=0.25 reverb_send1=0.06 reverb_send2=0.08" },
        { "Petit haut-parleur", "conv=1 conv_type=1 conv_size=0.4 conv_tone=0.45 conv_mix=0.7 lofi=1 lofi_type=0 lofi_drive=0.3 lofi_wow=0.3 lofi_mix=0.8 reverb_on=1 reverb_type=1 reverb_decay=1.4 reverb_send1=0.08 reverb_send2=0.12" },
        { "Mur", "conv=1 conv_type=0 conv_size=0.6 conv_mix=0.5 stereo=1 stereo_type=2 stereo_width=0.45 stereo_mix=0.5 limiter=1 limiter_type=1 limiter_drive=0.3 limiter_mix=0.55 reverb_on=1 reverb_decay=0.7 reverb_size=0.25 reverb_send1=0.05 reverb_send2=0.05" },
        { "Serré", "limiter=1 limiter_type=0 limiter_drive=0.35 stereo=1 stereo_type=0 stereo_width=0.35 stereo_mix=0.45 reverb_on=1 reverb_decay=0.8 reverb_size=0.2 reverb_send1=0.04 reverb_send2=0.08" },
        { "Bande fatiguée", "lofi=1 lofi_type=0 lofi_drive=0.45 lofi_wow=0.45 lofi_mix=1 stereo=1 stereo_type=1 stereo_width=0.4 stereo_rate=0.2 stereo_mix=0.4 reverb_on=1 reverb_type=1 reverb_decay=2 reverb_send1=0.12 reverb_send2=0.18" },
        { "Tube de métal", "conv=1 conv_type=3 conv_size=0.55 conv_tone=0.4 conv_mix=0.35 reverb_on=1 reverb_decay=2.4 reverb_predelay=20 reverb_damping=4500 reverb_send1=0.14 reverb_send2=0.2" },
    };
    return l;
}

// Une courbe ou une evolution n'est la que si elle sert le riff : sans elle, le champ est vide. Meme chose pour les macros :
// celles de depart conviennent presque partout, un preset ne change que celle qui n'a pas de sens chez lui.
const std::vector<Preset>& presets()
{
    using F = Famille;
    static const std::vector<Preset> l {
        { "Deux horloges", "Imbriqué", "Deux boucles qui se décalent, deux sons ronds.", F::imbrique, 7, "FM ronde", "FM métal", "Petite salle", "evo_periode=3", "", 0.9f },
        { "Horloge de bois", "Imbriqué", "Bois et verre, l'un dans les trous de l'autre.", F::imbrique, 31, "Balafon", "Gouttes de verre", "Écho discret", "", "", 0.8f },
        { "Pizz imbriqué", "Imbriqué", "Cello et violon pincés, pensés comme un seul riff.", F::imbrique, 12, "Cello pizz", "Violon pizz", "Petite salle", "s2_octave=1", "", 0.4f },
        { "Mécanique douce", "Imbriqué", "Une voix de machine change de voyelle sous une cloche mate.", F::imbrique, 44, "Voix de machine", "Cloche mate", "Profondeur", "", "1,2,48:s1_position,-0.25,0.35", -1.8f },
        { "Acid velours", "Acid", "Rond et chaud, le filtre respire sur quatre mesures.", F::acid, 4, "Acid velours", nullptr, "Sec et large", "evo_periode=3", "1,0,64:s1_cut,-0.06,0.1", 2.1f },
        { "Acid braise", "Acid", "Plus de grain, des accents d'une autre longueur que la ligne.", F::acid, 21, "Acid braise", nullptr, "Serré", "accents=5", "", -4.0f },
        { "Acid large", "Acid", "Épais et stéréo, avec le grave au centre.", F::acid, 12, "Acid large", "Métal lointain", "Mur", "", "", -0.3f },
        { "Acid caoutchouc", "Acid", "Court, élastique, un peu de balancement.", F::acid, 9, "Acid caoutchouc", "Bois sec", "Petite salle", "swing=0.25 evo_periode=4", "", -0.4f },
        { "Acid hurlant", "Acid", "La résonance monte par vagues.", F::acid, 33, "Acid hurlant", nullptr, "Ampli", "", "1,1,128:s1_res,-0.2,0.08", -0.9f },
        { "Accords de soie", "Accords", "Deux accords, beaucoup d'air, une liaison quand elle se justifie.", F::accords, 2, "Stab soie", "FM ronde", "Profondeur", "", "", 1.8f },
        { "Accords électriques", "Accords", "Un piano électrique et un pupitre pincé.", F::accords, 12, "Stab électrique", "Pupitre pizz", "Petite salle", "", "", 5.7f },
        { "Dub techno", "Accords", "Un accord rare ; ce sont les échos qui vivent.", F::accords, 18, "Stab brume", "Métal lointain", "Dub", "air=2", "12,1,128:s1_cut,-0.07,0.07:delay_feedback,-0.1,0.12", 5.9f },
        { "Lourd et saturé", "Lourd", "Peu de notes, larges, avec le poids des silences.", F::lourd, 6, "Mur saturé", nullptr, "Mur", "s1_sidechain_de=1 s1_sidechain=0.5", "", 6.0f },
        { "Basse qui plie", "Lourd", "L'onde se replie pendant que la note tient.", F::lourd, 15, "Basse qui plie", "FM métal", "Serré", "", "1,3,16:s1_drive,-0.2,0.3", -3.4f },
        { "Robot", "Lourd", "Le filtre à voyelles parle.", F::lourd, 24, "Robot large", nullptr, "Ampli", "", "13,2,32,e:s1_cut,-0.15,0.2:s1_position,-0.3,0.3", 0.1f },
        { "Reese et cloche", "Lourd", "Une basse sourde, une cloche loin derrière.", F::lourd, 8, "Reese sourde", "Cloche mate", "Profondeur", "", "", 1.0f },
        { "Ostinato de verre", "Ostinato", "La cellule ne bouge pas, la basse change la couleur.", F::ostinato, 5, "Verre numérique", "Reese sourde", "Écho discret", "", "", -1.3f },
        { "Ostinato pincé", "Ostinato", "Un violon têtu sur un cello.", F::ostinato, 11, "Violon pizz", "Cello pizz", "Petite salle", "", "", 0.8f },
        { "Trois contre deux", "Polyrythmie", "Un balafon et un bois sec, on retient le rythme.", F::poly, 8, "Balafon", "Bois sec", "Petite salle", "evo_periode=3", "", 1.3f },
        { "Métal lointain", "Polyrythmie", "Des frappes de métal dans un grand espace.", F::poly, 19, "Métal lointain", "Balafon", "Tube de métal", "", "", -0.5f },
        { "Riff de rock", "Guitares", "La note étouffée sert d'ancre, les quintes la coupent.", F::rock, 3, "Guitare saturée", "Basse qui plie", "Ampli", "", "", -0.4f },
        { "Rock de machine", "Guitares", "Le même geste, joué par un synthé.", F::rock, 14, "Acid braise", nullptr, "Mur", "s1_length=0.35", "", 5.4f },
        { "Guitares afrobeat", "Guitares", "Une question, une réponse, et l'autre guitare dans les trous.", F::afro, 4, "Guitare étouffée", "Guitare étouffée", "Petite salle", "swing=0.15", "", 1.6f },
        { "Afro de bois", "Guitares", "Le dialogue afrobeat, guitare et balafon.", F::afro, 17, "Guitare étouffée", "Balafon", "Petit haut-parleur", "evo_periode=4", "", 3.3f },
        { "Mélodie pincée", "Mélodie", "Une phrase qui monte et redescend.", F::melodie, 9, "Cello pizz", "Gouttes de verre", "Profondeur", "", "", 1.6f },
        { "Petite cloche", "Mélodie", "Une cloche mate sur une bande fatiguée.", F::melodie, 23, "Cloche mate", nullptr, "Bande fatiguée", "", "", 0.0f },
        { "Orgue sale", "Mélodie", "Une ligne d'orgue avec du grain.", F::melodie, 30, "Orgue sale", nullptr, "Petit haut-parleur", "evo_periode=3", "", -0.4f },
    };
    return l;
}

int rangSon (const juce::String& nom)
{
    for (int i = 0; i < (int) sons().size(); ++i)
        if (u (sons()[(size_t) i].nom) == nom)
            return i;
    return -1;
}
int rangEffets (const juce::String& nom)
{
    for (int i = 0; i < (int) effets().size(); ++i)
        if (u (effets()[(size_t) i].nom) == nom)
            return i;
    return -1;
}

void lireSon (const juce::String& t, Valeurs& v, int seq)
{
    for (int p = sSource; p < finParSon; ++p)
        if (duSon (p))
            v[(size_t) parSon (seq, p)] = table()[(size_t) parSon (seq, p)].defaut;
    lire (t, v, "s" + juce::String (seq + 1) + "_");
    if (! t.contains ("sustain="))
        enveloppeDe (v, seq);
}
void poserSon (Valeurs& v, int seq, int rang)
{
    if (rang < 0)
        return;
    lireSon (u (sons()[(size_t) rang].texte), v, seq);
}
void poserEffets (Valeurs& v, int rang)
{
    if (rang < 0)
        return;
    for (size_t i = 0; i < v.size(); ++i)
        if (table()[i].groupe == Groupe::effets)
            v[i] = table()[i].defaut;
    lire (u (effets()[(size_t) rang].texte), v);
}

bool lireCourbes (const char* texte, Mouvements& m)
{
    m = {};
    int k = 0;
    for (const auto& mot : juce::StringArray::fromTokens (u (texte), " ", ""))
    {
        const auto parties = juce::StringArray::fromTokens (mot, ":", "");
        const auto c = juce::StringArray::fromTokens (parties[0], ",", "");
        if (c.size() < 3 || parties.size() < 2 || k >= nbCourbes)
            return false;
        naitre (m.c[(size_t) k], c[0].getIntValue(), c[1].getIntValue(), c[2].getIntValue());
        m.c[(size_t) k].evolue = c[3] == "e";
        for (int i = 1; i < parties.size(); ++i)
        {
            const auto l = juce::StringArray::fromTokens (parties[i], ",", "");
            const int p = indice (l[0]);
            if (l.size() < 3 || p < 0 || ! table()[(size_t) p].courbable())
                return false;
            m.liens.push ({ (int16_t) p, (uint8_t) k, l[1].getFloatValue(), l[2].getFloatValue() });
        }
        ++k;
    }
    return true;
}

void composer (const Preset& p, Valeurs& v, Riff& r, Mouvements& m)
{
    for (size_t i = 0; i < v.size(); ++i)
        if (table()[i].memoire())
            v[i] = table()[i].defaut;
    poserSon (v, 0, rangSon (u (p.son1)));
    v[(size_t) parSon (1, sOn)] = p.son2 != nullptr ? 1.0f : 0.0f;
    if (p.son2 != nullptr)
        poserSon (v, 1, rangSon (u (p.son2)));
    poserEffets (v, rangEffets (u (p.effets)));
    v[(size_t) parSon (1, sNiveau)] -= 3; // le second son derriere le premier
    for (int s = 0; s < 2; ++s)
        v[(size_t) parSon (s, sNiveau)] = juce::jlimit (-48.0f, 6.0f, v[(size_t) parSon (s, sNiveau)] + p.gain);
    lire (u (p.reglages), v);
    Consigne c;
    c.imb = v[gImbrication];
    c.rich = 1 + juce::roundToInt (v[gRichesse]);
    c.lien = juce::roundToInt (v[gLiaisons]);
    c.air = 1 + juce::roundToInt (v[gAir]);
    r = algos::creer (p.fam, p.graine, c);
    lireCourbes (p.courbes, m);
}
} // namespace riff::usine
