#include "Cartes.h"

#include "../Styles.h"

#include <bit>

namespace ddm::ui
{
namespace
{
constexpr int nbIdees = 12;
using R = droz::reperes::Repere;
const juce::Colour ambre { 0xffffa43a };

uint32_t brasser (uint32_t x) noexcept
{
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}

juce::String cleIdee (int style, uint32_t graine, int energie)
{
    return "pat:" + juce::String::fromUTF8 (dds::styleDuRang (style).nom) + ":" + juce::String (graine) + ":" + juce::String (energie);
}

/** Au-dela du cadre, un trait de coupe plutot qu'un debordement. */
void texte (juce::Graphics& g, const juce::String& t, juce::Rectangle<int> r, float taille, juce::Colour c, juce::Justification j = juce::Justification::centredLeft)
{
    g.setColour (c);
    g.setFont (droz::ui::body (taille));
    g.drawText (t, r, j, true);
}
} // namespace

juce::String nomIdee (int style, uint32_t graine)
{
    // un nom et son mot : les deux colonnes donnent le masculin et le feminin
    static constexpr const char* noms[][2] = {
        { "Couloir", "Pluie" }, { "Verrou", "Dalle" }, { "Rideau", "Dérive" }, { "Tunnel", "Marée" }, { "Parking", "Cloison" }, { "Escalier", "Braise" }, { "Sillon", "Lucarne" }, { "Phare", "Brume" },
        { "Volet", "Vapeur" }, { "Quai", "Poussière" }, { "Orage", "Falaise" }, { "Reflet", "Verrière" }, { "Souffle", "Racine" }, { "Granit", "Boussole" }, { "Fanal", "Ruelle" }, { "Torrent", "Houle" },
        { "Ressac", "Écluse" }, { "Pylône", "Grille" }, { "Cratère", "Forge" }, { "Vertige", "Clairière" }, { "Carrefour", "Passerelle" }, { "Balancier", "Comète" }, { "Grenier", "Turbine" }, { "Sentier", "Carrière" },
    };
    static constexpr const char* mots[][2] = {
        { "lent", "lente" }, { "nerveux", "nerveuse" }, { "sourd", "sourde" }, { "clair", "claire" }, { "oblique", "oblique" }, { "tardif", "tardive" }, { "rouge", "rouge" }, { "creux", "creuse" },
        { "bancal", "bancale" }, { "serré", "serrée" }, { "froid", "froide" }, { "brûlant", "brûlante" }, { "désert", "déserte" }, { "secret", "secrète" }, { "lourd", "lourde" }, { "léger", "légère" },
        { "rapide", "rapide" }, { "nocturne", "nocturne" }, { "vif", "vive" }, { "trouble", "trouble" }, { "tendu", "tendue" }, { "ample", "ample" }, { "sec", "sèche" }, { "lointain", "lointaine" },
    };
    constexpr uint32_t n = (uint32_t) std::size (noms), m = (uint32_t) std::size (mots);
    static_assert (n == 24 && m == 24);
    // Un pas premier avec 1152 : deux graines voisines ne donnent jamais le meme nom dans un style
    const uint32_t x = (graine * 485u + brasser ((uint32_t) style * 977u + 13u)) % (n * m * 2u);
    const uint32_t genre = x % 2u, i = (x / 2u) % n, j = (x / (2u * n)) % m;
    return fr (noms[i][genre]) + " " + fr (mots[j][genre]);
}

//==============================================================================
void Rangement::lire()
{
    const auto f = Dossiers::dossierDonnees().getChildFile (nom);
    if (f.getLastModificationTime() == vu)
        return;
    vu = f.getLastModificationTime();
    const auto x = juce::parseXML (f);
    if (x == nullptr && f.getSize() > 0) // illisible : mis de cote, ce qu'on savait reste et le prochain changement le recrit
    {
        f.copyFileTo (f.withFileExtension ("abime.xml"));
        return;
    }
    dossiers.clear();
    derniers.clear();
    dans.clear();
    noms.clear();
    masques.clear();
    if (x != nullptr)
        for (const auto* e : x->getChildIterator())
        {
            const auto cle = e->getStringAttribute ("cle");
            if (cle.isEmpty())
                continue;
            if (e->hasTagName ("DOSSIER")) dossiers.addIfNotAlreadyThere (cle);
            else if (e->hasTagName ("DERNIER")) derniers.addIfNotAlreadyThere (cle);
            else if (e->hasTagName ("DANS")) dans[cle] = e->getStringAttribute ("dossier");
            else if (e->hasTagName ("NOM")) noms[cle] = e->getStringAttribute ("nom");
            else if (e->hasTagName ("MASQUE")) masques.insert (cle);
        }
}

bool Rangement::changer (const std::function<void (Rangement&)>& f)
{
    juce::InterProcessLock entreProcessus ("DrozDrumMachineCartes");
    const bool seul = entreProcessus.enter (500);
    lire();
    f (*this);
    juce::XmlElement x ("RANGEMENT");
    const auto ligne = [&x] (const char* balise, const juce::String& cle) {
        auto* e = x.createNewChildElement (balise);
        e->setAttribute ("cle", cle);
        return e;
    };
    for (const auto& d : dossiers)
        ligne ("DOSSIER", d);
    for (const auto& d : derniers)
        ligne ("DERNIER", d);
    for (const auto& [cle, d] : dans)
        ligne ("DANS", cle)->setAttribute ("dossier", d);
    for (const auto& [cle, n] : noms)
        ligne ("NOM", cle)->setAttribute ("nom", n);
    for (const auto& m : masques)
        ligne ("MASQUE", m);
    const auto fichier = Dossiers::dossierDonnees().getChildFile (nom);
    fichier.getParentDirectory().createDirectory();
    const bool ok = x.writeTo (fichier); // par un fichier temporaire : jamais a moitie ecrit
    vu = fichier.getLastModificationTime();
    if (seul)
        entreProcessus.exit();
    return ok;
}

//==============================================================================
void Apercu::jouer (const SeqProcessor::PhraseKit& k, double bpm)
{
    arreter();
    kit = k;
    pas = 0;
    enCours = true;
    startTimer (juce::jlimit (20, 1000, juce::roundToInt (60000.0 / juce::jlimit (40.0, 300.0, bpm) / juce::jmax (1, dds::pasParTemps (k.pas)))));
}

void Apercu::hiResTimerCallback()
{
    const int N = juce::jlimit (2, dds::maxPas, kit.pas);
    if (pas >= 2 * N)
    {
        enCours = false;
        return stopTimer();
    }
    const auto& motif = pas < N ? kit.a : kit.b;
    for (int v = 0; v < std::min ((int) nbPistes, (int) dds::maxPistes); ++v)
        if (const auto& x = motif[v][pas % N]; (kit.pistes >> v & 1u) != 0 && x.on)
            p.ecouter (v, (float) x.vel / 127.0f);
    ++pas;
}

//==============================================================================
Cartes::Cartes (Contexte& contexte) : c (contexte), apercu (contexte.p)
{
    setOpaque (true);
    setWantsKeyboardFocus (true);
    recherche.setTextToShowWhenEmpty (fr ("Chercher un nom, un style"), couleurs::dim);
    recherche.setFont (droz::ui::body (13.0f));
    recherche.setIndents (28, 7);
    recherche.onTextChange = [this] { barre.setCurrentRangeStart (0.0); filtrer(); };
    recherche.onEscapeKey = [this] {
        if (recherche.isEmpty())
            return fermer();
        recherche.clear();
        filtrer();
    };
    addAndMakeVisible (recherche);
    roles.avecTout = false;
    roles.change = [this] { repaint(); };
    addChildComponent (roles);
    for (auto* b : { &barre, &barreGauche })
    {
        b->setAutoHide (true);
        b->addListener (this);
        addAndMakeVisible (*b);
    }
}

void Cartes::ouvrir (bool kits, uint32_t lesRoles)
{
    modeKits = kits;
    rangement().lire();
    c.p.dossiers->ouvrir();
    recherche.setText ({}, false);
    energies = 0;
    seulFavoris = false;
    roles.poser (lesRoles);
    relire();
    if (kits)
    {
        const auto* k = c.m.kit.isNotEmpty() ? usine::trouverKit (c.m.kit.toRawUTF8()) : nullptr;
        choisie = k != nullptr ? "kit:" + juce::String (k->id) : juce::String();
        montrer (k != nullptr ? Genre::famille : Genre::tout, k != nullptr ? fr (k->famille) : juce::String());
    }
    else
    {
        const auto cle = cleEnCours();
        const int style = c.p.seq->reglages().style;
        choisie = cle;
        const auto famille = fr (dds::styleDuRang (style).famille);
        ouvertes = { famille };
        montrer (cle.startsWith ("mon:") ? Genre::miens : Genre::groupe, cle.startsWith ("mon:") ? juce::String() : ddsui::nomsStyles()[style]);
    }
    setVisible (true);
    toFront (true);
    resized();
}

void Cartes::fermer()
{
    apercu.arreter();
    champ = nullptr;
    enMain = false;
    tenue.clear();
    setVisible (false);
}

void Cartes::montrer (Genre g, const juce::String& nom)
{
    genre = g;
    quoi = nom;
    barre.setCurrentRangeStart (0.0);
    filtrer();
}

void Cartes::ajouterIdee (int style, uint32_t graine, int energie)
{
    Carte q;
    q.style = style;
    q.graine = graine;
    q.energie = energie;
    q.cle = cleIdee (style, graine, energie);
    const auto& r = rPatterns.noms;
    const auto n = r.find (q.cle);
    q.nom = n != r.end() ? n->second : nomIdee (style, graine);
    q.groupe = ddsui::nomsStyles()[style];
    q.famille = fr (dds::styleDuRang (style).famille);
    q.detail = fr ("idée Droz");
    toutes.push_back (std::move (q));
}

/** Toutes les cartes : l'usine, ce qu'on a a soi, et les idees rangees ou aimees qui ne sont pas dans les douze premieres. */
void Cartes::relire()
{
    rangement().lire();
    toutes.clear();
    const auto miens = [this] (const char* plugin, const char* format) {
        droz::biblio::Filtre f;
        f.plugin = plugin;
        f.format = format;
        f.inclureATrier = true;
        for (auto& p : droz::biblio::chercher (f))
        {
            Carte q;
            q.cle = "mon:" + juce::String (p.id);
            q.nom = juce::String::fromUTF8 (p.nom.c_str());
            q.detail = fr ("à moi");
            q.famille = q.groupe = fr ("À moi");
            q.preset = std::make_shared<const droz::biblio::Preset> (p);
            if (! modeKits)
            {
                const auto d = juce::StringArray::fromTokens (juce::String (droz::biblio::lireExtension (p.contenu, "drum-machine-carte")), " ", "");
                const auto& noms = ddsui::nomsStyles();
                for (const auto& e : p.etiquettes)
                    for (int s = 0; s < noms.size(); ++s)
                        if (q.style < 0 && noms[s].toLowerCase() == juce::String::fromUTF8 (e.c_str()))
                            q.style = s;
                if (d.size() == 2)
                {
                    q.graine = (uint32_t) juce::jlimit (1, 9999, d[0].getIntValue());
                    q.energie = juce::jlimit (1, 5, d[1].getIntValue());
                }
                if (q.style >= 0)
                {
                    q.groupe = noms[q.style];
                    q.famille = fr (dds::styleDuRang (q.style).famille);
                }
            }
            toutes.push_back (std::move (q));
        }
    };
    if (modeKits)
    {
        for (const auto& k : usine::kits())
        {
            Carte q;
            q.kit = &k;
            q.cle = "kit:" + juce::String (k.id);
            const auto n = rKits.noms.find (q.cle);
            q.nom = n != rKits.noms.end() ? n->second : fr (k.nom);
            q.groupe = q.famille = fr (k.famille);
            q.detail = fr (k.etiquettes).replace (",", ", ");
            q.energie = k.energie;
            toutes.push_back (std::move (q));
        }
        miens ("drum-machine", PluginProcessor::formatKit);
    }
    else
    {
        std::map<juce::String, int> rangs;
        const auto& noms = ddsui::nomsStyles();
        for (int s = 0; s < noms.size(); ++s)
            rangs[fr (dds::styleDuRang (s).nom)] = s;
        std::vector<std::vector<std::pair<uint32_t, int>>> enPlus ((size_t) noms.size());
        std::set<juce::String> citees (rPatterns.derniers.begin(), rPatterns.derniers.end());
        for (const auto& [cle, d] : rPatterns.dans)
            citees.insert (cle);
        for (const auto& [cle, n] : rPatterns.noms)
            citees.insert (cle);
        for (const auto& cle : c.p.dossiers->favoris())
            if (cle.startsWith ("pat:"))
                citees.insert (cle);
        citees.insert (cleEnCours()); // ce qui joue se retrouve toujours
        for (const auto& cle : citees)
        {
            const auto t = juce::StringArray::fromTokens (cle, ":", "");
            if (t.size() >= 4 && t[0] == "pat")
                if (const auto s = rangs.find (t.joinIntoString (":", 1, t.size() - 3)); s != rangs.end())
                    enPlus[(size_t) s->second].push_back ({ (uint32_t) juce::jlimit (1, 9999, t[t.size() - 2].getIntValue()), juce::jlimit (1, 5, t[t.size() - 1].getIntValue()) });
        }
        for (int s = 0; s < noms.size(); ++s)
        {
            const int n = nbIdees + (plus.count (s) != 0 ? plus[s] : 0);
            const size_t debut = toutes.size();
            for (int k = 0; k < n; ++k)
                ajouterIdee (s, SeqProcessor::graineIdee (k), 1 + k % 5);
            for (const auto& [graine, energie] : enPlus[(size_t) s])
            {
                const auto cle = cleIdee (s, graine, energie);
                if (std::none_of (toutes.begin() + (std::ptrdiff_t) debut, toutes.end(), [&] (const Carte& q) { return q.cle == cle; }))
                    ajouterIdee (s, graine, energie);
            }
        }
        miens (ds_presets::plugin, ds_presets::formatPhrase);
    }
    filtrer();
}

const Cartes::Carte* Cartes::trouver (const juce::String& cle) const
{
    for (const auto& q : toutes)
        if (q.cle == cle)
            return &q;
    return nullptr;
}

void Cartes::filtrer()
{
    vues.clear();
    totaux.clear();
    const auto& r = rangement();
    versionFavoris = c.p.dossiers->version.load();
    const auto aimes = c.p.dossiers->favoris();
    const auto mots = droz::biblio::pli (recherche.getText().trim().toStdString());
    const auto dedans = [&] (const Carte& q) {
        const bool masque = r.masques.count (q.cle) != 0;
        if (genre == Genre::masques || masque)
            return masque && genre == Genre::masques;
        if (! mots.empty()) // la recherche va partout
            return true;
        switch (genre)
        {
            case Genre::favoris: return aimes.count (q.cle) != 0;
            case Genre::derniers: return r.derniers.contains (q.cle);
            case Genre::miens: return q.preset != nullptr;
            case Genre::dossier: { const auto d = r.dans.find (q.cle); return d != r.dans.end() && d->second == quoi; }
            case Genre::famille: return q.famille == quoi;
            case Genre::groupe: return q.groupe == quoi;
            default: return true;
        }
    };
    for (const auto& q : toutes)
    {
        if (! dedans (q))
            continue;
        ++totaux[q.groupe];
        if (energies != 0 && (energies >> (q.energie - 1) & 1u) == 0)
            continue;
        if (seulFavoris && aimes.count (q.cle) == 0)
            continue;
        if (! mots.empty() && droz::biblio::pli ((q.nom + " " + q.groupe + " " + q.famille + " " + q.detail).toStdString()).find (mots) == std::string::npos)
            continue;
        vues.push_back (q);
    }
    if (genre == Genre::derniers && mots.empty())
        std::stable_sort (vues.begin(), vues.end(), [&] (const Carte& a, const Carte& b) { return r.derniers.indexOf (a.cle) < r.derniers.indexOf (b.cle); });
    else
    {
        // un seul paquet par groupe, dans l'ordre ou ils arrivent
        std::vector<juce::String> ordre;
        for (const auto& q : vues)
            if (std::find (ordre.begin(), ordre.end(), q.groupe) == ordre.end())
                ordre.push_back (q.groupe);
        std::stable_sort (vues.begin(), vues.end(), [&] (const Carte& a, const Carte& b) {
            return std::find (ordre.begin(), ordre.end(), a.groupe) - ordre.begin() < std::find (ordre.begin(), ordre.end(), b.groupe) - ordre.begin();
        });
    }
    repaint();
}

//==============================================================================
SeqProcessor::PhraseKit Cartes::phrase (const Carte& q) const
{
    SeqProcessor::PhraseKit k;
    if (q.preset == nullptr)
        return c.p.seq->phraseDroz (q.style, q.graine, q.energie);
    if (! ds_presets::lirePhraseKit (droz::biblio::lireExtension (q.preset->contenu, ds_presets::plugin), k))
        k = {};
    return k;
}

const droz::reperes::Miniature& Cartes::miniature (const Carte& q)
{
    static const droz::reperes::Miniature vide;
    if (const auto d = dessins.find (q.cle); d != dessins.end())
        return d->second;
    if (budget <= 0)
    {
        manque = true;
        return vide;
    }
    --budget;
    return dessins[q.cle] = c.p.seq->miniature (phrase (q));
}

juce::String Cartes::cleEnCours() const
{
    const auto r = c.p.seq->reglages();
    const auto g = c.p.patternGarde();
    if (g.cle.startsWith ("mon:"))
        return g.cle;
    return cleIdee (r.style, r.graine, r.intensite);
}

juce::String Cartes::nomEnCours() const
{
    const auto r = c.p.seq->reglages();
    const auto g = c.p.patternGarde();
    if (g.cle.startsWith ("mon:"))
        return g.nom;
    const auto n = rPatterns.noms.find (cleIdee (r.style, r.graine, r.intensite));
    return (n != rPatterns.noms.end() ? n->second : nomIdee (r.style, r.graine)) + (c.p.seq->retouche() ? fr (" *") : juce::String());
}

bool Cartes::aimeEnCours() const { return c.p.dossiers->favori (cleEnCours()) && (! c.p.seq->retouche() || c.p.patternGarde().cle.startsWith ("mon:")); }

void Cartes::aimerEnCours()
{
    const auto cle = cleEnCours();
    if (c.p.seq->retouche() && ! cle.startsWith ("mon:")) // une idee changee a la main : on la garde telle qu'elle est
    {
        const bool avant = std::exchange (modeKits, false);
        const bool ok = rangerEnCours (nomEnCours().trimCharactersAtEnd (" *"));
        modeKits = avant;
        if (! ok)
            return;
    }
    const auto maintenant = cleEnCours();
    c.aimer (maintenant, nomEnCours());
}

void Cartes::voisin (int sens)
{
    if (modeKits || toutes.empty())
    {
        modeKits = false;
        relire();
    }
    const int style = c.p.seq->reglages().style;
    std::vector<const Carte*> v;
    for (const auto& q : toutes)
        if (q.style == style && rPatterns.masques.count (q.cle) == 0)
            v.push_back (&q);
    if (v.empty())
        return;
    const auto cle = cleEnCours();
    int i = sens > 0 ? -1 : (int) v.size();
    for (int k = 0; k < (int) v.size(); ++k)
        if (v[(size_t) k]->cle == cle)
            i = k;
    const auto garde = roles.masque();
    roles.poser (0);
    charger (Carte (*v[(size_t) (((i + sens) % (int) v.size() + (int) v.size()) % (int) v.size())]));
    roles.poser (garde);
}

void Cartes::noterDernier (const juce::String& cle)
{
    rangement().changer ([&] (Rangement& r) {
        r.derniers.removeString (cle);
        r.derniers.insert (0, cle);
        r.derniers.removeRange (20, r.derniers.size());
    });
}

void Cartes::charger (const Carte& carte)
{
    const Carte q = carte; // la liste peut se refaire en route
    apercu.arreter();
    choisie = q.cle;
    auto& seq = *c.p.seq;
    if (q.kit != nullptr || modeKits)
    {
        const auto t = q.kit != nullptr ? c.p.photoDe (*q.kit) : q.preset != nullptr ? c.p.photoDe (*q.preset) : juce::String();
        if (t.isEmpty())
            return c.dire (fr ("Ce kit ne se lit pas : rien n'a changé."));
        c.p.arriver ({}, t);
    }
    else
    {
        const auto k = phrase (q);
        if (k.pistes == 0)
            return c.dire (fr ("Ce pattern ne se lit pas : rien n'a changé."));
        const uint32_t m = roles.tout() ? 0u : roles.masque();
        if (m == 0 && q.preset != nullptr && std::popcount (k.pistes) < 8) // une phrase de quelques pistes : elle ne prend que leur place
            c.p.arriver ([&seq, k] { seq.appliquerPhrase (k.pistes, k); }, {});
        else if (m != 0)
            c.p.arriver ([&seq, k, m] {
                uint32_t cibles = 0;
                for (int r = 1; r <= 6; ++r)
                    if ((m >> (r - 1) & 1u) != 0)
                        cibles |= seq.pistesDuRole (r);
                seq.appliquerPhrase (cibles, k);
            }, {});
        else if (q.preset == nullptr)
        {
            c.p.garderPattern ({ q.cle, q.nom, q.style, q.graine });
            c.p.arriver ([&seq, q] { seq.choisirGroove (q.style, q.graine, q.energie); }, {});
        }
        else
        {
            const int style = q.style >= 0 ? q.style : seq.reglages().style;
            c.p.garderPattern ({ q.cle, q.nom, style, q.graine });
            c.p.arriver ([&seq, q, k, style] { seq.poserPattern (style, q.graine, q.energie, k); }, {});
        }
    }
    noterDernier (q.cle);
    if (genre == Genre::derniers)
        filtrer();
    c.dire (fr (modeKits ? "Kit : " : "Pattern : ") + q.nom + fr (seq.memoireArmee() == SeqProcessor::caseIdee ? ", à la prochaine bascule." : "."));
    if (modeKits && ! seq.hostPlaying.load()) // a l'arret, on entend ce qu'on vient de choisir
        apercu.jouer (seq.phraseActuelle (0xffffu), seq.hostBpm.load() > 1.0 ? seq.hostBpm.load() : 120.0);
    repaint();
}

void Cartes::ecouter (const Carte& q)
{
    if (apercu.joue())
        return apercu.arreter();
    auto k = phrase (q);
    if (! roles.tout())
        for (int v = 0; v < dds::maxPistes; ++v)
            if (k.role[v] == 0 || (roles.masque() >> (k.role[v] - 1) & 1u) == 0)
                k.pistes &= ~(1u << v);
    const auto usuel = ddsui::tempoUsuel (juce::jmax (0, q.style));
    const double hote = c.p.seq->hostBpm.load();
    apercu.jouer (k, hote > 1.0 ? hote * c.p.seq->vitesse() : usuel.first > 0 ? 0.5 * (usuel.first + usuel.second) : 120.0);
}

bool Cartes::rangerEnCours (const juce::String& nom)
{
    if (nom.trim().isEmpty())
        return false;
    juce::String cle;
    if (modeKits)
    {
        if (! c.p.enregistrerKit (nom.trim()))
        {
            c.dire (fr ("Impossible d'écrire dans la bibliothèque."));
            return false;
        }
    }
    else
    {
        const auto r = c.p.seq->reglages();
        auto p = ds_presets::presetPhrase (*c.p.seq, c.p.seq->phraseActuelle (0xffffu), nom.trim());
        p.contenu = droz::biblio::avecExtension (p.contenu, "drum-machine-carte", (juce::String (r.graine) + " " + juce::String (r.intensite)).toStdString());
        if (! droz::biblio::enregistrer (p))
        {
            c.dire (fr ("Impossible d'écrire dans la bibliothèque."));
            return false;
        }
        cle = "mon:" + juce::String (p.id);
        c.p.garderPattern ({ cle, nom.trim(), r.style, r.graine });
    }
    const auto avant = toutes;
    relire();
    if (cle.isEmpty())
        for (const auto& q : toutes)
            if (std::none_of (avant.begin(), avant.end(), [&] (const Carte& a) { return a.cle == q.cle; }))
                cle = q.cle;
    choisie = cle;
    if (genre == Genre::dossier)
        deplacer (cle, quoi);
    c.dire (fr ("Rangé dans Mes ") + fr (modeKits ? "kits" : "patterns") + " : " + nom.trim());
    return true;
}

void Cartes::deplacer (const juce::String& cle, const juce::String& dossier)
{
    rangement().changer ([&] (Rangement& r) {
        if (dossier.isEmpty())
            r.dans.erase (cle);
        else
        {
            r.dossiers.addIfNotAlreadyThere (dossier);
            r.dans[cle] = dossier;
        }
    });
    filtrer();
}

void Cartes::masquer (const juce::String& cle, bool oui)
{
    rangement().changer ([&] (Rangement& r) { if (oui) r.masques.insert (cle); else r.masques.erase (cle); });
    filtrer();
}

void Cartes::renommer (const juce::String& cle, const juce::String& nom)
{
    const auto n = nom.trim();
    if (n.isEmpty())
        return;
    if (cle.startsWith ("mon:"))
        droz::biblio::renommer (cle.substring (4).toStdString(), n.toStdString());
    else
        rangement().changer ([&] (Rangement& r) { r.noms[cle] = n; });
    if (auto g = c.p.patternGarde(); g.cle == cle)
    {
        g.nom = n;
        c.p.garderPattern (g);
    }
    relire();
}

void Cartes::dupliquer (const Carte& q)
{
    droz::biblio::Preset p;
    if (q.preset != nullptr)
        p = *q.preset;
    else if (q.kit != nullptr)
    {
        p.type = droz::biblio::Type::kit;
        p.sousCat = droz::biblio::sc::kit;
        p.plugin = "drum-machine";
        p.format = PluginProcessor::formatKit;
        auto x = juce::parseXML (c.p.photoDe (*q.kit));
        p.contenu = x != nullptr ? x->toString (juce::XmlElement::TextFormat().singleLine().withoutHeader()).toStdString() : std::string();
    }
    else
    {
        p = ds_presets::presetPhrase (*c.p.seq, phrase (q), q.nom);
        p.etiquettes.front() = q.groupe.toLowerCase().toStdString();
        p.contenu = droz::biblio::avecExtension (p.contenu, "drum-machine-carte", (juce::String (q.graine) + " " + juce::String (q.energie)).toStdString());
    }
    p.id.clear();
    p.fichier.clear();
    p.origine = droz::biblio::Origine::mes;
    p.version = JucePlugin_VersionString;
    p.nom = (q.nom + " 2").toStdString();
    const bool ok = droz::biblio::enregistrer (p);
    relire();
    if (ok)
        choisie = "mon:" + juce::String (p.id);
    c.dire (ok ? fr ("Copié dans Mes ") + fr (modeKits ? "kits" : "patterns") + " : " + q.nom + " 2" : fr ("Impossible d'écrire dans la bibliothèque."));
}

/** Pour de bon : seulement ce qui est a moi, et deja dans les masques. */
void Cartes::supprimer (const Carte& q)
{
    const auto cle = q.cle;
    if (! cle.startsWith ("mon:") || ! droz::biblio::supprimer (cle.substring (4).toStdString()))
        return c.dire (fr ("Impossible de supprimer cette carte."));
    rangement().changer ([&] (Rangement& r) {
        r.masques.erase (cle);
        r.dans.erase (cle);
        r.derniers.removeString (cle);
    });
    if (c.p.dossiers->favori (cle))
        c.p.dossiers->aimer (cle, false);
    choisie.clear();
    relire();
}

//==============================================================================
/** Un champ de texte pose sur la fenetre : Entree valide, Echap ou un clic ailleurs renonce. */
void Cartes::demander (juce::Rectangle<int> ou, const juce::String& depart, std::function<void (juce::String)> f)
{
    champ = std::make_unique<juce::TextEditor>();
    addAndMakeVisible (*champ);
    champ->setBounds (ou);
    champ->setInputRestrictions (40);
    champ->setText (depart, false);
    champ->selectAll();
    const auto finir = [moi = juce::Component::SafePointer<Cartes> (this)] {
        juce::MessageManager::callAsync ([moi] { if (moi != nullptr) moi->champ = nullptr; });
    };
    champ->onReturnKey = [this, f = std::move (f), finir] {
        const auto t = champ->getText();
        champ->onFocusLost = nullptr;
        finir();
        f (t);
    };
    champ->onEscapeKey = finir;
    champ->onFocusLost = finir;
    if (champ->isShowing())
        champ->grabKeyboardFocus();
}

void Cartes::menuDossier (const juce::String& cle)
{
    juce::PopupMenu m;
    const auto& r = rangement();
    const auto d = r.dans.find (cle);
    for (int i = 0; i < r.dossiers.size(); ++i)
        m.addItem (10 + i, r.dossiers[i], true, d != r.dans.end() && d->second == r.dossiers[i]);
    if (d != r.dans.end())
        m.addItem (1, fr ("Sortir du dossier"));
    m.addSeparator();
    m.addItem (2, fr ("Nouveau dossier…"));
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [moi = juce::Component::SafePointer<Cartes> (this), cle, noms = r.dossiers] (int q) {
        if (moi == nullptr || q == 0)
            return;
        if (q == 1)
            moi->deplacer (cle, {});
        else if (q == 2)
            moi->demander (moi->zGauche().withHeight (28).translated (0, 90).reduced (8, 0), {}, [moi, cle] (const juce::String& t) { if (moi != nullptr && t.trim().isNotEmpty()) moi->deplacer (cle, t.trim()); });
        else if (q - 10 < noms.size())
            moi->deplacer (cle, noms[q - 10]);
    });
}

void Cartes::menuCarte (const juce::String& cle)
{
    const auto* q = trouver (cle);
    if (q == nullptr)
        return;
    choisie = cle;
    const bool cachee = rangement().masques.count (cle) != 0;
    juce::PopupMenu m;
    m.addItem (1, "Charger");
    m.addItem (2, aime (*q) ? fr ("Retirer des favoris") : fr ("Mettre en favori"));
    m.addItem (3, fr ("Déplacer vers un dossier…"));
    m.addItem (4, fr (modeKits ? "Dupliquer dans Mes kits" : "Dupliquer dans Mes patterns"));
    m.addItem (5, cachee ? fr ("Remettre") : fr ("Masquer"));
    if (cachee && q->preset != nullptr)
        m.addItem (6, "Supprimer pour de bon");
    m.setLookAndFeel (&getLookAndFeel());
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [moi = juce::Component::SafePointer<Cartes> (this), cle, cachee] (int r) {
        const auto* carte = moi != nullptr ? moi->trouver (cle) : nullptr;
        if (carte == nullptr || r == 0)
            return;
        const Carte k = *carte;
        if (r == 1) moi->charger (k);
        else if (r == 2) { moi->c.aimer (k.cle, k.nom); moi->filtrer(); }
        else if (r == 3) moi->menuDossier (cle);
        else if (r == 4) moi->dupliquer (k);
        else if (r == 5) moi->masquer (cle, ! cachee);
        else if (r == 6) moi->supprimer (k);
    });
}

//==============================================================================
void Cartes::bouton (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, bool allume, std::function<void()> f, const juce::String& aide, int repere, juce::Colour teinte)
{
    const bool survol = sous (r);
    const auto z = r.toFloat().reduced (0.5f);
    g.setColour (allume ? teinte : couleurs::background);
    g.fillRoundedRectangle (z, droz::ui::metrics::corner);
    g.setColour (allume ? teinte : survol ? couleurs::text : couleurs::line);
    g.drawRoundedRectangle (z, droz::ui::metrics::corner, 1.0f);
    const auto encre = allume ? couleurs::background : couleurs::text;
    const auto police = droz::ui::body (13.0f);
    const int l = juce::GlyphArrangement::getStringWidthInt (police, t);
    int x = r.getX() + (r.getWidth() - l) / 2;
    if (repere >= 0)
    {
        x += t.isEmpty() ? 0 : 11;
        droz::reperes::dessinerRepere (g, juce::Rectangle<int> (x - (t.isEmpty() ? 7 : 22), r.getCentreY() - 7, 14, 14).toFloat(), (R) repere, allume ? couleurs::background : repere == (int) R::etoile ? ambre : couleurs::text);
    }
    texte (g, t, { x, r.getY(), l + 6, r.getHeight() }, 13.0f, encre);
    zone (r, std::move (f), aide);
}

void Cartes::paint (juce::Graphics& g)
{
    zones.clear();
    rectsCartes.clear();
    rectsDossiers.clear();
    budget = 10;
    manque = false;
    if (const auto v = c.p.seq->versionKit.load() + (uint32_t) c.p.revision.load(); v != versionKitVue)
    {
        versionKitVue = v;
        dessins.clear(); // les couleurs des groupes ont pu changer
    }
    g.fillAll (couleurs::background);
    g.setColour (couleurs::line);
    g.drawRect (getLocalBounds());

    // en haut
    for (int k : { 0, 1 })
    {
        const juce::Rectangle<int> r (12 + k * 116, 12, 112, 30);
        bouton (g, r, fr (k == 0 ? "Patterns" : "Kits"), (int) modeKits == k, [this, k] { if ((int) modeKits != k) ouvrir (k == 1); }, fr (k == 0 ? "Ce que joue la batterie." : "Les seize sons ensemble."), (int) (k == 0 ? R::pattern : R::sons));
    }
    const int x0 = recherche.getRight() + 24;
    texte (g, fr ("Intensité"), { x0, 12, 56, 30 }, 13.0f, couleurs::dim);
    for (int e = 1; e <= 5; ++e)
        bouton (g, { x0 + 56 + (e - 1) * 32, 13, 28, 28 }, juce::String (e), (energies >> (e - 1) & 1u) != 0, [this, e] { energies ^= 1u << (e - 1); filtrer(); }, fr ("Ne montrer que cette intensité. Plusieurs possibles."), -1, ambre);
    bouton (g, { x0 + 232, 13, 104, 28 }, "Favoris", seulFavoris, [this] { seulFavoris = ! seulFavoris; filtrer(); }, fr ("Ne montrer que les favoris."), (int) R::etoile, ambre);
    const int xr = getWidth() - 12 - 32;
    bouton (g, { xr, 12, 32, 30 }, fr ("×"), false, [this] { fermer(); }, fr ("Fermer (Échap)."));
    const juce::Rectangle<int> ranger (xr - 12 - 190, 12, 190, 30);
    bouton (g, ranger, fr (modeKits ? "Ranger le kit joué" : "Ranger le pattern joué"), false, [this, ranger] {
        demander (ranger, modeKits ? c.m.nomKit : nomEnCours().trimCharactersAtEnd (" *"), [this] (const juce::String& t) { rangerEnCours (t); });
    }, fr (modeKits ? "Garde le kit du moment dans Mes kits." : "Garde ce que joue la batterie en ce moment dans Mes patterns, tes retouches comprises."), (int) R::dossier);

    peindreGauche (g);
    peindreCartes (g);
    peindreDroite (g);
}

void Cartes::peindreGauche (juce::Graphics& g)
{
    const auto z = zGauche();
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (z.toFloat(), droz::ui::metrics::corner);
    const auto& r = rangement();
    const auto aimes = c.p.dossiers->favoris();
    int nMiens = 0, nFavoris = 0, nMasques = 0;
    std::map<juce::String, int> parDossier, parGroupe;
    std::vector<std::pair<juce::String, std::vector<juce::String>>> familles;
    for (const auto& q : toutes)
    {
        if (r.masques.count (q.cle) != 0)
        {
            ++nMasques;
            continue;
        }
        nMiens += q.preset != nullptr ? 1 : 0;
        nFavoris += aimes.count (q.cle) != 0 ? 1 : 0;
        if (const auto d = r.dans.find (q.cle); d != r.dans.end())
            ++parDossier[d->second];
        ++parGroupe[q.groupe];
        auto f = std::find_if (familles.begin(), familles.end(), [&] (const auto& a) { return a.first == q.famille; });
        if (f == familles.end())
            f = familles.insert (familles.end(), { q.famille, {} });
        if (std::find (f->second.begin(), f->second.end(), q.groupe) == f->second.end())
            f->second.push_back (q.groupe);
    }
    const auto dedans = z.withTrimmedBottom (40).reduced (0, 6);
    const int debut = (int) barreGauche.getCurrentRangeStart();
    int y = dedans.getY() - debut;
    juce::Graphics::ScopedSaveState etat (g);
    g.reduceClipRegion (dedans);
    const auto ligne = [&] (const juce::String& t, int retrait, int repere, int nombre, bool ici, std::function<void()> f, const juce::String& aide, int h = 28) {
        const juce::Rectangle<int> l (z.getX() + 6, y, z.getWidth() - 12, h);
        y += h;
        if (l.getBottom() <= dedans.getY() || l.getY() >= dedans.getBottom())
            return l;
        const bool survol = sous (l) && dedans.contains (getMouseXYRelative());
        if (ici)
        {
            g.setColour (couleurs::accent.withAlpha (0.22f));
            g.fillRoundedRectangle (l.toFloat().reduced (0.5f, 1.0f), 3.0f);
            g.setColour (couleurs::accent);
            g.drawRoundedRectangle (l.toFloat().reduced (0.5f, 1.0f), 3.0f, 1.0f);
        }
        const auto encre = ici || survol ? couleurs::text : couleurs::text.withAlpha (0.8f);
        const int x = l.getX() + 8 + retrait;
        if (repere >= 0)
            droz::reperes::dessinerRepere (g, juce::Rectangle<int> (x, l.getCentreY() - 7, 14, 14).toFloat(), (R) repere, repere == (int) R::etoile ? ambre : encre);
        texte (g, t, { x + (repere >= 0 ? 22 : 0), l.getY(), l.getRight() - 30 - x - (repere >= 0 ? 22 : 0), h }, 13.0f, encre);
        if (nombre >= 0)
            texte (g, juce::String (nombre), l.withTrimmedRight (8), 11.0f, couleurs::dim, juce::Justification::centredRight);
        zone (l.getIntersection (dedans), std::move (f), aide);
        return l;
    };
    ligne ("Favoris", 0, (int) R::etoile, nFavoris, genre == Genre::favoris, [this] { montrer (Genre::favoris); }, fr ("Tout ce qui porte l'étoile."));
    ligne (fr (modeKits ? "Derniers chargés" : "Derniers joués"), 0, (int) R::horloge, r.derniers.size(), genre == Genre::derniers, [this] { montrer (Genre::derniers); }, fr ("Les vingt derniers, le plus récent d'abord."));
    ligne (fr (modeKits ? "Mes kits" : "Mes patterns"), 0, (int) R::dossier, nMiens, genre == Genre::miens, [this] { montrer (Genre::miens); }, fr ("Ce que tu as rangé ou copié."));
    for (const auto& d : r.dossiers)
    {
        const auto l = ligne (d, 18, (int) R::dossier, parDossier[d], genre == Genre::dossier && quoi == d, [this, d] { montrer (Genre::dossier, d); }, fr ("Glisse une carte ici pour la ranger. Clic droit : renommer ou retirer le dossier."));
        rectsDossiers.push_back ({ l.getIntersection (dedans), d });
        if (enMain && visee == d)
        {
            g.setColour (couleurs::variation);
            g.drawRoundedRectangle (l.toFloat().reduced (1.0f), 3.0f, 1.5f);
        }
    }
    ligne (fr ("+ nouveau dossier"), 18, -1, -1, false, [this, y] {
        demander ({ zGauche().getX() + 24, juce::jlimit (haut, getHeight() - 40, y - 4), 180, 26 }, {}, [this] (const juce::String& t) {
            if (t.trim().isEmpty())
                return;
            rangement().changer ([&] (Rangement& q) { q.dossiers.addIfNotAlreadyThere (t.trim()); });
            repaint();
        });
    }, fr ("Un dossier à toi, pour un set ou une idée."), 24);
    y += 8;
    g.setColour (couleurs::dim);
    g.setFont (droz::ui::caps (9.0f));
    g.drawText ("STYLES", z.getX() + 14, y, 100, 20, juce::Justification::centredLeft);
    y += 22;
    if (modeKits)
        ligne ("Tous", 0, -1, (int) toutes.size() - nMasques, genre == Genre::tout, [this] { montrer (Genre::tout); }, {}, 26);
    for (const auto& [famille, groupes] : familles)
    {
        const bool seul = groupes.size() < 2, ouverte = ! seul && ouvertes.count (famille) != 0;
        int n = 0;
        for (const auto& q : groupes)
            n += parGroupe[q];
        ligne ((seul ? juce::String() : fr (ouverte ? "▾ " : "▸ ")) + famille, 0, -1, n, genre == Genre::famille && quoi == famille, [this, famille = famille, ouverte, seul] {
            if (! seul)
            {
                if (ouverte && genre == Genre::famille && quoi == famille)
                    ouvertes.erase (famille);
                else
                    ouvertes.insert (famille);
            }
            montrer (Genre::famille, famille);
        }, {}, 26);
        if (ouverte)
            for (const auto& q : groupes)
                ligne (q, 20, -1, parGroupe[q], genre == Genre::groupe && quoi == q, [this, q] { montrer (Genre::groupe, q); }, {}, 24);
    }
    const int total = y + debut - dedans.getY();
    juce::MessageManager::callAsync ([moi = juce::Component::SafePointer<Cartes> (this), total, h = dedans.getHeight()] {
        if (moi == nullptr)
            return;
        moi->barreGauche.setRangeLimits (0.0, juce::jmax (total, h));
        moi->barreGauche.setCurrentRange (moi->barreGauche.getCurrentRangeStart(), h);
    });
    g.restoreState();
    g.saveState();
    const juce::Rectangle<int> bas (z.getX() + 6, z.getBottom() - 34, z.getWidth() - 12, 28);
    const bool ici = genre == Genre::masques;
    if (ici)
    {
        g.setColour (couleurs::accent.withAlpha (0.22f));
        g.fillRoundedRectangle (bas.toFloat(), 3.0f);
    }
    texte (g, fr ("Masqués"), bas.withTrimmedLeft (8), 13.0f, ici || sous (bas) ? couleurs::text : couleurs::dim);
    texte (g, juce::String (nMasques), bas.withTrimmedRight (8), 11.0f, couleurs::dim, juce::Justification::centredRight);
    zone (bas, [this] { montrer (Genre::masques); }, fr ("Ce que tu as masqué. Rien n'est perdu : remets-le, ou supprime pour de bon ce qui est à toi."));
}

void Cartes::peindreDessin (juce::Graphics& g, juce::Rectangle<float> r, const Carte& q)
{
    if (! modeKits)
        return miniature (q).dessiner (g, r);
    if (q.kit == nullptr)
        return texte (g, fr ("ton kit"), r.toNearestInt(), 12.0f, couleurs::dim, juce::Justification::centred);
    // un kit : l'onde de son kick, de sa snare, de son hat et d'une percussion
    static constexpr int pistes[] = { 0, 2, 4, 10 }, couleur[] = { 0, 1, 2, 4 };
    const float h = r.getHeight() / 4.0f;
    for (int i = 0; i < 4; ++i)
        if (const char* id = q.kit->sons[pistes[i]])
        {
            if (! c.ondeConnue (id))
            {
                if (budget < 9) // un son se calcule : deux par image suffisent
                {
                    manque = true;
                    continue;
                }
                --budget;
            }
            dessinerOnde (g, r.withY (r.getY() + (float) i * h).withHeight (h).reduced (0.0f, 1.5f), c.ondeSon (id), droz::reperes::son (couleur[i]));
        }
}

void Cartes::peindreCartes (juce::Graphics& g)
{
    const auto z = zCentre();
    const int debut = (int) barre.getCurrentRangeStart();
    const auto enCours = modeKits ? juce::String() : cleEnCours();
    const auto souris = getMouseXYRelative();
    int y = z.getY() - debut;
    {
        juce::Graphics::ScopedSaveState etat (g);
        g.reduceClipRegion (z);
        const int parLigne = juce::jmax (1, (z.getWidth() + ecartCarte) / (largeurCarte + ecartCarte));
        for (size_t i = 0; i < vues.size();)
        {
            const bool enOrdre = genre == Genre::derniers && recherche.isEmpty();
            const auto groupe = enOrdre ? fr ("Du plus récent au plus ancien") : vues[i].groupe;
            size_t fin = i;
            while (fin < vues.size() && (enOrdre || vues[fin].groupe == groupe))
                ++fin;
            const bool plie = plies.count (groupe) != 0;
            const juce::Rectangle<int> t (z.getX(), y, z.getWidth(), 28);
            if (t.intersects (z))
            {
                g.setColour (sous (t) ? couleurs::text : couleurs::text.withAlpha (0.85f));
                g.setFont (droz::ui::caps (10.5f));
                g.drawText (fr (plie ? "▸ " : "▾ ") + droz::ui::upper (groupe), t.withTrimmedBottom (4), juce::Justification::centredLeft);
                const int n = (int) (fin - i), sur = enOrdre ? n : totaux[groupe];
                texte (g, n == sur ? juce::String (n) : juce::String (n) + " sur " + juce::String (sur), t.withTrimmedBottom (4), 12.0f, couleurs::dim, juce::Justification::centredRight);
                g.setColour (couleurs::line);
                g.fillRect (t.getX(), t.getBottom() - 4, t.getWidth(), 1);
                zone (t.getIntersection (z), [this, groupe] { if (! plies.insert (groupe).second) plies.erase (groupe); repaint(); }, fr ("Plier ou déplier ce style."));
            }
            y += 34;
            for (int k = 0; ! plie && i + (size_t) k < fin; ++k)
            {
                const auto& q = vues[i + (size_t) k];
                const juce::Rectangle<int> r (z.getX() + (k % parLigne) * (largeurCarte + ecartCarte), y + (k / parLigne) * (hauteurCarte + ecartCarte), largeurCarte, hauteurCarte);
                if (! r.intersects (z))
                    continue;
                const bool survol = sous (r) && z.contains (souris), prise = q.cle == choisie, jouee = q.cle == enCours;
                g.setColour (survol ? couleurs::panel.brighter (0.06f) : couleurs::panel);
                g.fillRoundedRectangle (r.toFloat(), droz::ui::metrics::corner);
                g.setColour (prise ? couleurs::accent : survol ? couleurs::dim : couleurs::line);
                g.drawRoundedRectangle (r.toFloat().reduced (0.5f), droz::ui::metrics::corner, prise ? 1.8f : 1.0f);
                // poignee, nom, etoile
                g.setColour (couleurs::dim.withAlpha (survol ? 1.0f : 0.5f));
                for (int p = 0; p < 6; ++p)
                    g.fillEllipse ((float) r.getX() + 9.0f + (float) (p % 2) * 4.0f, (float) r.getY() + 9.0f + (float) (p / 2) * 4.0f, 2.0f, 2.0f);
                texte (g, q.nom, { r.getX() + 24, r.getY() + 4, r.getWidth() - 24 - 28, 20 }, 13.0f, jouee ? couleurs::accent : couleurs::text);
                peindreDessin (g, juce::Rectangle<int> (r.getX() + 9, r.getY() + 28, r.getWidth() - 18, 60).toFloat(), q);
                // energie
                for (int e = 0; e < 5; ++e)
                {
                    g.setColour (e < q.energie ? ambre : couleurs::line);
                    const float h = 3.0f + 2.0f * (float) e;
                    g.fillRect ((float) r.getX() + 10.0f + (float) e * 6.0f, (float) r.getBottom() - 9.0f - h, 4.0f, h);
                }
                const auto carteVisible = r.getIntersection (z);
                zone (carteVisible, {}, q.nom + (modeKits ? juce::String() : fr (" · ") + q.groupe) + fr (". Clic : l'aperçu. Double-clic : charger. Glisser sur un dossier : ranger. Clic droit : tout le reste."));
                rectsCartes.push_back ({ carteVisible, q.cle });
                const juce::Rectangle<int> et (r.getRight() - 26, r.getY() + 4, 20, 20);
                const bool oui = aime (q);
                droz::reperes::dessinerRepere (g, et.toFloat().withSizeKeepingCentre (14.0f, 14.0f), R::etoile, oui ? ambre : sous (et) ? couleurs::text : couleurs::line.brighter (0.3f));
                if (et.intersects (z))
                    zone (et, [this, cle = q.cle, nom = q.nom] { c.aimer (cle, nom); filtrer(); }, fr ("Favori."));
                const juce::Rectangle<int> pied (r.getX() + 46, r.getBottom() - 24, r.getWidth() - 46 - 8, 18);
                if (! survol)
                    texte (g, jouee ? fr ("joué en ce moment") : q.detail, pied, 11.0f, couleurs::dim);
                else
                {
                    struct A { const char* t; const char* aide; std::function<void()> f; };
                    const bool cachee = genre == Genre::masques;
                    const auto carte = q;
                    const A as[] = { { "Nom", "Renommer cette carte.", [this, carte, r] { demander ({ r.getX() + 6, r.getY() + 3, r.getWidth() - 12, 24 }, carte.nom, [this, cle = carte.cle] (const juce::String& t) { renommer (cle, t); }); } },
                                     { "Copier", "En faire une copie à toi, que tu peux changer.", [this, carte] { dupliquer (carte); } },
                                     { cachee ? "Remettre" : "Masquer", cachee ? "La remettre à sa place." : "La retirer de la bibliothèque. Elle reste dans Masqués.", [this, carte, cachee] { masquer (carte.cle, ! cachee); } } };
                    int x = pied.getRight();
                    for (int k2 = 2; k2 >= 0; --k2)
                    {
                        const int l = juce::GlyphArrangement::getStringWidthInt (droz::ui::body (11.0f), as[k2].t) + 10;
                        const juce::Rectangle<int> b (x - l, pied.getY(), l, 18);
                        x -= l;
                        texte (g, as[k2].t, b, 11.0f, sous (b) ? couleurs::accent : couleurs::text, juce::Justification::centred);
                        if (b.intersects (z))
                            zone (b, as[k2].f, fr (as[k2].aide));
                    }
                }
            }
            const int n = (int) (fin - i);
            y += plie ? 0 : ((n + parLigne - 1) / parLigne) * (hauteurCarte + ecartCarte) + 10;
            i = fin;
        }
        if (vues.empty())
        {
            static constexpr const char* rien[] = { "Rien ici avec ces filtres.", "Aucun favori pour l'instant : l'étoile d'une carte la met ici.", "Rien de joué depuis la bibliothèque pour l'instant.",
                                                    "Rien à toi pour l'instant : « Ranger » en haut garde ce qui joue.", "Dossier vide : glisse une carte dessus.", "", "", "Rien de masqué." };
            const bool filtre = energies != 0 || seulFavoris || ! recherche.isEmpty();
            const auto t = fr (filtre ? rien[0] : rien[(size_t) genre]);
            texte (g, t.isEmpty() ? fr (rien[0]) : t, z.withHeight (120), 14.0f, couleurs::dim, juce::Justification::centred);
        }
    }
    const int total = y + debut - z.getY();
    juce::MessageManager::callAsync ([moi = juce::Component::SafePointer<Cartes> (this), total, h = z.getHeight()] {
        if (moi == nullptr)
            return;
        moi->barre.setRangeLimits (0.0, juce::jmax (total, h));
        moi->barre.setCurrentRange (moi->barre.getCurrentRangeStart(), h);
    });
}

void Cartes::peindreDroite (juce::Graphics& g)
{
    const auto z = zDroite();
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (z.toFloat(), droz::ui::metrics::corner);
    const auto* trouvee = trouver (choisie);
    if (trouvee == nullptr)
        return texte (g, fr (modeKits ? "Choisis un kit pour le voir ici." : "Choisis un pattern pour le voir ici."), z.withHeight (120), 13.0f, couleurs::dim, juce::Justification::centred);
    const Carte q = *trouvee;
    auto r = z.reduced (14, 10);
    const int x = r.getX(), w = r.getWidth();
    int y = r.getY();
    texte (g, q.nom, { x, y, w - 30, 28 }, 18.0f, couleurs::text);
    const juce::Rectangle<int> et (x + w - 24, y + 2, 24, 24);
    droz::reperes::dessinerRepere (g, et.toFloat().withSizeKeepingCentre (17.0f, 17.0f), R::etoile, aime (q) ? ambre : sous (et) ? couleurs::text : couleurs::line.brighter (0.3f));
    zone (et, [this, q] { c.aimer (q.cle, q.nom); filtrer(); }, fr ("Favori."));
    y += 28;
    juce::String sousTitre = q.groupe + fr (" · intensité ") + juce::String (q.energie);
    if (! modeKits && q.style >= 0)
        if (const auto u = ddsui::tempoUsuel (q.style); u.first > 0)
            sousTitre << fr (" · ") << juce::String (u.first) << "-" << juce::String (u.second) << " BPM";
    texte (g, sousTitre, { x, y, w, 18 }, 12.0f, couleurs::dim);
    y += 26;
    // l'apercu, piste par piste (huit au plus)
    int lignes = 0;
    auto& seq = *c.p.seq;
    if (modeKits)
    {
        for (int i = 0; q.kit != nullptr && i < nbPistes && lignes < 9; ++i)
            if (const char* id = q.kit->sons[i])
                if (const auto* s = usine::trouverSon (id))
                {
                    const auto col = droz::reperes::son (droz::kit::groupeParDefaut (usine::roleSon (i, s)));
                    texte (g, fr (s->nom), { x, y + lignes * 22, 96, 22 }, 12.0f, col);
                    if (c.ondeConnue (id) || budget >= 9)
                    {
                        budget -= c.ondeConnue (id) ? 0 : 1;
                        dessinerOnde (g, juce::Rectangle<int> (x + 102, y + lignes * 22 + 2, w - 102, 18).toFloat(), c.ondeSon (id), col);
                    }
                    else
                        manque = true;
                    ++lignes;
                }
        if (q.kit == nullptr)
            texte (g, fr ("Un kit à toi : charge-le pour l'entendre."), { x, y, w, 22 }, 12.0f, couleurs::dim);
    }
    else
    {
        const auto k = phrase (q);
        const int N = juce::jlimit (2, dds::maxPas, k.pas);
        const float lp = (float) (w - 86) / (float) N;
        for (int v = 0; v < dds::maxPistes && lignes < 9; ++v)
        {
            if ((k.pistes >> v & 1u) == 0 || std::none_of (k.a[v], k.a[v] + N, [] (const dds::Pas& a) { return a.on; }))
                continue;
            const auto col = droz::reperes::son (seq.kitPerso.groupes[juce::jlimit (0, droz::kit::maxGroupes - 1, seq.groupeDe (v))].couleur);
            const bool gardee = roles.tout() || (k.role[v] > 0 && (roles.masque() >> (k.role[v] - 1) & 1u) != 0);
            texte (g, seq.nomPiste (v), { x, y + lignes * 22, 82, 22 }, 12.0f, col.withMultipliedAlpha (gardee ? 1.0f : 0.35f));
            for (int s = 0; s < N; ++s)
            {
                const auto& a = k.a[v][s];
                g.setColour (a.on ? col.withMultipliedAlpha ((gardee ? 1.0f : 0.3f) * (0.4f + 0.6f * (float) a.vel / 127.0f)) : juce::Colour ((s / dds::pasParTemps (N)) % 2 == 0 ? 0xff30363c : 0xff292e33));
                g.fillRoundedRectangle (juce::Rectangle<float> ((float) x + 86.0f + (float) s * lp, (float) (y + lignes * 22) + 2.0f, lp, 18.0f).reduced (0.8f, 0.0f), 1.0f);
            }
            ++lignes;
        }
    }
    y += juce::jmax (6, lignes) * 22 + 12;
    const bool arrete = ! seq.hostPlaying.load();
    if (modeKits)
        bouton (g, { x, y, w, 34 }, "Charger", true, [this, q] { charger (q); }, fr ("En lecture, il arrive à la bascule. À l'arrêt, tout de suite, et il joue deux mesures."));
    else
    {
        const int m = (w - 8) / 2;
        bouton (g, { x, y, m, 34 }, apercu.joue() ? "Stop" : fr ("Écouter"), false, [this, q, arrete] {
            if (arrete)
                ecouter (q);
            else
                c.dire (fr ("Écouter marche à l'arrêt. En lecture, Charger le fait entendre à la bascule, et Avant (page Live) revient."));
        }, fr ("À l'arrêt : deux mesures avec les sons du moment, sans rien changer."), apercu.joue() ? -1 : (int) R::ecouter);
        bouton (g, { x + m + 8, y, m, 34 }, "Charger", true, [this, q] { charger (q); }, fr ("En lecture, il arrive à la bascule. À l'arrêt, tout de suite."));
    }
    y += 48;
    if (! modeKits)
    {
        texte (g, fr ("Ne prendre que"), { x, y, w, 18 }, 12.0f, couleurs::dim);
        y += 22;
        zRoles = { x, y, w, 38 }; // pose au tic suivant : rien ne bouge pendant un dessin
        y += 48;
    }
    texte (g, fr ("Arrive à"), { x, y, w, 18 }, 12.0f, couleurs::dim);
    y += 22;
    if (auto* b = seq.apvts.getParameter ("bascule"))
    {
        static constexpr const char* noms[] = { "Temps", "Mesure", "Séquence", "Cosmo" };
        const int actuel = juce::roundToInt (b->convertFrom0to1 (b->getValue())), l = (w - 3 * 6) / 4;
        for (int i = 0; i < 4; ++i)
            bouton (g, { x + i * (l + 6), y, l, 28 }, fr (noms[i]), actuel == i, [b, i] {
                b->beginChangeGesture();
                b->setValueNotifyingHost (b->convertTo0to1 ((float) i));
                b->endChangeGesture();
            }, fr ("Quand il entre, en lecture. Le même réglage que pour les mémoires."));
    }
    y += 42;
    g.setColour (couleurs::line);
    g.fillRect (x, y, w, 1);
    y += 8;
    const auto action = [&] (const juce::String& t, std::function<void()> f, const juce::String& aide, int repere = -1) {
        const juce::Rectangle<int> l (x, y, w, 28);
        const auto encre = sous (l) ? couleurs::accent : couleurs::text;
        if (repere >= 0)
            droz::reperes::dessinerRepere (g, juce::Rectangle<int> (x + 2, l.getCentreY() - 7, 14, 14).toFloat(), (R) repere, encre);
        texte (g, t, l.withTrimmedLeft (repere >= 0 ? 26 : 0), 13.0f, encre);
        zone (l, std::move (f), aide);
        y += 28;
    };
    const bool cachee = rangement().masques.count (q.cle) != 0;
    action ("Renommer", [this, q, x, w, z] { demander ({ x, z.getY() + 8, w - 30, 28 }, q.nom, [this, cle = q.cle] (const juce::String& t) { renommer (cle, t); }); }, {});
    action (fr (modeKits ? "Dupliquer dans Mes kits" : "Dupliquer dans Mes patterns"), [this, q] { dupliquer (q); }, fr ("Une copie à toi."));
    action (fr ("Déplacer vers un dossier"), [this, q] { menuDossier (q.cle); }, fr ("Ou glisse sa carte sur le dossier."), -1);
    action (fr (cachee ? "Remettre dans la bibliothèque" : "Masquer"), [this, q, cachee] { masquer (q.cle, ! cachee); }, fr ("Une carte masquée reste dans Masqués, en bas à gauche."));
    if (cachee && q.preset != nullptr)
        action ("Supprimer pour de bon", [this, q] { supprimer (q); }, fr ("Efface le fichier. On ne peut pas revenir en arrière."));
    if (modeKits || q.style < 0)
        return;
    y += 6;
    g.setColour (couleurs::line);
    g.fillRect (x, y, w, 1);
    y += 8;
    // Du meme genre : les deux de ce style qui lui ressemblent le plus
    const auto& ici = miniature (q);
    std::vector<std::pair<int, const Carte*>> proches;
    for (const auto& a : toutes)
        if (a.style == q.style && a.cle != q.cle && rangement().masques.count (a.cle) == 0)
        {
            const auto& m = miniature (a);
            int d = std::abs (a.energie - q.energie);
            for (int l = 0; l < 4; ++l)
                for (int s = 0; s < 32; ++s)
                    d += (m.force[l][s] != 0) != (ici.force[l][s] != 0) ? 2 : 0;
            if (! m.vide())
                proches.push_back ({ d, &a });
        }
    std::stable_sort (proches.begin(), proches.end(), [] (const auto& a, const auto& b) { return a.first < b.first; });
    texte (g, fr ("Du même genre"), { x, y, w, 18 }, 12.0f, couleurs::dim);
    y += 22;
    const int l = (w - 8) / 2;
    for (size_t i = 0; i < std::min<size_t> (2, proches.size()); ++i)
    {
        const auto& a = *proches[i].second;
        const juce::Rectangle<int> b (x + (int) i * (l + 8), y, l, 72);
        g.setColour (sous (b) ? couleurs::dim : couleurs::line);
        g.drawRoundedRectangle (b.toFloat().reduced (0.5f), droz::ui::metrics::corner, 1.0f);
        texte (g, a.nom, b.withHeight (22).reduced (8, 0), 12.0f, couleurs::text);
        miniature (a).dessiner (g, b.withTrimmedTop (22).reduced (8, 4).toFloat());
        zone (b, [this, cle = a.cle] { choisir (cle); }, fr ("Le voir ici."));
    }
    y += 82;
    if (y + 32 <= z.getBottom() - 4)
        bouton (g, { x, y, w, 32 }, fr ("Douze autres idées de ce style"), false, [this, s = q.style, groupe = ddsui::nomsStyles()[q.style]] {
            plus[s] += nbIdees;
            relire();
            montrer (Genre::groupe, groupe);
            barre.setCurrentRangeStart (1.0e6);
        }, fr ("Elles s'ajoutent à la suite. Étoile, dossier ou nom : elles restent. Sinon elles repartent à la fermeture du plugin."));
}

void Cartes::paintOverChildren (juce::Graphics& g)
{
    droz::reperes::dessinerRepere (g, juce::Rectangle<int> (recherche.getX() + 8, recherche.getY() + 8, 14, 14).toFloat(), R::recherche, couleurs::dim);
    if (! enMain)
        return;
    const auto* q = trouver (tenue);
    if (q == nullptr)
        return;
    const auto p = getMouseXYRelative();
    const juce::Rectangle<int> r (p.x + 8, p.y + 8, 150, 68);
    g.setColour (couleurs::panel);
    g.fillRoundedRectangle (r.toFloat(), droz::ui::metrics::corner);
    g.setColour (couleurs::variation);
    g.drawRoundedRectangle (r.toFloat().reduced (0.5f), droz::ui::metrics::corner, 1.6f);
    texte (g, q->nom, r.withHeight (22).reduced (8, 0), 12.0f, couleurs::text);
    budget = juce::jmax (budget, 1);
    peindreDessin (g, r.withTrimmedTop (22).reduced (8, 5).toFloat(), *q);
}

void Cartes::resized()
{
    recherche.setBounds (xCentre + 8, 12, 250, 30);
    const auto z = zCentre(), q = zGauche();
    barre.setBounds (z.getRight() + 3, z.getY(), 9, z.getHeight());
    barreGauche.setBounds (q.getRight() + 2, q.getY(), 7, q.getHeight() - 40);
    roles.setVisible (! modeKits);
}

//==============================================================================
void Cartes::mouseDown (const juce::MouseEvent& e)
{
    champ = nullptr;
    tenue.clear();
    enMain = false;
    if (e.originalComponent == this)
        grabKeyboardFocus();
    for (const auto& [r, cle] : rectsCartes)
        if (r.contains (e.getPosition()))
            tenue = cle;
}

void Cartes::mouseDrag (const juce::MouseEvent& e)
{
    if (tenue.isEmpty() || (! enMain && e.getDistanceFromDragStart() < 8))
        return;
    enMain = true;
    visee.clear();
    for (const auto& [r, d] : rectsDossiers)
        if (r.contains (e.getPosition()))
            visee = d;
    repaint();
}

void Cartes::mouseUp (const juce::MouseEvent& e)
{
    if (std::exchange (enMain, false))
    {
        if (visee.isNotEmpty())
        {
            deplacer (tenue, visee);
            c.dire (fr ("Rangé dans ") + visee + ".");
        }
        visee.clear();
        return repaint();
    }
    const auto p = e.getPosition();
    if (e.mods.isPopupMenu())
    {
        for (const auto& [r, cle] : rectsCartes)
            if (r.contains (p))
                return menuCarte (cle);
        for (const auto& [r, d] : rectsDossiers)
            if (r.contains (p))
            {
                juce::PopupMenu m;
                m.addItem (1, "Renommer");
                m.addItem (2, fr ("Retirer le dossier (les cartes restent)"));
                m.setLookAndFeel (&getLookAndFeel());
                m.showMenuAsync (juce::PopupMenu::Options().withMousePosition(), [moi = juce::Component::SafePointer<Cartes> (this), d = d, r = r] (int k) {
                    if (moi == nullptr || k == 0)
                        return;
                    const auto poser = [moi, d] (const juce::String& t) {
                        moi->rangement().changer ([&] (Rangement& q) {
                            if (const int i = q.dossiers.indexOf (d); i >= 0)
                            {
                                if (t.isEmpty() || q.dossiers.contains (t))
                                    q.dossiers.remove (i);
                                else
                                    q.dossiers.set (i, t);
                            }
                            for (auto it = q.dans.begin(); it != q.dans.end();)
                                if (it->second != d)
                                    ++it;
                                else if (t.isEmpty())
                                    it = q.dans.erase (it);
                                else
                                    (it++)->second = t;
                        });
                        if (moi->genre == Genre::dossier && moi->quoi == d)
                            moi->montrer (t.isEmpty() ? Genre::miens : Genre::dossier, t);
                        else
                            moi->filtrer();
                    };
                    if (k == 2)
                        poser ({});
                    else
                        moi->demander (r, d, [poser, d] (const juce::String& t) { if (t.trim().isNotEmpty() && t.trim() != d) poser (t.trim()); });
                });
                return;
            }
        return;
    }
    for (auto i = zones.rbegin(); i != zones.rend(); ++i)
        if (i->r.contains (p))
        {
            if (i->f)
            {
                const auto f = i->f; // la zone peut disparaitre pendant l'appel
                f();
            }
            else if (tenue.isNotEmpty())
                choisie = tenue;
            return repaint();
        }
}

void Cartes::mouseDoubleClick (const juce::MouseEvent& e)
{
    // sur la carte elle-meme, pas sur son etoile ni ses mots
    for (auto i = zones.rbegin(); i != zones.rend(); ++i)
        if (i->r.contains (e.getPosition()))
        {
            if (! i->f)
                for (const auto& [r, cle] : rectsCartes)
                    if (r.contains (e.getPosition()))
                        if (const auto* q = trouver (cle))
                        {
                            charger (*q);
                            return fermer();
                        }
            return;
        }
}

void Cartes::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& d)
{
    auto& b = zGauche().contains (e.getPosition()) ? barreGauche : barre;
    b.setCurrentRangeStart (b.getCurrentRangeStart() - (double) d.deltaY * 400.0);
}

bool Cartes::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::escapeKey)
    {
        fermer();
        return true;
    }
    if (k == juce::KeyPress::returnKey)
    {
        if (const auto* q = trouver (choisie))
            charger (*q);
        return true;
    }
    const int pas = k.isKeyCode (juce::KeyPress::rightKey) ? 1 : k.isKeyCode (juce::KeyPress::leftKey) ? -1 : 0;
    if (pas == 0 || vues.empty())
        return false;
    int i = pas > 0 ? -1 : (int) vues.size();
    for (int j = 0; j < (int) vues.size(); ++j)
        if (vues[(size_t) j].cle == choisie)
            i = j;
    choisir (vues[(size_t) juce::jlimit (0, (int) vues.size() - 1, i + pas)].cle);
    return true;
}

juce::String Cartes::getTooltip()
{
    const auto p = getMouseXYRelative();
    for (auto i = zones.rbegin(); i != zones.rend(); ++i)
        if (i->r.contains (p))
            return i->aide;
    return {};
}

void Cartes::tic()
{
    if (c.p.dossiers->version.load() != versionFavoris)
        filtrer();
    roles.setBounds (zRoles);
    static constexpr int lent = 10;
    if (manque || apercu.joue() || ++compteur % lent == 0)
        repaint();
}
} // namespace ddm::ui
