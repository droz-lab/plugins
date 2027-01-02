#include "Pages.h"

namespace ui = droz::ui;
using namespace riff;
using textes::u;
using Ic = ui::BoutonIcone::Icone;
using P = PluginProcessor;

void Page::suivre (bool)
{
    for (auto* p : pots)
        p->suivre();
}
Pot& Page::pot (int i, const char* n, juce::Rectangle<int> r)
{
    auto& p = garder (new Pot (ctx, i, n), r);
    pots.push_back (&p);
    return p;
}
Choix& Page::choix (int i, const char* n, juce::Rectangle<int> r) { return garder (new Choix (proc, i, n), r); }
juce::TextButton& Page::bouton (const char* t, const char* b, juce::Rectangle<int> r, std::function<void()> f)
{
    auto& x = garder (new juce::TextButton (u (t)), r);
    x.setTooltip (u (b));
    x.setWantsKeyboardFocus (false);
    x.onClick = std::move (f);
    return x;
}
ui::BoutonIcone& Page::icone (Ic i, const char* t, const char* b, juce::Rectangle<int> r, std::function<void()> f)
{
    auto& x = garder (new ui::BoutonIcone (i, u (t)), r);
    x.setTooltip (u (b));
    x.setWantsKeyboardFocus (false);
    x.onClick = std::move (f);
    return x;
}
void Page::titre (juce::Graphics& g, const char* t, int x, int y, int l)
{
    g.setColour (ui::colours::dim);
    g.setFont (ui::policeLibelle (9.0f));
    g.drawText (ui::libelle (u (t)), x, y, l, 14, juce::Justification::centredLeft);
}

//======================================================================================================================
Selecteur::Selecteur (MenuPresets m, std::function<juce::String()> f, const juce::String& v)
    : q (std::move (m)), lire (std::move (f)), vide (v), gauche (u ("◂")), droite (u ("▸"))
{
    gauche.onClick = [this] { aller (-1); };
    droite.onClick = [this] { aller (1); };
    gauche.setTooltip (u ("Le précédent."));
    droite.setTooltip (u ("Le suivant."));
    nom.setTooltip (u ("La liste complète, les tiens, et Enregistrer."));
    nom.onClick = [this] { montrerPresets (nom, *this, q, lire()); };
    for (auto* b : { &gauche, &nom, &droite })
    {
        b->setWantsKeyboardFocus (false);
        addAndMakeVisible (b);
    }
    suivre();
}
void Selecteur::suivre()
{
    const auto n = lire();
    if (const auto t = n.isEmpty() ? vide : n; nom.getButtonText() != t)
        nom.setButtonText (t);
}
void Selecteur::resized()
{
    auto r = getLocalBounds();
    if (getHeight() > 40) // etroit : le nom en entier, les fleches dessous
    {
        nom.setBounds (r.removeFromTop (28));
        r.removeFromTop (4);
        gauche.setBounds (r.removeFromLeft (r.getWidth() / 2 - 2));
        droite.setBounds (r.withTrimmedLeft (4));
        return;
    }
    gauche.setBounds (r.removeFromLeft (26));
    droite.setBounds (r.removeFromRight (26));
    nom.setBounds (r.reduced (4, 0));
}
void Selecteur::aller (int d)
{
    const int i = q.usine.indexOf (lire()), n = q.usine.size();
    q.choisirUsine (i < 0 ? (d > 0 ? 0 : n - 1) : (i + d + n) % n);
    suivre();
}

static MenuPresets presetsSon (P& p, int seq)
{
    MenuPresets m;
    m.titre = "Mes sons";
    m.format = "riff-son-1";
    m.type = droz::biblio::Type::sons;
    for (const auto& s : usine::sons())
        m.usine.add (u (s.nom));
    m.choisirUsine = [&p, seq] (int i) { p.choisirSon (seq, i); };
    m.ecrire = [&p, seq] { return p.texteSon (seq); };
    m.lire = [&p, seq] (const juce::String& t, const juce::String& n) { p.poserTexteSon (seq, t, n); };
    return m;
}
static MenuPresets presetsEffets (P& p)
{
    MenuPresets m;
    m.titre = "Mes effets";
    m.format = "riff-effets-1";
    m.type = droz::biblio::Type::reglages;
    for (const auto& s : usine::effets())
        m.usine.add (u (s.nom));
    m.choisirUsine = [&p] (int i) { p.choisirEffets (i); };
    m.ecrire = [&p] { return p.texteEffets(); };
    m.lire = [&p] (const juce::String& t, const juce::String& n) { p.poserTexteEffets (t, n); };
    return m;
}
MenuPresets presetsComplets (P& p)
{
    MenuPresets m;
    m.titre = "Mes presets";
    m.format = "riff-complet-1";
    m.type = droz::biblio::Type::kit;
    for (const auto& s : usine::presets())
    {
        m.usine.add (u (s.nom));
        m.genres.add (u (s.genre));
    }
    m.choisirUsine = [&p] (int i) { p.choisirPreset (i); };
    m.ecrire = [&p] { return p.texteComplet(); };
    m.lire = [&p] (const juce::String& t, const juce::String& n) { p.poserTexteComplet (t, n); };
    return m;
}

//======================================================================================================================
PageMotifs::PageMotifs (Partage& c) : Page (c)
{
    int x = 18;
    const auto place = [&x] (int l, int ecart = 4) { const juce::Rectangle<int> r (x, 100, l, 28); x += l + ecart; return r; };
    juce::Component::SafePointer<PageMotifs> moi (this);
    famille = &bouton ("", "La façon d'écrire le motif. Les sons ne changent pas.", place (190), [this, moi] {
        juce::PopupMenu m;
        for (int i = 0; i < (int) Famille::nb; ++i)
            m.addItem (u (textes::famille ((Famille) i).nom), true, (int) ctx.vue.riff.fam == i, [moi, i] { if (moi != nullptr) moi->proc.varierMotif ((Famille) i); });
        m.setLookAndFeel (&getLookAndFeel());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (*famille));
    });
    icone (Ic::de, "Motif", "Un nouveau motif de la même façon d'écrire, pour les deux séquences. Les sons ne changent pas.", place (86), [this] { proc.varierMotif(); });
    icone (Ic::de, "Séq. 1", "Un nouveau motif pour la séquence 1 seule. La 2 ne change pas.", place (78), [this] { proc.reecrirePremiere(); });
    icone (Ic::de, "Séq. 2", "Compose la séquence 2 contre la 1 : elle remplit ses trous ou frappe avec elle, selon Imbrication. La 1 ne change pas.", place (78, 16), [this] { proc.seconde(); });
    icone (Ic::de, "Noyau", "Un nouveau noyau : les notes qui font reconnaître le riff. Les ornements restent.", place (86), [this] { proc.noyauNeuf(); });
    icone (Ic::de, "Ornements", "De nouveaux ornements autour du même noyau.", place (118, 16), [this] { proc.ornements(); });
    MenuPresets mm;
    mm.titre = "Mes motifs";
    mm.format = "riff-motif-1";
    mm.type = droz::biblio::Type::motifs;
    mm.ecrire = [this] { return riff::ecrire (proc.motif()); };
    mm.lire = [this] (const juce::String& t, const juce::String&) { proc.poserTexteMotif (t); };
    auto* mes = &icone (Ic::bibliotheque, "Mes motifs", "Tes motifs enregistrés, sans les sons.", place (120), {});
    mes->onClick = [this, mm, mes] { montrerPresets (*mes, *this, mm, {}); };
    clavier = &bouton ("Écrire au clavier", "Les notes que tu joues entrent dans le noyau, au pas entendu. À l'arrêt, elles se suivent toutes les croches. Clavier, plus bas, choisit la séquence.", place (160), [this] { proc.ecritClavier = ! proc.ecritClavier.load(); });

    // Les outils de la grille, comme Orbiter
    static constexpr Ic ic[] = { Ic::selection, Ic::crayon, Ic::gomme, Ic::velocite };
    static const char* bo[] = { "Sélection (1 ou V) : un cadre choisit des notes, glisser les déplace ensemble. Ctrl + clic en ajoute une.", "Crayon (2 ou B) : un clic pose une note, glisser l'allonge. Sur un pas déjà pris, elle entre dans l'accord.",
                                "Gomme (3 ou E) : un clic ou un passage enlève.", "Accent (4) : un clic ou un passage accentue, ou retire l'accent." };
    for (int i = 0; i < EditionGrille::nbOutils; ++i)
    {
        outils[(size_t) i] = &icone (ic[i], "", bo[i], { 150 + i * 38, 136, 34, 26 }, [this, i] { outil ((EditionGrille::Outil) i); });
        outils[(size_t) i]->touche = juce::String (i + 1);
    }
    const auto sur = [this] { return grilles[(size_t) edition.active].get(); };
    icone (Ic::annuler, "", "Annuler (Ctrl Z).", { 314, 136, 34, 26 }, [this] { proc.annuler(); });
    icone (Ic::retablir, "", "Rétablir (Ctrl Y).", { 352, 136, 34, 26 }, [this] { proc.retablir(); });
    icone (Ic::copier, "", "Copier (Ctrl C) : les notes choisies, ou toute la boucle.", { 398, 136, 34, 26 }, [sur] { sur()->copier(); });
    icone (Ic::coller, "", "Coller (Ctrl V) : sous la souris avec le raccourci, sinon à la même place. Marche d'une séquence à l'autre.", { 436, 136, 34, 26 }, [sur] { sur()->coller(); });
    icone (Ic::effacer, "", "Effacer les notes choisies (Suppr).", { 474, 136, 34, 26 }, [sur] { sur()->effacer(); });

    for (int s = 0; s < 2; ++s)
    {
        const int y = yGrille (s);
        garder (new BoutonSequence (proc, s), { 18, y, 122, 26 });
        const auto plus = [this, s] (int d) {
            const auto r = proc.motif();
            if (s < r.nb)
                proc.longueur (s, r.v[(size_t) s].len + d);
        };
        bouton ("-", "Un pas de moins dans la boucle.", { 18, y + 32, 26, 24 }, [plus] { plus (-1); });
        compte[(size_t) s] = &bouton ("", "La longueur de la boucle : toutes les valeurs.", { 46, y + 32, 66, 24 }, [this, s] { menuLongueur (s); });
        bouton ("+", "Un pas de plus dans la boucle.", { 114, y + 32, 26, 24 }, [plus] { plus (1); });
        for (int i = 0; i < 6; ++i)
            pas[(size_t) s][(size_t) i] = &bouton (juce::String (longueurs[(size_t) i]).toRawUTF8(), "La longueur de la boucle, en doubles croches.", { 18 + (i % 3) * 42, y + 60 + (i / 3) * 24, 38, 22 }, [this, s, i] {
                if (s < proc.motif().nb)
                    proc.longueur (s, longueurs[(size_t) i]);
            });
        sons[(size_t) s] = &garder (new Selecteur (presetsSon (proc, s), [this, s] { return proc.affiches.son[(size_t) s]; }, u ("Son retouché")), { 18, y + 112, 122, 54 });
        icone (Ic::de, "Son", "Tire un autre son. Le motif ne change pas.", { 18, y + 170, 122, 26 }, [this, s] { proc.varierSon (s); });
        grilles[(size_t) s] = std::make_unique<Grille> (proc, edition, s);
        addAndMakeVisible (*grilles[(size_t) s]);
        grilles[(size_t) s]->setBounds (150, y, 1112, hGrille);
        grilles[(size_t) s]->touchee = [this, s] {
            grilles[(size_t) (1 - s)]->toutChoisir (false);
            if (auto* p = getParentComponent())
                p->grabKeyboardFocus();
        };
    }
    outil (edition.outil);
    // Les reglages du motif
    constexpr int y = 604;
    choix (gOrnements, "Ornements", { 34, y, 130, 38 });
    pot (gSwing, "Swing", { 176, y - 4, Pot::l, Pot::h });
    pot (gAccents, "Accents", { 252, y - 4, Pot::l, Pot::h });
    deux.push_back (&pot (gImbrication, "Imbrication", { 332, y - 4, 84, Pot::h }));
    accords.push_back (&choix (gAir, "Air", { 34, y + 92, 180, 38 }));
    accords.push_back (&choix (gRichesse, "Richesse", { 222, y + 92, 130, 38 }));
    accords.push_back (&choix (gLiaisons, "Liaisons", { 34, y + 138, 180, 38 }));
    tonalite = &choix (gTonalite, "Tonalité", { 464, y, 90, 38 });
    mode = &choix (gMode, "Mode", { 562, y, 150, 38 });
    garder (new Bascule<juce::ToggleButton> (proc, gSuivre, "Suivre Cosmogony"), { 464, y + 50, 180, 24 });
    choix (gClavier, "Clavier", { 464, y + 92, 168, 38 });
    pot (gTransposition, "Transposer", { 638, y + 46, 76, Pot::h });
    for (int s = 0; s < 2; ++s)
        pot (parSon (s, sOctave), s == 0 ? "Octave 1" : "Octave 2", { 714 + s * 70, y + 46, 70, Pot::h });
    // Joue avec : la batterie, ou un autre synthe
    for (int s = 0; s < 2; ++s)
    {
        const int x0 = 232 + s * 516;
        avec[(size_t) s] = &bouton ("", "Cette séquence écoute une partie de la Drum Machine, ou un autre synthé Droz, et joue avec elle. Le lien se règle des deux côtés.", { x0, 756, 190, 24 }, [this, s] { menuAvec (s); });
        lien[(size_t) s] = { &choix (iRelation + s, "Relation", { x0 + 194, 742, 120, 38 }), &choix (iAdapte + s, "Qui s'adapte", { x0 + 318, 742, 150, 38 }) };
    }
}

void PageMotifs::menuAvec (int s)
{
    juce::Component::SafePointer<PageMotifs> moi (this);
    const auto poser = [moi, s] (Avec a, const juce::String& piste = {}, uint64_t qui = 0) { return [moi, s, a, piste, qui] { if (moi != nullptr) moi->proc.jouerAvec (s, a, piste, qui); }; };
    const int ici = juce::roundToInt (proc.valeur (iAvec + s));
    juce::PopupMenu m;
    m.addItem ("Personne", true, ici == 0, poser (Avec::personne));
    m.addSectionHeader (u (proc.batterieLa() ? "Drum Machine" : "Drum Machine (pas entendue pour l'instant)"));
    for (int a = 1; a <= (int) Avec::batterie; ++a)
        m.addItem (table()[iAvec].choix[a], true, ici == a, poser ((Avec) a));
    m.addSectionHeader (u ("Autres synthés"));
    const auto l = proc.synthes();
    for (const auto& v : l)
        m.addItem (v.nom + "  (" + droz::boson::nomSource (v.source) + ")", true, ici == (int) Avec::synthe && proc.nomAvec (s) == v.nom, poser (Avec::synthe, v.nom, v.instance));
    if (l.empty())
        m.addItem (u ("Aucun pour l'instant : pose un Orbiter ou un autre Riff"), false, false, nullptr);
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (*avec[(size_t) s]));
}

void PageMotifs::outil (EditionGrille::Outil o)
{
    edition.outil = o;
    for (int i = 0; i < EditionGrille::nbOutils; ++i)
        outils[(size_t) i]->setToggleState (i == o, juce::dontSendNotification);
}
void PageMotifs::menuLongueur (int s)
{
    if (s >= ctx.vue.riff.nb)
        return;
    const int len = ctx.vue.riff.v[(size_t) s].len;
    juce::PopupMenu m;
    const auto ajouter = [len] (juce::PopupMenu& ou, int n) {
        ou.addItem (n, juce::String (n) + " pas" + (n % 16 == 0 ? "  (" + juce::String (n / 16) + (n > 16 ? " mesures)" : " mesure)") : juce::String()), true, n == len);
    };
    for (int n : { 8, 12, 16, 24, 32, 48, 64, 96, 128 })
        ajouter (m, n);
    m.addSeparator();
    juce::PopupMenu courtes, longues;
    for (int n = 2; n <= 32; ++n)
        ajouter (courtes, n);
    for (int n = 33; n <= maxPas; ++n)
        ajouter (longues, n);
    m.addSubMenu (u ("De 2 à 32"), courtes);
    m.addSubMenu (u ("De 33 à 128"), longues);
    m.setLookAndFeel (&getLookAndFeel());
    juce::Component::SafePointer<PageMotifs> moi (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (*compte[(size_t) s]), [moi, s] (int n) { if (moi != nullptr && n > 0) moi->proc.longueur (s, n); });
}
bool PageMotifs::touche (const juce::KeyPress& k)
{
    auto& g = *grilles[(size_t) edition.active];
    const auto c = juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    const int code = k.getKeyCode();
    if (k.getModifiers().isCommandDown())
    {
        const auto l = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) code);
        if (l == 'a')
            g.toutChoisir();
        else if (l == 'c')
            g.copier();
        else if (l == 'v')
            return grilles[(size_t) (grilles[0]->isMouseOver() ? 0 : grilles[1]->isMouseOver() ? 1 : edition.active)]->coller();
        else
            return false;
        return true;
    }
    if (c >= '1' && c <= '4')
        outil ((EditionGrille::Outil) (c - '1'));
    else if (c == 'v' || c == 'b' || c == 'e')
        outil (c == 'v' ? EditionGrille::selection : c == 'b' ? EditionGrille::crayon : EditionGrille::gomme);
    else if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey)
        return g.effacer();
    else if (code == juce::KeyPress::leftKey || code == juce::KeyPress::rightKey)
        return g.pousser (code == juce::KeyPress::leftKey ? -1 : 1, 0);
    else if (code == juce::KeyPress::upKey || code == juce::KeyPress::downKey)
        return g.pousser (0, (code == juce::KeyPress::upKey ? 1 : -1) * (k.getModifiers().isShiftDown() ? 7 : 1));
    else
        return false;
    return true;
}

void PageMotifs::suivre (bool neuf)
{
    Page::suivre (neuf);
    for (auto& g : grilles)
        g->suivre();
    for (auto* s : sons)
        s->suivre();
    clavier->setToggleState (proc.ecritClavier.load(), juce::dontSendNotification);
    for (int s = 0; s < 2; ++s)
    {
        const bool oui = proc.valeur (iAvec + s) > 0.5f;
        avec[(size_t) s]->setButtonText (proc.nomAvec (s));
        avec[(size_t) s]->setToggleState (oui, juce::dontSendNotification);
        for (auto* c : lien[(size_t) s])
            c->setEnabled (oui);
        const uint32_t m = oui ? proc.masqueVu[(size_t) s].load (std::memory_order_relaxed) : 0;
        if (std::exchange (grilles[(size_t) s]->masque, m) != m)
            grilles[(size_t) s]->repaint();
    }
    const bool libre = ! proc.relie.load();
    tonalite->setEnabled (libre);
    mode->setEnabled (libre);
    if (! neuf)
        return;
    int visibles = 32;
    for (int i = 0; i < ctx.vue.riff.nb; ++i)
        visibles = juce::jmax (visibles, ctx.vue.riff.v[(size_t) i].len);
    for (auto& g : grilles)
        g->montrer (ctx.vue.riff, visibles);
    famille->setButtonText ("Motif : " + u (textes::famille (ctx.vue.riff.fam).nom));
    for (int i = 0; i < 2; ++i)
    {
        const int len = i < ctx.vue.riff.nb ? ctx.vue.riff.v[(size_t) i].len : 0;
        compte[(size_t) i]->setButtonText (len > 0 ? juce::String (len) + " pas" : juce::String ("vide"));
        for (size_t q = 0; q < longueurs.size(); ++q)
            pas[(size_t) i][q]->setToggleState (longueurs[q] == len, juce::dontSendNotification);
    }
    for (auto* a : accords)
        a->setVisible (ctx.vue.riff.fam == Famille::accords);
    for (auto* a : deux)
        a->setVisible (ctx.vue.riff.nb > 1);
    repaint();
}

juce::String PageMotifs::texte() const
{
    const auto& r = ctx.vue.riff;
    juce::String t = u (textes::famille (r.fam).dit) + "\n";
    if (r.fam == Famille::accords && r.dit.n > 0)
    {
        const auto nom = [this] (int m) { return textes::nomNote (proc.hauteurEntendue (m, 0)); };
        for (int i = 0; i < r.dit.n; ++i)
            t << "\n" << juce::String (i + 1) << " vers " << juce::String ((i + 1) % r.dit.n + 1) << " : " << textes::dit (r.dit[i], nom) << ".";
        return t;
    }
    if (r.nb > 1 && ! r.v[1].lente())
    {
        const auto c = algos::rencontres (r.v[0], r.v[1]);
        t << "\n" << u ("Les deux boucles se retrouvent au bout de ") << c.cycle << " pas"
          << (c.cycle % 16 == 0 ? " (" + juce::String (c.cycle / 16) + (c.cycle > 16 ? " mesures)" : " mesure)") : juce::String()) << u (". Dans ce cycle, la 2 joue ")
          << (c.ensemble + c.seule) << " fois, dont " << c.seule << " dans un trou de la 1.";
    }
    int n = 0, noy = 0;
    for (int i = 0; i < r.nb; ++i)
        for (const auto& x : r.v[(size_t) i].notes)
        {
            ++n;
            noy += x.n;
        }
    t << "\n" << n << " notes, dont " << noy << " de noyau.";
    return t;
}

void PageMotifs::paint (juce::Graphics& g)
{
    ui::drawPanel (g, { 18, 576, 1244, 212 });
    titre (g, "Réglages du motif", 34, 584);
    titre (g, "Hauteurs", 464, 584);
    titre (g, "Ce que l'algorithme a fait", 872, 584);
    juce::AttributedString as;
    as.append (texte(), ui::body (13.5f), ui::colours::text);
    as.setLineSpacing (3.0f);
    as.draw (g, { 872, 606, 376, 130 });
    for (int s = 0; s < 2; ++s)
        titre (g, s == 0 ? "Séq. 1 joue avec" : "Séq. 2 joue avec", 232 + s * 516, 742, 190);
    // Legende
    int x = 1000;
    for (const auto& [n, c] : { std::pair { "noyau", ui::colours::accent }, { "ornement", ui::colours::variation }, { "vient de changer", ui::colours::evolution } })
    {
        g.setColour (c);
        g.fillRect (x, 145, 8, 8);
        g.setColour (ui::colours::dim);
        g.setFont (ui::body (12.0f));
        g.drawText (n, x + 12, 141, 100, 16, juce::Justification::centredLeft);
        x += 24 + juce::GlyphArrangement::getStringWidthInt (ui::body (12.0f), n);
    }
}

//======================================================================================================================
Bloc::Bloc (Partage& c, int s, int b, const char* t, int i) : ctx (c), seq (s), bloc (b), inter (i), titre (ui::libelle (u (t))), ecran (c, s, b)
{
    if (! P::estSon (b))
        couleur = couleurEffet (b);
    addAndMakeVisible (ecran);
    de.setTooltip (u ("Tire ce bloc au hasard, d'une façon qui va à ce son."));
    de.setWantsKeyboardFocus (false);
    de.onClick = [this] { ctx.proc.varierBloc (seq, bloc); };
    addAndMakeVisible (de);
    cadenas.onClick = [this] { ctx.proc.cadenasser (seq, bloc, cadenas.getToggleState()); };
    addAndMakeVisible (cadenas);
    if (inter >= 0)
    {
        marche.couleur = couleur;
        marche.avant = [this] { ctx.proc.retenirGeste (inter); };
        marche.setTooltip (table()[(size_t) inter].bulle + u (" Éteint, il ne change rien et ne coûte rien."));
        lien = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (c.proc.apvts, table()[(size_t) inter].id, marche);
        marche.onClick = [this] {
            if (pliable && plie && marche.getToggleState())
            {
                plie = false;
                change();
            }
        };
        addAndMakeVisible (marche);
    }
}
void Bloc::grille (int p, std::initializer_list<int> l, int quand)
{
    pieces.push_back ({ std::make_unique<GrilleChoix> (ctx.proc, ind (p), l), quand, (int) l.size() * 26 - 4, nullptr });
    addChildComponent (*pieces.back().c);
}
void Bloc::menu (int p, const char* n, int quand)
{
    pieces.push_back ({ std::make_unique<Choix> (ctx.proc, ind (p), n), quand, 38, nullptr });
    addChildComponent (*pieces.back().c);
}
void Bloc::pot (int p, const char* n, int quand)
{
    auto k = std::make_unique<Pot> (ctx, ind (p), n);
    auto* q = k.get();
    pieces.push_back ({ std::move (k), quand, Pot::h, q, potard });
    addChildComponent (*pieces.back().c);
}
void Bloc::ligne (int p, const char* n, int quand)
{
    auto k = std::make_unique<Pot> (ctx, ind (p), n, true);
    auto* q = k.get();
    pieces.push_back ({ std::move (k), quand, Pot::hLigne, q, enLigne });
    q->teinte = couleur;
    addChildComponent (*pieces.back().c);
}
/** Un petit titre, et un trait jusqu'au bord. */
struct Groupage final : juce::Component
{
    explicit Groupage (const char* t) : nom (ui::libelle (u (t))) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics& g) override
    {
        const auto f = ui::policeLibelle (8.0f);
        g.setFont (f);
        g.setColour (ui::colours::text.withAlpha (0.75f));
        g.drawText (nom, getLocalBounds(), juce::Justification::centredLeft);
        const int l = juce::GlyphArrangement::getStringWidthInt (f, nom) + 8;
        g.setColour (ui::colours::line);
        g.fillRect (l, getHeight() / 2, juce::jmax (0, getWidth() - l), 1);
    }
    const juce::String nom;
};
void Bloc::groupe (const char* t, int quand)
{
    pieces.push_back ({ std::make_unique<Groupage> (t), quand, 13, nullptr });
    addChildComponent (*pieces.back().c);
}
void Bloc::deuxSons (int p)
{
    pieces.push_back ({ std::make_unique<DeuxSons> (ctx.proc, ind (p)), toujours, 22, nullptr });
    addChildComponent (*pieces.back().c);
}
void Bloc::bouton (std::unique_ptr<juce::Component> c, int h)
{
    pieces.push_back ({ std::move (c), toujours, h, nullptr });
    addChildComponent (*pieces.back().c);
}
bool Bloc::voir (int q) const noexcept { return q == toujours || (q >= 64 ? (q & (128 << juce::jmax (0, source))) != 0 : q == source); }
void Bloc::suivre()
{
    if (! plie)
    {
        ecran.suivre();
        for (auto& p : pieces)
            if (p.p != nullptr && p.c->isVisible())
                p.p->suivre();
    }
    cadenas.setToggleState (ctx.proc.cadenas (seq, bloc), juce::dontSendNotification);
    if (const bool o = inter < 0 || ctx.proc.valeur (inter) > 0.5f; o != on)
    {
        on = o;
        repaint();
    }
    if (condition >= 0)
        if (const int s = juce::roundToInt (ctx.proc.valeur (ind (condition))); s != source)
            resized();
}
void Bloc::resized()
{
    source = condition >= 0 ? juce::roundToInt (ctx.proc.valeur (ind (condition))) : -1;
    ecran.setVisible (! plie);
    de.setVisible (! plie && avecDe);
    cadenas.setVisible (! plie);
    for (auto& p : pieces)
        p.c->setVisible (! plie && voir (p.quand));
    if (plie)
    {
        marche.setBounds (0, 8, getWidth(), 20);
        return;
    }
    auto haut = juce::Rectangle<int> (8, 4, getWidth() - 14, 24);
    if (inter >= 0)
        marche.setBounds (haut.removeFromRight (34));
    cadenas.setBounds (haut.removeFromRight (18));
    de.setBounds (haut.removeFromRight (24));
    // Les lignes et le reste descendent sous le dessin ; les potards tiennent le bas, a la meme hauteur dans tous les blocs
    constexpr int ecart = 7;
    const auto poser = [this] (int y, bool pourDeVrai) {
        int k = 0; // place dans le rang de lignes
        const int l = (getWidth() - 16 - (colonnes - 1) * 10) / colonnes;
        for (auto& p : pieces)
        {
            if (! p.c->isVisible() || p.s == potard)
                continue;
            if (p.s == enLigne)
            {
                if (pourDeVrai)
                    p.c->setBounds (8 + k * (l + 10), y, l, p.h);
                if (++k == colonnes)
                {
                    k = 0;
                    y += p.h;
                }
                continue;
            }
            if (k > 0)
                y += Pot::hLigne;
            k = 0;
            if (pourDeVrai)
                p.c->setBounds (8, y, getWidth() - 16, p.h);
            y += p.h + (p.h < 20 ? 1 : ecart);
        }
        return y + (k > 0 ? Pot::hLigne : 0);
    };
    int nb = 0;
    for (auto& p : pieces)
        nb += p.c->isVisible() && p.s == potard;
    const int col = juce::jmax (1, nb <= 4 ? juce::jmin (nb, 2) : (getWidth() - 8) / 74), rangs = (nb + col - 1) / col, w = (getWidth() - 12) / col;
    const int pris = poser (0, false), libre = getHeight() - 32 - ecart - pris - rangs * 90 - 6;
    const int h = hDessin > 0 ? hDessin : juce::jlimit (90, 190, libre);
    ecran.setBounds (8, 32, getWidth() - 16, h);
    poser (32 + h + ecart, true);
    const int pas = 90 + juce::jlimit (0, hDessin > 0 ? 0 : 26, (libre - h) / juce::jmax (1, rangs));
    int k = 0;
    for (auto& p : pieces)
        if (p.c->isVisible() && p.s == potard)
        {
            const int l = juce::jmin (w, 84), y = getHeight() - 4 - (rangs - k / col) * pas;
            p.c->setBounds (6 + (k % col) * w + (w - l) / 2, y, l, (int) Pot::h);
            ++k;
        }
    repaint();
}
void Bloc::paint (juce::Graphics& g)
{
    ui::drawPanel (g, getLocalBounds());
    if (! P::estSon (bloc))
    {
        g.setColour (couleur.withAlpha (on ? 0.8f : 0.25f));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), ui::metrics::corner, 1);
    }
    g.setFont (ui::policeLibelle (9.5f));
    g.setColour (! on ? ui::colours::dim : ! P::estSon (bloc) ? couleur : ui::colours::text);
    if (plie)
    {
        juce::Graphics::ScopedSaveState garde (g);
        g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, (float) getWidth() * 0.5f, 110));
        g.drawText (titre, getWidth() / 2 - 70, 102, 140, 16, juce::Justification::centred);
        return;
    }
    if (deplacer != nullptr)
        for (int i = 0; i < 6; ++i)
            g.fillEllipse (10 + (float) (i % 2) * 4, 11 + (float) (i / 2) * 4, 2, 2);
    g.drawText (pliable ? titre.upToFirstOccurrenceOf (u (" ·"), false, false) : titre, deplacer != nullptr ? 22 : 10, 4, getWidth() - (deplacer != nullptr ? 102 : 88), 24, juce::Justification::centredLeft, true);
}
void Bloc::mouseDrag (const juce::MouseEvent& e)
{
    if (deplacer == nullptr || e.getMouseDownY() >= 30 || (! glisse && std::abs (e.getDistanceFromDragStartX()) < 6))
        return;
    glisse = true;
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    // le bloc bouge sous la souris : la distance se mesure dans la page
    const auto q = e.getEventRelativeTo (getParentComponent());
    deplacer (q.x - q.getMouseDownX(), false);
}
void Bloc::mouseUp (const juce::MouseEvent& e)
{
    if (std::exchange (glisse, false))
    {
        setMouseCursor (juce::MouseCursor::NormalCursor);
        deplacer (0, true);
        return;
    }
    if (pliable && (plie || e.y < 30))
    {
        plie = ! plie;
        change();
    }
}

PageSon::PageSon (Partage& c, int s) : Page (c), seq (s)
{
    nom = &garder (new Selecteur (presetsSon (proc, s), [this] { return proc.affiches.son[(size_t) seq]; }, u ("Son retouché")), { 18, 168, 300, 28 });
    icone (Ic::de, "Son entier", "Tire tous les blocs sans cadenas.", { 334, 168, 118, 28 }, [this] { proc.varierSon (seq); });
    icone (Ic::de, "Varier un peu", "Le même son, un peu plus loin.", { 456, 168, 138, 28 }, [this] { proc.varierSon (seq, true); });
    icone (Ic::de, "Réglages seuls", "D'autres réglages, sans changer de type de son : la source, l'instrument, le filtre et la saturation restent.", { 598, 168, 150, 28 }, [this] { proc.varierReglages (seq); });
    sortie = &garder (new Bascule<juce::TextButton> (proc, iSortie + s, u ("Sortie séparée")), { 752, 168, 190, 28 });
    bouton (s == 0 ? "Copier vers le son 2" : "Copier vers le son 1", "L'autre son devient celui-ci.", { 946, 168, 180, 28 }, [this] { proc.copierSon (seq, 1 - seq); });
    bouton ("Échanger 1 et 2", "Les deux sons changent de place, les motifs restent.", { 1130, 168, 132, 28 }, [this] { proc.echangerSons(); });

    static const char* noms[] = { "Source", "Filtre", "EQ 1 · avant", "Saturation", "EQ 2 · après", "Compression", "Enveloppe" };
    static constexpr int inter[] = { -1, sFiltreOn, sEq1, sSatOn, sEq2, sCompOn, -1 };
    for (int i = 0; i < 7; ++i)
    {
        const int q = inter[i] < 0 ? -1 : parSon (s, inter[i]);
        auto* b = blocs[(size_t) i] = &garder (new Bloc (c, s, i < 6 ? i : (int) P::bEnv, noms[i], q), {});
        b->change = [this] { placer(); };
        b->pliable = i == 2 || i == 4;
        b->plie = b->pliable && proc.valeur (q) < 0.5f;
    }
    blocs[0]->condition = blocs[6]->condition = sSource;
    auto& a = *blocs[0];
    a.menu (sSource, "Type de source");
    {
        auto b = std::make_unique<ui::BoutonIcone> (Ic::de, "Varier la source");
        b->setTooltip (u ("D'autres réglages pour cette source, sans changer de type."));
        b->setWantsKeyboardFocus (false);
        b->onClick = [this] { proc.varierBloc (seq, P::bSource); };
        a.bouton (std::move (b), 26);
        a.sansDe();
    }
    a.grille (sPoly, { 2 }, 0);
    a.pot (sOnde, "Wave", 0);
    a.pot (sSub, "Sub", 0);
    a.pot (sUnisson, "Unison", 0);
    a.pot (sDesaccord, "Detune", 0);
    a.grille (sFmType, { 3 }, 1);
    a.pot (sRatio, "Ratio", 1);
    a.pot (sIndice, "Amount", 1);
    a.pot (sRetour, "Feedback", 1);
    a.pot (sFmDec, "Decay FM", 1);
    a.grille (sTable, { 3 }, 2);
    a.pot (sPosition, "Position", 2);
    a.pot (sWarp, "Warp", 2);
    a.grille (sCorde, { 2, 2 }, 3);
    a.pot (sDoigt, "Finger", 3);
    a.pot (sPlace, "Position", 3);
    a.pot (sMute, "Mute", 3);
    a.pot (sCaisse, "Body", 3);
    a.pot (sClaque, "Snap", 3);
    a.pot (sPupitre, "Section", 3);
    a.grille (sMatiere, { 3 }, 4);
    a.pot (sDurete, "Hardness", 4);
    a.pot (sAnneau, "Ring", 4);
    a.pot (sClair, "Tone", 4);
    a.pot (sTube, "Tube", 4);
    a.pot (sGlide, "Glide", Bloc::parmi ({ 0, 2 })); // les autres sources frappent chaque note
    auto& v = *blocs[6];
    v.pot (sAttaqueA, "Attack");
    v.pot (sTenue, "Decay");
    v.pot (sSustain, "Sustain", Bloc::parmi ({ 0, 1, 2 })); // une corde ou une lame ne tient pas
    v.pot (sRelache, "Release");
    auto& f = *blocs[1];
    f.grille (sFiltre, { 2, 2 });
    f.pot (sCut, "Cutoff");
    f.pot (sRes, "Résonance");
    f.pot (sEnv, "Env Amount");
    f.pot (sEnvAtt, "Attack");
    f.pot (sDec, "Decay");
    f.pot (sAccent, "Accent");
    for (int e = 0; e < 2; ++e)
    {
        auto& q = *blocs[e == 0 ? 2 : 4];
        const int d = e == 0 ? sEq1 : sEq2;
        static const char* n[] = { "Low cut", "Bell 1", "Gain 1", "Bell 2", "Gain 2", "High cut" };
        q.groupe ("Coupures");
        for (int i : { 1, 6 })
            q.ligne (d + i, n[i - 1]);
        q.groupe ("Cloches");
        for (int i : { 2, 3, 4, 5 })
            q.ligne (d + i, n[i - 1]);
    }
    auto& t = *blocs[3];
    t.grille (sSat, { 2, 2 });
    t.pot (sDrive, "Drive");
    t.pot (sChaud, "Chaleur");
    t.pot (sGraves, "Graves gardés");
    t.pot (sAttaque, "Attaque gardée");
    auto& k = *blocs[5];
    k.grille (sComp, { 3 });
    k.menu (sPompeDe, "Sidechain par");
    k.pot (sForce, "Compression");
    k.pot (sPompe, "Sidechain");
    k.pot (sMake, "Make-up");
    k.pot (sNiveau, "Niveau");
}
void PageSon::placer()
{
    if (blocs[6] == nullptr)
        return;
    static constexpr int besoin[] = { 244, 190, 150, 168, 150, 176, 154 }; // ce que chaque bloc a a montrer
    int plies = 0, somme = 0;
    for (size_t i = 0; i < blocs.size(); ++i)
        blocs[i]->plie ? (void) ++plies : (void) (somme += besoin[i]);
    const int place = 1244 - 6 * 8 - plies * 34;
    int x = 18, reste = place, encore = somme;
    for (int i : { 0, 6, 1, 2, 3, 4, 5 }) // l'enveloppe a cote de la source
    {
        auto* b = blocs[(size_t) i];
        int w = 34;
        if (! b->plie)
        {
            w = reste * besoin[i] / encore; // ce qui reste d'arrondi va au suivant
            reste -= w;
            encore -= besoin[i];
        }
        b->setBounds (x, 208, w, 530);
        b->resized();
        x += w + 8;
    }
}
void PageSon::suivre (bool)
{
    nom->suivre();
    for (auto* b : blocs)
        b->suivre();
    const bool oui = proc.valeur (iSortie + seq) > 0.5f, la = proc.sortieActive (seq);
    sortie->setButtonText (u (oui && ! la ? "Sortie à activer dans l'hôte" : "Sortie séparée"));
}

PageEffets::PageEffets (Partage& c) : Page (c)
{
    nom = &garder (new Selecteur (presetsEffets (proc), [this] { return proc.affiches.effets; }, u ("Effets retouchés")), { 18, 168, 300, 28 });
    icone (Ic::de, "Tous les effets", "Tire tous les effets sans cadenas.", { 334, 168, 150, 28 }, [this] { proc.varierEffets(); });
    garder (new Bascule<juce::TextButton> (proc, fBypass, "Bypass"), { 900, 168, 74, 28 });
    garder (new Bascule<juce::TextButton> (proc, fDelta, "Delta"), { 978, 168, 74, 28 });
    sec = &garder (new Pot (c, fDosage, "Dry/Wet", true), { 1064, 172, 198, Pot::hLigne });
    static const char* noms[] = { "Convolution", "Stereo", "Lo-fi", "Delay", "Reverb", "Limiter" };
    static constexpr int inter[] = { fConv, fLarge, fLofi, fDelay, fReverb, fLimiter };
    for (int i = 0; i < 6; ++i)
        blocs[(size_t) i] = &garder (new Bloc (c, 0, P::bConv + i, noms[i], inter[i]), { i < 3 ? place (i) : i == 3 ? 582 : i == 4 ? 774 : 1072, 224, i < 3 ? 180 : i == 3 ? 184 : i == 4 ? 290 : 190, 514 });
    for (int i = 0; i < 3; ++i)
        blocs[(size_t) i]->deplacer = [this, i] (int dx, bool lache) { deplacer (i, dx, lache); };
    blocs[5]->condition = fLimType;
    auto &k = *blocs[0], &s = *blocs[1], &l = *blocs[2], &e = *blocs[3], &r = *blocs[4], &m = *blocs[5];
    for (auto* b : blocs)
        b->hDessin = 150;
    k.grille (fConvType, { 2, 2 });
    k.deuxSons (fConvSur);
    k.groupe ("Temps");
    k.ligne (fConvAvance, "Pre-delay");
    k.ligne (fConvDecay, "Decay");
    k.ligne (fConvTaille, "Size");
    k.groupe ("Filtres");
    k.ligne (fConvBas, "Low cut");
    k.ligne (fConvTon, "Tone");
    k.pot (fConvLargeur, "Width");
    k.pot (fConvMix, "Mix");
    s.grille (fLargeType, { 2, 2 });
    s.deuxSons (fLargeSur);
    s.groupe ("Image");
    s.ligne (fLargeur, "Width");
    s.ligne (fVitesse, "Rate");
    s.pot (fLargeMix, "Mix");
    l.grille (fLofiType, { 2 });
    l.deuxSons (fLofiSur);
    l.groupe ("Usure");
    l.ligne (fUsure, "Drive");
    l.ligne (fWow, "Wow");
    l.pot (fLofiMix, "Mix");
    e.grille (fDelayMode, { 2, 1 });
    e.menu (fDelayTemps, "Time");
    e.groupe ("Répétitions");
    e.ligne (fFeedback, "Feedback");
    e.ligne (fDelayAge, "Age");
    e.ligne (fDelayTon, "Tone");
    e.ligne (fDelayDuck, "Ducking");
    e.pot (fDelay1, "Send son 1");
    e.pot (fDelay2, "Send son 2");
    r.colonnes = 2;
    r.grille (fRevType, { 2 });
    r.groupe ("Temps");
    r.ligne (fDuree, "Decay");
    r.ligne (fTaille, "Size");
    r.ligne (fAvance, "Pre-delay");
    r.ligne (fPremieres, "Early");
    r.groupe ("Filtres");
    r.ligne (fBasse, "Low cut");
    r.ligne (fAigu, "High cut");
    r.ligne (fGrave, "Bass decay");
    r.ligne (fAmorti, "Damping");
    r.groupe ("Espace et mouvement");
    r.ligne (fRevLargeur, "Width");
    r.ligne (fDiffusion, "Diffusion");
    r.ligne (fNage, "Mod");
    r.ligne (fNageVite, "Mod Rate");
    r.groupe ("Ducking");
    r.ligne (fRevDuck, "Amount");
    r.ligne (fDuckFin, "Release");
    r.pot (fReverb1, "Send son 1");
    r.pot (fReverb2, "Send son 2");
    m.grille (fLimType, { 2 });
    m.groupe ("Bandes", 1);
    m.ligne (fOttGrave, "Low", 1);
    m.ligne (fOttMedium, "Mid", 1);
    m.ligne (fOttAigu, "High", 1);
    m.groupe ("Dynamique", 1);
    m.ligne (fOttEntree, "Input", 1);
    m.ligne (fOttTemps, "Time", 1);
    m.ligne (fOttStyle, "Upward", 1);
    m.groupe ("Niveau");
    m.ligne (fPousse, "Drive", 0);
    m.ligne (fRendu, "Make-up");
    m.ligne (fLimMix, "Mix", 1);
    m.pot (fPousse, "Depth", 1);
    m.pot (fLimMix, "Mix", 0);
    m.pot (gVolume, "Volume");
    for (auto* b : blocs)
        b->resized();
    ranger();
}
static constexpr int ordresEffets[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } }; // les choix de fOrdre
void PageEffets::ranger()
{
    ordre = juce::jlimit (0, 5, juce::roundToInt (proc.valeur (fOrdre)));
    for (int i = 0; i < 3; ++i)
        if (const int e = ordresEffets[ordre][i]; e != pris)
            blocs[(size_t) e]->setTopLeftPosition (place (i), 224);
}
/** Le bloc suit la souris, les deux autres lui font de la place ; l'ordre ne change qu'au lacher. */
void PageEffets::deplacer (int effet, int dx, bool lache)
{
    auto& b = *blocs[(size_t) effet];
    if (! lache)
    {
        int depart = 0;
        for (int i = 0; i < 3; ++i)
            if (ordresEffets[ordre][i] == effet)
                depart = i;
        pris = effet;
        b.toFront (false);
        b.setTopLeftPosition (juce::jlimit (place (0) - 10, place (2) + 10, place (depart) + dx), 224);
    }
    const int vise = juce::jlimit (0, 2, juce::roundToInt ((float) (b.getX() - place (0)) / (float) (place (1) - place (0))));
    int autres[2], n = 0;
    for (int i = 0; i < 3; ++i)
        if (ordresEffets[ordre][i] != effet)
            autres[n++] = ordresEffets[ordre][i];
    int neuf[3];
    for (int i = 0, k = 0; i < 3; ++i)
    {
        neuf[i] = i == vise ? effet : autres[k++];
        if (neuf[i] != effet)
            blocs[(size_t) neuf[i]]->setTopLeftPosition (place (i), 224);
    }
    if (! lache)
        return;
    pris = -1;
    for (int o = 0; o < 6; ++o)
        if (std::equal (neuf, neuf + 3, ordresEffets[o]) && o != ordre)
        {
            proc.retenirGeste (fOrdre);
            proc.poser (fOrdre, (float) o);
        }
    ranger();
}
void PageEffets::suivre (bool)
{
    nom->suivre();
    sec->suivre();
    if (pris < 0 && juce::roundToInt (proc.valeur (fOrdre)) != ordre)
        ranger();
    for (auto* b : blocs)
        b->suivre();
}
void PageEffets::paint (juce::Graphics& g)
{
    titre (g, "Matière : glisse un titre pour changer l'ordre", 20, 206);
    titre (g, "Espace, un send par son", 584, 206);
    titre (g, "Master", 1072, 206);
}

//======================================================================================================================
/** Le pad commun, qui retient l'etat d'avant pour Annuler. */
struct PadRetenu final : ui::PadXY
{
    explicit PadRetenu (P& x) : proc (x) {}
    void mouseDown (const juce::MouseEvent& e) override
    {
        proc.retenirGeste();
        ui::PadXY::mouseDown (e);
    }
    P& proc;
};

PageLive::PageLive (Partage& c) : Page (c)
{
    for (int i = 0; i < 2; ++i)
        series[(size_t) i] = &bouton (i == 0 ? "Série A" : "Série B", "Huit mémoires par série.", { 18 + i * 84, 168, 80, 28 }, [this, i] { cases->serie = i; cases->suivre (true); });
    static constexpr int rap[] = { lMotif, lSons, lEffets, lCourbes };
    static const char* nr[] = { "Motif", "Sons", "Effets", "Courbes" };
    for (int i = 0; i < 4; ++i)
        garder (new Bascule<juce::TextButton> (proc, rap[i], nr[i]), { 276 + i * 70, 168, 66, 28 });
    cases = &garder (new Cases (c), { 18, 204, 536, 350 });
    reglerRoles = &bouton ("Choisir les pads et les macros", "Ce que font les deux pads et les six macros.", { 1020, 168, 242, 28 }, [this] { choisir (! choix_); });
    for (int i = 0; i < 2; ++i)
        pads[(size_t) i] = &garder (new PadRetenu (proc), { 570 + i * 350, 204, 342, 222 });
    for (int i = 0; i < nbMacros; ++i)
        macros[(size_t) i] = &pot (mValeur1 + i, "", { 578 + i * 115, 448, 100, Pot::h });
    for (int i = 0; i < nbMacros; ++i)
        roles.push_back (&choix (mRole1 + i, ("Macro " + juce::String (i + 1)).toRawUTF8(), { 576 + i * 115, 490, 106, 38 }));
    for (int i = 0; i < nbAxes; ++i)
        roles.push_back (&choix (aRole1 + i, i % 2 == 0 ? "Horizontal" : "Vertical", { 590 + (i / 2) * 350, 230 + (i % 2) * 60, 180, 38 }));
    static constexpr int gg[] = { lDelayThrow, lReverbThrow, lStutter, lNoyau, lMute };
    static const char* ng[] = { "Delay throw", "Reverb throw", "Stutter", "Noyau seul", "Mute" };
    static const char* dg[] = { "la queue reste après", "tout part en reverb", "la note bégaie", "retire les ornements", "plus de notes" };
    for (int i = 0; i < 5; ++i)
        gestes.push_back (&garder (new Tenu (proc, gg[i], ng[i], u (dg[i])), { 32 + i * 145, 594, 140, 62 }));
    garder (new Bascule<juce::TextButton> (proc, lFiger, u ("Figer l'évolution")), { 32, 664, 212, 48 });
    bouton ("Un pas", "L'évolution fait un pas maintenant.", { 250, 664, 150, 48 }, [this] { proc.unPas(); });
    icone (Ic::de, "Ornements", "De nouveaux ornements autour du même noyau.", { 406, 664, 170, 48 }, [this] { proc.ornements(); });
    retour = &icone (Ic::annuler, "Retour", "Annule le dernier changement.", { 582, 664, 170, 48 }, [this] { proc.annuler(); });
    drop = &garder (new ui::BoutonDrop, { 1010, 594, 236, 62 });
    drop->setTooltip (u ("À la prochaine mesure : la boucle se resserre, le filtre s'ouvre, un court silence, puis l'arrivée. Un second appui annule."));
    drop->onClick = [this] { proc.drop(); };
    drop->setWantsKeyboardFocus (false);
    garder (new GrilleChoix (proc, lMontee, { 4 }, { "1 mes.", "2 mes.", "4 mes.", "8 mes." }), { 786, 610, 216, 30 });
    garder (new GrilleChoix (proc, lAuDrop, { 3 }), { 786, 684, 460, 30 });
    choisir (false);
}
void PageLive::choisir (bool oui)
{
    choix_ = oui;
    reglerRoles->setToggleState (oui, juce::dontSendNotification);
    for (auto* r : roles)
        r->setVisible (oui);
    for (auto* m : macros)
        m->setVisible (! oui);
    for (auto* p : pads)
    {
        p->setEnabled (! oui);
        p->setAlpha (oui ? 0.35f : 1.0f);
    }
}
void PageLive::suivre (bool neuf)
{
    Page::suivre (neuf);
    cases->suivre (neuf);
    for (int i = 0; i < 2; ++i)
        series[(size_t) i]->setToggleState (cases->serie == i, juce::dontSendNotification);
    for (auto* t : gestes)
        t->suivre();
    const auto role = [this] (int i) { return juce::jlimit (0, (int) rolesMacro().size() - 1, juce::roundToInt (proc.valeur (i))); };
    for (int i = 0; i < nbMacros; ++i)
        macros[(size_t) i]->nommer (u (rolesMacro()[(size_t) role (mRole1 + i)].nom));
    for (int i = 0; i < 2; ++i)
    {
        const int x = role (aRole1 + 2 * i), y = role (aRole1 + 2 * i + 1);
        if (std::exchange (axes[(size_t) (2 * i)], x) != x || std::exchange (axes[(size_t) (2 * i + 1)], y) != y)
            pads[(size_t) i]->setAxes (&proc.parametre (aValeur1 + 2 * i), u (rolesMacro()[(size_t) x].nom), &proc.parametre (aValeur1 + 2 * i + 1), u (rolesMacro()[(size_t) y].nom));
        pads[(size_t) i]->suivre();
    }
    axes = { role (aRole1), role (aRole1 + 1), role (aRole1 + 2), role (aRole1 + 3) };
    retour->setEnabled (proc.peutAnnuler());
    drop->setEtat ((ui::BoutonDrop::Phase) proc.phaseDropVue(), proc.avancementDrop.load());
}
void PageLive::paint (juce::Graphics& g)
{
    titre (g, "Rappeler", 206, 175);
    ui::drawPanel (g, { 570, 434, 692, 120 });
    ui::drawPanel (g, { 18, 566, 748, 160 });
    ui::drawPanel (g, { 774, 566, 488, 160 });
    titre (g, "Gestes : tant que tu appuies", 32, 574);
    titre (g, "Montée", 786, 590);
    titre (g, "Tension", 786, 574);
    titre (g, "Au drop", 786, 664);
    g.setFont (ui::body (13.0f));
    g.setColour (ui::colours::dim);
    g.drawText (u ("Cosmogony peut déclencher la montée, le drop et les mémoires. Au centre, une macro ou un pad ne change rien."), 18, 736, 1244, 20, juce::Justification::centredLeft);
}

Cases::Cases (Partage& c) : ctx (c)
{
    setTooltip (u ("Clic : rappeler, à la prochaine mesure. Case vide : enregistrer. Maj + clic : enregistrer par-dessus. Clic droit : nom, couleur, effacer."));
    suivre (true);
}
juce::Rectangle<int> Cases::place (int i) const
{
    const int w = (getWidth() - 8) / 2, h = (getHeight() - 24) / 4;
    return { (i % 2) * (w + 8), (i / 2) * (h + 8), w, h };
}
void Cases::suivre (bool neuf)
{
    bool change = neuf;
    const bool a = juce::Time::getMillisecondCounter() / 250 % 2 == 0;
    for (int k = 0; k < 8; ++k)
    {
        const int i = serie * 8 + k;
        ui::CaseMemoire m;
        m.pleine = ctx.proc.memoirePleine (i);
        m.active = ctx.proc.memoireActive() == i;
        m.attente = ctx.proc.memoireAttendue() >= 0 && (ctx.proc.memoireAttendue() & 0xff) == i;
        m.nom = ctx.proc.nomMemoire (i);
        m.couleur = ui::colours::memoire (ctx.proc.couleurMemoire (i));
        auto& v = vues[(size_t) k];
        if (neuf || m.pleine != v.pleine || m.active != v.active || m.attente != v.attente || m.nom != v.nom || m.couleur != v.couleur || (m.attente && a != allume))
        {
            change = true;
            v = m;
            riffs[(size_t) k] = ctx.proc.riffMemoire (i);
        }
    }
    allume = a;
    if (change)
        repaint();
}
void Cases::paint (juce::Graphics& g)
{
    for (int k = 0; k < 8; ++k)
    {
        const auto r = place (k).toFloat();
        ui::dessinerMemoire (g, r, serie * 8 + k + 1, vues[(size_t) k], allume, false);
        if (! vues[(size_t) k].pleine)
            continue;
        const auto& m = riffs[(size_t) k];
        auto z = r.withTrimmedLeft (44).withTrimmedRight (10).withTrimmedTop (8).withTrimmedBottom (24);
        int pas = 16;
        for (int i = 0; i < m.nb; ++i)
            pas = juce::jmax (pas, m.v[(size_t) i].len);
        const float h = z.getHeight() / (float) juce::jmax (1, m.nb);
        for (int i = 0; i < m.nb; ++i)
            dessinerMini (g, z.removeFromTop (h), m.v[(size_t) i], pas);
    }
}
void Cases::mouseDown (const juce::MouseEvent& e)
{
    for (int k = 0; k < 8; ++k)
        if (place (k).contains (e.getPosition()))
        {
            const int i = serie * 8 + k;
            if (e.mods.isPopupMenu())
                menu (i);
            else if (e.mods.isShiftDown() || ! vues[(size_t) k].pleine)
                ctx.proc.rangerMemoire (i);
            else
                ctx.proc.rappelerMemoire (i);
            suivre (true);
            return;
        }
}
void Cases::menu (int i)
{
    juce::Component::SafePointer<Cases> moi (this);
    auto& p = ctx.proc;
    const bool pleine = p.memoirePleine (i);
    const auto fait = [moi] { if (moi != nullptr) moi->suivre (true); };
    juce::PopupMenu m, c;
    m.addItem ("Enregistrer ici", [&p, i, fait] { p.rangerMemoire (i); fait(); });
    m.addItem ("Renommer...", pleine, false, [&p, i, fait, moi] {
        if (moi != nullptr)
            demanderNom (*moi, u ("Nom de la mémoire"), p.nomMemoire (i), [&p, i, fait] (const juce::String& n) { p.nommerMemoire (i, n); fait(); });
    });
    static const char* noms[] = { "Rouge", "Orange", "Jaune", "Terre", "Vert", "Bleu", "Lavande", "Violet" };
    for (int k = 0; k < ui::colours::nbCouleursMemoire; ++k)
    {
        juce::PopupMenu::Item it (noms[k]);
        it.colour = ui::colours::memoire (k);
        it.action = [&p, i, k, fait] { p.colorerMemoire (i, k); fait(); };
        c.addItem (std::move (it));
    }
    m.addSubMenu ("Couleur", c, pleine);
    m.addItem ("Effacer", pleine, false, [&p, i, fait] { p.viderMemoire (i); fait(); });
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition());
}

//======================================================================================================================
PageEvolution::PageEvolution (Partage& c) : Page (c)
{
    garder (new GrilleChoix (proc, gEvolution, { 6 }), { 18, 168, 620, 28 });
    garder (new GrilleChoix (proc, gCaractere, { 3 }), { 660, 168, 400, 28 });
    garder (new Bascule<juce::TextButton> (proc, lFiger, "Figer"), { 1162, 168, 100, 28 });
    avant = &bouton ("Avant / après", "Écoute la version d'avant le dernier changement, puis de nouveau celle d'après.", { 938, 378, 150, 28 }, [this] { proc.avantApres(); });
    bouton ("Revenir au départ", "Le riff et les courbes du départ.", { 1094, 378, 168, 28 }, [this] { proc.revenir(); });
    static constexpr int droits[] = { eNoyau, eOrnements, eAccents, eHauteurs, eLongueurs, eCourbes, eAmplitudes };
    for (int i = 0; i < 7; ++i)
        garder (new Bascule<juce::ToggleButton> (proc, droits[i], i == 0 ? u ("Noyau du riff") : table()[(size_t) droits[i]].nom), { 34, 456 + i * 34, 300, 26 });
    pot (gBeaucoup, "Ampleur", { 432, 462, 100, 100 });
    pot (gDensite, "Densité", { 560, 462, 100, 100 });
    pot (gMouvement, "Mouvement", { 560, 580, 100, 100 });
    bouton ("Un pas", "Change une chose maintenant.", { 760, 462, 240, 64 }, [this] { proc.unPas(); });
    bouton ("Dépouiller", "Enlève la moitié des ornements.", { 1008, 462, 240, 64 }, [this] { proc.depouiller(); });
    bouton ("Contraster", "Même rythme, autres notes.", { 760, 534, 240, 64 }, [this] { proc.contraster(); });
    bouton ("Développer", "Le riff se remplit autour de son noyau.", { 1008, 534, 240, 64 }, [this] { proc.developper(); });
    bouton ("Le noyau seul", "Retire tous les ornements du motif.", { 760, 606, 488, 48 }, [this] { proc.seulNoyau(); });
}
void PageEvolution::suivre (bool neuf)
{
    Page::suivre (neuf);
    avant->setToggleState (proc.ecouteAvant(), juce::dontSendNotification);
    avant->setEnabled (ctx.vue.ici > 0);
    const int n = proc.valeur (lFiger) > 0.5f ? -3 : proc.valeur (gEvolution) < 0.5f ? -1 : proc.joueVu.load() ? proc.mesuresAvantEtape.load() : -4;
    if (neuf || n != prochaine)
    {
        prochaine = n;
        repaint();
    }
}
void PageEvolution::mouseUp (const juce::MouseEvent& e)
{
    for (int i = 0; i < ctx.vue.trajet.n; ++i)
        if (ligne (i).contains (e.getPosition()))
            proc.allerA (i);
}
void PageEvolution::paint (juce::Graphics& g)
{
    titre (g, "Ce que le riff a vécu : un clic revient à cette étape", 18, 214, 800);
    const auto& t = ctx.vue.trajet;
    const int la = proc.ecouteAvant() ? ctx.vue.ici - 1 : ctx.vue.ici;
    for (int i = 0; i < PluginProcessor::maxTrajet; ++i)
    {
        const auto r = ligne (i).toFloat();
        const bool pleine = i < t.n, ici = i == la;
        g.setColour (ici ? ui::colours::evolution.withAlpha (0.18f) : pleine ? ui::colours::panel : ui::colours::panel.withAlpha (0.3f));
        g.fillRoundedRectangle (r, ui::metrics::corner);
        if (! pleine)
            continue;
        g.setColour (ici ? ui::colours::evolution : ui::colours::line);
        g.drawRoundedRectangle (r.reduced (0.5f), ui::metrics::corner, ici ? 1.6f : 1);
        g.setColour (ici ? ui::colours::text : ui::colours::dim);
        g.setFont (ui::body (13.0f));
        g.drawFittedText (textes::fait (t[i].quoi), r.reduced (10, 6).toNearestInt(), juce::Justification::centredLeft, 2);
    }
    g.setColour (prochaine >= 0 ? ui::colours::evolution : ui::colours::dim);
    g.setFont (ui::body (14.0f));
    const auto s = prochaine == -3 ? u ("Figé : rien ne change.")
                 : prochaine == -1 ? u ("Évolution arrêtée. « Un pas » change une chose à la demande.")
                 : prochaine == -4 ? u ("L'évolution avance quand la lecture tourne.")
                 : prochaine <= 1  ? u ("Prochain changement à la mesure suivante.")
                                   : u ("Prochain changement dans ") + juce::String (prochaine) + " mesures.";
    g.drawText (s, 18, 380, 700, 24, juce::Justification::centredLeft);
    ui::drawPanel (g, { 18, 420, 330, 306 });
    ui::drawPanel (g, { 356, 420, 380, 306 });
    ui::drawPanel (g, { 744, 420, 518, 306 });
    titre (g, "Ce qui a le droit de changer", 34, 432);
    titre (g, "Combien", 372, 432);
    titre (g, "Pousser maintenant", 760, 432);
    g.setColour (ui::colours::dim);
    g.setFont (ui::body (12.5f));
    g.drawFittedText (u ("Ampleur : une seule chose à la fois, ou jusqu'à quatre."), 372, 592, 170, 64, juce::Justification::topLeft, 4, 1.0f);
    g.drawFittedText (u ("Seules les courbes marquées « Évolue » dans l'onglet Courbes changent toutes seules."), 760, 668, 480, 40, juce::Justification::topLeft, 2);
}
