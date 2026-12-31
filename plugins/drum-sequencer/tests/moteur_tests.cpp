// Tests du moteur (C++ pur). Lances par ctest sous le nom drum-sequencer_moteur.
#include "moteur/Courbes.h"
#include "moteur/Drop.h"
#include "moteur/Interactions.h"
#include <memory>

#include <cstdio>
#include <cstring>
#include <string>

namespace
{
int echecs = 0;

/** Une empreinte qui differe : on l'ecrit (pour retrouver le reglage, ou reporter une difference voulue). */
int ecart (const char* table, int k, uint32_t vu, uint32_t attendu)
{
    if (vu != attendu)
        std::printf ("    %s[%d] = 0x%08xu (attendu 0x%08xu)\n", table, k, vu, attendu);
    return vu != attendu ? 1 : 0;
}

void verifier (bool ok, const char* nom, const std::string& detail = {})
{
    std::printf ("  %s  %s %s\n", ok ? "OK   " : "ECHEC", nom, detail.c_str());
    if (! ok)
        ++echecs;
}

/** Empreintes du prototype web (0.0.68, graine 77, AABA, gestes par defaut, variation 50 %, fill en mesure 4) :
    8 mesures jouees, 12 pistes, velocite / roll de chaque pas. Le moteur C++ doit donner exactement la meme chose. */
constexpr uint32_t empreintesPrototype[] = {
    0x1b026384u, // Trap
    0xe931590bu, // Drill UK (0.16 : caisse sur 2.4 et 4.3, demande de Zomban ; le prototype la met sur 3 et 4.2)
    0xbb0d24e7u, // Phonk
    0x941f5e54u, // Boom bap
    0x741b5d9cu, // Lo-fi
    0x43632911u, // Hip-hop
    0x1df85e75u, // Downtempo
    0x03442ecdu, // Folktronica
    0x790dee7bu, // House
    0xf7c00750u, // Deep house
    0xa155f0c6u, // Organic house
    0xbf8ff00cu, // UK garage
    0x363318f7u, // UK bass
    0xdd718457u, // Dance
    0xa56aee04u, // Techno
    0xaca63e5du, // Dub techno
    0x3c370a78u, // Minimal
    0xd01f527bu, // Hard techno
    0x72ec2d37u, // Industrial
    0xba799857u, // Trance
    0x6564bdb7u, // Progressive
    0x5b7c1babu, // Psytrance
    0x0ba1760bu, // Psydub
    0xb07a7500u, // Dubstep
    0x194f1261u, // Riddim
    0x13421413u, // Halftime
    0x4893042au, // Mid-tempo
    0x7ca9b972u, // Drum & bass
    0x1c8d3c04u, // Liquid
    0x35801942u, // Jungle
    0x479c0dd4u, // Breakbeat
    0xbf321ca0u, // Rock
    0x7e1204bcu, // Métal
    0x626170aeu, // Funk
    0x78428ba0u, // Afro house
    0xbcd3d9deu, // Amapiano
    0xd896667fu, // Dembow
    0x0dd964b3u, // Afrobeat
    0x31009447u, // Reggae one drop
    0x56363276u, // Deep dubstep (0.34 : nouveau, pas dans le prototype)
    0x2e5c8e5au, // Trip-hop (0.34)
    0xcef8e92du, // Électro (0.34)
    0x385be212u, // IDM / Glitch (0.34)
    0x85155925u, // Djembé (31/12, Drum Machine 0.9)
    0x336755b6u, // Taïko (31/12, Drum Machine 0.9)
    0xf3526a9bu, // Chamane (31/12, Drum Machine 0.9)
    0xa9425e48u, // Derbouka (31/12, Drum Machine 0.9)
    0xbfa0a375u, // Tribal techno (31/12, Drum Machine 0.9)
    0x2400e7e3u, // Batucada (31/12, Drum Machine 0.9)
};

uint32_t fnv (const std::string& s)
{
    uint32_t h = 0x811c9dc5u;
    for (const unsigned char c : s)
    {
        h ^= c;
        h *= 0x01000193u;
    }
    return h;
}

std::string jouer (const dds::Reglages& r, const dds::Calques& cq, int mesures)
{
    dds::Motif a, b;
    dds::generer (r, a, b);
    const auto kit = dds::kitDu (dds::styleDuRang (r.style));
    std::string t;
    for (int bar = 0; bar < mesures; ++bar)
        for (int v = 0; v < dds::nbPistes; ++v)
        {
            for (int s = 0; s < 16; ++s)
            {
                const auto c = dds::caseJouee (r, kit, cq, a, b, bar, s, v);
                t += c.x.on ? " " + std::to_string (c.x.vel) + "/" + std::to_string (c.x.roll) : std::string (" .");
            }
            t += "\n";
        }
    return t;
}

/** Arc : 6 styles x 4 reglages (longueur, forme, profondeur, longueur de fill), 16 mesures, comme le prototype 0.0.68. */
constexpr uint32_t empreintesArc[] = {
    0x28343669u, 0x286a01c8u, 0x15aba794u, 0x02c663e3u, 0x65671616u, 0x66c560b9u, 0x45b9b404u, 0xc99d181du,
    0x8d477fc2u, 0xf43811eeu, 0x4c7a069eu, 0xfb3a9602u, 0x5ee228adu, 0xd5ef2613u, 0x422609fau, 0x13f0bf61u,
    0x30e427d4u, 0x44dd5665u, 0x175cfd96u, 0x9bdceac6u, 0xfd52bc25u, 0x231a0944u, 0xef3e1279u, 0xe7124bc7u,
};

constexpr uint32_t empreintesJeu[] = { 0xc1a13d6du, 0x4a696c06u, 0x72a854c8u, 0xec2306f5u, 0xe20aa7dcu, 0x01479ecfu, 0xabed4cc8u, 0x1c0d09a5u, 0x07095fb0u, 0x43086161u, 0xa463be6eu, 0x5536ddddu, 0x871c4d9au, 0x654758feu, 0xd9675ec2u, 0x99875889u, 0x307b1bf4u, 0x52c18c0au, 0xb58eb010u, 0x767af01fu, 0x68417601u, 0x8844becbu, 0xdbac2698u, 0x5766822bu, 0x1929bb58u, 0x86c4b066u, 0x1d49686au, 0x2d4af72cu, 0xf024060cu, 0xa65cae8cu, 0x2b454f60u, 0x2452ee5fu, 0xf5ddd693u, 0xa510ced4u, 0xd2255e5du, 0xa15bebd9u };

constexpr uint32_t empreintesMesures[] = { 0x4cfa1073u, 0x8e220e87u, 0x93a8ec12u, 0x2f23aebdu, 0xc23c04f8u, 0xd3b210d0u, 0x94d61b26u, 0x30e6a76bu, 0x47db9ee4u, 0xf05a4d1au, 0xa8d0a61eu, 0xe8cba5a7u, 0xa95200fcu, 0x53be6025u, 0x0617f54au, 0x80c03c4au, 0x01aa073cu, 0xe61c92edu, 0xb5a3c362u, 0x5a9fa824u, 0xeb009746u, 0x9a5f9134u, 0x8fe9c2b4u, 0x51f9d3abu, 0xf45b69e5u, 0x653de5b6u, 0x0f2e2583u, 0x26b1007au, 0xc533f3ceu, 0xf5644db8u, 0x4a0dd209u, 0xcddc06aeu, 0x4fc258a7u, 0x1445bcd4u, 0x778419e5u, 0x014c5c5du, 0xa837d3feu, 0x595dc9e0u, 0xd22c35a1u, 0x4c725ec8u, 0x32f2394bu, 0xf27eb8cdu, 0x10b3e739u, 0x35969b85u, 0x9c05ca08u, 0x0ea3ca4bu, 0x2beb663eu, 0x5c0c22b9u, 0x1f9cbc00u, 0xebbf2a64u, 0x81a4519du, 0x88ab5834u, 0xb744387au, 0x74db92dfu, 0xeffd5fd8u, 0x4c26aaf8u, 0xbf73cc92u, 0xb1a67193u, 0x3f04a5f4u, 0xc445d257u, 0x4e3ef40eu, 0x3df27d8eu, 0x91eacb9bu, 0xc0b6bad7u };

constexpr uint32_t empreintesHauteur[] = { 0xdd8e75a5u, 0xdd8e75a5u, 0xdd8e75a5u, 0xdd8e75a5u, 0xaaba52fcu, 0xf9462664u, 0xb90b551au, 0x23eefeffu, 0x9a226c81u, 0xe6377f0au, 0x1cb76e74u, 0xe6377f0au, 0x845713bcu, 0x7cae1c17u, 0x254f2f37u, 0x0d358d64u, 0x7d18a987u, 0x3ae34c0bu, 0xf4a52de8u, 0x8a36c32eu, 0xa7b5b311u, 0xeb73014bu, 0xf9170715u, 0x302253ffu, 0xf36bd5f6u, 0x3566f8feu, 0xfc566ed5u, 0x3566f8feu, 0xa5878df0u, 0xb54a9acbu, 0x4fc4ebb7u, 0x171462c3u, 0xe7c84d07u, 0xc33484e5u, 0x4ab4101fu, 0xc33484e5u, 0xecb740fbu, 0xdf5aa683u, 0x3edcae17u, 0xd5975283u, 0x2296c6fau, 0x06fe35cau, 0x5bd2e90bu, 0x06fe35cau, 0xfa2e4429u, 0x00c2e66bu, 0xbf282812u, 0x21fc53cau, 0xf26f54ecu, 0x58d5f41bu, 0x393fe61bu, 0xf83b3369u, 0x3523f7a9u, 0xb0ccce4du, 0x114faa79u, 0xe2c7bc8au, 0xe82605ccu, 0x770c0cb1u, 0x2b2544bfu, 0x25287696u, 0xaee82699u, 0x77930734u, 0x35e8517eu, 0xb1a0850eu };

constexpr uint32_t empreintesCourbes[] = { 0x987640d0u, 0x5f598513u, 0xb8bf4c4du, 0x356aca9au, 0x1ffc9127u, 0xf501f941u, 0xa6430f8du, 0x4edec671u, 0x32a2855du, 0xc3c216f6u, 0xda6088a8u, 0x3c868d85u, 0x9d15d188u, 0x7a42380fu, 0xc97c7aacu, 0x0adde408u, 0x8b26561bu, 0x040a7c7bu, 0x6ae8dd5du, 0x01b6153eu, 0x106e5cc2u, 0xac245c2bu, 0x4c2f6fddu, 0x285b5476u, 0x561119bfu, 0xc642cdd3u, 0x11813e7bu, 0x941139a5u, 0x8aae34a5u, 0x424cd40fu };

constexpr uint32_t empreintesEvolution[] = { 0x071cfc22u, 0x58ff7c92u, 0x9f0a37d7u, 0x1b71cdb3u, 0x67f1118eu, 0xf9ca55f9u, 0x84ea3ee7u, 0x6e5d09fcu, 0x3915abdfu, 0x521704f7u, 0xddde9731u, 0x6007d86cu };

constexpr uint32_t empreintesGroupes[] = { 0xf6cae838u, 0x5955183du, 0x3224c18au, 0x4f30eec8u, 0xe40941a9u, 0xc414e68du, 0xbc2fb619u, 0x8414552du, 0x473e6b9fu, 0xae449d63u, 0x1fb818fcu, 0xf8803044u };

constexpr uint32_t empreintesConditions[] = { 0x7c7432c8u, 0xba6d584fu, 0xdac59ad7u, 0xae92c9deu, 0x382a47afu, 0x6aadad12u, 0xbc767d64u, 0x88c30d8eu, 0x895e60c5u, 0x7120ae68u, 0x5356d938u, 0x4ca4533au };

std::string jouerArc (const dds::Reglages& r, const dds::Calques& cq, int mesures)
{
    dds::Motif a, b;
    dds::generer (r, a, b);
    static dds::CacheArc cache;
    cache.vider();
    const auto kit = dds::kitDu (dds::styleDuRang (r.style));
    std::string t;
    for (int bar = 0; bar < mesures; ++bar)
    {
        const dds::Motif *A, *B;
        cache.motifs (r, nullptr, dds::arcQ (cq, bar), a, b, A, B);
        for (int v = 0; v < dds::nbPistes; ++v)
        {
            for (int s = 0; s < 16; ++s)
            {
                const auto c = dds::caseJouee (r, kit, cq, *A, *B, bar, s, v);
                t += c.x.on ? " " + std::to_string (c.x.vel) + "/" + std::to_string (c.x.roll) : std::string (" .");
            }
            t += "\n";
        }
    }
    return t;
}

int compter (const dds::Motif& m)
{
    int n = 0;
    for (const auto& l : m.pistes)
        for (const auto& p : l.pas)
            n += p.on;
    return n;
}
} // namespace

int main()
{
    std::printf ("Drum Sequencer : tests du moteur\n");
    const int nb = dds::catalogue().nb;
    verifier (nb == static_cast<int> (sizeof (empreintesPrototype) / sizeof (uint32_t)), "catalogue",
              std::to_string (nb) + " styles proposes en V1");

    // 1. Identique au prototype, style par style.
    int differents = 0;
    std::string liste;
    for (int i = 0; i < nb && i < static_cast<int> (sizeof (empreintesPrototype) / sizeof (uint32_t)); ++i)
    {
        dds::Reglages r;
        r.fillsPrototype = true;
        r.style = i;
        r.graine = 77;
        r.variation = 0.5f;
        if (ecart ("empreintesPrototype", i, fnv (jouer (r, {}, 8)), empreintesPrototype[i]) != 0)
        {
            ++differents;
            liste += std::string (dds::styleDuRang (i).nom) + " ";
        }
    }
    verifier (differents == 0, "prototype", differents == 0 ? "8 mesures identiques au prototype pour chaque style" : "differents : " + liste);

    // 2. Determinisme : memes reglages = meme grille.
    {
        dds::Reglages r;
        r.fillsPrototype = true;
        r.style = 3;
        r.graine = 4242;
        verifier (jouer (r, {}, 4) == jouer (r, {}, 4), "determinisme", "meme graine, meme lecture");
        dds::Reglages r2 = r;
        r2.graine = 4243;
        verifier (jouer (r, {}, 4) != jouer (r2, {}, 4), "graine", "une autre graine change le groove");
    }

    // 3. Chaque style a un kick et des hats ou percus ; velocites valides.
    {
        bool ok = true;
        std::string pb;
        for (int i = 0; i < nb; ++i)
            for (uint32_t g = 1; g < 40; g += 7)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                r.style = i;
                r.graine = g;
                dds::Motif a, b;
                dds::generer (r, a, b);
                int kick = 0, autres = 0;
                for (int s = 0; s < 16; ++s)
                {
                    kick += a.pistes[0].pas[s].on;
                    for (int v = 4; v < 12; ++v)
                        autres += a.pistes[v].pas[s].on;
                    for (int v = 0; v < 12; ++v)
                    {
                        const auto& p = a.pistes[v].pas[s];
                        if (p.on && (p.vel < 1 || p.vel > 127 || p.roll < 1 || p.roll > 6 || p.prob > 100))
                            ok = false;
                    }
                }
                if (kick == 0 || autres == 0)
                {
                    ok = false;
                    pb = dds::styleDuRang (i).nom;
                }
            }
        verifier (ok, "styles", ok ? "kick, hats ou percus, valeurs valides partout" : "probleme : " + pb);
    }

    // 4. Gestes : densite haute = plus de notes que densite basse (en moyenne sur les styles).
    {
        long bas = 0, haut = 0;
        for (int i = 0; i < nb; ++i)
            for (uint32_t g = 1; g < 20; g += 3)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                r.style = i;
                r.graine = g;
                dds::Motif a, b;
                r.densite = 0.05f;
                dds::generer (r, a, b);
                bas += compter (a);
                r.densite = 0.95f;
                dds::generer (r, a, b);
                haut += compter (a);
            }
        verifier (haut > bas * 1.3, "densite", std::to_string (bas) + " notes a 5 %, " + std::to_string (haut) + " a 95 %");
    }

    // 5. Intensite : le niveau 5 est plus charge que le niveau 1.
    {
        long n1 = 0, n5 = 0;
        for (int i = 0; i < nb; ++i)
        {
            dds::Reglages r;
            r.fillsPrototype = true;
            r.style = i;
            dds::Motif a, b;
            r.intensite = 1;
            dds::generer (r, a, b);
            n1 += compter (a);
            r.intensite = 5;
            dds::generer (r, a, b);
            n5 += compter (a);
        }
        verifier (n5 > n1, "intensite", std::to_string (n1) + " notes au niveau 1, " + std::to_string (n5) + " au niveau 5");
    }

    // Arc : identique au prototype (le point Densite / Energie bouge mesure par mesure, fill de fin d'arc 2 fois plus long).
    {
        const char* styles[] = { "Trap", "House", "Techno", "Rock", "Dubstep", "Drum & bass" };
        static constexpr int arcs[] = { 8, 16, 8, 16 }, formes[] = { 0, 2, 3, 1 }, longueurs[] = { 4, 16, 8, 16 };
        static constexpr double profondeurs[] = { 0.2, 0.35, 0.5, 0.2 };
        int faux = 0, k = 0;
        for (const char* nom : styles)
            for (int cfg = 0; cfg < 4; ++cfg, ++k)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                for (int i = 0; i < nb; ++i)
                    if (std::strcmp (dds::styleDuRang (i).nom, nom) == 0)
                        r.style = i;
                r.graine = 77;
                dds::Calques cq;
                cq.arc = arcs[cfg];
                cq.arcForme = formes[cfg];
                cq.arcProfondeur = profondeurs[cfg];
                cq.longueurFill = longueurs[cfg];
                faux += ecart ("empreintesArc", k, fnv (jouerArc (r, cq, 16)), empreintesArc[k]);
            }
        verifier (faux == 0, "arc identique au prototype", std::to_string (24 - faux) + " reglages sur 24");
    }

    // Onglet Jeu : dialogue, type de fill (auto, qui tourne, fixe), break verrouille, variations fixes ou gardees.
    {
        const char* styles[] = { "Trap", "House", "Techno", "Rock", "Dubstep", "Drum & bass" };
        int faux = 0, k = 0;
        for (const char* nom : styles)
            for (int cfg = 0; cfg < 6; ++cfg, ++k)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                for (int i = 0; i < nb; ++i)
                    if (std::strcmp (dds::styleDuRang (i).nom, nom) == 0)
                        r.style = i;
                r.graine = 77;
                dds::Calques cq;
                bool V[4] = { false, false, true, false }, F[4] = { false, false, false, true };
                if (cfg == 0)
                    r.dialogue = 0;
                if (cfg == 1)
                {
                    r.dialogue = 0.8;
                    cq.modeFill = 1;
                    F[1] = true;
                }
                if (cfg == 2)
                {
                    cq.modeFill = 2 + 2;
                    cq.varChangent = false;
                    V[1] = true;
                }
                if (cfg == 3)
                {
                    cq.modeFill = 2 + 7;
                    cq.varVerrou = 2;
                    V[0] = true;
                }
                if (cfg == 4)
                {
                    cq.modeFill = 2 + 1;
                    cq.longueurFill = 16;
                    F[2] = true;
                }
                if (cfg == 5)
                {
                    cq.modeFill = 1;
                    cq.longueurFill = 8;
                    F[0] = F[1] = F[2] = true;
                }
                for (int q = 0; q < 4; ++q)
                {
                    cq.variation[q] = V[q];
                    cq.fill[q] = F[q];
                }
                if (cfg == 5)
                {
                    const auto d = dds::descFill (r, dds::kitDu (dds::styleDuRang (r.style)), cq, 9);
                    cq.fillVerrou = true;
                    cq.fillSd = d.sd;
                    cq.fillTy = d.ty;
                }
                faux += ecart ("empreintesJeu", k, fnv (jouerArc (r, cq, 12)), empreintesJeu[k]);
            }
        verifier (faux == 0, "onglet Jeu identique au prototype", std::to_string (36 - faux) + " reglages sur 36");
    }

    // Mesures impaires, ternaire et polymetrie : identiques au prototype.
    {
        const char* styles[] = { "Trap", "House", "Techno", "Rock", "Dubstep", "Drum & bass", "Boom bap", "Afro house" };
        static constexpr int Ns[] = { 12, 6, 20, 14, 18, 10, 16, 16 };
        int faux = 0, k = 0;
        for (const char* nom : styles)
            for (int cfg = 0; cfg < 8; ++cfg, ++k)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                for (int i = 0; i < nb; ++i)
                    if (std::strcmp (dds::styleDuRang (i).nom, nom) == 0)
                        r.style = i;
                r.graine = 77;
                r.pas = Ns[cfg];
                dds::Calques cq;
                if (cfg == 6)
                {
                    r.longueur[5] = 12;
                    r.longueur[9] = 6;
                    r.longueur[10] = 10;
                    r.longueur[11] = 14;
                }
                if (cfg == 7)
                {
                    r.longueur[4] = 8;
                    r.longueur[8] = 24;
                    r.longueur[2] = 32;
                    cq.longueurFill = 16;
                }
                dds::Motif a, b;
                dds::generer (r, a, b);
                const auto kit = dds::kitDu (dds::styleDuRang (r.style));
                std::string t;
                for (int bar = 0; bar < 8; ++bar)
                    for (int v = 0; v < dds::nbPistes; ++v)
                    {
                        for (int s = 0; s < r.pas; ++s)
                        {
                            const auto c = dds::caseJouee (r, kit, cq, a, b, bar, s, v);
                            t += c.x.on ? " " + std::to_string (c.x.vel) + "/" + std::to_string (c.x.roll) + (c.x.span > 1 ? "s" : "") : std::string (" .");
                        }
                        t += "\n";
                    }
                faux += ecart ("empreintesMesures", k, fnv (t), empreintesMesures[k]);
            }
        verifier (faux == 0, "mesures impaires, ternaire et polymetrie identiques au prototype", std::to_string (64 - faux) + " reglages sur 64");
    }

    // 5c. Hauteur (0.8) : rolls de hats qui glissent, percus melodiques dans la gamme, variations de hauteur.
    {
        const char* styles[] = { "Trap", "Drill UK", "Afro house", "Amapiano", "Deep house", "Dubstep", "Techno", "Downtempo" };
        const int Ns[] = { 16, 16, 16, 16, 12, 16, 16, 14 }, GM[] = { 0, 1, 2, 3, 4, 5, 1, 0 };
        int faux = 0, k = 0, hauteurs = 0;
        for (const char* nom : styles)
            for (int cfg = 0; cfg < 8; ++cfg, ++k)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                for (int i = 0; i < nb; ++i)
                    if (std::strcmp (dds::styleDuRang (i).nom, nom) == 0)
                        r.style = i;
                r.graine = 77;
                r.pas = Ns[cfg];
                r.gamme = GM[cfg];
                if (cfg == 5)
                    r.complexite = 0.85;
                if (cfg == 6)
                    r.complexite = 0.1;
                dds::Calques cq;
                dds::Motif a, b;
                dds::generer (r, a, b);
                const auto kit = dds::kitDu (dds::styleDuRang (r.style));
                std::string t;
                for (int bar = 0; bar < 8; ++bar)
                    for (int v = 0; v < dds::nbPistes; ++v)
                    {
                        for (int s = 0; s < r.pas; ++s)
                        {
                            const auto c = dds::caseJouee (r, kit, cq, a, b, bar, s, v);
                            hauteurs += c.x.on && (c.x.aPt || c.x.gl != 0);
                            t += c.x.on ? " " + std::to_string (c.x.vel) + "/" + std::to_string (c.x.roll) + (c.x.span > 1 ? "s" : "")
                                              + (c.x.aPt ? "^" + std::to_string (c.x.pt) : "") + (c.x.gl != 0 ? "~" + std::to_string (c.x.gl) : "")
                                        : std::string (" .");
                        }
                        t += "\n";
                    }
                faux += ecart ("empreintesHauteur", k, fnv (t), empreintesHauteur[k]);
            }
        verifier (faux == 0 && hauteurs > 100, "hauteurs (glisses, percus melodiques, gammes) identiques au prototype",
                  std::to_string (64 - faux) + " reglages sur 64, " + std::to_string (hauteurs) + " notes avec hauteur");
    }

    // 5d. Courbes CC (0.8) : presets du style, valeurs pas a pas et pitch des pistes identiques au prototype.
    {
        const char* styles[] = { "Trap", "Drill UK", "Afro house", "House", "Techno", "Dubstep", "Rock", "Downtempo", "Boom bap", "Psytrance" };
        const char* P[] = { "Pitch", "Filtre", "Decay", "Volume", "Pan", "Effet", "CC" };
        const char* G[] = { "g:ks", "g:kicks", "g:snares", "g:hats", "g:perc", "g:all" };
        const char* F[] = { "rampe", "lfo", "pas", "accents", "souffle", "dessin" };
        int faux = 0, k = 0;
        for (const char* nom : styles)
            for (int cfg = 0; cfg < 3; ++cfg, ++k)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                for (int i = 0; i < nb; ++i)
                    if (std::strcmp (dds::styleDuRang (i).nom, nom) == 0)
                        r.style = i;
                r.graine = 77;
                r.pas = cfg == 2 ? 12 : 16;
                r.forme = cfg == 1 ? 2 : 0;
                dds::Calques cq;
                cq.longueurFill = cfg == 2 ? 16 : 4;
                dds::Motif a, b;
                dds::generer (r, a, b);
                const auto kit = dds::kitDu (dds::styleDuRang (r.style));
                dds::Courbes cs;
                cs.nb = dds::courbes::generer (dds::styleDuRang (r.style), 1234 + cfg * 7, cs.c);
                std::string t;
                for (int i = 0; i < cs.nb; ++i)
                {
                    const auto& c = cs.c[i];
                    if (i)
                        t += ";";
                    t += std::string (P[c.par]) + "," + G[c.cible] + "," + F[c.forme] + "," + std::to_string (c.lo) + "," + std::to_string (c.hi) + ","
                         + std::to_string (c.rng) + "," + std::to_string (c.cc);
                }
                t += "\n";
                for (int bar = 0; bar < 8; ++bar)
                {
                    for (int i = 0; i < cs.nb; ++i)
                    {
                        for (int s = 0; s < r.pas; ++s)
                            t += " " + std::to_string (dds::courbes::valeur (cs.c[i], r, kit, cq, a, b, bar, s, true));
                        t += "\n";
                    }
                    for (int v = 0; v < 12; ++v)
                    {
                        for (int s = 0; s < r.pas; ++s)
                            t += " " + std::to_string (dds::courbes::pitchDe (cs, r, kit, cq, a, b, bar, s, v, true));
                        t += "\n";
                    }
                }
                faux += ecart ("empreintesCourbes", k, fnv (t), empreintesCourbes[k]);
            }
        verifier (faux == 0, "courbes CC (presets, valeurs, pitch) identiques au prototype", std::to_string (30 - faux) + " reglages sur 30");
    }

    // 5d bis. Courbes vivantes (0.12) : l'energie change l'amplitude, une mesure « Var » joue une variante, rien ne sort de 0-127.
    {
        dds::Reglages r;
        r.fillsPrototype = true;
        r.graine = 77;
        r.courbesVivantes = 1.0;
        dds::Calques cq;
        dds::Motif a, b;
        dds::generer (r, a, b);
        const auto kit = dds::kitDu (dds::styleDuRang (r.style));
        bool amplitude = true, variante = true, bornes = true;
        for (int f = 0; f < 5; ++f)
        {
            auto c = dds::courbes::nouvelle (dds::courbes::filtre, dds::courbes::gHats, 500 + f, f);
            c.lo = 0;
            c.hi = 127;
            const auto ecart = [&] (double e, bool var) {
                auto rr = r;
                rr.energie = e;
                rr.complexite = 0.9;
                auto q = cq;
                q.variation[1] = var;
                int mn = 127, mx = 0;
                std::string t;
                for (int s = 0; s < 16; ++s)
                {
                    const int v = dds::courbes::valeur (c, rr, kit, q, a, b, 1, s, true);
                    bornes = bornes && v >= 0 && v <= 127;
                    mn = std::min (mn, v);
                    mx = std::max (mx, v);
                    t += std::to_string (v) + ",";
                }
                return std::make_pair (mx - mn, t);
            };
            if (f != 3)
            {
                amplitude = amplitude && ecart (0.0, false).first < ecart (1.0, false).first;
                variante = variante && ecart (0.5, false).second != ecart (0.5, true).second;
            }
        }
        verifier (amplitude && variante && bornes, "courbes vivantes : energie = amplitude, mesure Var = variante, valeurs bornees");
    }

    // 5e. Evolution (0.9) : 6 cycles d'evolution cumulee, identiques au prototype (evolve).
    {
        const char* styles[] = { "Trap", "House", "Techno", "Afro house", "Rock", "Dubstep" };
        int faux = 0, k = 0;
        for (const char* nom : styles)
            for (int cfg = 0; cfg < 2; ++cfg, ++k)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                for (int i = 0; i < nb; ++i)
                    if (std::strcmp (dds::styleDuRang (i).nom, nom) == 0)
                        r.style = i;
                r.graine = 77;
                r.pas = cfg == 1 ? 12 : 16;
                auto ed = std::make_unique<dds::Editions>();
                if (cfg == 1)
                {
                    ed->evolue[0] = 1;
                    ed->evolue[6] = 2;
                }
                auto a0 = std::make_unique<dds::Motif>(), b0 = std::make_unique<dds::Motif>();
                dds::generer (r, *a0, *b0, ed.get());
                auto E = std::make_unique<dds::Evolution>();
                std::string t;
                for (int cy = 1; cy <= 6; ++cy)
                {
                    const dds::Motif *A, *B;
                    E->aller (r, cfg == 1 ? 0.9 : 0.5, *ed, *a0, *b0, cy, A, B);
                    for (int v = 0; v < 12; ++v)
                    {
                        for (int s = 0; s < r.pas; ++s)
                        {
                            const auto& x = A->pistes[v].pas[s];
                            t += x.on ? " " + std::to_string (x.vel) + "/" + std::to_string (x.prob) + "/" + std::to_string (x.roll) : std::string (" .");
                        }
                        t += "\n";
                    }
                }
                faux += ecart ("empreintesEvolution", k, fnv (t), empreintesEvolution[k]);
            }
        verifier (faux == 0, "evolution cycle apres cycle identique au prototype", std::to_string (12 - faux) + " reglages sur 12");
        // 0.40.2 : refaite par tranches (un reglage bouge tard dans le morceau) = la meme que d'un coup ou cycle par cycle
        dds::Reglages r;
        r.graine = 77;
        r.forme = 1;
        auto ed = std::make_unique<dds::Editions>();
        auto a0 = std::make_unique<dds::Motif>(), b0 = std::make_unique<dds::Motif>();
        dds::generer (r, *a0, *b0, ed.get());
        auto pas = std::make_unique<dds::Evolution>(), coup = std::make_unique<dds::Evolution>(), tranches = std::make_unique<dds::Evolution>();
        const auto texte = [&] (const dds::Motif& m)
        {
            std::string t;
            for (const auto& p : m.pistes)
                for (int s = 0; s < r.pas; ++s)
                    t += std::to_string (p.pas[s].on) + "/" + std::to_string (p.pas[s].vel) + "/" + std::to_string (p.pas[s].prob) + "/" + std::to_string (p.pas[s].roll) + " ";
            return t;
        };
        const dds::Motif *A = nullptr, *B = nullptr, *C = nullptr, *D = nullptr;
        for (int cy = 1; cy <= 61; ++cy)
            pas->aller (r, 0.7, *ed, *a0, *b0, cy, A, B);
        coup->aller (r, 0.7, *ed, *a0, *b0, 61, C, D);
        int tours = 1;
        tranches->depart (*ed, *a0, *b0);
        while (! tranches->avancer (r, 0.7, 61, 8))
            ++tours;
        verifier (texte (*A) == texte (*C) && texte (*B) == texte (*D) && texte (tranches->a) == texte (*A) && texte (tranches->b) == texte (*B) && tours == 8,
                  "evolution refaite par tranches = la meme", std::to_string (tours) + " tours");
        const dds::Motif *E1, *F1, *E2, *F2; // et le cycle d'avant reste juste
        pas->aller (r, 0.7, *ed, *a0, *b0, 60, E1, F1);
        coup->aller (r, 0.7, *ed, *a0, *b0, 60, E2, F2);
        verifier (texte (*E1) == texte (*E2) && texte (*F1) == texte (*F2), "evolution : le cycle precedent aussi", "");
    }

    // 5f. Style par groupe (0.10, G1) : kick+snare, hats, percus d'un autre style ; percus nommees par leur style.
    {
        struct C
        {
            const char *m, *k, *h, *p;
        };
        const C cfgs[] = { { "Trap", nullptr, "House", "Afro house" }, { "House", "Techno", nullptr, nullptr }, { "Rock", nullptr, nullptr, "Afro house" },
                           { "Afro house", "Trap", "Drill UK", nullptr }, { "Techno", "Boom bap", "Trap", "House" }, { "Dubstep", nullptr, nullptr, "Rock" } };
        const auto F = [&] (const char* n) {
            for (int i = 0; i < nb; ++i)
                if (std::strcmp (dds::styleDuRang (i).nom, n) == 0)
                    return i;
            return -1;
        };
        int faux = 0, k = 0;
        for (const auto& c : cfgs)
            for (int cfg = 0; cfg < 2; ++cfg, ++k)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                r.style = F (c.m);
                r.graine = 77;
                r.pas = cfg == 1 ? 12 : 16;
                const char* g[3] = { c.k, c.h, c.p };
                for (int i = 0; i < 3; ++i)
                    r.styleGroupe[i] = g[i] != nullptr ? F (g[i]) : -1;
                dds::Calques cq;
                dds::Motif a, b;
                dds::generer (r, a, b);
                const auto kit = dds::kitDe (r);
                std::string t;
                for (int bar = 0; bar < 8; ++bar)
                    for (int v = 0; v < 12; ++v)
                    {
                        for (int s = 0; s < r.pas; ++s)
                        {
                            const auto x = dds::caseJouee (r, kit, cq, a, b, bar, s, v).x;
                            t += x.on ? " " + std::to_string (x.vel) + "/" + std::to_string (x.roll) + (x.span > 1 ? "s" : "") + (x.aPt ? "^" + std::to_string (x.pt) : "")
                                            + (x.gl != 0 ? "~" + std::to_string (x.gl) : "")
                                      : std::string (" .");
                        }
                        t += "\n";
                    }
                for (int v = 8; v < 12; ++v)
                    t += std::string (v > 8 ? "," : "") + kit.son[v] + ":" + std::to_string (kit.note[v]);
                t += "\n";
                faux += ecart ("empreintesGroupes", k, fnv (t), empreintesGroupes[k]);
            }
        verifier (faux == 0, "style par groupe identique au prototype", std::to_string (12 - faux) + " reglages sur 12");
    }

    // 5c. Conditions par pas (1:2, 4:4, FILL, PRE...) posees par le generateur, comme le prototype.
    {
        static const char* CDS[] = { "1:2", "2:2", "1:4", "2:4", "3:4", "4:4", "FILL", "!FILL", "PRE" };
    {
        struct C
        {
            const char *m, *k, *h, *p;
        };
        const C cfgs[] = { { "Trap", nullptr, "House", "Afro house" }, { "House", "Techno", nullptr, nullptr }, { "Rock", nullptr, nullptr, "Afro house" },
                           { "Afro house", "Trap", "Drill UK", nullptr }, { "Techno", "Boom bap", "Trap", "House" }, { "Dubstep", nullptr, nullptr, "Rock" } };
        const auto F = [&] (const char* n) {
            for (int i = 0; i < nb; ++i)
                if (std::strcmp (dds::styleDuRang (i).nom, n) == 0)
                    return i;
            return -1;
        };
        int faux = 0, k = 0;
        for (const auto& c : cfgs)
            for (int cfg = 0; cfg < 2; ++cfg, ++k)
            {
                dds::Reglages r;
                r.fillsPrototype = true;
                r.style = F (c.m);
                r.graine = 77;
                r.pas = 16;
                r.densite = 0.6;
                r.complexite = cfg == 1 ? 0.95 : 0.7;
                const char* g[3] = { c.k, c.h, c.p };
                for (int i = 0; i < 3; ++i)
                    r.styleGroupe[i] = g[i] != nullptr ? F (g[i]) : -1;
                dds::Calques cq;
                dds::Motif a, b;
                dds::generer (r, a, b);
                const auto kit = dds::kitDe (r);
                std::string t;
                for (int bar = 0; bar < 8; ++bar)
                    for (int v = 0; v < 12; ++v)
                    {
                        for (int s = 0; s < r.pas; ++s)
                        {
                            const auto x = dds::caseJouee (r, kit, cq, a, b, bar, s, v).x;
                            t += x.on ? " " + std::to_string (x.vel) + "/" + std::to_string (x.roll) + (x.span > 1 ? "s" : "") + (x.aPt ? "^" + std::to_string (x.pt) : "")
                                            + (x.gl != 0 ? "~" + std::to_string (x.gl) : "") + (x.cd != 0 ? "@" + std::string (CDS[x.cd - 1]) : "")
                                      : std::string (" .");
                        }
                        t += "\n";
                    }
                for (int v = 8; v < 12; ++v)
                    t += std::string (v > 8 ? "," : "") + kit.son[v] + ":" + std::to_string (kit.note[v]);
                t += "\n";
                faux += ecart ("empreintesConditions", k, fnv (t), empreintesConditions[k]);
            }
        verifier (faux == 0, "conditions par pas identiques au prototype", std::to_string (12 - faux) + " reglages sur 12");
    }
    }

    // 6. Fills : chaque fill est un nouveau break (deux passages de la mesure 4 different le plus souvent).
    {
        int differents4 = 0;
        for (int i = 0; i < nb; ++i)
        {
            dds::Reglages r;
            r.fillsPrototype = true;
            r.style = i;
            dds::Calques cq;
            cq.longueurFill = 8;
            const auto t = jouer (r, cq, 16);
            // compare les mesures 3 et 7 (deux fills) sur toutes les pistes
            std::string m3, m7;
            size_t pos = 0;
            for (int l = 0; l < 16 * 12; ++l)
            {
                const auto fin = t.find ('\n', pos);
                const auto s = t.substr (pos, fin - pos);
                if (l / 12 == 3)
                    m3 += s;
                if (l / 12 == 7)
                    m7 += s;
                pos = fin + 1;
            }
            differents4 += m3 != m7;
        }
        verifier (differents4 * 2 > nb, "fills", std::to_string (differents4) + " styles sur " + std::to_string (nb) + " : fill different au passage suivant");
    }

    // 7. Mutation : dose 1 change quelques pistes, dose 5 change la graine.
    {
        dds::Reglages r;
        r.fillsPrototype = true;
        dds::muter (r, 1, 12345);
        int changees = 0;
        for (int v = 0; v < dds::nbPistes; ++v)
            changees += r.decalage[v] != 0;
        verifier (changees >= 1 && changees <= 2 && r.graine == 1, "mutation dose 1", std::to_string (changees) + " piste(s) changee(s)");
        dds::Reglages r5;
        r5.fillsPrototype = true;
        dds::muter (r5, 5, 12345);
        verifier (r5.graine != 1, "mutation dose 5", "nouvelle graine " + std::to_string (r5.graine));
    }

    // 0.13 : fill "batteur" (logique de Patafill) : beaucoup de sons, toms qui descendent, chaque fill different, deterministe
    {
        const char* styles[] = { "Rock", "House", "Techno", "Afro house", "Funk", "Drum & bass" };
        int pistesMin = 99, differents = 0, descend = 0, montent = 0;
        bool stable = true;
        for (const char* nom : styles)
        {
            dds::Reglages r;
            for (int i = 0; i < nb; ++i)
                if (std::strcmp (dds::styleDuRang (i).nom, nom) == 0)
                    r.style = i;
            r.graine = 31;
            dds::Calques cq;
            cq.modeFill = 2 + 8;
            cq.longueurFill = 16;
            for (int q = 0; q < 4; ++q)
            {
                cq.fill[q] = q == 3;
                cq.variation[q] = false;
            }
            static dds::Motif a, b;
            dds::generer (r, a, b, nullptr);
            const auto kit = dds::kitDe (r);
            const auto V = dds::batteur::voixDu (kit);
            bool pistes[dds::nbPistes] {};
            uint32_t avant = 0;
            for (int bar = 3; bar < 40; bar += 4)
            {
                uint32_t h = 2166136261u;
                for (int v = 0; v < dds::nbPistes; ++v)
                    for (int s = 0; s < 16; ++s)
                    {
                        const auto c = dds::caseJouee (r, kit, cq, a, b, bar, s, v);
                        const auto c2 = dds::caseJouee (r, kit, cq, a, b, bar, s, v);
                        stable = stable && c.x.on == c2.x.on && c.x.vel == c2.x.vel;
                        if (c.x.on && c.origine == dds::Origine::fill)
                            pistes[v] = true;
                        h = (h ^ (c.x.on ? 1u + c.x.vel : 0u)) * 16777619u;
                    }
                differents += h != avant;
                avant = h;
                // toms : le premier tom joue est-il plus aigu (rang plus petit) que le dernier ?
                int premier = -1, dernier = -1;
                for (int s = 0; s < 16; ++s)
                    for (int i = 0; i < V.nToms; ++i)
                        if (dds::caseJouee (r, kit, cq, a, b, bar, s, V.toms[i]).x.on)
                        {
                            if (premier < 0)
                                premier = i;
                            dernier = i;
                        }
                if (premier >= 0 && dernier != premier)
                    (dernier > premier ? descend : montent) += 1;
            }
            int n = 0;
            for (bool p : pistes)
                n += p;
            pistesMin = std::min (pistesMin, n);
        }
        verifier (pistesMin >= 4, "fill batteur : au moins 4 pistes par style", std::to_string (pistesMin) + " au minimum");
        verifier (differents >= 50, "fill batteur : chaque fill est un nouveau break", std::to_string (differents) + " sur 60");
        verifier (descend > montent, "fill batteur : les toms descendent plus souvent qu'ils ne montent",
                  std::to_string (descend) + " contre " + std::to_string (montent));
        verifier (stable, "fill batteur : deterministe");
    }

    // 0.13 : montee de batteur : unites de 2 ou 4 mesures, A A B A (les A partagent leur graine), fins variees
    {
        bool unites = true, theme = true;
        int fins[dds::drop::nbFins] {};
        const auto V = dds::batteur::voixDu (dds::kitDu (dds::styleDuRang (0)));
        for (uint32_t sd = 1; sd < 200; ++sd)
        {
            ++fins[dds::drop::finDe (sd, 3, V)];
            for (int nb : { 4, 8, 16, 32 })
            {
                const int G = dds::drop::mesuresParUnite (nb);
                for (int k = 0; k < nb; ++k)
                    unites = unites && dds::drop::graineUnite (sd, k, nb) == dds::drop::graineUnite (sd, (k / G) * G, nb);
                if (nb / G >= 4)
                    theme = theme && dds::drop::graineUnite (sd, 0, nb) == dds::drop::graineUnite (sd, G, nb)
                            && dds::drop::graineUnite (sd, 0, nb) != dds::drop::graineUnite (sd, 2 * G, nb)
                            && dds::drop::graineUnite (sd, 0, nb) == dds::drop::graineUnite (sd, 3 * G, nb);
            }
        }
        int sortes = 0;
        for (int n : fins)
            sortes += n > 0;
        verifier (unites, "montee : une phrase tient toute son unite (2 ou 4 mesures)");
        verifier (theme, "montee : forme A A B A");
        verifier (sortes == dds::drop::nbFins && fins[dds::drop::finRoulement] < 40, "montee : six fins, le roulement minoritaire",
                  std::to_string (fins[dds::drop::finRoulement]) + " roulements sur 199");
    }

    // 0.17 : roles et clave ; la snare garde son backbeat (le clap ne la remplace plus)
    {
        bool claveJouee = true, backbeat = true, neutre = true, stable = true;
        int snareSansBackbeat = 0;
        for (int st = 0; st < dds::catalogue().nb; ++st)
            for (uint32_t g = 1; g <= 12; ++g)
            {
                dds::Reglages r;
                r.style = st;
                r.graine = g * 11;
                dds::Motif a0, b0, a1, b1, a2, b2;
                dds::generer (r, a0, b0);
                r.claveDose = 1.0;
                dds::generer (r, a1, b1);
                dds::generer (r, a2, b2);
                stable = stable && std::memcmp (&a1, &a2, sizeof (a1)) == 0;
                const auto kit = dds::kitDe (r);
                dds::roles::Role ro[dds::maxPistes];
                dds::roles::resoudre (dds::styleDuRang (st), kit.son, r.role, ro);
                const uint32_t M = dds::roles::masque (dds::roles::modeleDuStyle (dds::styleDuRang (st), r.graine), 16, 0);
                for (int v = 0; v < dds::nbPistes; ++v)
                    if (ro[v] == dds::roles::clave)
                        for (int s = 0; s < 16; ++s)
                            if (((M >> s) & 1u) != 0)
                                claveJouee = claveJouee && a1.pistes[v].pas[s].on; // dose 1 : chaque accent est joue
                for (int s = 0; s < 16; ++s)
                    backbeat = backbeat && (! a0.pistes[2].pas[s].on || a1.pistes[2].pas[s].on); // la snare n'est jamais retiree
                bool sn = false;
                for (int s = 0; s < 16; ++s)
                    sn = sn || a1.pistes[2].pas[s].on;
                snareSansBackbeat += sn ? 0 : 1;
                r.claveDose = 0.0;
                dds::generer (r, a2, b2);
                neutre = neutre && std::memcmp (&a0, &a2, sizeof (a0)) == 0;
            }
        verifier (claveJouee, "roles : la piste Clave joue tous les accents de la clave a 100 %");
        verifier (backbeat, "roles : la snare n'est jamais retiree");
        verifier (snareSansBackbeat == 0, "snare : toujours presente (le clap ne la remplace plus)", std::to_string (snareSansBackbeat) + " patterns sans snare");
        verifier (neutre, "roles : influence 0 = moteur d'avant");
        verifier (stable, "roles : deterministe");
    }

    {
        // 0.22 : structure dessinee (arc et fills au crayon) et interactions
        using namespace dds;
        Structure st;
        inter::poserForme (st, 0, 16, 8, true);
        verifier (st.main == 1 && st.arc[0] < 0 && st.arc[15] > 0 && st.fill[7] == 9 && st.fill[15] == 2 && st.fill[3] == 0,
                  "structure", "forme Montee : arc qui monte, fill batteur en fin de phrase, toms a la fin de l'arc");
        Calques cq;
        cq.arc = 16;
        cq.main = true;
        std::memcpy (cq.arcMain, st.arc, sizeof (cq.arcMain));
        std::memcpy (cq.fillMain, st.fill, sizeof (cq.fillMain));
        verifier (fillA (cq, 7) && ! fillA (cq, 3) && fillA (cq, 23) && arcA (cq, 0) < -0.7 && arcA (cq, 15) > 0.7,
                  "structure lue", "les fills et l'arc suivent le dessin, mesure par mesure");
        Pas x = note (100), vide;
        Structure si;
        si.lien[roles::accompagnement - 1] = 123;
        si.relation[roles::accompagnement - 1] = inter::evite;
        const uint64_t m = 1u << 5;
        si.phrase = 8;
        const bool evite = ! inter::appliquer (si, x, x, false, 4, roles::accompagnement, 5, 16, 4, 0, 1, m, false, true).on;
        si.relation[roles::accompagnement - 1] = inter::unisson;
        const bool unis = inter::appliquer (si, vide, vide, false, 4, roles::accompagnement, 6, 16, 4, 0, 1, 1u << 6, false, true).on;
        Structure sf;
        sf.fin[roles::accompagnement - 1] = 1 + inter::taire;
        const bool tait = ! inter::appliquer (sf, x, x, false, 4, roles::accompagnement, 14, 16, 4, 7, 1, 0, false, true).on
                          && inter::appliquer (sf, x, x, false, 4, roles::accompagnement, 14, 16, 4, 6, 1, 0, false, true).on;
        const bool ancre = inter::appliquer (sf, x, x, false, 2, roles::backbeat, 12, 16, 4, 7, 1, 0, false, true).on;
        int gardes = 0;
        Structure sr;
        sr.rang[roles::accompagnement - 1] = 5;
        for (int s = 0; s < 16; ++s)
            for (int b = 0; b < 8; ++b)
                gardes += inter::appliquer (sr, x, vide, true, 4, roles::accompagnement, s, 16, 4, b * 8, 1, 0, false, true).on;
        verifier (evite && unis && tait && ancre && gardes > 10 && gardes < 60, "interactions",
                  "Evite retire, Unisson ajoute, Se tait en fin de phrase (pas la snare du 4), rang 5 : " + std::to_string (gardes) + " ornements sur 128");
    }
    verifier (dds::inter::rangAuto (dds::roles::clave, true) == 1 && dds::inter::rangAuto (dds::roles::pouls, true) == 2 && dds::inter::rangAuto (dds::roles::pouls, false) == 1
                  && dds::inter::rangAuto (dds::roles::backbeat, false) == 1 && dds::inter::rangAuto (dds::roles::accompagnement, false) == 4,
              "rang automatique", "Clave occupee : elle mene ; Clave vide : Kick + Snare menent");

    // 0.29 (Zomban, 25/12) : metiers. Une piste ecrit pour le son qu'on lui donne, plus seulement pour sa place.
    {
        namespace mt = dds::metiers;
        const auto coups = [] (const dds::Motif& m, int v) {
            int n = 0;
            for (const auto& p : m.pistes[v].pas)
                n += p.on;
            return n;
        };
        int sty = 0;
        for (int i = 0; i < dds::catalogue().nb; ++i)
            if (std::strcmp (dds::styleDuRang (i).nom, "House") == 0)
                sty = i;
        dds::Reglages r;
        r.style = sty;
        r.graine = 99;
        r.intensite = 3;
        dds::Editions ed;
        ed.ajoutees = 4;
        dds::Motif a, b, a2, b2;
        dds::generer (r, a, b, &ed);
        dds::generer (r, a2, b2, &ed);
        bool vivantes = true;
        for (int v = dds::nbPistes; v < dds::maxPistes; ++v)
            if (v != 14) // le crash ne s'ecrit pas dans la grille : il tombe sur le 1 des phrases
                vivantes = vivantes && coups (a, v) > 0;
        const bool determ = std::memcmp (&a, &a2, sizeof (a)) == 0;
        // un crash a la place du 2e hat : sa grille est vide, il tombe sur le 1 de la phrase (pas d'empreinte de hat)
        dds::Reglages rc = r;
        rc.son[5] = mt::crash;
        dds::Motif ca, cb;
        dds::generer (rc, ca, cb, &ed);
        const auto kc = dds::kitDe (rc);
        dds::Calques cq;
        const bool crashGrille = coups (ca, 5) == 0 && kc.place[5] < 0;
        const bool crash1 = dds::caseJouee (rc, kc, cq, ca, cb, 0, 0, 5).x.on && ! dds::caseJouee (rc, kc, cq, ca, cb, 0, 4, 5).x.on;
        // un tom aigu sur la piste du shaker : des coups de tom, pas la partie du shaker
        dds::Reglages rt = r;
        rt.son[8] = mt::tomAigu;
        dds::Motif ta, tb;
        dds::generer (rt, ta, tb, &ed);
        const bool tom = coups (ta, 8) > 0 && std::memcmp (&ta.pistes[8], &a.pistes[8], sizeof (dds::Ligne)) != 0;
        // la conga du style passe sur la piste 13 quand sa propre piste prend un autre son
        dds::Reglages rv = r;
        const auto k0 = dds::kitDe (r);
        int conga = -1;
        for (int v = 8; v < 12; ++v)
            if (std::strcmp (k0.son[v], "conga") == 0)
                conga = v;
        bool voix = true;
        if (conga >= 0)
        {
            rv.son[conga] = mt::glitch;
            rv.son[13] = mt::conga;
            voix = dds::kitDe (rv).place[13] == conga && dds::kitDe (rv).place[conga] < 0;
        }
        // un son choisi egal a celui du style ne change rien
        dds::Reglages rs = r;
        rs.son[0] = mt::kick;
        dds::Motif sa, sb;
        dds::generer (rs, sa, sb, &ed);
        const bool neutre = std::memcmp (&sa, &a, sizeof (a)) == 0;
        // kick et clap echanges (pistes 0 et 9) : le kick deplace garde le groove du kick, la piste 0 ne le joue plus
        dds::Reglages re = r;
        re.son[0] = mt::clap;
        re.son[9] = mt::kick;
        dds::Motif ea, eb;
        dds::generer (re, ea, eb, &ed);
        bool kickSuit = true;
        for (int s = 0; s < 16; ++s)
            kickSuit = kickSuit && ea.pistes[9].pas[s].on == a.pistes[0].pas[s].on;
        const bool echange = kickSuit && std::memcmp (&ea.pistes[0], &a.pistes[0], sizeof (dds::Ligne)) != 0;
        // un hat sur la piste du kick : il joue le hat, pas le kick
        dds::Reglages rh = r;
        rh.son[0] = mt::hatFerme;
        dds::Motif ha, hb;
        dds::generer (rh, ha, hb, &ed);
        int nh = 0, nk = 0; // des coups ailleurs que sur ceux du kick : une partie de hat, pas le groove du kick
        for (int s = 0; s < 16; ++s)
        {
            nh += ha.pistes[0].pas[s].on;
            nk += ha.pistes[0].pas[s].on && ! a.pistes[0].pas[s].on;
        }
        const bool hatSuit = nh > 0 && nk > 0;
        verifier (echange && hatSuit, "metiers (kick et snare deplaces)",
                  std::string ("kick deplace ") + (echange ? "oui" : "non") + ", hat sur la piste du kick " + (hatSuit ? "oui" : "non") + " (" + std::to_string (nh) + "/" + std::to_string (nk) + ", place " + std::to_string (dds::kitDe (rh).place[0]) + ")");
        // 0.31 : en Dubstep, le tom des pistes ajoutees joue la partie ecrite pour le style (Ecritures.h)
        {
            dds::Reglages rd = r;
            for (int i = 0; i < dds::catalogue().nb; ++i)
                if (std::strcmp (dds::styleDuRang (i).nom, "Dubstep") == 0)
                    rd.style = i;
            rd.intensite = 1;
            dds::Motif da, db;
            dds::generer (rd, da, db, &ed);
            bool ecrite = coups (da, 13) > 0;
            for (int s = 0; s < 16; ++s)
                if (da.pistes[13].pas[s].on)
                    ecrite = ecrite && (s == 6 || s == 14);
            verifier (ecrite, "ecritures par style", std::string ("tom du Dubstep sur ses deux coups : ") + (ecrite ? "oui" : "non"));
        }
        verifier (vivantes && determ && crashGrille && crash1 && tom && voix && neutre, "metiers",
                  std::string ("pistes 13 a 16 jouees ") + (vivantes ? "oui" : "non") + ", crash sur le 1 " + (crash1 ? "oui" : "non")
                      + ", tom a la place du shaker " + (tom ? "oui" : "non") + ", voix liberee reprise " + (voix ? "oui" : "non")
                      + ", meme son = rien ne change " + (neutre ? "oui" : "non"));
    }
    std::printf ("%s\n", echecs == 0 ? "Tout est bon." : "Des tests echouent.");
    return echecs == 0 ? 0 : 1;
}
