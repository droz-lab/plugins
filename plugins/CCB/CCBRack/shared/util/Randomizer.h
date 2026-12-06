#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <cmath>
#include <vector>

namespace ccb
{

/** Randomisation reutilisable par toutes les briques CCB et par CCB Rack.

    Chaque brique declare, pour les parametres qu'elle accepte de voir tires
    au sort, une plage "musicale" (en unites reelles du parametre : %, Hz,
    index de choix...). Les parametres absents (output, bypass, oversampling...)
    ne sont jamais touches.

    Amount (0..1) :
      - parametre continu : la nouvelle valeur part de la valeur actuelle et va
        vers une cible tiree dans la plage, d'autant plus loin que Amount est grand.
        A 10 % : petite variation autour du reglage. A 100 % : tirage complet.
      - parametre a choix (vitesse...) : change avec une probabilite egale a Amount.

    Le lissage des valeurs est fait par la brique DSP (SmoothedValue) :
    le changement ne produit pas de clic sur les reglages continus.
    A appeler depuis le fil de l'interface (message thread).
*/
class Randomizer
{
public:
    /** Au-dessus de cet Amount, les plages elargies commencent a s'ouvrir. */
    static constexpr float wideFrom = 0.7f;

    struct Range
    {
        juce::String paramID;
        float min = 0.0f, max = 1.0f;
        /** Plage elargie, atteinte progressivement quand Amount est eleve
            (au-dessus de wideFrom). Par defaut identique a la plage normale. */
        float wideMin = 0.0f, wideMax = 1.0f;
        /** A Amount = 100 %, la plage s'ouvre a toute la course du parametre. */
        bool fullRangeAtMaxAmount = false;
        /** En dessous de cet Amount (0..1), le parametre n'est pas touche. */
        float minAmount = 0.0f;
        /** Tirage sur une echelle logarithmique (frequences...). Bornes > 0. */
        bool logarithmic = false;

        /** Plage effective pour un Amount donne (0..1), hors fullRangeAtMaxAmount. */
        juce::Range<float> forAmount (float amount) const noexcept
        {
            const float t = juce::jlimit (0.0f, 1.0f, (amount - wideFrom) / (1.0f - wideFrom));
            const float k = t * t * (3.0f - 2.0f * t);
            return { min + (wideMin - min) * k, max + (wideMax - max) * k };
        }
    };

    /** fullRangeAtMaxAmount : a Amount = 100 %, la plage s'ouvre a toute la course
        du parametre (ex. drive a fond permis seulement a 100 %). Desactive par defaut. */
    void add (const juce::String& paramID, float min, float max, bool fullRangeAtMaxAmount = false)
    {
        auto r = make (paramID, min, max, min, max);
        r.fullRangeAtMaxAmount = fullRangeAtMaxAmount;
        ranges.push_back (r);
    }

    /** minAmount (0..1) : le parametre n'est tire au sort que si Amount >= minAmount
        (ex. un mode extreme reserve aux grands tirages). */
    void add (const juce::String& paramID, float min, float max, float minAmount)
    {
        auto r = make (paramID, min, max, min, max);
        r.minAmount = minAmount;
        ranges.push_back (r);
    }

    /** Variante avec une plage plus large, utilisee seulement quand Amount est eleve
        (ex. niveaux de bruit discrets par defaut, extremes possibles a 100 %). */
    void add (const juce::String& paramID, float min, float max, float wideMin, float wideMax)
    {
        ranges.push_back (make (paramID, min, max, wideMin, wideMax));
    }

    /** Parametre en echelle log (frequence, valeurs > 0), avec plage elargie
        pour les grands Amount (utilise par CCB Filter). */
    void addLog (const juce::String& paramID, float min, float max, float wideMin, float wideMax)
    {
        add (paramID, min, max, wideMin, wideMax);
        setLogarithmic (paramID);
    }

    /** Tire ce parametre sur une echelle logarithmique (frequences : autant de
        chances d'aller de 500 Hz a 1 kHz que de 10 a 20 kHz). */
    void setLogarithmic (const juce::String& paramID, bool shouldBeLog = true)
    {
        for (auto& r : ranges)
            if (r.paramID == paramID)
                r.logarithmic = shouldBeLog && r.min > 0.0f && r.wideMin > 0.0f;
    }

    const std::vector<Range>& getRanges() const noexcept { return ranges; }

    /** Retire un parametre du tirage (ex. CCB Rack : le Mix du Filter et de la Tape). */
    void remove (const juce::String& paramID)
    {
        ranges.erase (std::remove_if (ranges.begin(), ranges.end(), [&] (const Range& r) { return r.paramID == paramID; }),
                      ranges.end());
    }

    /** Calcule une nouvelle valeur (en unites reelles). Fonction pure, testable. */
    static float pick (float current, float lo, float hi, float amount, bool discrete, juce::Random& rng)
    {
        amount = juce::jlimit (0.0f, 1.0f, amount);
        if (discrete)
        {
            if (rng.nextFloat() >= amount)
                return current;
            const int a = juce::roundToInt (lo), b = juce::roundToInt (hi);
            return (float) (a + rng.nextInt (b - a + 1));
        }
        const float target = lo + rng.nextFloat() * (hi - lo);
        return current + (target - current) * amount;
    }

    /** Tire de nouvelles valeurs et les envoie a l'hote (automation comprise). */
    void randomize (juce::AudioProcessorValueTreeState& state, float amount, juce::Random& rng) const
    {
        for (const auto& r : ranges)
        {
            auto* p = state.getParameter (r.paramID);
            if (p == nullptr || amount < r.minAmount)
                continue;

            const auto& range = p->getNormalisableRange();
            const float current = p->convertFrom0to1 (p->getValue());
            const bool discrete = p->isDiscrete() || p->isBoolean();
            const bool open = r.fullRangeAtMaxAmount && amount >= 0.999f;
            const auto span = open ? juce::Range<float> (range.start, range.end) : r.forAmount (amount);
            float v;
            if (r.logarithmic && ! discrete && current > 0.0f && span.getStart() > 0.0f)
                v = std::exp (pick (std::log (current), std::log (span.getStart()), std::log (span.getEnd()),
                                    amount, false, rng));
            else
                v = pick (current, span.getStart(), span.getEnd(), amount, discrete, rng);
            v = juce::jlimit (range.start, range.end, v);

            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
    }

private:
    static Range make (const juce::String& id, float min, float max, float wideMin, float wideMax)
    {
        Range r;
        r.paramID = id;
        r.min = juce::jmin (min, max);       r.max = juce::jmax (min, max);
        r.wideMin = juce::jmin (wideMin, wideMax); r.wideMax = juce::jmax (wideMin, wideMax);
        return r;
    }

    std::vector<Range> ranges;
};

} // namespace ccb
