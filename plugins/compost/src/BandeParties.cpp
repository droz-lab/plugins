// Interface de Compost : la bande des parties de la forme (decoupe de PluginEditor.cpp, etape AA).
#include "EditeurCommun.h"
#include "Savoir.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>

//==============================================================================
BandeParties::BandeParties (PluginProcessor& p) : processor (p)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

int BandeParties::nbCases() const
{
    return processor.formeEnBoucle() ? PluginProcessor::nbEmplacements : static_cast<int> (processor.planDeForme().suite.size());
}

int BandeParties::emplacementDe (int i) const
{
    if (processor.formeEnBoucle())
        return i;
    const auto& suite = processor.planDeForme().suite;
    return i >= 0 && i < static_cast<int> (suite.size()) ? suite[static_cast<size_t> (i)] : -1;
}

juce::String BandeParties::nomCase (int i) const
{
    const int e = emplacementDe (i);
    const auto& noms = processor.planDeForme().emplacements;
    return e >= 0 && e < static_cast<int> (noms.size()) ? compost_plugin::accentuer (noms[static_cast<size_t> (e)]) : juce::String();
}

juce::Rectangle<int> BandeParties::zoneCase (int i) const
{
    const int n = nbCases();
    if (n <= 0 || i < 0 || i >= n)
        return {};
    // Etape BA3 (PALIER-5.md 8, "Parties") : chaque case a la largeur de son nom (aucune troncature) ; si toutes ne tiennent
    // pas, elles se partagent la place au prorata de leur nom.
    constexpr int ecart = 4;
    float total = 0.0f, x = 0.0f, avant = 0.0f;
    for (int k = 0; k < n; ++k)
    {
        const float l = largeurNaturelle (k);
        if (k < i)
            avant += l;
        total += l;
    }
    const float place = static_cast<float> (getWidth() - (n - 1) * ecart);
    const float f = total > place && total > 0.0f ? place / total : 1.0f;
    x = avant * f + static_cast<float> (i * ecart);
    const int gauche = juce::roundToInt (x);
    return { gauche, 0, juce::roundToInt (x + largeurNaturelle (i) * f) - gauche, getHeight() };
}

float BandeParties::largeurNaturelle (int i) const
{
    return juce::GlyphArrangement::getStringWidth (droz::ui::body (13.0f), nomCase (i)) + 18.0f;
}

int BandeParties::largeurVoulue() const
{
    const int n = nbCases();
    float total = 0.0f;
    for (int k = 0; k < n; ++k)
        total += largeurNaturelle (k);
    return juce::roundToInt (total) + juce::jmax (0, n - 1) * 4;
}

int BandeParties::caseSous (juce::Point<int> p) const
{
    for (int i = 0; i < nbCases(); ++i)
        if (zoneCase (i).contains (p))
            return i;
    return -1;
}

int BandeParties::caseJouee() const
{
    const int courant = processor.emplacementCourant();
    if (processor.formeEnBoucle())
        return courant;
    const int position = processor.partieDansLaForme();
    return position >= 0 && position < nbCases() && emplacementDe (position) == courant ? position : -1;
}

bool BandeParties::actualiser()
{
    // Ce qui change le dessin : la forme, la partie jouee, l'emplacement, et en lecture enchainee la case du cycle.
    const bool avance = processor.apvts.getRawParameterValue ("enchainer")->load() > 0.5f && processor.vuLecture.load();
    juce::String cle;
    cle << valeur (processor, "forme") << "/" << processor.emplacementCourant() << "/" << processor.partieDansLaForme() << "/"
        << (avance ? processor.vuCase.load() : -1) << "/" << (avance ? processor.vuCases.load() : 0) << "/" << survolee;
    if (cle == vu)
        return false;
    vu = cle;
    repaint();
    return true;
}

void BandeParties::paint (juce::Graphics& g)
{
    const int n = nbCases();
    const int jouee = caseJouee();
    const int courant = processor.emplacementCourant();
    const bool avance = processor.apvts.getRawParameterValue ("enchainer")->load() > 0.5f && processor.vuLecture.load();
    for (int i = 0; i < n; ++i)
    {
        const auto zone = zoneCase (i).toFloat().reduced (0.5f);
        const bool pleine = i == jouee;
        const bool soeur = ! pleine && emplacementDe (i) == courant; // meme emplacement que la partie jouee
        if (pleine)
        {
            g.setColour (c::accent);
            g.fillRoundedRectangle (zone, m::corner);
        }
        else
        {
            g.setColour (i == survolee ? c::line : c::panel);
            g.fillRoundedRectangle (zone, m::corner);
            g.setColour (soeur ? c::accent : (i == survolee ? c::dim : c::line));
            g.drawRoundedRectangle (zone, m::corner, soeur ? 1.5f : 1.0f);
        }
        // Etape BA3 : le nom en texte de 13 (comme la maquette) ; trop large (cases serrees) : 11.
        const auto texte = nomCase (i);
        auto police = droz::ui::body (14.0f);
        if (juce::GlyphArrangement::getStringWidth (police, texte) > zone.getWidth() - 6.0f)
            police = droz::ui::body (13.0f);
        g.setFont (police);
        g.setColour (pleine ? c::background : (soeur ? c::text : c::dim));
        g.drawText (texte, zoneCase (i).reduced (3, 0), juce::Justification::centred, true);
        // Enchainer en lecture : un filet sous la partie jouee avance avec le cycle.
        if (pleine && avance && processor.vuCases.load() > 0 && processor.vuCase.load() >= 0)
        {
            const float part = static_cast<float> (processor.vuCase.load() + 1) / static_cast<float> (processor.vuCases.load());
            g.setColour (c::background.withAlpha (0.6f));
            g.fillRect (zone.withTop (zone.getBottom() - 3.0f).withWidth (zone.getWidth() * juce::jlimit (0.0f, 1.0f, part)));
        }
    }
}

void BandeParties::mouseUp (const juce::MouseEvent& e)
{
    if (const int i = caseSous (e.getPosition()); i >= 0)
    {
        processor.choisirPartie (i);
        actualiser();
    }
}

void BandeParties::mouseMove (const juce::MouseEvent& e)
{
    survolee = caseSous (e.getPosition());
    actualiser();
}

void BandeParties::mouseExit (const juce::MouseEvent&)
{
    survolee = -1;
    actualiser();
}

juce::String BandeParties::getTooltip()
{
    const int i = survolee;
    if (i < 0)
        return utf8 ("Les parties de la forme, dans l'ordre. Clic : la partie jouée (ses réglages et sa progression reviennent).");
    const int e = emplacementDe (i);
    juce::String t = nomCase (i) + utf8 (" : partie ") + juce::String (i + 1) + utf8 (" de la forme, emplacement ") + juce::String (e + 1)
                     + utf8 (" (un pad : réglage Emplacement = ") + juce::String (e + 1) + ").";
    int memes = 0;
    for (int k = 0; k < nbCases(); ++k)
        memes += emplacementDe (k) == e ? 1 : 0;
    if (memes > 1 && ! processor.formeEnBoucle())
        t << utf8 (" Ses ") << memes << utf8 (" passages partagent la même progression et les mêmes réglages.");
    t << utf8 (" Clic : la jouer.");
    return t;
}
