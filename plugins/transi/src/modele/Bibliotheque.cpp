#include "Bibliotheque.h"

namespace transi
{
// ---------------------------------------------------------------- presets d'automation
namespace
{
struct Pt { float p, x, t = 0; };
Courbe tracer (int id, std::initializer_list<Pt> q)
{
    Courbe c;
    for (const auto& k : q)
        c.push_back ({ k.p, norme (id, k.x), k.t });
    return c;
}
struct Trace { int id; std::initializer_list<Pt> q; };
Automation automation (const char* nom, std::initializer_list<Trace> traces)
{
    Automation a { juce::String::fromUTF8 (nom), {} };
    for (const auto& t : traces)
        a.courbes.push_back ({ t.id, tracer (t.id, t.q) });
    return a;
}
} // namespace

const std::vector<Automation>& automationsUsine()
{
    // en unites vraies : dB, Hz, demi-tons, ms, %
    static const std::vector<Automation> n {
        automation ("Montée classique", { { vol, { { -1, -36, .2f }, { 0, 0 }, { 0, -60 }, { 1, -60 } } }, { f_lp, { { -1, 250, .3f }, { 0, 18000 }, { 1, 18000 } } },
                                          { pitch, { { -1, 0, .3f }, { 0, 12 }, { 1, 12 } } }, { r_mix, { { -1, 10 }, { 0, 45 }, { 1, 45 } } } }),
        automation ("Chute classique", { { vol, { { -1, -60 }, { -.02f, -60 }, { 0, 0, -.2f }, { 1, -60 } } }, { f_lp, { { -1, 18000 }, { 0, 18000, -.35f }, { 1, 150 } } },
                                         { pitch, { { -1, 0 }, { 0, 0, -.2f }, { 1, -24 } } }, { r_mix, { { -1, 15 }, { 0, 15 }, { 1, 50 } } } }),
        automation ("Whoosh", { { vol, { { -1, -60, .25f }, { 0, 0, -.3f }, { 1, -60 } } }, { f_lp, { { -1, 250, .3f }, { 0, 14000, -.35f }, { 1, 250 } } }, { pan, { { -1, -60 }, { 0, 0 }, { 1, 60 } } } }),
        automation ("Coupure nette", { { vol, { { -1, -24, .25f }, { 0, 0 }, { 0, -60 }, { 1, -60 } } }, { f_hp, { { -1, 20, .4f }, { 0, 600 }, { 0, 20 }, { 1, 20 } } } }),
        automation ("Aspiration", { { vol, { { -1, -60, .7f }, { 0, 2 }, { 0, -60 }, { 1, -60 } } }, { f_lp, { { -1, 400, .6f }, { 0, 16000 }, { 0, 400 }, { 1, 400 } } },
                                    { pitch, { { -1, -12, .7f }, { 0, 7 }, { 0, 0 }, { 1, 0 } } } }),
        automation ("Sous l'eau", { { f_lp, { { -1, 18000, -.3f }, { -.4f, 400 }, { -.03f, 350 }, { 0, 18000 }, { 1, 18000 } } }, { f_res, { { -1, 5 }, { -.4f, 28 }, { 0, 5 }, { 1, 5 } } },
                                    { r_mix, { { -1, 8 }, { -.4f, 40 }, { 0, 10 }, { 1, 10 } } } }),
        automation ("Coupe-bas qui monte", { { f_hp, { { -1, 20, .3f }, { 0, 2500 }, { 0, 20 }, { 1, 20 } } }, { r_mix, { { -1, 5 }, { 0, 50 }, { 0, 10 }, { 1, 10 } } } }),
        [] {
            Automation a { "Hachage", {} }; // des coups de plus en plus serres
            Courbe c;
            const float bas = norme (vol, -60), haut = norme (vol, 0);
            for (const auto& [de, pas] : { std::pair { -1.0f, .125f }, { -.5f, .0625f }, { -.25f, .03125f } })
                for (float p = de; p < de / 2 - 1.0e-4f || (juce::exactlyEqual (de, -.25f) && p < -1.0e-4f); p += pas)
                    for (const Point& q : { Point { p, haut, 0 }, Point { p + pas * .5f, haut, 0 }, Point { p + pas * .5f, bas, 0 }, Point { p + pas, bas, 0 } })
                        c.push_back (q);
            c.push_back ({ 0, haut, -.2f });
            c.push_back ({ 1, bas, 0 });
            a.courbes.push_back ({ vol, c });
            return a;
        }(),
        automation ("Plongeon", { { pitch, { { -1, 0 }, { -.25f, 0, .3f }, { 0, -36 }, { 0, 0 }, { 1, 0 } } }, { f_lp, { { -1, 18000 }, { -.25f, 18000, .2f }, { 0, 300 }, { 0, 18000 }, { 1, 18000 } } } }),
        automation ("Lointain vers proche", { { vol, { { -1, -30, .3f }, { 0, 0 }, { 1, 0 } } }, { f_lp, { { -1, 900, .3f }, { 0, 20000 }, { 1, 20000 } } },
                                              { r_mix, { { -1, 85, .2f }, { 0, 8 }, { 1, 8 } } }, { r_size, { { -1, 95 }, { 0, 40 }, { 1, 40 } } } }),
    };
    return n;
}

int appliquer (Lane& l, const Automation& a)
{
    int n = 0, montre = aucunId;
    const auto& possibles = reglagesDe (l.type);
    for (const auto& [de, courbe] : a.courbes)
    {
        const bool entree = l.type == Type::master && de == vol; // le master n'a pas de Volume : c'est son Entree
        const int id = entree ? (int) m_in : de;
        if (courbe.empty() || ! automatisable (id) || std::find (possibles.begin(), possibles.end(), id) == possibles.end())
            continue;
        const auto z = (size_t) id;
        l.liens[z] = {};
        l.tirees[z].clear();
        l.courbes[z] = courbe;
        if (entree)
            for (auto& q : l.courbes[z])
                q.y = norme (m_in, vraie (vol, q.y));
        if (const int f = fxDe (id); f >= 0)
            l.fx[(size_t) f] = true;
        montre = montre == aucunId ? id : montre;
        ++n;
    }
    if (montre != aucunId && ! l.automatise (l.act))
        l.act = montre;
    return n;
}

Automation automationsDe (const Etat& e, const Lane& l, const juce::String& nom)
{
    Automation a { nom, {} };
    for (int i : reglagesDe (l.type))
    {
        if (! automatisable (i) || ! l.automatise (i))
            continue;
        const auto z = (size_t) i;
        auto c = l.courbes[z];
        if (const auto& k = l.liens[z]; k.actif() && k.m < (int) e.maitresses.size())
        {
            c = e.maitresses[(size_t) k.m].pts;
            for (auto& q : c)
                q.y = k.a + (k.b - k.a) * q.y;
        }
        if (i == m_in) // reutilisable dans une lane
            for (auto& q : c)
                q.y = norme (vol, vraie (m_in, q.y));
        a.courbes.push_back ({ i == m_in ? (int) vol : i, c });
    }
    return a;
}

// ---------------------------------------------------------------- fichiers
juce::File Bibliotheque::racine()
{
    const auto force = juce::SystemStats::getEnvironmentVariable ("DROZ_DONNEES", {});
    return (force.isNotEmpty() ? juce::File (force) : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Droz")).getChildFile ("Transi");
}

juce::File Bibliotheque::dossierSamples()
{
    const auto t = racine().getChildFile ("dossier-samples.txt").loadFileAsString().trim();
    if (juce::File::isAbsolutePath (t) && juce::File (t).isDirectory())
        return juce::File (t);
    return racine().getChildFile ("Samples");
}
void Bibliotheque::choisirDossierSamples (const juce::File& d)
{
    racine().createDirectory();
    racine().getChildFile ("dossier-samples.txt").replaceWithText (d.getFullPathName());
}

juce::StringArray Bibliotheque::categories()
{
    auto c = categoriesPresets();
    c.add ("User");
    return c;
}

juce::String Bibliotheque::nomDeFichier (const juce::String& nom)
{
    juce::String propre;
    for (auto c = nom.trim().getCharPointer(); ! c.isEmpty(); ++c)
        if (*c >= 32 && *c != 127)
            propre << juce::String::charToString (*c == '#' ? (juce::juce_wchar) 0xe000 : *c); // un diese est permis partout, JUCE l'enlevait
    auto n = juce::File::createLegalFileName (propre).replaceCharacter ((juce::juce_wchar) 0xe000, '#').substring (0, 60).trim();
    while (n.endsWithChar ('.') || n.startsWithChar ('.')) // Windows refuse un point au bout, un point devant cache le fichier
        n = n.trimCharactersAtEnd (". ").trimCharactersAtStart (". ");
    static const juce::StringArray reserves { "CON", "PRN", "AUX", "NUL", "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9", "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9" };
    if (reserves.contains (n.upToFirstOccurrenceOf (".", false, false).trim(), true)) // noms interdits par Windows
        n = "_" + n;
    return n;
}

juce::File Bibliotheque::fichierPour (const juce::String& nom, const juce::String& categorie)
{
    const auto c = categories().contains (categorie) ? categorie : juce::String ("User");
    return dossierPresets().getChildFile (c).getChildFile (nomDeFichier (nom) + extPreset);
}
juce::File Bibliotheque::fichierAutomation (const juce::String& nom) { return dossierAutomations().getChildFile (nomDeFichier (nom) + extAutomation); }

static std::vector<juce::File> dans (const juce::File& dossier, const char* ext)
{
    std::vector<juce::File> v;
    for (const auto& f : dossier.findChildFiles (juce::File::findFiles, false, juce::String ("*") + ext))
        v.push_back (f);
    std::sort (v.begin(), v.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileName().compareNatural (b.getFileName()) < 0; });
    return v;
}

std::vector<Bibliotheque::Fiche> Bibliotheque::presets() const
{
    std::vector<Fiche> v;
    const auto& usine = presetsUsine();
    for (const auto& c : categories())
    {
        for (size_t i = 0; i < usine.size(); ++i)
            if (usine[i].categorie == c)
                v.push_back ({ usine[i].nom, c, (int) i, {} });
        for (const auto& f : dans (dossierPresets().getChildFile (c), extPreset))
            v.push_back ({ f.getFileNameWithoutExtension(), c, -1, f });
    }
    return v;
}

void Bibliotheque::relire()
{
    etoiles.clear();
    etoiles.addLines (racine().getChildFile ("etoiles.txt").loadFileAsString());
    etoiles.removeEmptyStrings();
}
void Bibliotheque::garder() const
{
    const auto f = racine().getChildFile ("etoiles.txt");
    if (f.getParentDirectory().createDirectory().wasOk())
        f.replaceWithText (etoiles.joinIntoString ("\n"));
}
void Bibliotheque::etoiler (const Fiche& f)
{
    relire(); // une autre fenetre du plugin a pu en ajouter
    if (const int i = etoiles.indexOf (f.cle()); i >= 0)
        etoiles.remove (i);
    else
        etoiles.add (f.cle());
    garder();
}

static bool ecrireArbre (const juce::File& f, const juce::ValueTree& t)
{
    const auto xml = t.createXml();
    return xml != nullptr && f.getParentDirectory().createDirectory().wasOk() && xml->writeTo (f);
}
static juce::ValueTree lireArbre (const juce::File& f, const char* type)
{
    if (! f.existsAsFile() || f.getSize() > 512 * 1024 * 1024)
        return {};
    const auto xml = juce::parseXML (f);
    return xml != nullptr && xml->hasTagName (type) ? juce::ValueTree::fromXml (*xml) : juce::ValueTree();
}

bool Bibliotheque::ecrirePreset (const juce::File& f, const Etat& e, const juce::String& nom, const juce::String& categorie, const Banque& banque)
{
    auto x = e;
    figerHauteur (x); // un preset se recharge avec le Pitch general a zero
    verrouillerPitchs (x, false); // le bouton est a la personne, pas au preset
    x.preset = nom;
    juce::ValueTree t ("PRESET");
    t.setProperty ("version_etat", 3, nullptr);
    t.setProperty ("nom", nom, nullptr);
    t.setProperty ("categorie", categorie, nullptr);
    t.appendChild (versArbre (x), nullptr);
    t.appendChild (banque.versArbre (sonsUtiles (x)), nullptr);
    return ecrireArbre (f, t);
}

bool Bibliotheque::lirePreset (const juce::File& f, Banque& banque, Etat& e)
{
    const auto t = lireArbre (f, "PRESET");
    Etat x;
    if (! t.isValid() || ! depuisArbre (t.getChildWithName ("TRANSI"), x))
        return false;
    banque.depuisArbre (t.getChildWithName ("SONS"));
    convertirSamples (x, banque.durees());
    convertirTon (x, [&banque] (const juce::String& id) { return banque.cleDe (id); });
    x.preset = f.getFileNameWithoutExtension();
    e = std::move (x);
    return true;
}

bool Bibliotheque::ouvrir (const Fiche& f, Banque& banque, Etat& e)
{
    if (f.usine < 0)
        return lirePreset (f.fichier, banque, e);
    e = preset (f.usine);
    return true;
}

juce::String Bibliotheque::deplacer (const Fiche& f, const juce::String& nom, const juce::String& categorie)
{
    if (f.usine >= 0 || nomDeFichier (nom).isEmpty())
        return juce::String::fromUTF8 ("Donne-lui un nom.");
    const auto cible = fichierPour (nom, categorie);
    if (cible.getFullPathName() == f.fichier.getFullPathName())
        return {};
    // sur un disque qui ne distingue pas les majuscules, changer la casse n'ecrase rien
    if (cible.exists() && cible != f.fichier)
        return juce::String::fromUTF8 ("Un preset porte déjà ce nom dans ") + categorie + ".";
    if (! cible.getParentDirectory().createDirectory().wasOk() || ! f.fichier.moveFileTo (cible))
        return juce::String::fromUTF8 ("Impossible d'écrire dans ") + cible.getParentDirectory().getFullPathName();
    if (auto t = lireArbre (cible, "PRESET"); t.isValid()) // envoye a quelqu'un, il arrive dans la bonne categorie
    {
        t.setProperty ("nom", cible.getFileNameWithoutExtension(), nullptr);
        t.setProperty ("categorie", cible.getParentDirectory().getFileName(), nullptr);
        ecrireArbre (cible, t);
    }
    relire();
    if (const int i = etoiles.indexOf (f.cle()); i >= 0)
    {
        etoiles.set (i, Fiche { cible.getFileNameWithoutExtension(), cible.getParentDirectory().getFileName(), -1, cible }.cle());
        garder();
    }
    return {};
}

juce::String Bibliotheque::supprimer (const Fiche& f)
{
    if (f.usine >= 0)
        return juce::String::fromUTF8 ("Un preset d'usine ne se supprime pas.");
    if (! f.fichier.moveToTrash())
        return juce::String::fromUTF8 ("Impossible de mettre ce fichier à la corbeille.");
    relire();
    etoiles.removeString (f.cle());
    garder();
    return {};
}

juce::File Bibliotheque::importer (const juce::File& f, juce::String& erreur)
{
    juce::File cible;
    if (f.hasFileExtension (extAutomation))
    {
        Automation a;
        if (lireAutomation (f, a))
            cible = fichierAutomation (f.getFileNameWithoutExtension());
    }
    else if (const auto t = lireArbre (f, "PRESET"); t.isValid() && t.getChildWithName ("TRANSI").isValid())
        cible = fichierPour (f.getFileNameWithoutExtension(), t["categorie"].toString());
    if (cible == juce::File())
    {
        erreur = juce::String::fromUTF8 ("Fichier illisible : ") + f.getFileName();
        return {};
    }
    if (cible == f)
        return f; // deja range
    if (cible.exists() && cible.hasIdenticalContentTo (f))
        return cible;
    cible = cible.getNonexistentSibling();
    if (cible.getParentDirectory().createDirectory().wasOk() && f.copyFileTo (cible))
        return cible;
    erreur = juce::String::fromUTF8 ("Impossible d'écrire dans ") + cible.getParentDirectory().getFullPathName();
    return {};
}

std::vector<juce::File> Bibliotheque::automationsPerso() { return dans (dossierAutomations(), extAutomation); }

bool Bibliotheque::ecrireAutomation (const juce::File& f, const Automation& a)
{
    juce::ValueTree t ("AUTOMATIONS");
    t.setProperty ("version_etat", 1, nullptr);
    t.setProperty ("nom", a.nom, nullptr);
    for (const auto& [id, c] : a.courbes)
    {
        juce::ValueTree q ("COURBE");
        q.setProperty ("id", reglage (id).cle, nullptr);
        q.setProperty ("pts", courbeVersTexte (c), nullptr);
        t.appendChild (q, nullptr);
    }
    return ecrireArbre (f, t);
}

bool Bibliotheque::lireAutomation (const juce::File& f, Automation& a)
{
    const auto t = lireArbre (f, "AUTOMATIONS");
    if (! t.isValid())
        return false;
    Automation x { f.getFileNameWithoutExtension(), {} };
    for (const auto& q : t)
    {
        const int id = idDepuisCle (q["id"].toString());
        auto c = courbeDepuisTexte (q["pts"].toString());
        if (id == aucunId || c.empty())
            continue; // un reglage inconnu : une version plus recente
        if (c.size() > 2000)
            c.resize (2000);
        auto borne = [] (float v, float mini, float maxi) { return std::isfinite (v) ? juce::jlimit (mini, maxi, v) : 0.0f; };
        for (auto& k : c)
            k = { borne (k.p, -1, 1), borne (k.y, 0, 1), borne (k.t, -1, 1) };
        std::stable_sort (c.begin(), c.end(), [] (const Point& u, const Point& v) { return u.p < v.p; });
        x.courbes.push_back ({ id, c });
    }
    if (x.courbes.empty())
        return false;
    a = std::move (x);
    return true;
}
} // namespace transi
