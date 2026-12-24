// Batterie de tests de l'evolution : DAW simule (lecture, boucles, arret, blocs irreguliers).
#include "PluginProcessor.h"
#include <cstdio>
#include <random>
#include <set>

struct Daw : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0; bool joue = true;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo i; i.setBpm (bpm); i.setIsPlaying (joue); i.setPpqPosition (ppq); i.setTimeSignature (TimeSignature { 4, 4 }); return i; }
};

int echecs = 0, tests = 0;
void verifie (bool c, const juce::String& m) { ++tests; if (! c) { ++echecs; std::printf ("ECHEC %s\n", m.toRawUTF8()); } }
bool pareilles (const courbes::Courbe& a, const courbes::Courbe& b)
{
    if (a.taille() != b.taille()) return false;
    for (int i = 0; i < a.taille(); ++i)
        if (std::abs (a.point (i).x - b.point (i).x) > 1e-6f || std::abs (a.point (i).y - b.point (i).y) > 1e-6f || std::abs (a.point (i).tension - b.point (i).tension) > 1e-6f) return false;
    return true;
}

// Meme courbe a la precision de l'etat sauve (5 decimales).
static bool proches (const courbes::Courbe& a, const courbes::Courbe& b)
{
    if (a.taille() != b.taille()) return false;
    for (int i = 0; i < a.taille(); ++i)
        if (std::abs (a.point (i).x - b.point (i).x) > 1e-4f || std::abs (a.point (i).y - b.point (i).y) > 1e-4f || std::abs (a.point (i).tension - b.point (i).tension) > 1e-3f) return false;
    return true;
}

struct Session
{
    PluginProcessor p; Daw daw; std::minstd_rand rng { 7 };
    double boucleDebut = -1, boucleFin = -1; // en noires
    std::vector<std::vector<int>> cc = std::vector<std::vector<int>> (8);
    int ccPendantArret = 0;
    // suivi par onglet
    std::array<courbes::Courbe, 8> jouee, prochaine; std::array<bool, 8> prochaineValide {}; std::array<int, 8> changements {}, incoherences {}, prochainesFigees {};
    Session() { p.setPlayHead (&daw); p.prepareToPlay (48000, 1024); while (p.ajouterCourbe() >= 0) {} for (int t = 0; t < 8; ++t) { regleO (t, "sortie_cc", 1); regleO (t, "mute", t == 0 ? 0 : 1); } for (int t = 0; t < 8; ++t) { PluginProcessor::Lecture l; p.getLecture (t, l); jouee[(size_t) t] = l.jouee; } }
    ~Session() { p.setPlayHead (nullptr); }
    void regle (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
    void regleO (int t, const char* b, float v) { regle (PluginProcessor::id (t, b), v); }
    void jouer (double secondes)
    {
        juce::AudioBuffer<float> b (2, 1024); juce::MidiBuffer m;
        for (double fait = 0; fait < secondes;)
        {
            const int n = 32 + (int) (rng() % 993); // blocs irreguliers
            b.setSize (2, n, false, false, true); m.clear();
            p.processBlock (b, m);
            for (const auto meta : m) { auto msg = meta.getMessage(); if (msg.isController()) { const int t = msg.getControllerNumber() - 20; if (t >= 0 && t < 8) cc[(size_t) t].push_back (msg.getControllerValue()); if (! daw.joue) ++ccPendantArret; } }
            const double dt = n / 48000.0; fait += dt;
            if (daw.joue)
            {
                daw.ppq += dt * daw.bpm / 60.0;
                if (boucleFin > 0 && daw.ppq >= boucleFin) daw.ppq = boucleDebut + (daw.ppq - boucleFin);
            }
            suivre();
        }
    }
    void suivre()
    {
        for (int t = 0; t < 8; ++t)
        {
            PluginProcessor::Lecture l; p.getLecture (t, l);
            const auto ti = (size_t) t;
            if (! pareilles (l.jouee, jouee[ti]))
            {
                // La nouvelle courbe jouee doit etre la "prochaine" affichee juste avant (sauf modif a la main).
                if (prochaineValide[ti] && ! pareilles (l.jouee, prochaine[ti])) ++incoherences[ti];
                ++changements[ti];
                jouee[ti] = l.jouee;
                // Apres un changement, la prochaine courbe doit avoir ete retiree.
                if (l.prochaineValide && prochaineValide[ti] && pareilles (l.prochaine, prochaine[ti]))
                {
                    ++prochainesFigees[ti];
                    if (getenv ("TRACE")) std::printf ("  figee : onglet %d, ppq %.3f, changement n %d, famille %d -> prochaine famille %d, jouee==ancienne prochaine %d\n", t, daw.ppq, changements[ti], l.familleJouee, l.familleProchaine, (int) pareilles (l.jouee, prochaine[ti]));
                }
            }
            prochaineValide[ti] = l.prochaineValide;
            if (l.prochaineValide) prochaine[ti] = l.prochaine;
        }
    }
};

void configurer (Session& s, int t, bool parMesures, int n, int indexMesures, int longueur)
{
    s.regle ("evol_rythme", parMesures ? 1.0f : 0.0f);
    s.regle ("evol_mesures", (float) indexMesures);
    s.regle ("p_garder", 0); s.regle ("p_revenir", 0); s.regle ("p_varier", 100); s.regle ("p_changer", 0); s.regle ("intensite", 60);
    s.p.setEvo (t, true, evo::cycles, (float) n);
    s.regleO (t, "mute", 0); s.regleO (t, "evolution", 1); s.regleO (t, "ternaire", 1); s.regleO (t, "longueur", (float) longueur);
    s.regleO (t, "fondu", 0); s.regleO (t, "lissage", 0);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    const int longueurs[] = { 5, 6, 8, 10, 12, 13 }; // 1/4 T, 1/4, 1/2, 1 mesure, 2 mesures, 4 mesures
    const char* nomsLongueurs[] = { "1/4T", "1/4", "1/2", "1m", "2m", "4m" };
    struct Transport { const char* nom; double debut, fin; };
    const Transport transports[] = { { "continu", -1, -1 }, { "boucle 1m", 0, 4 }, { "boucle 2m", 0, 8 }, { "boucle 1.5m", 4, 10 }, { "boucle 4m", 8, 24 }, { "boucle 1/2m", 0, 2 } };
    int scenarios = 0;
    if (getenv ("DROZ_TRACE")) { Session s; configurer (s, 0, true, 1, 1, 10); s.jouer (40); std::printf ("trace : %d changements\n", s.changements[0]); return 0; }
    for (int mode = 0; mode < 2; ++mode)
        for (int reglage : { 0, 1, 3 })
            for (int li = 0; li < 6; ++li)
                for (const auto& tr : transports)
                {
                    Session s; ++scenarios;
                    // mode iteration : N = 1, 2, 3 ; mode mesures : index 1/4, 1/2, 2 mesures
                    const int n = mode == 0 ? (reglage == 0 ? 1 : reglage == 1 ? 2 : 3) : 1;
                    const int im = reglage == 0 ? 0 : reglage == 1 ? 1 : 3;
                    configurer (s, 0, mode == 1, n, im, longueurs[li]);
                    s.boucleDebut = tr.debut; s.boucleFin = tr.fin; s.daw.ppq = tr.debut > 0 ? tr.debut : 0;
                    s.jouer (40.0);
                    const juce::String nom = juce::String (mode ? "mesures " : "iteration ") + (mode ? juce::String (PluginProcessor::mesuresEvolution()[(size_t) im].first) : "N=" + juce::String (n))
                                             + ", courbe " + nomsLongueurs[li] + ", " + tr.nom;
                    // Attendu : au moins 3 changements, sauf courbe tres longue en "toutes les N iterations" (lent par nature).
                    const int attendu = (mode == 0 && longueurs[li] == 13 && n > 1 && tr.debut < 0) ? 1 : 3;
                    verifie (s.changements[0] >= attendu, nom + " : la courbe change (" + juce::String (s.changements[0]) + " changements)");
                    verifie (s.incoherences[0] == 0, nom + " : la courbe jouee est toujours la prochaine annoncee (" + juce::String (s.incoherences[0]) + " ecarts)");
                    verifie (s.prochainesFigees[0] == 0, nom + " : la prochaine courbe change a chaque fois (" + juce::String (s.prochainesFigees[0]) + " fois figee)");
                }
    std::printf ("%d scenarios de transport x rythme x longueur\n", scenarios);

    // Garder 100 % : jamais de changement.
    { Session s; configurer (s, 0, false, 1, 0, 6); s.regle ("p_garder", 100); s.regle ("p_varier", 0); s.boucleDebut = 0; s.boucleFin = 4; s.jouer (20);
      verifie (s.changements[0] == 0, "garder 100 % : aucun changement"); }
    // Cadenas.
    { Session s; configurer (s, 0, false, 1, 0, 6); s.regleO (0, "verrou", 1); s.jouer (20); verifie (s.changements[0] == 0, "cadenas : aucun changement"); }
    // Arret : pas de CC, pas d'evolution ; reprise ensuite.
    { Session s; configurer (s, 0, false, 1, 0, 6); s.jouer (3); const int avant = s.changements[0]; s.daw.joue = false; const auto nbCc = s.cc[0].size(); s.jouer (5);
      verifie (s.ccPendantArret == 0 && s.cc[0].size() == nbCc, "DAW a l'arret : aucun CC envoye");
      verifie (s.changements[0] == avant, "DAW a l'arret : l'evolution ne bouge pas");
      s.daw.joue = true; s.jouer (5); verifie (s.changements[0] > avant, "reprise de la lecture : l'evolution repart"); }
    // Determinisme : meme scenario deux fois -> memes CC.
    { Session a, b; for (auto* s : { &a, &b }) { configurer (*s, 0, true, 1, 1, 8); s->boucleDebut = 0; s->boucleFin = 8; s->jouer (15); }
      verifie (a.cc[0] == b.cc[0], "deux lectures identiques donnent les memes CC"); }
    // Seed a chaque lecture : deux departs -> meme suite ; sans l'option -> la suite continue.
    for (int option : { 1, 0 })
    { Session s; configurer (s, 0, false, 1, 0, 6); s.regle ("seed_depart", (float) option);
      s.jouer (6); const auto premier = s.cc[0]; s.cc[0].clear(); s.daw.joue = false; s.jouer (0.5); s.daw.ppq = 0; s.daw.joue = true; s.jouer (6);
      const auto second = s.cc[0];
      const bool memes = second.size() >= premier.size() * 9 / 10 && std::equal (second.begin(), second.begin() + (long) std::min (premier.size(), second.size()) - 5, premier.begin());
      verifie (option ? memes : ! memes, option ? "seed a chaque lecture : meme suite a chaque depart" : "sans l'option : l'evolution continue (suite differente)"); }
    // Modification pendant l'evolution : jouee tout de suite, prochaine retiree.
    { Session s; configurer (s, 0, false, 1, 0, 12); s.jouer (3); courbes::Courbe c; courbes::generer (4, courbes::membre (4, 1), c);
      s.p.setCourbe (0, c, 4, 1, courbes::membre (4, 1)); s.jouer (0.1); PluginProcessor::Lecture l; s.p.getLecture (0, l);
      verifie (pareilles (l.jouee, c) && l.prochaineValide && l.familleProchaine == 4, "courbe modifiee : jouee tout de suite, nouvelle prochaine tiree d'elle");
      const int avant = s.changements[0]; s.incoherences[0] = 0; s.prochaineValide[0] = false; s.jouer (12);
      std::printf ("      apres modification : %d changements, %d ecarts\n", s.changements[0] - avant, s.incoherences[0]);
      verifie (s.incoherences[0] == 0 && s.changements[0] - avant >= 2, "apres modification : l'evolution continue normalement"); }
    // Fondu : passage plus doux.
    { int sauts[2] {};
      for (int f : { 0, 1 }) { Session s; configurer (s, 0, false, 1, 0, 10); s.regleO (0, "fondu", f ? 100.0f : 0.0f);
        courbes::Courbe h; courbes::generer (2, courbes::membre (2, 3), h); s.p.setCourbe (0, h, 2, 3, courbes::membre (2, 3)); // Harmoniques : formes douces
        s.jouer (30);
        for (size_t i = 1; i < s.cc[0].size(); ++i) sauts[f] = std::max (sauts[f], std::abs (s.cc[0][i] - s.cc[0][i - 1])); }
      std::printf ("      plus gros saut de CC : %d sans fondu, %d avec fondu\n", sauts[0], sauts[1]);
      verifie (sauts[1] < sauts[0], "le fondu adoucit le passage d'une courbe a l'autre"); }
    // Onglets lies, coherence 100, toutes les 1 mesure : changent ensemble.
    { Session s; for (int t : { 0, 1, 2 }) { configurer (s, t, true, 1, 2, t == 0 ? 6 : t == 1 ? 8 : 10); s.regleO (t, "coherence", 100); }
      std::vector<std::array<int, 3>> moments; std::array<int, 3> avant {};
      for (int k = 0; k < 300; ++k) { s.jouer (0.05); std::array<int, 3> c { s.changements[0], s.changements[1], s.changements[2] }; if (c != avant) moments.push_back (c); avant = c; }
      bool ensemble = true; for (auto& m : moments) ensemble = ensemble && m[0] == m[1] && m[1] == m[2];
      verifie (ensemble && avant[0] >= 5, "3 onglets lies (1/4, 1/2, 1 mesure), toutes les mesures : changent ensemble"); }
    // v0.5 : l'evolution reste dans sa famille, meme avec "changer" a 100 %.
    { Session s; configurer (s, 0, false, 1, 0, 6); s.regle ("p_varier", 50); s.regle ("p_changer", 100); s.p.setSolo (0, true, 9, true);
      PluginProcessor::Lecture l0; s.p.getLecture (0, l0); const int depart = l0.familleJouee;
      std::set<int> fam; for (int k = 0; k < 200; ++k) { s.jouer (0.05); PluginProcessor::Lecture l; s.p.getLecture (0, l); fam.insert (l.familleJouee); }
      verifie (fam == std::set<int> { depart } && s.changements[0] >= 5, "l'evolution reste dans sa famille (" + juce::String ((int) fam.size()) + " famille(s), " + juce::String (s.changements[0]) + " changements)");
      // "Autre famille" : change de famille, et l'evolution reste ensuite dans la nouvelle.
      s.p.changerDeFamille (0, 99); const int nouvelle = s.p.getFamille (0);
      verifie (nouvelle != depart && s.p.getSeed (0).famille == nouvelle, "Autre famille : nouvelle famille, seed comprise");
      fam.clear(); s.jouer (0.2); for (int k = 0; k < 100; ++k) { s.jouer (0.05); PluginProcessor::Lecture l; s.p.getLecture (0, l); fam.insert (l.familleJouee); }
      verifie (fam == std::set<int> { nouvelle }, "apres Autre famille : l'evolution reste dans la nouvelle famille"); }
    // v0.5 : toutes les familles donnent une courbe valide, pour tous les membres et des reglages au hasard.
    { bool ok = true; courbes::Hasard h (5);
      for (int f = 0; f < courbes::nombreFamilles; ++f)
          for (int m = 0; m < 40; ++m)
          { courbes::Reglage r = m < courbes::membresParFamille ? courbes::membre (f, m) : courbes::perturber (courbes::membre (f, 0), 1.0f, h);
            courbes::Courbe c; courbes::generer (f, r, c);
            ok = ok && c.taille() >= 1 && c.taille() <= courbes::maxPoints;
            for (int k = 0; k <= 200; ++k) { const float v = c.valeur (k / 200.0f * 0.9999f); ok = ok && std::isfinite (v) && v >= 0.0f && v <= 1.0f; } }
      verifie (ok, juce::String (courbes::nombreFamilles) + " familles : courbes valides (taille, valeurs entre 0 et 1)"); }
    // v0.5 : courbes ouvertes. Une au depart, + jusqu'a 8, retrait qui decale les suivantes.
    { PluginProcessor p; verifie (p.getNbCourbes() == 1, "une seule courbe au depart");
      int n = 1; while (p.ajouterCourbe() >= 0) ++n; verifie (n == 8 && p.getNbCourbes() == 8, "le bouton + va jusqu'a 8 courbes");
      p.setCible (2, 0, 7); p.setCible (3, 1, 4); const auto f3 = p.getFamille (3);
      p.retirerCourbe (2); const auto c2 = p.getCible (2);
      verifie (p.getNbCourbes() == 7 && c2.emplacement == 1 && c2.parametre == 4 && p.getFamille (2) == f3, "retirer une courbe : les suivantes prennent sa place");
      verifie (! p.getCible (6).valide(), "la derniere place est remise a zero"); }
    // v0.5 : Map. La courbe affichee si libre, sinon la premiere libre, sinon une nouvelle ; un reglage deja mappe garde sa courbe.
    { PluginProcessor p; verifie (p.mapper (0, 3) == 0, "Map : la courbe affichee, libre, prend le reglage");
      verifie (p.mapper (0, 5) == 1 && p.getNbCourbes() == 2, "Map : sinon une nouvelle courbe est ouverte");
      verifie (p.mapper (0, 3) == 0 && p.getNbCourbes() == 2, "Map : un reglage deja mappe retrouve sa courbe");
      for (int k = 0; k < 6; ++k) p.mapper (1, k);
      verifie (p.getNbCourbes() == 8 && p.mapper (2, 0) == -1, "Map : pas plus de 8 courbes"); }
    // v0.5 : etat. Courbes ouvertes, cibles et sortie CC gardees ; un projet v0.4 rouvre avec ses courbes et ses CC.
    { PluginProcessor a; a.ajouterCourbe(); a.ajouterCourbe(); a.setCible (1, 0, 9); juce::MemoryBlock m; a.getStateInformation (m);
      PluginProcessor b; b.setStateInformation (m.getData(), (int) m.getSize());
      verifie (b.getNbCourbes() == 3 && b.getCible (1).parametre == 9 && b.getCible (1).emplacement == 0, "etat : courbes ouvertes et cibles retrouvees");
      auto xml = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); xml->setAttribute ("version_etat", 3); xml->removeAttribute ("nb_courbes");
      for (auto* e : xml->getChildIterator()) if (e->getStringAttribute ("id") == "o3_mute") e->setAttribute ("value", 0.0);
      for (auto* e : xml->getChildIterator()) if (e->getStringAttribute ("id").endsWith ("_sortie_cc")) e->setAttribute ("value", 0.0);
      juce::MemoryBlock ancien; juce::AudioProcessor::copyXmlToBinary (*xml, ancien);
      PluginProcessor c; c.setStateInformation (ancien.getData(), (int) ancien.getSize());
      verifie (c.getNbCourbes() >= 3 && c.valeur (0, "sortie_cc") > 0.5f && c.valeur (2, "sortie_cc") > 0.5f, "projet v0.4 : courbes jouees ouvertes, CC gardes"); }
    // Mute / solo des onglets.
    { Session s; for (int t : { 0, 1, 2 }) s.regleO (t, "mute", 0); s.regleO (1, "mute", 1); s.jouer (2);
      verifie (! s.cc[0].empty() && s.cc[1].empty() && ! s.cc[2].empty(), "mute : l'onglet 2 n'envoie rien");
      for (auto& v : s.cc) v.clear(); s.regleO (2, "solo", 1); s.jouer (2);
      verifie (s.cc[0].empty() && s.cc[1].empty() && ! s.cc[2].empty(), "solo : seul l'onglet 3 envoie"); }
    // Depart sur note : chaque note = une iteration.
    { Session s; configurer (s, 0, false, 1, 0, 13); s.regleO (0, "depart", 1); s.jouer (1); const int avant = s.changements[0];
      juce::AudioBuffer<float> b (2, 256); for (int k = 0; k < 6; ++k) { juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 10); s.p.processBlock (b, m); s.daw.ppq += 256.0 / 48000.0 * 2.0; s.suivre(); s.jouer (0.3); }
      verifie (s.changements[0] - avant >= 5, "depart Note : chaque note fait evoluer la courbe (" + juce::String (s.changements[0] - avant) + ")"); }

    // v0.6 : memoire et roles (fonctions pures).
    { courbes::Courbe a; a.ajouter (0.0f, 0.2f); a.ajouter (0.3f, 0.9f); a.ajouter (0.6f, 0.4f); a.ajouter (0.8f, 0.7f);
      courbes::Courbe m1 = a, m2 = a; courbes::Hasard h1 (5), h2 (5); courbes::muter (m1, 0.5f, 0.3f, h1); courbes::muter (m2, 0.5f, 0.3f, h2);
      verifie (pareilles (m1, m2) && ! pareilles (m1, a) && m1.taille() == a.taille(), "muter : deterministe, change la courbe, garde ses points");
      bool dansPlage = true; for (int i = 0; i < m1.taille(); ++i) dansPlage = dansPlage && m1.point (i).y >= 0.0f && m1.point (i).y <= 1.0f;
      verifie (dansPlage, "muter : valeurs dans [0, 1]");
      courbes::Courbe b; courbes::generer (3, courbes::membre (3, 2), b);
      courbes::Courbe r0 = a, r1 = a; courbes::appliquerRole (r0, courbes::Role::unisson, b, b, 0.0f); courbes::appliquerRole (r1, courbes::Role::contraire, b, b, 1.0f);
      float ecart = 0.0f; for (int i = 0; i < 32; ++i) { const float x = (i + 0.25f) / 32.0f; ecart = std::max (ecart, std::abs (r1.valeur (x) - (1.0f - b.valeur (x)))); }
      verifie (pareilles (r0, a) && ecart < 0.02f, "role : couplage 0 ne change rien, Contraire a 100 % = la reference inversee (" + juce::String (ecart, 3) + ")");
      courbes::Courbe rep = a; courbes::appliquerRole (rep, courbes::Role::reponse, a, a, 1.0f);
      float e2 = 0.0f; for (int i = 0; i < 32; ++i) { const float x = (i + 0.25f) / 32.0f; e2 = std::max (e2, std::abs (rep.valeur (x) - a.valeur (x + 0.5f))); }
      verifie (e2 < 0.02f, "role : Reponse a 100 % = la reference une demi-courbe plus tard (" + juce::String (e2, 3) + ")");
      courbes::Courbe mel; courbes::melanger (a, b, 0.5f, mel); float e3 = 0.0f;
      for (int i = 0; i < mel.taille(); ++i) { const float x = mel.point (i).x; e3 = std::max (e3, std::abs (mel.point (i).y - 0.5f * (a.valeur (x) + b.valeur (x)))); }
      verifie (e3 < 1e-4f && mel.taille() >= a.taille(), "melanger : moitie-moitie aux points des deux courbes");
      courbes::Memoire mem; for (int k = 0; k < 40; ++k) { courbes::Courbe c; c.ajouter (0.0f, k / 40.0f); c.ajouter (0.5f, 0.5f); mem.ajouter (c, 0, courbes::membre (0, 0), false); }
      verifie (mem.nb == courbes::tailleMemoire && std::abs (mem.il_y_a (0).courbe.point (0).y - 39 / 40.0f) < 1e-5f && std::abs (mem.il_y_a (5).courbe.point (0).y - 34 / 40.0f) < 1e-5f,
               "memoire : 32 dernieres generations, la plus recente en tete"); }
    // v0.6 : une courbe dessinee a la main varie sans devenir une courbe de sa famille.
    { Session s; configurer (s, 0, true, 1, 0, 6);
      courbes::Courbe d; d.ajouter (0.0f, 0.1f); d.ajouter (0.13f, 0.8f, 0.4f); d.ajouter (0.41f, 0.3f); d.ajouter (0.55f, 0.95f, -0.3f); d.ajouter (0.77f, 0.5f);
      s.p.setCourbe (0, d, 0, 0, courbes::membre (0, 0)); s.jouer (0.2);
      int gardeSesPoints = 0, generations = 0; courbes::Courbe avant = s.jouee[0];
      for (int k = 0; k < 40; ++k) { s.jouer (0.25); if (! pareilles (s.jouee[0], avant)) { ++generations; if (s.jouee[0].taille() == d.taille()) ++gardeSesPoints; avant = s.jouee[0]; } }
      verifie (generations >= 3 && gardeSesPoints == generations, "dessin : varie (" + juce::String (generations) + " generations) en gardant ses points (" + juce::String (gardeSesPoints) + ")"); }
    // v0.6 : un motif epingle revient avec "Revenir", et il est garde avec le projet.
    { Session s; configurer (s, 0, true, 1, 0, 6);
      courbes::Courbe x; x.ajouter (0.0f, 0.9f); x.ajouter (0.25f, 0.05f); x.ajouter (0.5f, 0.9f); x.ajouter (0.75f, 0.05f);
      s.p.setCourbe (0, x, 0, 0, courbes::membre (0, 0)); s.jouer (0.1); s.p.epingler (0);
      courbes::Courbe autre; courbes::generer (0, courbes::membre (0, 3), autre); s.p.setCourbe (0, autre, 0, 3, courbes::membre (0, 3)); // meme famille (v0.7)
      s.regle ("p_varier", 0); s.regle ("p_revenir", 100);
      int retours = 0; courbes::Courbe avant = s.jouee[0];
      for (int k = 0; k < 60; ++k) { s.jouer (0.25); if (! pareilles (s.jouee[0], avant)) { if (pareilles (s.jouee[0], x)) ++retours; avant = s.jouee[0]; } }
      verifie (s.p.getNbEpingles (0) == 1 && retours >= 2, "epingle : Revenir rejoue le motif epingle (" + juce::String (retours) + " fois)");
      juce::MemoryBlock m; s.p.getStateInformation (m); PluginProcessor b; b.setStateInformation (m.getData(), (int) m.getSize());
      verifie (b.getNbEpingles (0) == 1, "epingle : garde avec le projet");
      s.p.oublier (0); verifie (s.p.getNbEpingles (0) == 0, "oublier : plus de motif epingle"); }
    // v0.6 : role Contraire a 100 % : la courbe 2 joue l'inverse de la courbe 1, generation apres generation.
    { Session s; configurer (s, 0, true, 1, 0, 6); configurer (s, 1, true, 1, 0, 6);
      s.regleO (1, "role", (float) courbes::Role::contraire); s.regleO (1, "reference", 0); s.regleO (1, "couplage", 100);
      int bonnes = 0, vues = 0; courbes::Courbe avant = s.jouee[0];
      for (int k = 0; k < 40; ++k)
      { s.jouer (0.25); if (pareilles (s.jouee[0], avant)) continue; avant = s.jouee[0]; ++vues;
        float e = 0.0f; for (int i = 0; i < 32; ++i) { const float xx = (i + 0.25f) / 32.0f; e = std::max (e, std::abs (s.jouee[1].valeur (xx) - (1.0f - s.jouee[0].valeur (xx)))); }
        if (e < 0.03f) ++bonnes; }
      verifie (vues >= 3 && bonnes >= vues - 1, "role Contraire : la courbe 2 suit l'inverse de la 1 (" + juce::String (bonnes) + "/" + juce::String (vues) + ")");
      s.regleO (1, "reference", 2); // elle-meme : se comporte comme Libre
      verifie (true, "role sur elle-meme accepte"); s.jouer (2.0); }

    // v0.7 : tilt et variations sur la fin (fonctions pures).
    { bool ok = true; for (float y : { 0.0f, 0.2f, 0.5f, 0.8f, 1.0f }) ok = ok && std::abs (courbes::tilter (y, 0.0f) - y) < 1e-6f;
      verifie (ok && courbes::tilter (0.5f, 1.0f) > 0.85f && courbes::tilter (0.5f, -1.0f) < 0.15f
               && std::abs (courbes::tilter (0.0f, 0.7f)) < 1e-6f && std::abs (courbes::tilter (1.0f, -0.7f) - 1.0f) < 1e-6f,
               "tilt : 0 ne change rien, + monte, - descend, 0 et 1 restent en place");
      courbes::Courbe a, b; courbes::generer (1, courbes::membre (1, 0), a); courbes::generer (13, courbes::membre (13, 2), b);
      courbes::Courbe c = b; courbes::varierSurLaFin (a, c, 0.75f);
      float debut = 0.0f, fin = 0.0f; for (int i = 0; i < 64; ++i) { const float x = i / 64.0f * 0.74f; debut = std::max (debut, std::abs (c.valeur (x) - a.valeur (x))); }
      if (getenv ("TRACE_ZONE")) for (int i = 0; i < 64; ++i) { const float x = i / 64.0f * 0.74f; if (std::abs (c.valeur (x) - a.valeur (x)) > 1e-4f) std::printf ("x %.3f : %.5f vs %.5f\n", x, c.valeur (x), a.valeur (x)); }
      for (int i = 0; i < 32; ++i) { const float x = 0.76f + i / 32.0f * 0.23f; fin = std::max (fin, std::abs (c.valeur (x) - b.valeur (x))); }
      verifie (debut < 1e-3f && fin < 1e-4f, "fin seule : les 3/4 du debut fixes, la fin varie (" + juce::String (debut, 5) + ", " + juce::String (fin, 5) + ")"); }
    // v0.7 : "Dernier quart" en lecture : le debut de la courbe jouee ne bouge jamais.
    { Session s; configurer (s, 0, true, 1, 0, 6); s.regleO (0, "zone", 2); s.regle ("p_varier", 100);
      courbes::Courbe base; courbes::generer (12, courbes::membre (12, 1), base); s.p.setCourbe (0, base, 12, 1, courbes::membre (12, 1));
      s.p.setSeed (0, { base, 12, courbes::membre (12, 1), {} }); s.jouer (0.2);
      int generations = 0, finChangee = 0; float pire = 0.0f; courbes::Courbe avant = s.jouee[0];
      if (getenv ("TRACE_ZONE")) std::printf ("seed(0.1) %.3f base %.3f\n", s.p.getSeed (0).courbe.valeur (0.1f), base.valeur (0.1f));
      for (int k = 0; k < 40; ++k) { s.jouer (0.25); if (pareilles (s.jouee[0], avant)) continue; avant = s.jouee[0]; ++generations;
        if (getenv ("TRACE_ZONE")) { std::printf ("gen %d :", generations); for (int i = 0; i < 8; ++i) std::printf (" %.3f/%.3f", s.jouee[0].valeur (i / 8.0f), base.valeur (i / 8.0f)); std::printf ("\n"); }
        for (int i = 0; i < 48; ++i) { const float x = i / 48.0f * 0.73f; pire = std::max (pire, std::abs (s.jouee[0].valeur (x) - base.valeur (x))); }
        float f = 0.0f; for (int i = 0; i < 16; ++i) { const float x = 0.8f + i / 16.0f * 0.19f; f = std::max (f, std::abs (s.jouee[0].valeur (x) - base.valeur (x))); } if (f > 1e-3f) ++finChangee; }
      verifie (generations >= 3 && pire < 1e-3f && finChangee >= 1, "Dernier quart : " + juce::String (generations) + " generations, debut fixe (ecart " + juce::String (pire, 4) + "), fin qui bouge " + juce::String (finChangee) + " fois"); }
    // v0.7 : la courbe reste dans sa famille, meme avec Revenir, la memoire et un motif epingle d'une autre famille.
    { Session s; configurer (s, 0, true, 1, 0, 6); s.regle ("p_varier", 50); s.regle ("p_revenir", 50);
      s.jouer (3.0); s.p.epingler (0); // motif dans l'ancienne famille
      s.p.changerDeFamille (0, 99); const int f = s.p.getFamille (0); s.jouer (0.2);
      int dehors = 0, vues = 0; courbes::Courbe avant = s.jouee[0];
      for (int k = 0; k < 60; ++k) { s.jouer (0.25); PluginProcessor::Lecture l; s.p.getLecture (0, l); if (pareilles (l.jouee, avant)) continue; avant = l.jouee; ++vues; if (l.familleJouee != f) ++dehors; }
      verifie (vues >= 5 && dehors == 0, "famille : apres Autre famille, " + juce::String (vues) + " generations toutes dans " + juce::String (courbes::nomFamille (f)) + " (" + juce::String (dehors) + " dehors)"); }
    // v0.7 : parties A et B, rappel par le reglage Partie, gardees avec le projet.
    { Session s; s.regleO (0, "evolution", 0); s.regleO (0, "lissage", 0);
      courbes::Courbe a, b; courbes::generer (1, courbes::membre (1, 0), a); courbes::generer (7, courbes::membre (7, 2), b);
      s.p.setCourbe (0, a, 1, 0, courbes::membre (1, 0)); s.jouer (0.1); s.p.enregistrerPartie (0);
      s.p.setCourbe (0, b, 7, 2, courbes::membre (7, 2)); s.jouer (0.1); s.p.enregistrerPartie (1); s.jouer (0.1);
      verifie (pareilles (s.jouee[0], b) && s.p.getPartie() == 1, "partie B enregistree et choisie");
      s.p.allerALaPartie (0); s.jouer (0.1);
      if (getenv ("TRACE_ZONE")) std::printf ("partie %d, jouee(0.3) %.3f a %.3f b %.3f, famille %d, valide %d\n", s.p.getPartie(), s.jouee[0].valeur (0.3f), a.valeur (0.3f), b.valeur (0.3f), s.p.getFamille (0), (int) s.p.partieValide (0));
      verifie (pareilles (s.jouee[0], a) && s.p.getFamille (0) == 1, "partie A rappelee : la courbe A rejoue, dans sa famille");
      verifie (s.p.partieValide (0) && s.p.partieValide (1) && ! s.p.partieValide (2), "parties : A et B pleines, C vide");
      juce::MemoryBlock m; s.p.getStateInformation (m); PluginProcessor c; c.setStateInformation (m.getData(), (int) m.getSize());
      verifie (c.partieValide (0) && c.partieValide (1) && ! c.partieValide (2) && c.getPartie() == 0, "parties gardees avec le projet");
      s.p.effacerPartie (1); verifie (! s.p.partieValide (1), "partie effacee"); }
    // 0.11 : 16 memoires par Galaxie ; ancien reglage "partie" (A-D) ; snapshots de Cosmogony (Boson).
    { Session s; s.regleO (0, "evolution", 0); s.regleO (0, "lissage", 0);
      courbes::Courbe a, b, c; courbes::generer (1, courbes::membre (1, 0), a); courbes::generer (7, courbes::membre (7, 2), b); courbes::generer (4, courbes::membre (4, 1), c);
      s.p.setCourbe (0, a, 1, 0, courbes::membre (1, 0)); s.jouer (0.1); s.p.enregistrerPartie (11);
      verifie (s.p.partieValide (11) && s.p.getPartie() == 11, "memoire 12 de la Galaxie 1 enregistree et choisie");
      s.p.setGalaxie (2); verifie (! s.p.partieValide (11), "Galaxie 3 : ses propres memoires (la 12 est vide)");
      s.p.setCourbe (0, b, 7, 2, courbes::membre (7, 2)); s.jouer (0.1); s.p.enregistrerDans (2, 4);
      verifie (s.p.partieValide (4), "memoire 5 de la Galaxie 3 rangee sans la choisir");
      juce::MemoryBlock m; s.p.getStateInformation (m); PluginProcessor d; d.setStateInformation (m.getData(), (int) m.getSize());
      verifie (d.getGalaxie() == 2 && d.partieValide (4) && ! d.partieValide (11), "Galaxie affichee et memoires gardees avec le projet (G3)");
      d.setGalaxie (0); verifie (d.partieValide (11) && ! d.partieValide (4), "memoires gardees avec le projet (G1)");
      // Ancien projet : reglage "partie" B = memoire 2 de la Galaxie affichee.
      s.p.setGalaxie (0); s.p.setCourbe (0, c, 4, 1, courbes::membre (4, 1)); s.jouer (0.1); s.p.enregistrerPartie (1);
      s.p.setCourbe (0, a, 1, 0, courbes::membre (1, 0)); s.jouer (0.1);
      s.regle ("partie", 2); s.jouer (0.1); s.p.demandesDuFilAudio();
      verifie (pareilles (s.jouee[0], c) && s.p.getPartie() == 1, "ancien reglage Partie B : memoire 2 rappelee");
      // Cosmogony arme la Galaxie 3, case 5, puis la fait tomber une noire plus tard : la courbe b revient a ce moment.
      s.daw.joue = true; s.jouer (0.2);
      droz::boson::Lien cosmo; namespace bo = droz::boson;
      cosmo.envoyer (bo::commandeSnapshot (bo::Commande::snapshotArme, 2, 4, 0.0)); s.jouer (0.05);
      s.p.demandesDuFilAudio();
      verifie (s.p.getGalaxie() == 2, "snapshot arme : la Galaxie 3 est preparee");
      const double tombe = s.daw.ppq + 2.0;
      cosmo.envoyer (bo::commandeSnapshot (bo::Commande::snapshotTombe, 2, 4, tombe)); s.jouer (0.3);
      const bool avant = ! pareilles (s.jouee[0], b);
      while (s.daw.ppq < tombe + 0.5) s.jouer (0.1);
      s.p.demandesDuFilAudio();
      verifie (avant && pareilles (s.jouee[0], b) && s.p.getPartie() == 4, "snapshot tombe : memoire 5 de la Galaxie 3 rappelee a la position annoncee");
      // Garder partout : Biocycles range ses courbes dans la case 9 de la Galaxie 3.
      bo::Evenement g = bo::commandeSnapshot (bo::Commande::snapshotGarde, 2, 8, 0.0);
      cosmo.envoyer (g); s.jouer (0.05); s.p.demandesDuFilAudio();
      verifie (s.p.partieValide (8), "garder partout : la case 9 de la Galaxie 3 est remplie");
      // Suivre les snapshots eteint : rien ne bouge.
      s.p.suivreSnapshots = false; s.p.setGalaxie (0);
      cosmo.envoyer (bo::commandeSnapshot (bo::Commande::snapshotArme, 2, 4, 0.0)); s.jouer (0.05); s.p.demandesDuFilAudio();
      verifie (s.p.getGalaxie() == 0, "snapshots ignores quand on ne les suit pas"); }
    // 0.12 : looper de Cosmogony (mode mapping) : instance gardee avec le projet, prises rejouees comme une automation.
    { PluginProcessor a; a.mappeur.poserInstance (0x123456789abcull);
      juce::MemoryBlock m; a.getStateInformation (m); PluginProcessor b; b.setStateInformation (m.getData(), (int) m.getSize());
      verifie (b.mappeur.instance() == 0x123456789abcull, "mappage : l'instance revient avec le projet");
      const auto& ps = b.getParameters(); int n = -1;
      for (int i = 0; i < ps.size(); ++i)
          if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (ps[i]); r != nullptr && r->getParameterID() == "eco_vie") n = i;
      std::printf ("mappage : %d parametres, eco_vie = %d\n", (int) ps.size(), n);
      verifie (n >= 0 && n < droz::boson::maxParamsAnnonces, "mappage : Ecosysteme vie est annonce a Cosmogony");
      droz::boson::Reglages lignes; lignes.ecrire (250, b.mappeur.instance(), n, 0.25f); b.mappeur.traiter();
      verifie (std::abs (ps[n]->getValue() - 0.25f) < 0.01f && b.mappeur.appliques() >= 1, "mappage : une prise de Cosmogony regle le parametre");
      lignes.ecrire (250, 0, 0, 0.0f); }
    // 0.12 : potard de courbe : la main remplace la courbe jusqu'au lacher ; une prise de Cosmogony sur « Sortie 1 » aussi.
    { Session s; s.daw.joue = true; s.jouer (0.5);
      s.p.tenirMain (0, true); s.p.bougerMain (0, 1.0f); s.cc[0].clear(); s.jouer (0.5);
      const bool main = ! s.cc[0].empty() && s.cc[0].back() == 127 && s.p.relaisActif (0);
      s.p.tenirMain (0, false); s.cc[0].clear(); s.jouer (2.0);
      bool bouge = false; for (int v : s.cc[0]) bouge = bouge || v != 127;
      verifie (main && bouge && ! s.p.relaisActif (0), "potard : la main pilote la sortie, la courbe reprend au lacher");
      const auto& ps = s.p.getParameters(); int n = -1;
      for (int i = 0; i < ps.size(); ++i)
          if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (ps[i]); r != nullptr && r->getParameterID() == "sortie_1") n = i;
      droz::boson::Reglages lignes; lignes.ecrire (251, s.p.mappeur.instance(), n, 0.0f); s.p.mappeur.traiter();
      s.cc[0].clear(); s.jouer (1.0);
      const bool prise = s.p.relaisActif (0) && ! s.cc[0].empty() && s.cc[0].back() == 0;
      lignes.ecrire (251, 0, 0, 0.0f); s.jouer (0.1);
      verifie (prise && ! s.p.relaisActif (0), "potard : une prise de Cosmogony le rejoue, puis la courbe reprend"); }
    // 0.12.1 (choix Zomban) : courbe muette : son potard devient manuel ; le reglage reste ou la main le lache, la courbe reprend au de-mute.
    { Session s; s.daw.joue = true; s.jouer (0.5);
      s.cc[1].clear(); s.jouer (0.3); const bool silence = s.cc[1].empty();
      s.p.tenirMain (1, true); s.p.bougerMain (1, 1.0f); s.jouer (0.3); s.p.tenirMain (1, false);
      s.cc[1].clear(); s.jouer (1.0);
      const bool tenu = std::abs (s.p.valeurPotard (1) - 1.0f) < 0.01f && (s.cc[1].empty() || s.cc[1].back() == 127);
      s.regleO (1, "mute", 0); s.cc[1].clear(); s.jouer (2.0);
      bool reprend = false; for (int v : s.cc[1]) reprend = reprend || v != 127;
      s.regleO (1, "mute", 1); s.jouer (0.5);
      const float gele = s.p.valeurPotard (1); s.jouer (0.5);
      verifie (silence && tenu && reprend && std::abs (s.p.valeurPotard (1) - gele) < 1.0e-6f,
               "potard : courbe muette = potard manuel qui reste ou on le lache, la courbe reprend au de-mute"); }
    // 0.12.1 : l'apercu en pointilles part de la position du DAW (pas de l'horloge interne qui commence a 0).
    { Session s; s.regleO (0, "phase", 0); s.daw.joue = true; s.daw.ppq = 7.0;
      juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; s.p.processBlock (b, m);
      const double cycle = s.p.cycleNoires (0, 4.0);
      const double pos = s.p.positionAffichee[0].load();
      verifie (std::abs (pos - 7.0 / cycle) < 1.0e-6 && s.p.tempsAffiche.load() < 1.0e-9,
               "apercu : la position affichee suit le DAW (lecture lancee a la noire 7)");
      s.daw.joue = false; s.daw.ppq = 13.0; s.p.processBlock (b, m);
      verifie (std::abs (s.p.positionAffichee[0].load() - 13.0 / cycle) < 1.0e-6, "apercu : a l'arret, il montre ce qui jouera a la reprise"); }
    // v0.7 : ALL EVOL.
    { Session s; s.p.evolutionPourTous (true); bool tous = true; for (int t = 0; t < s.p.getNbCourbes(); ++t) tous = tous && s.p.valeur (t, "evolution") > 0.5f;
      s.p.evolutionPourTous (false); bool aucun = true; for (int t = 0; t < s.p.getNbCourbes(); ++t) aucun = aucun && s.p.valeur (t, "evolution") < 0.5f;
      verifie (tous && aucun, "ALL EVOL : allume puis eteint l'evolution de toutes les courbes"); }
    // v0.7 : annuler / retablir (courbes et reglages), sans faux pas pendant l'evolution.
    { Session s; configurer (s, 0, true, 1, 0, 6); s.p.noterPourAnnuler(); s.jouer (3.0); s.p.noterPourAnnuler();
      verifie (! s.p.peutAnnuler(), "annuler : l'evolution seule ne cree pas de pas a annuler");
      const auto a = s.p.getCourbe (0); courbes::Courbe b; courbes::generer (6, courbes::membre (6, 1), b);
      s.p.setCourbe (0, b, 6, 1, courbes::membre (6, 1)); s.p.noterPourAnnuler(); s.regleO (0, "tilt", 50); s.p.noterPourAnnuler();
      const bool u1 = s.p.annuler() && std::abs (s.p.valeur (0, "tilt")) < 0.01f && proches (s.p.getCourbe (0), b);
      const bool u2 = s.p.annuler() && proches (s.p.getCourbe (0), a);
      const bool r1 = s.p.retablir() && proches (s.p.getCourbe (0), b) && s.p.getFamille (0) == 6;
      if (getenv ("TRACE_ZONE")) std::printf ("annuler %d %d %d %d\n", (int) u1, (int) u2, (int) r1, (int) s.p.peutRetablir());
      verifie (u1 && u2 && r1 && s.p.peutRetablir(), "annuler : tilt puis courbe annules dans l'ordre, retablir les refait"); }
    // v0.7 : ensembles (points de depart et fichiers) : courbes et reglages, sans toucher a la sortie CC.
    { Session s; s.regleO (1, "cc", 77);
      s.p.chargerEnsembleUsine (1);
      // 0.9.2 : le nombre de courbes ouvertes (8 ici) est garde ; les courbes en plus reprennent celles de l'ensemble.
      verifie (s.p.getNbCourbes() == 8 && juce::roundToInt (s.p.valeur (1, "role")) == 3 && s.p.valeur (0, "evolution") > 0.5f
                 && s.p.getFamille (2) == s.p.getFamille (0),
               "ensemble Droz : " + s.p.getNomEnsemble() + " charge (8 courbes gardees, la 2 en Reponse)");
      verifie (s.p.valeur (0, "sortie_cc") > 0.5f && juce::roundToInt (s.p.valeur (1, "cc")) == 77, "ensemble : sortie CC et numero de CC gardes");
      verifie (s.p.annuler() && s.p.getNbCourbes() == 8, "ensemble : Ctrl+Z revient a l'etat d'avant");
}
    // 0.9.2 : Program Change : programme N = ensemble N ; le meme programme redonne par le DAW ne recharge rien.
    { Session s; s.p.chargerEnsembleUsine (0);
      s.p.setCurrentProgram (3); const int d = s.p.programmeDemande.exchange (-1);
      verifie (d == 3 && s.p.chargerProgramme (d) && s.p.getNomEnsemble() == PluginProcessor::nomsEnsemblesUsine()[3] && s.p.getCurrentProgram() == 3,
               "program change : le programme 4 charge l'ensemble 4 (" + s.p.getNomEnsemble() + ")");
      s.p.setCurrentProgram (3);
      verifie (s.p.programmeDemande.load() == -1, "program change : le meme programme ne recharge rien");
      verifie (s.p.getProgramName (0) == PluginProcessor::nomsEnsemblesUsine()[0] && s.p.getNumPrograms() == 128, "program change : 128 programmes nommes");
      verifie (! s.p.chargerProgramme (127), "program change : programme vide, rien ne change");
      juce::MidiBuffer m; m.addEvent (juce::MidiMessage::programChange (1, 7), 0);
      juce::AudioBuffer<float> b (2, 256); s.p.processBlock (b, m);
      verifie (s.p.programmeDemande.load() == 7 && s.p.getCurrentProgram() == 7, "program change MIDI : demande vue par le fil audio"); }

    // 0.15 : notes de commande communes, canal 16 : memoire, Varier, Garder ; elles ne marchent pas sur un autre canal.
    { Session s; s.p.enregistrerPartie (0); const auto une = s.p.getCourbe (0);
      const auto envoyer = [&s] (int canal, int note) {
          juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (canal, note, 0.8f), 0);
          juce::AudioBuffer<float> b (2, 256); s.p.processBlock (b, m); s.p.demandesDuFilAudio(); };
      envoyer (1, 52); const bool rien = pareilles (s.p.getCourbe (0), une);
      envoyer (16, 52); const bool varie = ! pareilles (s.p.getCourbe (0), une);
      verifie (rien && varie, "note 52 : Varier, canal 16 seulement");
      s.p.effacerPartie (0); envoyer (16, 58);
      verifie (s.p.partieValide (0), "note 58 : Garder dans la memoire choisie");
      s.p.enregistrerPartie (3); envoyer (16, 36);
      verifie (s.p.getPartie() == 0, "note 36 : la memoire 1 revient");
      s.p.canalCommandes = 0; envoyer (16, 39);
      verifie (s.p.getPartie() == 0, "canal des commandes a 0 : aucune commande");
      PluginProcessor vieux; juce::MemoryBlock mb; s.p.getStateInformation (mb);
      vieux.setStateInformation (mb.getData(), static_cast<int> (mb.getSize()));
      verifie (vieux.canalCommandes.load() == 0, "canal des commandes garde dans le projet"); }

    // v0.8 : modes d'evolution : chances, roles et zone de toutes les courbes ouvertes.
    { Session s; s.p.appliquerModeEvolution (5); // Dialogue
      bool roles = juce::roundToInt (s.p.valeur (0, "role")) == 0;
      for (int t = 1; t < s.p.getNbCourbes(); ++t) roles = roles && juce::roundToInt (s.p.valeur (t, "role")) == 3 && s.p.valeur (t, "evolution") > 0.5f;
      verifie (roles && std::abs (s.p.getEvo (0, true, evo::varier) - 55.0f) < 0.5f && std::abs (s.p.getEvo (3, false, evo::varier) - 55.0f) < 0.5f
               && s.p.getEvo (0, true, evo::changer) < 0.5f, "mode Dialogue : la 1 libre, les autres repondent a la precedente, chances reglees partout");
      s.p.appliquerModeEvolution (4);
      verifie (juce::roundToInt (s.p.valeur (2, "zone")) == 2 && juce::roundToInt (s.p.valeur (2, "role")) == 0, "mode Fin vivante : dernier quart, roles remis a Libre");
      juce::MemoryBlock m; s.p.getStateInformation (m); PluginProcessor c; c.setStateInformation (m.getData(), (int) m.getSize());
      verifie (c.modeEvolution.load() == 4, "mode d'evolution garde avec le projet"); }

    // v1.0 : ecosystemes : toutes les familles donnent des valeurs finies, dans 0..1, quel que soit le nombre de courbes.
    { bool ok = true; juce::String pire;
      for (int k = 1; k < courbes::ecosysteme::nombre; ++k)
          for (int nb = 1; nb <= 8; ++nb)
              for (int t = 0; t < nb; ++t)
                  for (double tours = 0.0; tours < 70.0; tours += 0.137)
                      for (float vie : { 0.0f, 0.5f, 1.0f })
                      { const auto e = courbes::ecosysteme::etat (k, tours, t, nb, vie);
                        const bool bon = std::isfinite (e.energie) && std::isfinite (e.decalage) && e.energie >= 0.0f && e.energie <= 1.0f && std::abs (e.decalage) <= 1.0f;
                        if (! bon && ok) pire = courbes::ecosysteme::nom (k);
                        ok = ok && bon; }
      verifie (ok, "ecosystemes : energie dans 0..1 et decalage fini pour les " + juce::String (courbes::ecosysteme::nombre - 1) + " ecosystemes " + pire);
      bool fiches = true; for (int k = 1; k < courbes::ecosysteme::nombre; ++k) fiches = fiches && juce::String::fromUTF8 (courbes::ecosysteme::fiche (k)).length() > 200;
      verifie (fiches, "ecosystemes : chaque ecosysteme a sa fiche detaillee"); }

    // v1.0 : l'ecosysteme ne touche que les courbes dont l'evolution est allumee.
    { Session s; courbes::Courbe plate; plate.ajouter (0.0f, 1.0f, 0.0f, courbes::Segment::marche); plate.ajouter (1.0f, 1.0f, 0.0f, courbes::Segment::marche);
      for (int t = 0; t < 2; ++t) { s.p.setCourbe (t, plate, 0, -1, courbes::Reglage {}); s.regleO (t, "mute", 0); s.regleO (t, "lissage", 0); s.regleO (t, "longueur", 10); }
      s.regle ("p_garder", 100); s.regle ("p_revenir", 0); s.regle ("p_varier", 0); s.regle ("p_changer", 0);
      s.regleO (0, "evolution", 1); s.regleO (1, "evolution", 0);
      s.regle ("eco_type", 1); s.regle ("eco_vie", 100); s.regle ("eco_cycle", 1); s.regle ("eco_densite", 0);
      s.cc[0].clear(); s.cc[1].clear(); s.jouer (24.0);
      const auto mini = [] (const std::vector<int>& v) { int m = 127; for (int x : v) m = std::min (m, x); return m; };
      verifie (! s.cc[0].empty() && mini (s.cc[0]) < 100, "ecosysteme : la courbe avec E bouge (CC mini " + juce::String (mini (s.cc[0])) + ")");
      verifie (! s.cc[1].empty() && mini (s.cc[1]) == 127, "ecosysteme : la courbe sans E reste intacte (CC mini " + juce::String (mini (s.cc[1])) + ")"); }

    // v1.0 : cycle d'ecosysteme jusqu'a 1 generation ; mode Chaotique : garder 0 %.
    { PluginProcessor p; auto* q = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter ("eco_cycle"));
      verifie (q != nullptr && q->getNormalisableRange().start <= 1.0f, "ecosysteme : le cycle descend a 1 generation");
      const int chaos = PluginProcessor::nomsModesEvolution().indexOf ("Chaotique");
      p.appliquerModeEvolution (chaos);
      verifie (chaos >= 0 && p.getEvo (0, true, evo::garder) < 0.5f, "mode Chaotique : 0 % de chances de garder"); }

    // v1.0 : export MIDI (rendu hors temps reel) et sorties automatisables.
    { Session s; courbes::Courbe rampe; rampe.ajouter (0.0f, 0.0f); rampe.ajouter (1.0f, 1.0f);
      s.p.setCourbe (0, rampe, 0, -1, courbes::Reglage {}); s.regleO (0, "lissage", 0); s.regleO (0, "longueur", 10);
      auto dossier = juce::File::createTempFile ("export"); dossier.createDirectory();
      const auto un = s.p.exporterMidi (dossier, 2, false);
      int nbCc = 0, mini = 127, maxi = 0;
      if (un.size() == 1)
      { juce::FileInputStream in (un.getFirst()); juce::MidiFile mf; if (mf.readFrom (in)) for (int k = 0; k < mf.getNumTracks(); ++k) for (auto* ev : *mf.getTrack (k))
          if (ev->message.isController() && ev->message.getControllerNumber() == juce::roundToInt (s.p.valeur (0, "cc"))) { ++nbCc; mini = std::min (mini, ev->message.getControllerValue()); maxi = std::max (maxi, ev->message.getControllerValue()); } }
      verifie (un.size() == 1 && nbCc > 50 && mini < 10 && maxi > 117, "export MIDI : un clip, la rampe de la courbe 1 en CC (" + juce::String (nbCc) + " CC, " + juce::String (mini) + " a " + juce::String (maxi) + ")");
      s.regleO (1, "mute", 0);
      const auto parCourbe = s.p.exporterMidi (dossier, 1, true);
      verifie (parCourbe.size() == 2, "export MIDI : un clip par courbe qui joue (" + juce::String (parCourbe.size()) + ")");
      dossier.deleteRecursively();
      s.p.sortiesAutomatisables = true; auto* sortie = s.p.apvts.getParameter ("sortie_1");
      float a = 1.0f, b = 0.0f; for (int k = 0; k < 40; ++k) { s.jouer (0.05); a = std::min (a, sortie->getValue()); b = std::max (b, sortie->getValue()); }
      verifie (b - a > 0.7f, "sorties automatisables : Sortie 1 suit la courbe 1 (" + juce::String (a, 2) + " a " + juce::String (b, 2) + ")"); }

    // Correctif 0.9.2 : Cycle a 1 generation (et Densite au maximum) avec chaque ecosysteme, boucles, sauts de tempo,
    // courbes tres courtes : rien ne plante, les CC restent dans 0..127.
    { bool ok = true;
      for (int k = 1; k < courbes::ecosysteme::nombre; ++k)
          for (int lg : { 0, 6, 12 })
          { Session s; for (int t = 0; t < 4; ++t) { s.regleO (t, "mute", 0); s.regleO (t, "evolution", 1); s.regleO (t, "longueur", (float) lg); }
            s.regle ("eco_type", (float) k); s.regle ("eco_cycle", 1); s.regle ("eco_vie", 100); s.regle ("eco_densite", 100);
            s.boucleDebut = 0; s.boucleFin = 6; s.jouer (4.0); s.daw.bpm = 174; s.jouer (3.0); s.regle ("eco_cycle", 64); s.jouer (1.0); s.regle ("eco_cycle", 1); s.jouer (2.0);
            for (int t = 0; t < 4; ++t) for (int x : s.cc[(size_t) t]) ok = ok && x >= 0 && x <= 127; }
      verifie (ok, "cycle a 1 generation : tous les ecosystemes tiennent (boucles, tempo, courbes courtes)"); }

    // Retouches : 40 ensembles de depart en 5 groupes ; chacun se charge et joue sans valeur hors bornes.
    { const auto noms = PluginProcessor::nomsEnsemblesUsine(); juce::StringArray groupes; bool ok = true;
      for (int i = 0; i < noms.size(); ++i)
      { groupes.addIfNotAlreadyThere (PluginProcessor::groupeEnsembleUsine (i));
        Session s; s.p.chargerEnsembleUsine (i); s.cc[0].clear(); s.jouer (0.5);
        ok = ok && s.p.getNbCourbes() >= 1 && s.p.getNomEnsemble() == noms[i];
        for (int x : s.cc[0]) ok = ok && x >= 0 && x <= 127; }
      verifie (noms.size() == 40 && groupes.size() == 5 && ok, "ensembles de depart : " + juce::String (noms.size()) + " en " + juce::String (groupes.size()) + " groupes, tous chargent"); }

    // v0.7.1 : un dossier VST3 ajoute a la main est fouille ; un paquet compte une fois (pas son binaire interne).
    { auto racine = juce::File::createTempFile ("vst3"); racine.createDirectory();
      auto paquet = racine.getChildFile ("Sous").getChildFile ("Essai Droz.vst3");
      paquet.getChildFile ("Contents").getChildFile ("x86_64-win").createDirectory();
      paquet.getChildFile ("Contents").getChildFile ("x86_64-win").getChildFile ("Essai Droz.vst3").replaceWithText ("x");
      Hote::ajouterDossier (racine); PluginProcessor p; int vus = 0;
      for (const auto& f : p.hote.paquetsDisponibles()) if (f.getFileNameWithoutExtension() == "Essai Droz") ++vus;
      const bool liste = Hote::dossiersRecherche().contains (racine);
      Hote::retirerDossier (racine.getFullPathName()); racine.deleteRecursively();
      verifie (liste && vus == 1 && ! Hote::dossiersAjoutes().contains (racine.getFullPathName()),
               "dossier VST3 ajoute : fouille, paquet vu une fois (" + juce::String (vus) + "), puis retire"); }

    // v0.5 : hebergement d'un vrai VST3 (chemin dans DROZ_VST3_ESSAI, ex. le plugin modele compile).
    if (const char* chemin = getenv ("DROZ_VST3_ESSAI"))
    { Session s; juce::String erreur; const bool charge = s.p.hote.chargerFichier (0, juce::File (juce::String::fromUTF8 (chemin)), erreur);
      verifie (charge && s.p.hote.occupe (0), "hote : le VST3 se charge (" + erreur + ")");
      if (charge)
      { auto* inst = s.p.hote.instance (0); auto* q = inst->getParameters()[0];
        // Map : un geste sur le reglage du plugin heberge le donne a une courbe.
        const int avant = s.p.hote.compteurTouche.load(); q->beginChangeGesture(); q->endChangeGesture();
        verifie (s.p.hote.compteurTouche.load() == avant + 1 && s.p.hote.toucheParametre.load() == 0, "hote : toucher un reglage est vu par Map");
        const int t = s.p.mapper (s.p.hote.toucheEmplacement.load(), s.p.hote.toucheParametre.load());
        verifie (t == 0 && s.p.nomCible (0).isNotEmpty(), "hote : Map donne le reglage a la courbe 1 (" + s.p.nomCible (0) + ")");
        // La courbe pilote le reglage : une rampe montante, on lit la valeur du reglage pendant la lecture.
        courbes::Courbe c; courbes::generer (0, courbes::membre (0, 0), c); s.p.setCourbe (0, c, 0, 0, courbes::membre (0, 0));
        s.regleO (0, "lissage", 0); s.regleO (0, "longueur", 10); s.regleO (0, "sortie_cc", 0); s.cc[0].clear();
        float mini = 1.0f, maxi = 0.0f; for (int k = 0; k < 40; ++k) { s.jouer (0.05); const float v = q->getValue(); mini = std::min (mini, v); maxi = std::max (maxi, v); }
        verifie (maxi - mini > 0.8f, "hote : le reglage mappe suit la courbe (" + juce::String (mini, 2) + " a " + juce::String (maxi, 2) + ")");
        verifie (s.cc[0].empty(), "hote : Sortie CC eteinte, aucun CC");
        // Etat : la chaine et la cible reviennent avec le projet.
        juce::MemoryBlock m; s.p.getStateInformation (m); PluginProcessor b; b.setStateInformation (m.getData(), (int) m.getSize());
        verifie (b.hote.occupe (0) && b.getCible (0).valide() && b.hote.nom (0) == s.p.hote.nom (0), "hote : chaine et cible retrouvees avec le projet");
        // v0.6 : un preset .vstpreset glisse sur Courbes charge son plugin avec ses reglages.
        { auto* client = inst->getVST3Client(); q->setValueNotifyingHost (0.123f);
          const auto preset = client != nullptr ? client->getPreset() : juce::MemoryBlock();
          int idLu = 0; verifie (Hote::idDuPreset (preset, idLu) && idLu == inst->getPluginDescription().uniqueId, "preset : identifiant du plugin lu dans l'en-tete");
          auto fichier = juce::File::createTempFile (".vstpreset"); fichier.replaceWithData (preset.getData(), preset.getSize());
          PluginProcessor c; juce::String texte; const int e = c.hote.chargerPreset (fichier, texte);
          // Le plugin modele n'est pas dans les dossiers VST3 habituels : on le charge d'abord, le preset s'applique a lui.
          if (e < 0) { juce::String err; c.hote.chargerFichier (1, juce::File (juce::String::fromUTF8 (chemin)), err); }
          const int e2 = c.hote.chargerPreset (fichier, texte);
          auto* i2 = c.hote.instance (e2 >= 0 ? e2 : 1);
          verifie (e2 == 1 && i2 != nullptr && std::abs (i2->getParameters()[0]->getValue() - 0.123f) < 0.01f, "preset : applique au plugin de la chaine (" + texte + ")");
          fichier.deleteFile(); }
        s.p.chargerEnsembleUsine (2);
        verifie (s.p.hote.occupe (0) && s.p.getCible (0).valide(), "ensemble : la chaine et les cibles restent en place");
        s.p.hote.retirer (0); s.p.oublierCibles (0); verifie (! s.p.hote.occupe (0) && ! s.p.getCible (0).valide(), "hote : retirer le plugin oublie ses cibles"); } }
    else
        std::printf ("(hebergement non teste : DROZ_VST3_ESSAI=<chemin d'un .vst3> pour l'essayer)\n");

    std::printf ("%d verifications, %d echec(s)\n", tests, echecs);
    return echecs ? 1 : 0;
}
