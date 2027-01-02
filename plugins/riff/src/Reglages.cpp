#include "Reglages.h"

#include <cmath>
#include <map>

namespace riff
{
namespace
{
juce::String u (const char* s) { return juce::String::fromUTF8 (s); }

struct Fabrique
{
    std::vector<Def> t;
    juce::String avantId, avantNom;
    Groupe groupe = Groupe::aucun;

    Def& ajouter (const char* id, const char* nom, const char* bulle)
    {
        Def d;
        d.id = avantId + id;
        d.nom = avantNom + u (nom);
        d.bulle = u (bulle);
        d.groupe = groupe;
        t.push_back (d);
        return t.back();
    }
    void nombre (const char* id, const char* nom, float min, float max, float defaut, const char* bulle, const char* unite = "", float milieu = 0)
    {
        auto& d = ajouter (id, nom, bulle);
        d.min = min;
        d.max = max;
        d.defaut = defaut;
        d.unite = u (unite);
        if (milieu > min && milieu < max && std::abs (milieu) > 0)
        {
            d.milieu = milieu;
            d.pente = std::log (0.5f) / std::log ((milieu - min) / (max - min));
        }
    }
    void entier (const char* id, const char* nom, int min, int max, int defaut, const char* bulle, const char* unite = "")
    {
        nombre (id, nom, (float) min, (float) max, (float) defaut, bulle, unite);
        t.back().entier = true;
    }
    void bascule (const char* id, const char* nom, bool defaut, const char* bulle)
    {
        nombre (id, nom, 0, 1, defaut ? 1.0f : 0.0f, bulle);
        t.back().bascule = true;
    }
    void parmi (const char* id, const char* nom, std::initializer_list<const char*> choix, int defaut, const char* bulle)
    {
        auto& d = ajouter (id, nom, bulle);
        for (auto* c : choix)
            d.choix.add (u (c));
        d.max = (float) d.choix.size() - 1;
        d.defaut = (float) defaut;
    }
};

std::vector<Def> construire()
{
    Fabrique f;
    f.t.reserve ((size_t) nbPar);
    for (int s = 0; s < 2; ++s)
    {
        f.avantId = "s" + juce::String (s + 1) + "_";
        f.avantNom = juce::String (s + 1) + " ";
        f.groupe = Groupe::motif;
        f.bascule ("on", "Séquence", true, "Allume ou éteint cette séquence. Éteinte, elle ne coûte rien au processeur.");
        f.groupe = s == 0 ? Groupe::son1 : Groupe::son2;
        f.parmi ("type", "Source", { "Analog", "FM", "Wavetable", "String", "Mallet" }, s == 0 ? 1 : 4, "Ce qui fabrique le son.");
        f.parmi ("voix", "Voix", { "Mono", "Poly" }, 0, "Mono : une ligne, les notes liées glissent. Poly : chaque note s'éteint à son rythme.");
        f.nombre ("wave", "Wave", 0, 1, 0.08f, "De la dent de scie au carré, puis à l'impulsion fine.");
        f.nombre ("sub", "Sub", 0, 1, 0.35f, "Un sinus sous la note.");
        f.entier ("unison", "Unison", 1, 7, 1, "Le nombre de voix, réparties en stéréo.");
        f.nombre ("detune", "Detune", 0, 1, 0.3f, "Écarte les voix de l'unison.");
        f.parmi ("fm_type", "Type FM", { "Round", "Bell", "Metal" }, 0, "Round : orgue et basse. Bell : cloche. Metal : plus sale.");
        f.nombre ("ratio", "Ratio", 0.5f, 12, 2, "Entier : harmonique. Entre deux : métallique.", "x", 3);
        f.nombre ("amount", "Amount", 0, 6, 1.4f, "La force de la modulation.", "", 2);
        f.nombre ("feedback", "Feedback", 0, 1, 0, "Du son pur au son sale.");
        f.nombre ("fm_decay", "Decay FM", 0.02f, 2, 0.14f, "En combien de temps la modulation retombe.", "s", 0.2f);
        f.parmi ("table", "Table", { "Basic", "Vocal", "Digital" }, 1, "Le jeu d'ondes que Position parcourt.");
        f.nombre ("position", "Position", 0, 1, 0.35f, "La place dans la table. Une courbe dessus fait parler le son.");
        f.nombre ("warp", "Warp", 0, 1, 0, "Tord l'onde : plus nasale, plus dure.");
        f.parmi ("corde", "Corde", { "Guitar", "Violin", "Viola", "Cello" }, 3, "L'instrument : la corde et sa caisse.");
        f.nombre ("finger", "Finger", 0, 1, 0.4f, "De la pulpe molle à l'ongle.");
        f.nombre ("pick", "Position", 0, 1, 0.4f, "Où l'on pince : rond vers la touche, sec vers le chevalet.");
        f.nombre ("mute", "Mute", 0, 1, 0.1f, "La main qui étouffe la corde.");
        f.nombre ("body", "Body", 0, 1, 0.55f, "La résonance du bois.");
        f.nombre ("snap", "Snap", 0, 1, 0, "La corde claque sur la touche.");
        f.nombre ("section", "Section", 0, 1, 0, "D'un seul joueur à un petit pupitre.");
        f.parmi ("matiere", "Matière", { "Wood", "Metal", "Glass" }, 0, "La lame : bois, métal ou verre.");
        f.nombre ("hardness", "Hardness", 0, 1, 0.4f, "La dureté de la mailloche.");
        f.nombre ("ring", "Ring", 0, 1, 0.35f, "Combien de temps la lame chante.");
        f.nombre ("tone", "Tone", 0, 1, 0.5f, "La force des partiels aigus.");
        f.nombre ("tube", "Tube", 0, 1, 0.3f, "Le tube sous la lame, comme un balafon ou un vibraphone.");
        f.nombre ("length", "Decay", 0.03f, 2, s == 0 ? 0.3f : 0.5f, "En combien de temps la note retombe vers Sustain. Court, il raccourcit aussi les notes tenues.", "s", 0.4f);
        f.parmi ("filter", "Filtre", { "Ladder", "Diode", "Scream", "Vowel" }, 0, "Ladder : rond et gras. Diode : serré. Scream : il crie. Vowel : des voyelles.");
        f.nombre ("cut", "Cutoff", 1, 9.4f, 6.4f, "L'ouverture du filtre.", "oct");
        f.nombre ("res", "Résonance", 0, 1, 0.15f, "Le filtre chante à sa coupure.");
        f.nombre ("env", "Env Amount", 0, 5, 0.8f, "De combien chaque note ouvre le filtre, comme l'Env Mod d'une 303.", "oct");
        f.nombre ("decay", "Decay filtre", 0.02f, 2, 0.16f, "En combien de temps le filtre se referme.", "s", 0.2f);
        f.nombre ("accent", "Accent", 0, 1, 0.4f, "Ce que les notes fortes ajoutent. Plusieurs accents de suite montent, comme sur une 303.");
        f.nombre ("glide", "Glide", 0.002f, 0.4f, 0.03f, "La durée du glissé entre deux notes liées.", "s", 0.05f);
        for (int e = 1; e <= 2; ++e)
        {
            const juce::String i = "eq" + juce::String (e), n = "EQ " + juce::String (e);
            const auto un = [&] (const char* id, const char* nom) { return std::pair { i + id, n + " " + nom }; };
            f.bascule (i.toRawUTF8(), n.toRawUTF8(), false, e == 1 ? "L'EQ avant la saturation : il choisit ce qui sature." : "L'EQ après la saturation : il sculpte le résultat.");
            const auto hz = [&] (const char* id, const char* nom, float de, float a, float defaut, const char* b) {
                const auto [x, y] = un (id, nom);
                f.nombre (x.toRawUTF8(), y.toRawUTF8(), de, a, defaut, b, "Hz", std::sqrt (de * a));
            };
            const auto db = [&] (const char* id, const char* nom, const char* b) {
                const auto [x, y] = un (id, nom);
                f.nombre (x.toRawUTF8(), y.toRawUTF8(), -15, 15, 0, b, "dB");
            };
            hz ("_low", "Low cut", 20, 1000, 20, "Coupe ce qui est plus grave.");
            hz ("_f1", "Bell 1", 40, 2000, 250, "Première cloche : sa fréquence.");
            db ("_g1", "Gain 1", "Première cloche : son gain.");
            hz ("_f2", "Bell 2", 400, 16000, 2500, "Seconde cloche : sa fréquence.");
            db ("_g2", "Gain 2", "Seconde cloche : son gain.");
            hz ("_high", "High cut", 1000, 20000, 20000, "Coupe ce qui est plus aigu.");
            if (e == 1)
            {
                f.parmi ("sat_type", "Saturation", { "Tube", "Diode", "Fuzz", "Fold" }, 0, "Tube : chaude. Diode : granuleuse. Fuzz : écrase tout. Fold : replie l'onde.");
                f.nombre ("drive", "Drive", 0, 1, 0.15f, "Pousse la saturation. Le volume ne bouge presque pas.");
                f.nombre ("warmth", "Chaleur", 0, 1, 0.35f, "Du grave en plus, des aigus en moins.");
                f.nombre ("keep_low", "Graves gardés", 0, 1, 0.5f, "Le grave passe à côté de la saturation : il reste net.");
                f.nombre ("keep_attack", "Attaque gardée", 0, 1, 0.35f, "L'attaque passe à côté : la saturation épaissit la note sans écraser le coup.");
            }
        }
        f.parmi ("comp_type", "Compression", { "Opto", "VCA", "FET" }, 1, "Opto : douce. VCA : nette. FET : nerveuse.");
        f.nombre ("comp_force", "Compression", 0, 1, 0.3f, "Serre le son : seuil et taux ensemble. Le volume perdu est rendu.");
        f.nombre ("sidechain", "Sidechain", 0, 1, 0.2f, "Combien le son s'efface sous la source choisie.");
        f.parmi ("sidechain_de", "Source du sidechain", { "Ce son", "Le kick", "L'autre son" }, 0, "Le kick : celui de la Drum Machine, sans câblage.");
        f.nombre ("makeup", "Make-up", 0, 18, 0, "Du volume en plus après la compression.", "dB");
        f.nombre ("level", "Niveau", -48, 6, -10, "Le niveau de ce son.", "dB", -12);
        f.groupe = Groupe::motif;
        f.entier ("octave", "Octave", -2, 2, 0, "Toute la séquence, d'octave en octave.");
    }
    f.avantId = f.avantNom = {};
    f.groupe = Groupe::aucun;
    f.parmi ("tonalite", "Tonalité", { "Do", "Do♯", "Ré", "Mi♭", "Mi", "Fa", "Fa♯", "Sol", "La♭", "La", "Si♭", "Si" }, 9, "Quand Cosmogony est là et suivi, c'est la sienne.");
    f.parmi ("mode", "Mode", { "Majeur", "Mineur", "Dorien", "Phrygien", "Lydien", "Mixolydien", "Locrien", "Mineur harmonique" }, 1, "Le motif garde ses degrés, ses notes changent de place.");
    f.entier ("transposition", "Transposer", -12, 12, 0, "En demi-tons, en plus de la tonalité.", "demi-tons");
    f.bascule ("suivre", "Suivre Cosmogony", true, "Tonalité, énergie, drops et mémoires viennent de Cosmogony.");
    f.parmi ("clavier", "Clavier", { "Joue le son 1", "Joue le son 2", "Transpose le riff" }, 0, "Ce que font les notes MIDI reçues. Le canal 16 reste celui des commandes.");
    f.nombre ("volume", "Volume", -48, 6, 0, "Le niveau général.", "dB", -12);
    f.groupe = Groupe::motif;
    f.nombre ("swing", "Swing", 0, 1, 0, "Retarde une double croche sur deux.");
    f.entier ("accents", "Boucle d'accents", 0, 16, 0, "Une boucle d'accents d'une autre longueur que les notes. 0 : les accents du motif.", "pas");
    f.nombre ("imbrication", "Imbrication", 0, 1, 0.8f, "La séquence 2 remplit les trous de la 1 (100 %) ou frappe avec elle (0 %). Au prochain motif.");
    f.parmi ("richesse", "Richesse", { "Simple", "Avec septième", "Riche", "Très riche" }, 2, "De trois sons à très riche. Au prochain motif.");
    f.parmi ("liaisons", "Liaisons", { "Aucune", "Une seule", "Quand il y a une raison", "Partout" }, 2, "Une note relie deux accords si elle a une raison. Au prochain motif.");
    f.parmi ("air", "Air", { "3 accords, 4 mesures", "2 accords, 4 mesures", "3 accords, 8 mesures" }, 1, "Combien d'accords, sur combien de mesures. Au prochain motif.");
    f.parmi ("ornements", "Ornements", { "Aucun", "Peu", "Moyen", "Beaucoup" }, 2, "Combien de notes le dé Ornements ajoute autour du noyau.");
    f.parmi ("evo_periode", "Évolution", { "Arrêtée", "Chaque mesure", "2 mesures", "4 mesures", "8 mesures", "16 mesures" }, 0, "Tous les combien quelque chose change.");
    f.parmi ("evo_caractere", "Caractère", { "Vivante", "En construction", "En déconstruction" }, 0, "Vivante : elle change. En construction : elle ajoute. En déconstruction : elle retire.");
    f.nombre ("evo_beaucoup", "Ampleur", 0, 1, 0, "Une seule chose à la fois, ou plusieurs.");
    f.bascule ("evo_noyau", "Noyau", false, "L'évolution peut toucher aux notes qui font reconnaître le riff.");
    f.bascule ("evo_ornements", "Ornements", true, "Des notes s'ajoutent, partent ou se décalent.");
    f.bascule ("evo_accents", "Accents et glissés", true, "Les appuis et les glissés changent.");
    f.bascule ("evo_hauteurs", "Hauteurs", true, "Des ornements changent de note.");
    f.bascule ("evo_longueurs", "Longueur des boucles", false, "La séquence 2 gagne ou perd un pas.");
    f.groupe = Groupe::courbes;
    f.bascule ("evo_courbes", "Forme des courbes", true, "Les courbes marquées « évolue » changent de forme.");
    f.bascule ("evo_amplitudes", "Amplitude des courbes", false, "Les courbes marquées « évolue » bougent plus ou moins.");
    f.groupe = Groupe::motif;
    f.nombre ("densite", "Densité", 0, 2, 1, "0 % : le noyau seul. 100 % : le motif écrit. Au-delà : des échos de notes en plus.");
    f.groupe = Groupe::courbes;
    f.nombre ("mouvement", "Mouvement", 0, 2, 1, "La force de toutes les courbes. 0 % : elles ne bougent plus.");
    f.groupe = Groupe::effets;
    f.parmi ("fx_ordre", "Ordre", { "Convolution, Stereo, Lo-fi", "Convolution, Lo-fi, Stereo", "Stereo, Convolution, Lo-fi", "Stereo, Lo-fi, Convolution", "Lo-fi, Convolution, Stereo", "Lo-fi, Stereo, Convolution" }, 0,
             "L'ordre des trois premiers effets.");
    static constexpr auto sur = { "Son 1", "Son 2", "Les deux" };
    f.bascule ("conv", "Convolution", false, "Le son passe dans un objet.");
    f.parmi ("conv_type", "Type de convolution", { "Amp", "Cab", "Plate", "Tube" }, 0, "Ampli, petit haut-parleur, tôle ou tube.");
    f.nombre ("conv_size", "Conv. Size", 0, 1, 0.5f, "Petit et aigu, ou grand et grave.");
    f.nombre ("conv_tone", "Conv. Tone", 0, 1, 0.5f, "Sombre ou clair.");
    f.nombre ("conv_mix", "Conv. Mix", 0, 1, 0.5f, "Du son seul à l'objet seul.");
    f.parmi ("conv_sur", "Convolution sur", sur, 2, "Le son qui passe dans cet effet.");
    f.bascule ("stereo", "Stereo", false, "Élargit le son. Le grave reste au centre.");
    f.parmi ("stereo_type", "Type de Stereo", { "Double", "Chorus", "Haas", "Cross" }, 0, "Double : deux doublures. Chorus : ça ondule. Haas : la droite arrive après. Cross : les deux sons se croisent de gauche à droite.");
    f.nombre ("stereo_width", "Width", 0, 1, 0.5f, "L'écart entre les deux côtés.");
    f.nombre ("stereo_rate", "Rate", 0, 1, 0.3f, "La vitesse du mouvement. En Cross, tout en bas : fixe, un son de chaque côté.");
    f.nombre ("stereo_mix", "Stereo Mix", 0, 1, 0.6f, "La quantité d'effet.");
    f.parmi ("stereo_sur", "Stereo sur", sur, 2, "Le son qui passe dans cet effet.");
    f.bascule ("lofi", "Lo-fi", false, "Use le son : bande ou crush.");
    f.parmi ("lofi_type", "Type de Lo-fi", { "Tape", "Crush" }, 0, "Tape : la bande. Crush : moins de bits et de fréquence.");
    f.nombre ("lofi_drive", "Lo-fi Drive", 0, 1, 0.35f, "L'usure.");
    f.nombre ("lofi_wow", "Wow", 0, 1, 0.3f, "La hauteur flotte.");
    f.nombre ("lofi_mix", "Lo-fi Mix", 0, 1, 1, "La quantité d'effet.");
    f.parmi ("lofi_sur", "Lo-fi sur", sur, 2, "Le son qui passe dans cet effet.");
    f.bascule ("delay", "Delay", false, "L'écho, calé sur le tempo.");
    f.parmi ("delay_mode", "Type de Delay", { "Stereo", "Ping-pong", "Mid-side" }, 1, "Comment les répétitions se placent.");
    f.parmi ("delay_time", "Delay Time", { "1/64 T", "1/64", "1/32 T", "1/64 D", "1/32", "1/16 T", "1/32 D", "1/16", "1/8 T", "1/16 D", "1/8", "1/4 T", "1/8 D", "1/4", "1/2 T", "1/4 D",
                                           "1/2", "1 bar T", "1/2 D", "1 bar", "2 bars T", "1 bar D", "2 bars", "2 bars D" }, 12, "Le temps entre deux répétitions.");
    f.nombre ("delay_feedback", "Delay Feedback", 0, 0.95f, 0.35f, "Combien de répétitions.");
    f.nombre ("delay_tone", "Delay Tone", -1, 1, -0.25f, "Répétitions sombres ou claires.");
    f.nombre ("delay_age", "Delay Age", 0, 1, 0.3f, "Les répétitions s'usent comme sur une bande.");
    f.nombre ("delay_duck", "Delay Ducking", 0, 1, 0.4f, "L'écho s'efface pendant les notes et remonte dans les silences.");
    f.nombre ("delay_send1", "Delay Send 1", 0, 1, 0.1f, "Ce que le son 1 envoie dans le Delay.");
    f.nombre ("delay_send2", "Delay Send 2", 0, 1, 0.2f, "Ce que le son 2 envoie dans le Delay.");
    f.bascule ("reverb_on", "Reverb", true, "La réverb commune aux deux sons.");
    f.parmi ("reverb_type", "Type de Reverb", { "Modern", "Vintage" }, 0, "Modern : nette. Vintage : plus sombre et granuleuse.");
    f.nombre ("reverb_decay", "Reverb Decay", 0.2f, 12, 1.8f, "Le temps que met la réverb à s'éteindre.", "s", 2);
    f.nombre ("reverb_damping", "Damping", 1000, 16000, 5500, "Ce qui est plus aigu s'éteint plus vite.", "Hz", 4500);
    f.nombre ("reverb_size", "Reverb Size", 0, 1, 0.45f, "De la petite pièce au grand hall.");
    f.nombre ("reverb_predelay", "Pre-delay", 0, 150, 14, "Un temps avant la réverb : le son reste devant.", "ms", 30);
    f.nombre ("reverb_lowcut", "Reverb Low cut", 20, 800, 220, "Ce qui est plus grave n'entre pas dans la réverb.", "Hz", 200);
    f.nombre ("reverb_width", "Reverb Width", 0, 1, 1, "Réverb au centre ou très large.");
    f.nombre ("reverb_mod", "Reverb Mod", 0, 1, 0.3f, "La queue ondule un peu : plus vivante.");
    f.nombre ("reverb_duck", "Reverb Ducking", 0, 1, 0.3f, "La réverb s'efface pendant les notes et remonte dans les silences.");
    f.nombre ("reverb_send1", "Reverb Send 1", 0, 1, 0.1f, "Ce que le son 1 envoie dans la Reverb.");
    f.nombre ("reverb_send2", "Reverb Send 2", 0, 1, 0.16f, "Ce que le son 2 envoie dans la Reverb.");
    f.bascule ("limiter", "Limiter", false, "Serre l'ensemble à la fin.");
    f.parmi ("limiter_type", "Type de Limiter", { "Clean", "OTT" }, 0, "Clean : il tient. OTT : trois bandes remontées, très dense.");
    f.nombre ("limiter_drive", "Limiter Drive", 0, 1, 0.25f, "Combien on pousse dedans.");
    f.nombre ("limiter_makeup", "Limiter Make-up", -12, 12, 0, "Le volume après.", "dB");
    f.nombre ("limiter_mix", "Limiter Mix", 0, 1, 1, "Mélange avec le son d'avant.");
    f.nombre ("fx_dosage", "Dry/Wet", 0, 1, 1, "Tous les effets ensemble, du son sec au son traité.");
    // Macros et pads : la place du bouton et ce qu'il fait partent avec les courbes
    f.groupe = Groupe::courbes;
    const auto roles = [] { juce::StringArray l; for (const auto& r : rolesMacro()) l.add (u (r.nom)); return l; }();
    const auto poste = [&f, &roles] (const juce::String& id, const juce::String& nom, int role) {
        f.parmi (id.toRawUTF8(), nom.toRawUTF8(), {}, role, "Ce que ce bouton fait bouger.");
        f.t.back().choix = roles;
        f.t.back().max = (float) roles.size() - 1;
    };
    static constexpr int departs[] = { 1, 5, 10, 17, 18, 21 };
    for (int i = 1; i <= nbMacros; ++i)
        f.nombre (("macro" + juce::String (i)).toRawUTF8(), ("Macro " + juce::String (i)).toRawUTF8(), 0, 1, 0.5f, "Au centre, elle ne change rien. Double-clic : retour au centre.");
    for (int i = 1; i <= nbMacros; ++i)
        poste ("macro" + juce::String (i) + "_role", u ("Rôle macro ") + juce::String (i), departs[i - 1]);
    static constexpr int axes[] = { 1, 6, 10, 9 };
    static const char* nomsAxes[] = { "Pad 1 X", "Pad 1 Y", "Pad 2 X", "Pad 2 Y" };
    for (int i = 0; i < nbAxes; ++i)
        f.nombre (("axe" + juce::String (i + 1)).toRawUTF8(), nomsAxes[i], 0, 1, 0.5f, "Au centre, il ne change rien.");
    for (int i = 0; i < nbAxes; ++i)
        poste ("axe" + juce::String (i + 1) + "_role", juce::String (nomsAxes[i]) + u (", rôle"), axes[i]);
    f.groupe = Groupe::aucun;
    f.parmi ("montee", "Montée", { "1 mesure", "2 mesures", "4 mesures", "8 mesures" }, 1, "Durée de la montée avant le drop. Celle de Cosmogony passe devant.");
    f.parmi ("au_drop", "Au drop", { "Continuer", "Développer", "Revenir" }, 0, "Après la montée. Continuer : les mêmes notes. Développer : le riff se remplit. Revenir : le riff du départ.");
    f.bascule ("figer", "Figer l'évolution", false, "Tout reste comme c'est, jusqu'à ce que tu relâches.");
    f.bascule ("rappel_motif", "Motif", true, "Une mémoire rappelle le motif.");
    f.bascule ("rappel_sons", "Sons", true, "Une mémoire rappelle les deux sons.");
    f.bascule ("rappel_effets", "Effets", true, "Une mémoire rappelle les effets.");
    f.bascule ("rappel_courbes", "Courbes et macros", true, "Une mémoire rappelle les courbes et les macros.");
    f.bascule ("delay_throw", "Delay throw", false, "À tenir : tout part dans le Delay, la queue reste.");
    f.bascule ("reverb_throw", "Reverb throw", false, "À tenir : tout se noie dans la Reverb.");
    f.bascule ("stutter", "Stutter", false, "À tenir : la dernière note bégaie en doubles croches.");
    f.bascule ("noyau_seul", "Noyau seul", false, "À tenir : seules les notes du noyau jouent.");
    f.bascule ("mute_riff", "Mute", false, "À tenir : plus de notes, les queues finissent.");

    // Ajoutes en 0.3
    for (int s = 0; s < 2; ++s)
    {
        f.avantId = "s" + juce::String (s + 1) + "_";
        f.avantNom = juce::String (s + 1) + " ";
        f.groupe = s == 0 ? Groupe::son1 : Groupe::son2;
        f.bascule ("filter_on", "Filtre actif", true, "Le filtre et son enveloppe.");
        f.bascule ("sat_on", "Saturation active", true, "La saturation, avec sa chaleur.");
        f.bascule ("comp_on", "Compression active", true, "La compression, son sidechain et son make-up.");
        f.nombre ("attack", "Attack", 0.001f, 2, 0.001f, "En combien de temps la note arrive.", "s", 0.12f);
        f.nombre ("sustain", "Sustain", 0, 1, 0, "Ce qui reste tant que la note dure.");
        f.nombre ("release", "Release", 0.005f, 3, 3, "En combien de temps la note s'éteint une fois finie. Tout en haut, sans Sustain : rien ne la coupe.", "s", 0.2f);
        f.nombre ("env_attack", "Attack filtre", 0.001f, 1.5f, 0.001f, "En combien de temps l'enveloppe ouvre le filtre.", "s", 0.1f);
    }
    f.avantId = f.avantNom = {};
    f.groupe = Groupe::effets;
    f.nombre ("conv_decay", "Conv. Decay", 0, 1, 1, "L'objet résonne en entier, ou s'étouffe.");
    f.nombre ("conv_predelay", "Conv. Pre-delay", 0, 120, 0, "L'objet répond après le son.", "ms", 25);
    f.nombre ("conv_lowcut", "Conv. Low cut", 20, 1000, 20, "Ce qui est plus grave n'entre pas dans l'objet.", "Hz", 160);
    f.nombre ("conv_width", "Conv. Width", 0, 1.6f, 1, "L'objet au centre, ou très large.");
    f.nombre ("reverb_highcut", "Reverb High cut", 2000, 20000, 12000, "Ce qui est plus aigu n'entre pas dans la réverb.", "Hz", 7000);
    f.nombre ("reverb_diffusion", "Diffusion", 0, 1, 0.75f, "Des échos qu'on distingue, ou un nuage lisse.");
    f.nombre ("reverb_bass", "Bass decay", 0.5f, 2, 1, "Le grave s'éteint plus vite, ou plus lentement, que le reste.", "x", 1.1f);
    f.nombre ("reverb_early", "Early", -60, 0, -12, "Les premières réflexions : les murs de la pièce.", "dB", -18);
    f.nombre ("reverb_mod_rate", "Mod Rate", 0.05f, 3, 0.5f, "La vitesse de l'ondulation de la queue.", "Hz", 0.5f);
    f.nombre ("reverb_duck_release", "Duck Release", 50, 2000, 320, "En combien de temps la réverb remonte après une note.", "ms", 320);
    f.nombre ("ott_time", "OTT Time", 0, 1, 0.35f, "Rapide et nerveux, ou lent et lisse.");
    f.nombre ("ott_style", "OTT Upward", 0, 1, 1, "Combien les sons faibles remontent. À zéro : une compression ordinaire.");
    f.nombre ("ott_input", "OTT Input", -18, 18, 0, "Le niveau qui entre dans les trois bandes.", "dB");
    f.nombre ("ott_low", "OTT Low", -12, 12, 0, "Le niveau du grave, sous 120 Hz.", "dB");
    f.nombre ("ott_mid", "OTT Mid", -12, 12, 0, "Le niveau du médium.", "dB");
    f.nombre ("ott_high", "OTT High", -12, 12, 0, "Le niveau de l'aigu, au-dessus de 2500 Hz.", "dB");
    f.groupe = Groupe::aucun; // c'est le morceau, pas le motif : une memoire n'y touche pas
    const auto deux = [&f] (const char* id, const char* nom, std::initializer_list<const char*> l, const char* bulle) {
        for (int s = 1; s <= 2; ++s)
            f.parmi ((id + juce::String (s)).toRawUTF8(), (juce::String (s) + " " + u (nom)).toRawUTF8(), l, 0, bulle);
    };
    deux ("avec", "Joue avec", { "Personne", "Kick", "Snare", "Hats", "Percs", "Toute la batterie", "Un autre synthé" }, "Une partie de la Drum Machine, ou la piste d'un autre synthé Droz.");
    deux ("relation", "Relation", { "Suit", "Évite", "Unisson", "Réponse" }, "Suit : elle s'en rapproche. Évite : elle se tait où l'autre frappe. Unisson : elle frappe avec. Réponse : elle répond juste après.");
    deux ("adapte", "Qui s'adapte", { "Cette séquence", "L'autre" }, "Lequel des deux change ses notes. Un seul à la fois, sinon ils se vident l'un l'autre.");
    // Ajoutes en 0.4. Une facon d'ecouter, pas un reglage du son : ni les presets ni les memoires n'y touchent
    f.bascule ("fx_bypass", "Effets Bypass", false, "Contourne tous les effets, pour comparer. Ils ne coûtent alors plus rien.");
    f.bascule ("fx_delta", "Effets Delta", false, "Fait entendre seulement ce que les effets ajoutent ou enlèvent au son.");
    for (int s = 1; s <= 2; ++s)
        f.bascule (("sortie" + juce::String (s)).toRawUTF8(), (juce::String (s) + u (" Sortie séparée")).toRawUTF8(), false,
                   "Ce son quitte la sortie principale et prend la sienne, à activer aussi dans l'hôte. Il garde Convolution, Stereo et Lo-fi ; Delay et Reverb restent dans la principale.");
    jassert ((int) f.t.size() == nbPar);
    return f.t;
}

// Dans l'ordre de rolesMacro().
enum { rRien = 0, rOuvre, rOuvre1, rOuvre2, rRes, rMordant, rTimbre, rLongueur, rFm, rEcho, rEspace, rLarge, rUsure, rConv, rPompe, rPousse, rBalance, rOrnements, rMouvement, rSwing, rAigus, rEvolution, nbRoles };

void pousser (Valeurs& v, int i, float de, int inter) noexcept
{
    const auto& d = table()[(size_t) i];
    float p = d.versPart (v[(size_t) i]);
    if (inter >= 0 && v[(size_t) inter] < 0.5f) // l'effet est eteint : tourner vers la droite l'allume, en partant de rien
    {
        if (de <= 0)
            return;
        v[(size_t) inter] = 1;
        p = 0;
    }
    v[(size_t) i] = d.dePart (juce::jlimit (0.0f, 1.0f, p + de));
}
} // namespace

float Def::versPart (float v) const noexcept
{
    const float p = juce::jlimit (0.0f, 1.0f, (v - min) / (max - min));
    return std::abs (milieu) > 0 && p > 0 ? std::pow (p, pente) : p;
}
float Def::dePart (float p) const noexcept
{
    p = juce::jlimit (0.0f, 1.0f, p);
    return min + (max - min) * (std::abs (milieu) > 0 && p > 0 ? std::pow (p, 1 / pente) : p);
}

const std::vector<Def>& table()
{
    static const auto t = construire();
    return t;
}

int indice (const juce::String& id)
{
    static const auto carte = [] {
        std::map<juce::String, int> m;
        for (int i = 0; i < (int) table().size(); ++i)
            m[table()[(size_t) i].id] = i;
        return m;
    }();
    const auto i = carte.find (id);
    return i == carte.end() ? -1 : i->second;
}

juce::AudioProcessorValueTreeState::ParameterLayout disposition()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : table())
    {
        const juce::ParameterID id { d.id, 2 };
        if (d.bascule)
            l.add (std::make_unique<juce::AudioParameterBool> (id, d.nom, d.defaut > 0.5f));
        else if (! d.choix.isEmpty())
            l.add (std::make_unique<juce::AudioParameterChoice> (id, d.nom, d.choix, (int) d.defaut));
        else if (d.entier)
            l.add (std::make_unique<juce::AudioParameterInt> (id, d.nom, (int) d.min, (int) d.max, (int) d.defaut,
                                                             juce::AudioParameterIntAttributes().withLabel (d.unite)));
        else
        {
            const auto* p = &d; // la table vit aussi longtemps que le programme
            juce::NormalisableRange<float> r (
                d.min, d.max, [p] (float, float, float x) { return p->dePart (x); }, [p] (float, float, float x) { return p->versPart (x); });
            const bool coupure = d.unite == "oct" && d.max > 9;
            const bool pourcent = d.part();
            const int chiffres = d.max - d.min >= 100 ? 0 : d.unite == "dB" ? 1 : 2;
            l.add (std::make_unique<juce::AudioParameterFloat> (
                id, d.nom, r, d.defaut,
                juce::AudioParameterFloatAttributes()
                    .withLabel (pourcent ? juce::String ("%") : coupure ? juce::String ("Hz") : d.unite)
                    .withStringFromValueFunction ([pourcent, coupure, chiffres, s = d.unite == "s"] (float v, int) {
                        if (coupure)
                            return juce::String (juce::roundToInt (20 * std::exp2 (v)));
                        return pourcent ? juce::String (juce::roundToInt (v * 100)) : chiffres == 0 ? juce::String (juce::roundToInt (v)) : juce::String (v, s && v < 0.0995f ? 3 : chiffres);
                    })
                    .withValueFromStringFunction ([pourcent, coupure] (const juce::String& s) {
                        const float v = s.replaceCharacter (',', '.').getFloatValue();
                        return pourcent ? v / 100 : coupure ? std::log2 (juce::jmax (20.0f, v) / 20) : v;
                    })));
        }
    }
    return l;
}

//======================================================================================================================
namespace
{
int parmiN (float v, int n) noexcept { return juce::jlimit (0, n - 1, juce::roundToInt (v)); }
}

void enveloppeDe (Valeurs& v, int seq) noexcept
{
    const auto src = (Source) parmiN (v[(size_t) parSon (seq, sSource)], (int) Source::nb);
    const bool tient = (src == Source::analog || src == Source::wavetable) && v[(size_t) parSon (seq, sPoly)] < 0.5f;
    v[(size_t) parSon (seq, sAttaqueA)] = v[(size_t) parSon (seq, sEnvAtt)] = 0.001f;
    v[(size_t) parSon (seq, sSustain)] = tient ? 1.0f : 0.0f;
    v[(size_t) parSon (seq, sRelache)] = tient ? 0.015f : 3.0f;
}

Son versSon (const Valeurs& v, int seq) noexcept
{
    const auto lire = [&v, seq] (int p) { return v[(size_t) parSon (seq, p)]; };
    Son s;
    s.source = (Source) parmiN (lire (sSource), (int) Source::nb);
    s.poly = lire (sPoly) > 0.5f;
    s.onde = lire (sOnde);
    s.sub = lire (sSub);
    s.unisson = juce::roundToInt (lire (sUnisson));
    s.desaccord = lire (sDesaccord);
    s.fmType = parmiN (lire (sFmType), 3);
    s.ratio = lire (sRatio);
    s.indice = lire (sIndice);
    s.retour = lire (sRetour);
    s.fmDec = lire (sFmDec);
    s.table = parmiN (lire (sTable), 3);
    s.position = lire (sPosition);
    s.warp = lire (sWarp);
    s.corde = parmiN (lire (sCorde), 4);
    s.doigt = lire (sDoigt);
    s.place = lire (sPlace);
    s.mute = lire (sMute);
    s.caisse = lire (sCaisse);
    s.claque = lire (sClaque);
    s.pupitre = lire (sPupitre);
    s.matiere = parmiN (lire (sMatiere), 3);
    s.durete = lire (sDurete);
    s.anneau = lire (sAnneau);
    s.clair = lire (sClair);
    s.tube = lire (sTube);
    s.tenue = lire (sTenue);
    s.filtre = (Filtre) parmiN (lire (sFiltre), (int) Filtre::nb);
    s.cut = lire (sCut);
    s.res = lire (sRes);
    s.env = lire (sEnv);
    s.dec = lire (sDec);
    s.accent = lire (sAccent);
    s.glide = lire (sGlide);
    s.filtreOn = lire (sFiltreOn) > 0.5f;
    s.attaque = lire (sAttaqueA);
    s.tient = lire (sSustain);
    s.relache = lire (sRelache);
    s.attaqueF = lire (sEnvAtt);
    return s;
}

ReglagesChaine versChaine (const Valeurs& v, int seq) noexcept
{
    const auto lire = [&v, seq] (int p) { return v[(size_t) parSon (seq, p)]; };
    const auto eq = [&lire] (int p) {
        ReglagesEq e;
        e.on = lire (p) > 0.5f;
        e.bas = lire (p + 1);
        e.f1 = lire (p + 2);
        e.g1 = lire (p + 3);
        e.f2 = lire (p + 4);
        e.g2 = lire (p + 5);
        e.haut = lire (p + 6);
        return e;
    };
    ReglagesChaine r;
    r.eq1 = eq (sEq1);
    r.eq2 = eq (sEq2);
    r.satOn = lire (sSatOn) > 0.5f;
    r.compOn = lire (sCompOn) > 0.5f;
    r.sat = parmiN (lire (sSat), 4);
    r.drive = lire (sDrive);
    r.chaud = lire (sChaud);
    r.graves = lire (sGraves);
    r.attaque = lire (sAttaque);
    r.comp = parmiN (lire (sComp), 3);
    r.force = lire (sForce);
    r.pompe = lire (sPompe);
    r.source = (Pompe) parmiN (lire (sPompeDe), (int) Pompe::nb);
    r.make = lire (sMake);
    r.niveau = lire (sNiveau);
    return r;
}

ReglagesEffets versEffets (const Valeurs& v) noexcept
{
    const auto lire = [&v] (int p) { return v[(size_t) p]; };
    const auto on = [&v] (int p) { return v[(size_t) p] > 0.5f; };
    ReglagesEffets r;
    r.ordre = parmiN (lire (fOrdre), 6);
    r.conv = on (fConv);
    r.convType = parmiN (lire (fConvType), nbCorps);
    r.convTaille = lire (fConvTaille);
    r.convTon = lire (fConvTon);
    r.convMix = lire (fConvMix);
    r.convSur = (Sur) parmiN (lire (fConvSur), 3);
    r.large = on (fLarge);
    r.largeType = parmiN (lire (fLargeType), 4);
    r.largeur = lire (fLargeur);
    r.vitesse = lire (fVitesse);
    r.largeMix = lire (fLargeMix);
    r.largeSur = (Sur) parmiN (lire (fLargeSur), 3);
    r.lofi = on (fLofi);
    r.lofiType = parmiN (lire (fLofiType), 2);
    r.usure = lire (fUsure);
    r.pleure = lire (fWow);
    r.lofiMix = lire (fLofiMix);
    r.lofiSur = (Sur) parmiN (lire (fLofiSur), 3);
    r.delay = on (fDelay);
    r.delayMode = parmiN (lire (fDelayMode), 3);
    r.delayTemps = juce::roundToInt (lire (fDelayTemps));
    r.feedback = lire (fFeedback);
    r.delayTon = lire (fDelayTon);
    r.delayAge = lire (fDelayAge);
    r.delayDuck = lire (fDelayDuck);
    r.delaySend = { lire (fDelay1), lire (fDelay2) };
    r.reverb = on (fReverb);
    r.vintage = on (fRevType);
    r.duree = lire (fDuree);
    r.amorti = lire (fAmorti);
    r.taille = lire (fTaille);
    r.avance = lire (fAvance);
    r.basse = lire (fBasse);
    r.revLargeur = lire (fRevLargeur);
    r.nage = lire (fNage);
    r.revDuck = lire (fRevDuck);
    r.reverbSend = { lire (fReverb1), lire (fReverb2) };
    r.limiter = on (fLimiter);
    r.ott = on (fLimType);
    r.pousse = lire (fPousse);
    r.rendu = lire (fRendu);
    r.limiterMix = lire (fLimMix);
    r.dosage = lire (fDosage);
    r.bypass = on (fBypass);
    r.delta = on (fDelta);
    r.convDecay = lire (fConvDecay);
    r.convAvance = lire (fConvAvance);
    r.convBas = lire (fConvBas);
    r.convLargeur = lire (fConvLargeur);
    r.aigu = lire (fAigu);
    r.diffusion = lire (fDiffusion);
    r.grave = lire (fGrave);
    r.premieres = lire (fPremieres);
    r.nageVite = lire (fNageVite);
    r.duckFin = lire (fDuckFin);
    r.ottTemps = lire (fOttTemps);
    r.ottStyle = lire (fOttStyle);
    r.ottEntree = lire (fOttEntree);
    r.ottBandes = { lire (fOttGrave), lire (fOttMedium), lire (fOttAigu) };
    return r;
}

//======================================================================================================================
const std::vector<RoleMacro>& rolesMacro()
{
    static const std::vector<RoleMacro> l { // dans l'ordre de l'enum r..., ajouter en fin seulement
        { "Rien", "Ce bouton ne fait rien." },
        { "Ouverture", "Ouvre ou ferme le filtre des deux sons." },
        { "Ouverture 1", "Ouvre ou ferme le filtre du son 1." },
        { "Ouverture 2", "Ouvre ou ferme le filtre du son 2." },
        { "Résonance", "Le filtre chante plus ou moins." },
        { "Mordant", "Plus de saturation et d'accent, ou un son plus doux." },
        { "Timbre", "Le caractère de chaque source : onde, modulation, position, doigt ou mailloche." },
        { "Longueur", "Des notes courtes et sèches, ou longues." },
        { "Mélange FM", "Le feedback et la modulation des sons FM." },
        { "Écho", "Ce qui part dans le Delay, et combien de fois il revient." },
        { "Espace", "Près ou loin : ce qui part dans la Reverb, et sa durée." },
        { "Largeur", "Serré au centre, ou très large." },
        { "Usure", "Le Lo-fi : propre, ou très usé." },
        { "Convolution", "La Convolution : le son entre dans l'objet." },
        { "Sidechain", "Le son respire plus ou moins fort." },
        { "Poussée", "Le Limiter : plus dense, plus fort." },
        { "Balance", "Le son 1 devant, ou le son 2." },
        { "Ornements", "Le noyau seul à gauche, des notes en plus à droite." },
        { "Mouvement", "La force de toutes les courbes." },
        { "Swing", "Droit, ou balancé." },
        { "Aigus", "Un son sombre ou brillant, après la saturation." },
        { "Évolution", "Une seule chose change à la fois, ou plusieurs." },
    };
    jassert ((int) l.size() == nbRoles);
    return l;
}

int timbre (const Valeurs& v, int seq) noexcept
{
    static constexpr int l[] = { sOnde, sIndice, sPosition, sDoigt, sDurete };
    return parSon (seq, l[parmiN (v[(size_t) parSon (seq, sSource)], 5)]);
}

void appliquerMacros (Valeurs& v) noexcept
{
    const auto faire = [&v] (int role, float x) {
        const auto un = [&v, x] (int par, float force, int inter = -1) { pousser (v, par, force * x, inter); };
        const auto paire = [&un] (int p, float force) { un (parSon (0, p), force); un (parSon (1, p), force); };
        switch (role)
        {
            case rOuvre: paire (sCut, 0.28f); break;
            case rOuvre1: un (parSon (0, sCut), 0.3f); break;
            case rOuvre2: un (parSon (1, sCut), 0.3f); break;
            case rRes: paire (sRes, 0.45f); break;
            case rMordant: paire (sDrive, 0.5f); paire (sAccent, 0.3f); paire (sEnv, 0.15f); break;
            case rTimbre: un (timbre (v, 0), 0.5f); un (timbre (v, 1), 0.5f); break;
            case rLongueur: paire (sTenue, 0.4f); paire (sDec, 0.3f); break;
            case rFm: paire (sRetour, 0.6f); paire (sIndice, 0.3f); break;
            case rEcho: un (fFeedback, 0.35f); un (fDelay2, 0.5f, v[fDelay] < 0.5f ? (int) fDelay : -1); if (v[fDelay] > 0.5f) un (fDelay1, 0.35f); break;
            case rEspace:
            {
                const bool eteinte = v[fReverb] < 0.5f;
                un (fReverb2, 0.5f, fReverb);
                if (eteinte)
                    v[fReverb1] = 0;
                un (fReverb1, 0.4f);
                un (fDuree, 0.25f);
                break;
            }
            case rLarge: un (fLargeMix, 0.7f, fLarge); un (fLargeur, 0.4f); un (fRevLargeur, 0.5f); break;
            case rUsure: un (fLofiMix, 0.8f, fLofi); un (fUsure, 0.5f); break;
            case rConv: un (fConvMix, 0.7f, fConv); break;
            case rPompe: paire (sPompe, 0.6f); break;
            case rPousse: un (fLimMix, 0.9f, fLimiter); un (fPousse, 0.5f); break;
            case rBalance:
                v[(size_t) parSon (0, sNiveau)] = juce::jmax (-48.0f, v[(size_t) parSon (0, sNiveau)] - juce::jmax (0.0f, x) * 24);
                v[(size_t) parSon (1, sNiveau)] = juce::jmax (-48.0f, v[(size_t) parSon (1, sNiveau)] + juce::jmin (0.0f, x) * 24);
                break;
            case rOrnements: un (gDensite, 0.5f); break;
            case rMouvement: un (gMouvement, 0.5f); break;
            case rSwing: un (gSwing, 0.6f); break;
            case rAigus: paire (sChaud, -0.6f); break;
            case rEvolution:
                if (x > 0 && v[gEvolution] < 0.5f)
                    v[gEvolution] = 3; // arretee : tourner la reveille, toutes les 4 mesures
                un (gBeaucoup, 0.7f);
                break;
            default: break;
        }
    };
    for (int i = 0; i < nbMacros + nbAxes; ++i)
    {
        const bool macro = i < nbMacros;
        const float x = 2 * v[(size_t) (macro ? mValeur1 + i : aValeur1 + i - nbMacros)] - 1;
        if (std::abs (x) > 0.004f)
            faire (parmiN (v[(size_t) (macro ? mRole1 + i : aRole1 + i - nbMacros)], nbRoles), x);
    }
}
} // namespace riff
