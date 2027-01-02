#include "Matieres.h"

#include <map>
#include <mutex>

namespace ddm::matieres
{
namespace
{
/** Une recette : un bruit taille, quelques modes, puis ce qui les abime. */
struct Recette
{
    Info info;
    float duree;                                    // s
    float bruit, bas, haut, q, tBruit, montee;      // niveau, passe-haut et passe-bas (Hz), largeur, chute et entree (s)
    float grains;                                   // par seconde, 0 = bruit continu
    const ddm::Matiere* modes; float hz, tModes, gModes; // nullptr = aucun
    float glisse;                                   // demi-tons au depart
    float crans, drive, large;                      // crans : 0 = net ; large : 0 a 1
    int mains;                                      // coups serres (piece, mains)
};
constexpr const ddm::Matiere* rien = nullptr;
const Recette recettes[] = {
    // Le kick : ce qui lui donne une peau, une piece ou un grain, sans toucher a son grave
    { { "k-feutre", "Feutre", Place::kick, "Une mailloche douce sur la peau" }, 0.14f, 0.5f, 120, 1400, 0.7f, 0.05f, 0.002f, 0, &peaux[9], 150, 0.09f, 0.5f, 3, 0, 0, 0, 1 },
    { { "k-bois", "Bois", Place::kick, "Un batteur en bois, sec" }, 0.12f, 0.25f, 900, 5200, 0.8f, 0.012f, 0.0002f, 0, &lames[0], 420, 0.05f, 0.9f, 2, 0, 0.1f, 0, 1 },
    { { "k-plastique", "Plastique", Place::kick, "Le claquement net d'un batteur en plastique" }, 0.06f, 0.9f, 2200, 9000, 1.2f, 0.006f, 0.0001f, 0, &lames[1], 1900, 0.018f, 0.5f, 5, 0, 0.1f, 0, 1 },
    { { "k-carton", "Carton", Place::kick, "Une boîte en carton, creuse" }, 0.22f, 0.35f, 180, 2400, 0.8f, 0.05f, 0.0005f, 0, &peaux[11], 130, 0.12f, 0.8f, 2, 0, 0.15f, 0, 1 },
    { { "k-vinyle", "Vinyle", Place::kick, "Craquements et souffle de disque" }, 0.55f, 0.55f, 500, 7000, 0.7f, 0.40f, 0.001f, 160, rien, 0, 0, 0, 0, 40, 0.1f, 0.5f, 1 },
    { { "k-souffle", "Souffle", Place::kick, "De l'air poussé par la peau" }, 0.40f, 0.8f, 250, 3200, 0.7f, 0.22f, 0.012f, 0, rien, 0, 0, 0, 0, 0, 0, 0.35f, 1 },
    { { "k-metal", "Métal", Place::kick, "Un choc de tôle, grave" }, 0.45f, 0.2f, 1200, 8000, 0.8f, 0.02f, 0.0002f, 0, &peauAcier, 210, 0.28f, 0.8f, 1, 0, 0.25f, 0.3f, 1 },
    { { "k-piece", "Pièce", Place::kick, "Le coup entendu depuis le fond d'une salle" }, 0.60f, 0.9f, 90, 2600, 0.6f, 0.34f, 0.006f, 0, rien, 0, 0, 0, 0, 0, 0.1f, 0.9f, 5 },
    { { "k-casse", "Cassé", Place::kick, "Un ampli qui sature, en gros grains" }, 0.30f, 0.7f, 200, 6000, 0.8f, 0.12f, 0.0005f, 2600, &peaux[1], 95, 0.16f, 0.7f, 6, 9, 0.8f, 0, 1 },

    // La snare : l'attaque
    { { "a-claque", "Claque", Place::attaque, "Un coup de baguette, clair et sec" }, 0.05f, 1.0f, 1400, 12000, 0.8f, 0.012f, 0.0001f, 0, &peauBois, 620, 0.02f, 0.5f, 4, 0, 0.15f, 0.1f, 1 },
    { { "a-baguette", "Baguette", Place::attaque, "Le bois de la baguette" }, 0.07f, 0.2f, 2500, 11000, 0.8f, 0.005f, 0.0001f, 0, &lames[9], 780, 0.035f, 1.0f, 1, 0, 0, 0.1f, 1 },
    { { "a-clic", "Clic", Place::attaque, "Un clic de machine, très court" }, 0.02f, 1.0f, 3500, 17000, 1.0f, 0.0025f, 0.0001f, 0, &lames[1], 2600, 0.006f, 0.6f, 9, 0, 0, 0, 1 },
    { { "a-fouet", "Fouet", Place::attaque, "Un claquement qui siffle" }, 0.07f, 1.0f, 2200, 15000, 2.2f, 0.022f, 0.006f, 0, rien, 0, 0, 0, 0, 0, 0.3f, 0.4f, 1 },
    { { "a-mains", "Mains", Place::attaque, "Trois mains très serrées" }, 0.07f, 1.0f, 900, 9000, 1.2f, 0.009f, 0.0002f, 0, rien, 0, 0, 0, 0, 0, 0.15f, 0.5f, 3 },
    { { "a-glitch", "Glitch", Place::attaque, "Un fichier abîmé" }, 0.05f, 0.9f, 800, 14000, 0.8f, 0.016f, 0.0001f, 1800, &lames[6], 2100, 0.02f, 0.7f, 12, 5, 0.5f, 0.2f, 1 },

    // Le corps
    { { "c-peau", "Peau", Place::corps, "Une peau bien tendue" }, 0.30f, 0.12f, 400, 3000, 0.7f, 0.04f, 0.001f, 0, &peauCuir, 190, 0.20f, 1.0f, 5, 0, 0.1f, 0.1f, 1 },
    { { "c-808", "Machine", Place::corps, "Deux notes pures, comme une vieille machine" }, 0.25f, 0, 400, 3000, 0.7f, 0.04f, 0.001f, 0, &peauMachine, 185, 0.16f, 1.0f, 9, 0, 0, 0, 1 },
    { { "c-caisson", "Caisson", Place::corps, "Un fût en bois, court" }, 0.22f, 0.25f, 300, 2400, 0.8f, 0.05f, 0.0008f, 0, &peauBois, 230, 0.12f, 1.0f, 3, 0, 0.2f, 0.1f, 1 },
    { { "c-acier", "Acier", Place::corps, "Un fût en métal qui chante" }, 0.50f, 0.1f, 900, 7000, 0.8f, 0.03f, 0.0005f, 0, &peauAcier, 260, 0.34f, 1.0f, 1, 0, 0.1f, 0.25f, 1 },
    { { "c-grave", "Grave", Place::corps, "Une peau détendue, large" }, 0.35f, 0.15f, 200, 1800, 0.7f, 0.06f, 0.001f, 0, &peaux[9], 135, 0.24f, 1.0f, 4, 0, 0.25f, 0.1f, 1 },
    { { "c-vocal", "Voyelle", Place::corps, "Une résonance qui parle" }, 0.28f, 0.9f, 480, 1250, 3.5f, 0.12f, 0.002f, 0, &peauTon, 240, 0.14f, 0.5f, -3, 0, 0.3f, 0.2f, 1 },

    // La queue
    { { "q-fils", "Fils", Place::queue, "Les fils sous la peau" }, 0.45f, 1.0f, 1500, 11000, 0.7f, 0.30f, 0.004f, 0, rien, 0, 0, 0, 0, 0, 0, 0.4f, 1 },
    { { "q-fils-courts", "Fils courts", Place::queue, "Les mêmes, serrés" }, 0.18f, 1.0f, 1900, 13000, 0.7f, 0.10f, 0.002f, 0, rien, 0, 0, 0, 0, 0, 0.1f, 0.3f, 1 },
    { { "q-sable", "Sable", Place::queue, "Des grains qui retombent" }, 0.50f, 1.0f, 2600, 14000, 0.8f, 0.34f, 0.003f, 1500, rien, 0, 0, 0, 0, 0, 0, 0.8f, 1 },
    { { "q-salle", "Salle", Place::queue, "Une pièce vive" }, 0.80f, 1.0f, 350, 6500, 0.6f, 0.60f, 0.010f, 0, rien, 0, 0, 0, 0, 0, 0, 1.0f, 4 },
    { { "q-vapeur", "Vapeur", Place::queue, "Un souffle fin qui s'éteint" }, 0.90f, 1.0f, 5200, 16000, 0.9f, 0.70f, 0.020f, 0, rien, 0, 0, 0, 0, 0, 0, 0.9f, 1 },
    { { "q-ressort", "Ressort", Place::queue, "Une vieille reverb à ressort" }, 0.70f, 0.5f, 700, 4200, 1.6f, 0.40f, 0.006f, 420, &peauAcier, 540, 0.42f, 0.35f, 2, 0, 0.1f, 0.5f, 1 },

    // Sa couche Matiere : de la texture par-dessus, moins forte
    { { "s-vinyle", "Vinyle", Place::snare, "Craquements et souffle de disque" }, 0.60f, 0.8f, 900, 9000, 0.7f, 0.45f, 0.001f, 220, rien, 0, 0, 0, 0, 40, 0.1f, 0.6f, 1 },
    { { "s-papier", "Papier", Place::snare, "Du papier froissé" }, 0.35f, 0.9f, 1800, 12000, 0.9f, 0.20f, 0.002f, 900, rien, 0, 0, 0, 0, 0, 0.2f, 0.7f, 1 },
    { { "s-cles", "Clés", Place::snare, "Un trousseau qui tombe" }, 0.45f, 0.15f, 4000, 15000, 0.8f, 0.06f, 0.0005f, 300, &lames[10], 2300, 0.30f, 0.8f, 0, 0, 0, 0.5f, 3 },
    { { "s-verre", "Verre", Place::snare, "Un éclat de verre" }, 0.35f, 0.3f, 4500, 16000, 0.8f, 0.05f, 0.0002f, 700, &lames[7], 1700, 0.18f, 0.7f, 0, 0, 0, 0.5f, 2 },
    { { "s-chaine", "Chaîne", Place::snare, "Des maillons lourds" }, 0.50f, 0.5f, 1100, 7000, 1.0f, 0.22f, 0.001f, 130, &peauAcier, 480, 0.16f, 0.6f, 0, 0, 0.3f, 0.5f, 4 },
    { { "s-bits", "Bits", Place::snare, "Un échantillonneur à bout de souffle" }, 0.30f, 0.9f, 500, 9000, 0.8f, 0.16f, 0.0005f, 4200, rien, 0, 0, 0, 0, 4, 0.5f, 0.2f, 1 },
};

SamplePtr fabriquer (const Recette& r, int rang)
{
    constexpr float sr = 48000.0f;
    const int n = (int) (r.duree * sr);
    auto s = std::make_shared<Sample>();
    s->frequence = sr;
    s->audio.setSize (2, n);
    s->audio.clear();
    droz::Rng h;
    h.seed (977u + (uint32_t) rang * 7919u);
    for (int i = 0; i < 8; ++i)
        h.next();
    const int mains = std::max (1, r.mains);
    std::array<int, 8> dates {};
    for (int i = 1; i < mains; ++i)
        dates[(size_t) i] = dates[(size_t) i - 1] + (int) ((0.007f + 0.009f * h.uni()) * sr);
    Svf haut[2], bas[2];
    for (int c = 0; c < 2; ++c)
    {
        haut[c].regle (sr, r.bas, r.q);
        bas[c].regle (sr, r.haut, 0.7f);
    }
    float grain[2] {};
    const float rBruit = std::exp (-6.9078f / (std::max (0.001f, r.tBruit) * sr));
    std::array<std::array<float, 2>, 12> phase {};
    std::array<float, 8> env {};
    Satur sat[2];
    const float drive = dbGain (r.drive * 26.0f);
    for (int i = 0; i < n; ++i)
    {
        const float t = (float) i / sr;
        float e = 0.0f, em = 0.0f;
        for (int k = 0; k < mains; ++k)
            if (i >= dates[(size_t) k])
            {
                auto& v = env[(size_t) k];
                const float force = k == mains - 1 ? 1.0f : 0.7f;
                const float age = (float) (i - dates[(size_t) k] + 1) / sr;
                v = i == dates[(size_t) k] ? force : v * (k == mains - 1 ? rBruit : rBruit * rBruit);
                e = std::max (e, v * std::min (1.0f, age / std::max (0.00005f, r.montee)));
                em = std::max (em, force * std::exp (-6.9078f * age / std::max (0.003f, r.tModes)));
            }
        const float commun = h.bi();
        float x[2];
        for (int c = 0; c < 2; ++c)
        {
            float b = melange (commun, h.bi(), r.large);
            if (r.grains > 0.0f)
            {
                if (h.uni() < r.grains / sr)
                    grain[c] = 0.4f + 0.6f * h.uni();
                b *= grain[c] * 2.2f;
                grain[c] *= 0.992f;
            }
            haut[c].traite (b);
            bas[c].traite (haut[c].haut + (r.q > 1.0f ? haut[c].bande * (r.q - 1.0f) : 0.0f));
            x[c] = bas[c].bas * e * r.bruit;
        }
        if (r.modes != nullptr)
            for (int k = 0; k < r.modes->nb; ++k)
            {
                const float hz = r.hz * r.modes->ratios[k] * std::pow (2.0f, r.glisse * std::exp (-t / 0.012f) / 12.0f);
                const float a = r.modes->niveaux[k] * em * std::exp (-6.9078f * t * (std::pow (r.modes->ratios[k], r.modes->amorti) - 1.0f) / std::max (0.003f, r.tModes)) * r.gModes * 0.5f;
                for (int c = 0; c < 2; ++c)
                {
                    auto& p = phase[(size_t) k][(size_t) c];
                    p += std::min (hz * (1.0f + 0.004f * r.large * (float) (c == 0 ? 1 : -1)), sr * 0.45f) / sr;
                    p -= std::floor (p);
                    x[c] += std::sin (deuxPi * p) * a;
                }
            }
        for (int c = 0; c < 2; ++c)
        {
            float y = x[c];
            if (r.drive > 0.0f)
                y = sat[c].tanh (y * drive) / std::sqrt (drive);
            if (r.crans > 0.0f)
                y = std::round (y * r.crans) / r.crans;
            const int reste = n - i;
            s->audio.setSample (c, i, y * std::min (1.0f, (float) reste / (0.02f * sr)));
        }
    }
    const float crete = s->audio.getMagnitude (0, n);
    s->audio.applyGain (0.7f / std::max (1.0e-4f, crete));
    return s;
}
} // namespace

const std::vector<Info>& toutes()
{
    static const auto l = [] {
        std::vector<Info> v;
        for (const auto& r : recettes)
            v.push_back (r.info);
        return v;
    }();
    return l;
}

const Info* lire (const juce::String& sample)
{
    if (sample.startsWith ("matiere:"))
        for (const auto& i : toutes())
            if (sample.substring (8) == i.id)
                return &i;
    return nullptr;
}

SamplePtr son (const Info& i)
{
    static std::mutex verrou;
    static std::map<juce::String, SamplePtr> faits;
    const std::lock_guard<std::mutex> garde (verrou);
    auto& s = faits[i.id];
    for (int k = 0; s == nullptr && k < (int) std::size (recettes); ++k)
        if (juce::String (recettes[k].info.id) == i.id)
            s = fabriquer (recettes[k], k);
    return s;
}

juce::String nom (const juce::String& sample)
{
    if (const auto* i = lire (sample))
        return juce::String::fromUTF8 (i->nom);
    return juce::File::createFileWithoutCheckingPath (sample).getFileNameWithoutExtension();
}
} // namespace ddm::matieres
