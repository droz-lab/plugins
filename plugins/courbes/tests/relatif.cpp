// 0.19 : les courbes bougent autour du potard, et une courbe peut piloter les reglages d'une autre. Hors CI.
//   DROZ_VST3_ESSAI=<un .vst3> ./relatif   (pour l'essai dans la chaine)
#include "PluginEditor.h"
#include <cstdio>

static int tests = 0, echecs = 0;
static void verifie (bool c, const juce::String& m) { ++tests; if (! c) ++echecs; std::printf ("%s %s\n", c ? "ok   " : "ECHEC", m.toRawUTF8()); }

struct Daw final : juce::AudioPlayHead
{
    double ppq = 0.0; bool joue = true;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo i; i.setBpm (120.0); i.setIsPlaying (joue); i.setPpqPosition (ppq); i.setTimeSignature (TimeSignature { 4, 4 }); return i; }
};

struct Seance
{
    PluginProcessor p; Daw daw; std::vector<float> v[8]; int nbCc = 0;
    explicit Seance (int n = 2) { p.setPlayHead (&daw); p.prepareToPlay (48000, 256); while (p.getNbCourbes() < n) p.ajouterCourbe();
        for (int t = 0; t < n; ++t) { rampe (t); regle (t, "lissage", 0); regle (t, "longueur", 10); } }
    ~Seance() { p.setPlayHead (nullptr); }
    void rampe (int t) { courbes::Courbe c; c.ajouter (0, 0); c.ajouter (1, 1); p.setCourbe (t, c, 0, -1, {}); p.setSeed (t, { c, 0, {}, {} }); }
    void plate (int t, float y) { courbes::Courbe c; c.ajouter (0, y); c.ajouter (1, y); p.setCourbe (t, c, 0, -1, {}); p.setSeed (t, { c, 0, {}, {} }); }
    void regle (int t, const char* b, float x) { auto* q = p.apvts.getParameter (PluginProcessor::id (t, b)); q->setValueNotifyingHost (q->convertTo0to1 (x)); }
    void jouer (double noires)
    {
        for (auto& x : v) x.clear();
        nbCc = 0;
        juce::AudioBuffer<float> b (2, 256); juce::MidiBuffer m;
        for (int k = 0; k < (int) (noires * 24000 / 256); ++k)
        {
            m.clear(); b.clear(); p.processBlock (b, m);
            for (const auto x : m) if (x.getMessage().isController()) ++nbCc;
            if (daw.joue) daw.ppq += 256 / 24000.0;
            for (int t = 0; t < 8; ++t) v[t].push_back (p.valeurAffichee[(size_t) t].load());
        }
    }
    float bas (int t) const { return *std::min_element (v[t].begin(), v[t].end()); }
    float haut (int t) const { return *std::max_element (v[t].begin(), v[t].end()); }
    bool plage (int t, float a, float b, float tol = 0.02f) const { return std::abs (bas (t) - a) < tol && std::abs (haut (t) - b) < tol; }
    juce::String dit (int t) const { return " (" + juce::String (bas (t), 3) + " a " + juce::String (haut (t), 3) + ")"; }
};

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    { Seance s; s.jouer (8); verifie (s.plage (0, 0, 1), "par defaut : toute la course autour du milieu" + s.dit (0));
      s.regle (0, "amount", 40); s.regle (0, "potard", 30); s.jouer (1); s.jouer (8); verifie (s.plage (0, 0.1f, 0.5f), "potard 30 %, amount 40 %" + s.dit (0));
      s.regle (0, "potard", 60); s.jouer (1); s.jouer (8); verifie (s.plage (0, 0.4f, 0.8f), "tourner le potard deplace toute la course" + s.dit (0));
      s.regle (0, "amount", 0); s.jouer (1); s.jouer (4); verifie (s.plage (0, 0.6f, 0.6f, 0.001f), "amount 0 : pile au potard" + s.dit (0));
      s.regle (0, "amount", 100); s.regle (0, "potard", 90); s.jouer (1); s.jouer (8); verifie (s.plage (0, 0.4f, 1.0f), "pres du bord : borne a 1" + s.dit (0)); }
    // Muette : retour au potard, qui reste un reglage a la main. Rien n'est envoye si elle l'etait des l'ouverture.
    { Seance s; s.regle (0, "sortie_cc", 1); s.regle (0, "potard", 30); s.jouer (4); s.regle (0, "mute", 1); s.jouer (1); s.jouer (4);
      verifie (s.plage (0, 0.3f, 0.3f, 0.001f), "muette : revient au potard" + s.dit (0));
      s.p.tenirMain (0, true); s.p.bougerMain (0, 0.8f); s.p.tenirMain (0, false); s.jouer (1);
      verifie (std::abs (s.v[0].back() - 0.8f) < 0.001f && s.nbCc > 0, "muette : le potard regle a la main");
      s.regle (0, "mute", 0); s.jouer (4); verifie (s.haut (0) - s.bas (0) > 0.3f, "de-mute : la courbe reprend"); }
    { Seance s; s.regle (0, "sortie_cc", 1); s.regle (0, "mute", 1); s.jouer (4); verifie (s.nbCc == 0, "muette des l'ouverture : aucun CC"); }
    // Ecosysteme / Cosmogony : le calcul.
    verifie (std::abs (relatif::ecart (1, 0, 1, 1, 0.3f) - 0.3f) < 1e-6f && relatif::ecart (1, 0, 1, 1, 1.8f) == 1.0f && relatif::ecart (0, -0.5f, 0.5f, 1, 0) == 0.0f
                 && relatif::ecart (0, -0.5f, 0.5f, 1, 1.8f) == -0.5f, "energie : se retire vers le potard, s'ouvre sans depasser la plage");
    // Une courbe pilote l'amount d'une autre.
    { Seance s; s.regle (0, "amount", 50); s.plate (1, 1.0f); verifie (s.p.piloter (0, relatif::rAmount, 1) == 1, "liaison creee");
      s.jouer (1); s.jouer (8); verifie (s.plage (0, 0.125f, 0.875f), "amount 50 % + 25 % : course de 75 %" + s.dit (0));
      s.plate (1, 0.0f); s.jouer (1); s.jouer (8); verifie (s.plage (0, 0.375f, 0.625f), "amount 50 % - 25 % : course de 25 %" + s.dit (0));
      s.regle (1, "mute", 1); s.jouer (1); s.jouer (8); verifie (s.plage (0, 0.25f, 0.75f), "source muette : amount revient a son potard" + s.dit (0));
      verifie (! s.p.peutPiloter (0, 1) && s.p.piloter (1, relatif::rTilt, 0) < 0 && ! s.p.peutPiloter (0, 0), "boucle refusee"); }
    // Chaque reglage : la valeur suit, et reste finie.
    for (int r = 0; r < relatif::nombreReglages; ++r)
    { const bool evolue = r == relatif::rFondu || r == relatif::rGrain || r == relatif::rCouplage || r == relatif::rCoherence;
      const auto preparer = [&] (Seance& s)
      { if (r >= relatif::rMacro1 || (evolue && r != relatif::rGrain)) { const auto m = courbes::membre (1, 1); courbes::Courbe c; courbes::generer (1, m, c); s.p.setCourbe (0, c, 1, 1, m); s.p.setSeed (0, { c, 1, m, {} }); }
        if (r == relatif::rGrain) { courbes::Courbe c; for (float x : { 0.0f, 0.2f, 0.45f, 0.7f, 1.0f }) c.ajouter (x, x < 0.5f ? 2 * x : 2 - 2 * x); s.p.setCourbe (0, c, 1, -1, {}); s.p.setSeed (0, { c, 1, {}, {} }); }
        if (r == relatif::rSwing) s.regle (0, "swing", 20);
        if (evolue) { s.regle (0, "evolution", 1); s.regle (0, "lie", r == relatif::rCoherence ? 1.0f : 0.0f); for (const char* id : { "p_garder", "p_revenir" }) s.p.apvts.getParameter (id)->setValueNotifyingHost (0); s.p.apvts.getParameter ("p_varier")->setValueNotifyingHost (1);
            for (int c : { evo::garder, evo::revenir }) s.p.setEvo (0, false, c, 0); s.p.setEvo (0, false, evo::varier, 100); s.p.setEvo (0, false, evo::intensite, 80); }
        if (r == relatif::rCoherence) { s.p.apvts.getParameter ("p_garder")->setValueNotifyingHost (1); } // tirage commun : garder ou varier
        if (r == relatif::rCouplage) { s.regle (0, "role", 1); s.regle (0, "reference", 2); }
        s.regle (1, "longueur", 12); s.regle (1, "amount", 100); };
      Seance s, u; preparer (s); preparer (u); u.p.piloter (0, r, 1); u.regle (1, "moins", -50); u.regle (1, "plus", 50); u.regle (1, "amount", 100);
      s.jouer (32); u.jouer (32);
      double ecart = 0; bool fini = true; const auto& a = s.v[0]; const auto& b = u.v[0];
      for (size_t i = 0; i < a.size(); ++i) { ecart += std::abs (a[i] - b[i]) / (double) a.size(); fini = fini && std::isfinite (b[i]) && b[i] >= 0 && b[i] <= 1; }
      verifie (fini && ecart > 0.002, juce::String ("pilote : ") + juce::String::fromUTF8 (relatif::nomReglage (r)) + " (ecart moyen " + juce::String (ecart, 4) + ")"); }
    // Vitesse : x4 quand la source est en haut, et la courbe retombe sur la grille a chaque tour de la source.
    { Seance s; s.plate (1, 1.0f); s.p.piloter (0, relatif::rVitesse, 1); s.regle (1, "amount", 100); s.regle (1, "longueur", 12); s.jouer (4);
      int tours = 0; for (size_t i = 1; i < s.v[0].size(); ++i) tours += s.v[0][i] < s.v[0][i - 1] - 0.3f; verifie (tours >= 3 && tours <= 4, "vitesse x4 : " + juce::String (tours) + " retours en une mesure"); }
    { Seance s; s.p.piloter (0, relatif::rVitesse, 1); s.regle (1, "amount", 100); s.regle (1, "longueur", 12); s.jouer (8); const auto a = s.v[0]; s.jouer (8); double e = 0; for (size_t i = 0; i < a.size(); ++i) e = std::max (e, (double) std::abs (a[i] - s.v[0][i]) );
      int faux = 0; for (size_t i = 0; i < a.size(); ++i) faux += std::abs (a[i] - s.v[0][i]) > 0.06f; verifie (faux < 12, "vitesse : meme dessin a chaque tour de la source (" + juce::String (faux) + " ecarts)"); }
    // Arret : tourner le potard regle la cible ; courbe retiree : les liaisons suivent.
    { Seance s; s.jouer (2); s.daw.joue = false; s.jouer (1); s.p.tenirMain (0, true); s.p.bougerMain (0, 0.2f); s.p.tenirMain (0, false); s.jouer (1); verifie (std::abs (s.v[0].back() - 0.2f) < 0.001f, "a l'arret : le potard regle directement"); }
    { Seance s (4); s.p.piloter (2, relatif::rTilt, 3); s.p.piloter (1, relatif::rAmount, 0); s.p.retirerCourbe (1);
      const auto l = s.p.getLiaison (2); verifie (l.courbe == 1 && l.reglage == relatif::rTilt && ! s.p.getLiaison (0).valide(), "courbe retiree : les autres liaisons suivent, la sienne s'efface"); }
    { Seance s (2); const int t = s.p.piloter (0, relatif::rPotard); const int u = s.p.piloter (1, relatif::rAmount); verifie (t == 1 && u == 2 && s.p.getNbCourbes() == 3, "Map : courbe libre d'abord, sinon une nouvelle"); }
    // Anciens projets : min / max absolus.
    for (auto [mi, ma] : { std::pair { 0.0f, 100.0f }, { 20.0f, 70.0f }, { 80.0f, 30.0f } })
    { Seance s (1); juce::MemoryBlock m; s.p.getStateInformation (m); auto xml = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize());
      for (int i = xml->getNumChildElements(); --i >= 0;) { auto* e = xml->getChildElement (i); const auto id = e->getStringAttribute ("id");
          if (id.endsWith ("_potard") || id.endsWith ("_amount") || id.endsWith ("_moins") || id.endsWith ("_plus") || id.contains ("_vers")) xml->removeChildElement (e, true); }
      for (auto [nom, x] : { std::pair { "o1_min", mi }, { "o1_max", ma } }) { auto* e = xml->createNewChildElement ("PARAM"); e->setAttribute ("id", nom); e->setAttribute ("value", x); }
      xml->setAttribute ("version_etat", 6); juce::AudioProcessor::copyXmlToBinary (*xml, m);
      s.p.setStateInformation (m.getData(), (int) m.getSize()); s.jouer (1); s.jouer (8);
      verifie (s.plage (0, std::min (mi, ma) * 0.01f, std::max (mi, ma) * 0.01f), "projet 0.18, " + juce::String (mi) + " a " + juce::String (ma) + " % : meme course" + s.dit (0));
      juce::MemoryBlock m2; s.p.getStateInformation (m2); PluginProcessor b; b.setStateInformation (m2.getData(), (int) m2.getSize());
      verifie (std::abs (b.valeurPotard (0) - mi * 0.01f) < 1e-4f && b.plageAbsolue (0) == s.p.plageAbsolue (0), "projet sauve puis relu"); }
    // Interface : le bouton + ouvre vraiment une courbe ; Map puis un curseur ; la fenetre s'ouvre avec des liaisons.
    { preferences::ecrire ("tuto_vu", true); Seance s (2); std::unique_ptr<juce::AudioProcessorEditor> ed (s.p.createEditorAndMakeActive()); auto* e = dynamic_cast<PluginEditor*> (ed.get());
      juce::TextButton* plus = nullptr;
      for (auto* c : ed->getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (c); b != nullptr && b->getButtonText() == "+") plus = b;
      ed->setVisible (true); const auto sous = plus != nullptr ? ed->getComponentAt (ed->getLocalPoint (plus, plus->getLocalBounds().getCentre())) : nullptr;
      if (plus != nullptr && plus->onClick != nullptr) plus->onClick();
      s.jouer (2); e->rafraichir(); int cartes = 0; for (auto* c : ed->getChildren()) cartes += dynamic_cast<BoutonOnglet*> (c) != nullptr && c->isVisible() ? 1 : 0;
      verifie (plus != nullptr && sous == plus && s.p.getNbCourbes() == 3 && cartes == 3, "bouton + : cliquable, la courbe s'ouvre et joue");
      s.p.piloter (0, relatif::rVitesse, 1); s.p.piloter (1, relatif::rAmount, 2); s.jouer (3); s.p.ongletAffiche = 0; e->rafraichir();
      const auto im = ed->createComponentSnapshot (ed->getLocalBounds()); verifie (im.isValid(), "interface : se dessine avec des liaisons");
      s.p.editorBeingDeleted (ed.get()); }
    // Dans la chaine : Map part de la position du potard ; le tourner dans le plugin deplace la course.
    if (const char* chemin = getenv ("DROZ_VST3_ESSAI"))
    { Seance s (1); juce::String err; const bool ok = s.p.hote.chargerFichier (0, juce::File (juce::String::fromUTF8 (chemin)), err); verifie (ok, "chaine : chargee " + err);
      if (ok) { auto* q = s.p.hote.instance (0)->getParameters()[0]; q->setValueNotifyingHost (0.6f);
        const int t = s.p.mapper (0, 0); verifie (t == 0 && std::abs (s.p.valeurPotard (0) - 0.6f) < 0.01f, "Map : potard a 60 %, la ou il etait");
        float a = 1, b = 0; const auto lire = [&] { a = 1; b = 0; for (int k = 0; k < 400; ++k) { s.jouer (0.011); a = std::min (a, q->getValue()); b = std::max (b, q->getValue()); } };
        lire(); verifie (std::abs (a - 0.35f) < 0.03f && std::abs (b - 0.85f) < 0.03f, "chaine : bouge de 35 a 85 % (" + juce::String (a, 2) + " a " + juce::String (b, 2) + ")");
        q->beginChangeGesture(); q->setValueNotifyingHost (0.3f); s.jouer (1); verifie (std::abs (q->getValue() - 0.3f) < 0.01f, "chaine : la main tient le reglage"); q->endChangeGesture();
        lire(); verifie (std::abs (a - 0.05f) < 0.03f && std::abs (b - 0.55f) < 0.03f, "chaine : lache a 30 %, la course suit (" + juce::String (a, 2) + " a " + juce::String (b, 2) + ")");
        s.regle (0, "mute", 1); s.jouer (1); verifie (std::abs (q->getValue() - 0.3f) < 0.01f, "chaine : muette, le reglage revient au potard");
        s.regle (0, "mute", 0); s.p.chargerEnsembleUsine (3); verifie (std::abs (s.p.valeurPotard (0) - 0.3f) < 0.01f && std::abs (s.p.valeur (0, "amount") - 50.0f) < 0.1f, "chaine : changer d'ensemble garde le potard et l'amount");
        // Deux reglages tenus ensemble (pad XY), l'un lache avant l'autre ; puis le plugin retire pendant la prise.
        const auto& ps = s.p.hote.instance (0)->getParameters(); auto* q2 = ps.size() > 1 ? ps[1] : nullptr;
        if (q2 != nullptr && ! q2->getName (40).containsIgnoreCase ("bypass")) { const int u = s.p.mapper (0, 1);
          q->beginChangeGesture(); q2->beginChangeGesture(); q->setValueNotifyingHost (0.42f); q2->setValueNotifyingHost (0.7f); s.jouer (1);
          verifie (std::abs (s.p.valeurPotard (0) - 0.42f) < 0.01f && std::abs (s.p.valeurPotard (u) - 0.7f) < 0.01f && std::abs (q->getValue() - 0.42f) < 0.01f, "chaine : deux reglages tenus ensemble");
          q->endChangeGesture(); lire(); verifie (b - a > 0.2f && std::abs (q2->getValue() - 0.7f) < 0.01f, "chaine : le premier lache repart, le second reste tenu"); q2->endChangeGesture(); }
        else std::printf ("info  pas de second reglage : prise double non essayee\n");
        q->beginChangeGesture(); q->setValueNotifyingHost (0.5f); s.p.hote.retirer (0); s.p.hote.chargerFichier (0, juce::File (juce::String::fromUTF8 (chemin)), err);
        q = s.p.hote.instance (0)->getParameters()[0]; lire(); verifie (b - a > 0.2f, "chaine : plugin retire pendant la prise, la courbe n'est pas bloquee"); } }
    // Changer d'ensemble garde une courbe qui en pilote une autre, sans boucle.
    { Seance s (2); s.p.piloter (0, relatif::rAmount, 1); const float pot = s.p.valeurPotard (1); s.p.chargerEnsembleUsine (5); const auto l = s.p.getLiaison (1);
      verifie (l.courbe == 0 && l.reglage == relatif::rAmount && std::abs (s.p.valeurPotard (1) - pot) < 0.01f && ! s.p.getLiaison (0).valide(), "changer d'ensemble garde les liaisons entre courbes" + juce::String::formatted (" (vers %d, %d ; reglage %d ; potard %.2f / %.2f ; %d courbes)", l.courbe, s.p.getLiaison (0).courbe, l.reglage, pot, s.p.valeurPotard (1), s.p.getNbCourbes())); }
    std::printf ("%d verifications, %d echec(s)\n", tests, echecs);
    return echecs ? 1 : 0;
}
