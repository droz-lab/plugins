#include "Dossiers.h"

#include "Styles.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace ddm
{
namespace
{
constexpr int magie = 0x44445832; // change avec le format de l'index : l'ancien est alors refait

/** Les mots d'un nom : coupes aux signes, aux chiffres et aux majuscules ("OpenHat_01" -> open, hat, 01). */
juce::StringArray mots (const juce::String& nom)
{
    juce::StringArray r;
    juce::String mot;
    juce::juce_wchar avant = 0;
    auto poser = [&] { if (mot.isNotEmpty()) r.add (mot.toLowerCase()); mot.clear(); };
    for (auto p = nom.getCharPointer(); ! p.isEmpty();)
    {
        const auto c = p.getAndAdvance();
        const bool lettre = juce::CharacterFunctions::isLetter (c), chiffre = juce::CharacterFunctions::isDigit (c);
        if (! lettre && ! chiffre)
            poser();
        else
        {
            const bool avantLettre = juce::CharacterFunctions::isLetter (avant);
            if (mot.isNotEmpty() && (lettre != avantLettre || (juce::CharacterFunctions::isUpperCase (c) && juce::CharacterFunctions::isLowerCase (avant))))
                poser();
            mot += c;
        }
        avant = c;
    }
    poser();
    return r;
}

/** Les sons d'usine les plus proches d'une empreinte. */
template <size_t N>
std::array<std::pair<float, const timbre::Place*>, N> voisins (const timbre::Empreinte& e)
{
    std::array<std::pair<float, const timbre::Place*>, N> v;
    v.fill ({ 1.0e9f, nullptr });
    for (const auto& p : timbre::carte())
        if (const std::pair<float, const timbre::Place*> q { timbre::distance (e, p.e), &p }; q.first < v.back().first)
        {
            v.back() = q;
            for (size_t i = N - 1; i > 0 && v[i].first < v[i - 1].first; --i)
                std::swap (v[i], v[i - 1]);
        }
    return v;
}

Machine familleALOreille (const timbre::Empreinte& e, bool percussion)
{
    std::array<float, nbMachines> voix {};
    for (const auto& [d, p] : voisins<7> (e))
    {
        if (p == nullptr)
            continue;
        auto m = p->son->machine;
        m = m == Machine::kickFantome ? Machine::kick : m;
        if (! percussion || m >= Machine::peau || m == Machine::grains)
            voix[(size_t) m] += 1.0f / (d + 1.0f);
    }
    const auto i = std::max_element (voix.begin(), voix.end());
    return *i > 0.0f ? (Machine) (i - voix.begin()) : Machine::peau;
}

void placer (Echantillon& s)
{
    float x = 0.0f, y = 0.0f, w = 0.0f;
    for (const auto& [d, p] : voisins<6> (s.e))
        if (p != nullptr)
        {
            const float q = 1.0f / std::pow (d + 0.3f, 4.0f);
            x += p->x * q;
            y += p->y * q;
            w += q;
        }
    s.x = w > 0.0f ? x / w : 0.5f;
    s.y = w > 0.0f ? y / w : 0.5f;
}

void lireStyles (Echantillon& s)
{
    s.styles = styles::lire (juce::File::createFileWithoutCheckingPath (s.racine).getFileName() + "/" + s.chemin.substring (s.racine.length()).upToLastOccurrenceOf (".", false, false));
    if (s.styles != 0 || s.famille == Machine::nb)
        return;
    float mieux = 1.0e9f;
    for (const auto& p : timbre::carte())
        if (const float d = timbre::distance (s.e, p.e); d < mieux)
            if (const auto st = styles::de (*p.son); st != 0)
            {
                mieux = d;
                s.styles = st;
            }
}

/** Change quand la carte d'usine change : les places gardees sont alors refaites. */
int signatureCarte()
{
    uint32_t h = 2166136261u;
    for (const auto& p : timbre::carte())
        for (const float v : { p.x, p.y })
            h = (h ^ (uint32_t) std::lround (v * 1000.0f)) * 16777619u;
    return (int) h;
}

bool dedans (const juce::String& chemin, const juce::String& racine) { return juce::File (chemin).isAChildOf (juce::File (racine)); }
} // namespace

const Dossiers::Vue* Dossiers::Liste::trouver (const juce::String& chemin) const noexcept
{
    const auto i = std::lower_bound (v.begin(), v.end(), chemin, [] (const Vue& a, const juce::String& b) { return a.s->chemin < b; });
    return i != v.end() && i->s->chemin == chemin ? &*i : nullptr;
}

Dossiers::Dossiers() : juce::Thread ("Droz Drum Machine : samples") {}
Dossiers::~Dossiers() { stopThread (-1); } // jamais de force : un fil tue garderait ses verrous dans l'hote

juce::File Dossiers::dossierDonnees()
{
    if (const char* t = std::getenv ("DROZ_DONNEES"); t != nullptr && *t != 0) // les tests
        return juce::File (juce::String::fromUTF8 (t)).getChildFile ("Drum Machine");
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Droz").getChildFile ("Drum Machine");
}

//==============================================================================
bool Dossiers::lireListe()
{
    const auto f = dossierDonnees().getChildFile ("dossiers.xml");
    const auto date = f.getLastModificationTime();
    std::unique_ptr<juce::XmlElement> x;
    if (f.existsAsFile())
    {
        juce::FileInputStream flux (f);
        if (! flux.openedOk())
            return false; // occupe : on garde ce qu'on a
        x = juce::parseXML (flux.readEntireStreamAsString());
        if (x == nullptr)
            f.copyFileTo (f.getSiblingFile ("dossiers.abime.xml"));
    }
    dateListe = date;
    racines.clear();
    caches.clear();
    aimes.clear();
    if (x != nullptr)
    {
        for (const auto* e : x->getChildWithTagNameIterator ("DOSSIER"))
            if (const auto c = e->getStringAttribute ("chemin"); juce::File::isAbsolutePath (c))
                racines.push_back (c);
        for (const auto* e : x->getChildWithTagNameIterator ("CACHE"))
            caches.insert (e->getStringAttribute ("cle"));
        for (const auto* e : x->getChildWithTagNameIterator ("FAVORI"))
            aimes.insert (e->getStringAttribute ("cle"));
    }
    return true;
}

void Dossiers::changer (const std::function<void()>& f)
{
    juce::InterProcessLock entreProcessus ("DrozDrumMachineDossiers");
    const bool seul = entreProcessus.enter (500);
    const juce::ScopedLock l (verrou);
    const auto fichier = dossierDonnees().getChildFile ("dossiers.xml");
    const bool ajour = fichier.getLastModificationTime() == dateListe || lireListe();
    f();
    if (ajour)
        ecrireListe();
    if (seul)
        entreProcessus.exit();
}

void Dossiers::ecrireListe()
{
    juce::XmlElement x ("SAMPLES");
    for (const auto& r : racines)
        x.createNewChildElement ("DOSSIER")->setAttribute ("chemin", r);
    for (const auto& c : caches)
        x.createNewChildElement ("CACHE")->setAttribute ("cle", c);
    for (const auto& c : aimes)
        x.createNewChildElement ("FAVORI")->setAttribute ("cle", c);
    const auto f = dossierDonnees().getChildFile ("dossiers.xml");
    f.getParentDirectory().createDirectory();
    x.writeTo (f); // par un fichier temporaire : jamais a moitie ecrit
    dateListe = f.getLastModificationTime();
}

void Dossiers::ouvrir()
{
    {
        const juce::ScopedLock l (verrou);
        if (ouvert && dossierDonnees().getChildFile ("dossiers.xml").getLastModificationTime() == dateListe)
            return;
        ouvert = lireListe();
        if (! ouvert)
            return; // on reessaiera a la prochaine ouverture
        if (racines.empty() && publiee->racines.empty())
            return;
    }
    ++version;
    relire();
}

void Dossiers::relire()
{
    demande = true;
    enCours = true;
    startThread (juce::Thread::Priority::low);
    notify();
}

std::shared_ptr<const Dossiers::Liste> Dossiers::liste() const
{
    const juce::ScopedLock l (verrou);
    return publiee;
}

Dossiers::Ajout Dossiers::ajouter (const juce::File& dossier)
{
    if (! dossier.isDirectory())
        return Ajout::refuse;
    ouvrir();
    const auto c = dossier.getFullPathName();
    bool deja = false;
    changer ([&] {
        for (const auto& r : racines)
            deja = deja || juce::File (r) == dossier || dedans (c, r);
        if (deja)
            return;
        std::erase_if (racines, [&c] (const juce::String& r) { return dedans (r, c); }); // le nouveau les contient
        racines.push_back (c);
        caches.erase (c);
    });
    if (deja)
        return Ajout::deja;
    ++version;
    relire();
    return Ajout::ok;
}

void Dossiers::retirer (const juce::String& racine)
{
    changer ([&] {
        std::erase (racines, racine);
        std::erase_if (caches, [&racine] (const juce::String& c) { return c == racine || c.startsWith (racine + "|"); });
    });
    ++version;
    relire();
}

bool Dossiers::visible (const juce::String& cle) const
{
    const juce::ScopedLock l (verrou);
    return caches.count (cle) == 0;
}

std::set<juce::String> Dossiers::favoris() const
{
    const juce::ScopedLock l (verrou);
    return aimes;
}

bool Dossiers::favori (const juce::String& cle) const
{
    const juce::ScopedLock l (verrou);
    return aimes.count (cle) != 0;
}

void Dossiers::aimer (const juce::String& cle, bool oui)
{
    ouvrir(); // sinon la premiere ecriture partirait d'une liste vide
    changer ([&] {
        if (oui)
            aimes.insert (cle);
        else
            aimes.erase (cle);
    });
    ++version;
}

Dossiers::Filtre Dossiers::filtre() const
{
    const juce::ScopedLock l (verrou);
    return { caches };
}

void Dossiers::montrer (const juce::String& cle, bool oui)
{
    changer ([&] {
        if (oui)
        {
            caches.erase (cle);
            const auto racine = cle.upToFirstOccurrenceOf ("|", false, false);
            if (racine != cle && caches.erase (racine) != 0) // ouvrir un sous-dossier d'un dossier cache : lui seul revient
                for (const auto& r : publiee->racines)
                    if (r.chemin == racine)
                        for (const auto& [nom, nb] : r.sous)
                            if (const auto autre = Echantillon::cleSous (racine, nom); autre != cle)
                                caches.insert (autre);
        }
        else
            caches.insert (cle);
    });
    ++version;
}

void Dossiers::seulement (const juce::String& cle)
{
    changer ([&] {
        caches.clear();
        if (cle.isNotEmpty())
        {
            if (cle != usine)
                caches.insert (usine);
            for (const auto& r : racines)
                if (cle != r && ! cle.startsWith (r + "|"))
                    caches.insert (r);
            for (const auto& r : publiee->racines)
                if (cle.startsWith (r.chemin + "|"))
                    for (const auto& [nom, nb] : r.sous)
                        if (const auto autre = Echantillon::cleSous (r.chemin, nom); autre != cle)
                            caches.insert (autre);
        }
    });
    ++version;
}

//==============================================================================
Machine Dossiers::familleDuNom (const juce::String& nom, bool& boucle)
{
    struct Mot { const char* m; Machine f; bool entier; }; // entier : le mot seul ; sinon il peut etre colle a d'autres
    static constexpr Mot table[] = {
        { "snare", Machine::snare, false }, { "sidestick", Machine::snareFantome, false }, { "rimshot", Machine::snareFantome, false }, { "rim", Machine::snareFantome, true },
        { "rims", Machine::snareFantome, true }, { "clap", Machine::clap, false }, { "snap", Machine::clap, true }, { "snaps", Machine::clap, true },
        { "hihat", Machine::hat, false }, { "hat", Machine::hat, true }, { "hats", Machine::hat, true }, { "openhat", Machine::hat, false }, { "closedhat", Machine::hat, false },
        { "hh", Machine::hat, true }, { "ohh", Machine::hat, true }, { "chh", Machine::hat, true }, { "charley", Machine::hat, false },
        { "shaker", Machine::grains, false }, { "cabasa", Machine::grains, false }, { "maraca", Machine::grains, false }, { "tamb", Machine::grains, false },
        { "crash", Machine::cymbale, false }, { "cymbal", Machine::cymbale, false }, { "ride", Machine::cymbale, true }, { "rides", Machine::cymbale, true }, { "splash", Machine::cymbale, true }, { "gong", Machine::cymbale, true },
        { "cowbell", Machine::lame, false }, { "bell", Machine::lame, true }, { "bells", Machine::lame, true }, { "clave", Machine::lame, false }, { "wood", Machine::lame, false },
        { "triangle", Machine::lame, true }, { "kalimba", Machine::lame, false }, { "marimba", Machine::lame, false },
        { "conga", Machine::peau, false }, { "bongo", Machine::peau, false }, { "djemb", Machine::peau, false }, { "tabla", Machine::peau, true }, { "taiko", Machine::peau, false },
        { "tom", Machine::peau, true }, { "toms", Machine::peau, true }, { "timbale", Machine::peau, false }, { "darbuka", Machine::peau, false },
        { "glitch", Machine::fm, false }, { "blip", Machine::fm, true }, { "zap", Machine::fm, true }, { "metal", Machine::tole, true }, { "anvil", Machine::tole, true },
        { "kick", Machine::kick, false }, { "bassdrum", Machine::kick, false }, { "bd", Machine::kick, true }, { "sd", Machine::snare, true }, { "snr", Machine::snare, true }, { "808", Machine::kick, true },
    };
    const auto m = mots (nom);
    for (const auto& q : m)
        if (q.contains ("loop") || q == "bpm" || q.startsWith ("boucle"))
            boucle = true;
    for (const auto& t : table)
        for (const auto& q : m)
            if (t.entier ? q == t.m : q.contains (t.m))
                return t.f;
    return Machine::nb;
}

EchantillonPtr Dossiers::analyser (const juce::File& f, const juce::String& racine, juce::AudioFormatManager& formats)
{
    auto s = std::make_shared<Echantillon>();
    s->chemin = f.getFullPathName();
    s->nom = f.getFileNameWithoutExtension();
    s->racine = racine;
    s->taille = f.getSize();
    s->date = f.getLastModificationTime().toMilliseconds();
    const auto relatif = f.getRelativePathFrom (juce::File (racine)).replaceCharacter ('\\', '/');
    s->sous = relatif.containsChar ('/') ? relatif.upToFirstOccurrenceOf ("/", false, false) : juce::String();
    s->finir();

    // Le nom du fichier d'abord, puis ses dossiers, du plus proche au plus lointain
    bool boucle = false, percussion = false;
    auto dit = familleDuNom (s->nom, boucle);
    auto parties = juce::StringArray::fromTokens (juce::File (racine).getFileName() + "/" + relatif, "/", {});
    parties.remove (parties.size() - 1);
    for (int i = parties.size(); --i >= 0;)
    {
        bool dossierDeBoucles = false;
        const auto d = familleDuNom (parties[i], dossierDeBoucles);
        boucle = boucle || (dossierDeBoucles && i > 0);
        if (dit == Machine::nb)
            dit = d;
    }
    for (const auto& q : mots (s->nom + "/" + relatif))
        percussion = percussion || q.startsWith ("perc");
    if (boucle)
        return s;

    const std::unique_ptr<juce::AudioFormatReader> lecteur (formats.createReaderFor (f));
    if (lecteur == nullptr || lecteur->sampleRate < 8000.0 || lecteur->sampleRate > 400000.0 || lecteur->lengthInSamples < 16 || lecteur->numChannels < 1)
        return nullptr;
    s->secondes = (float) ((double) lecteur->lengthInSamples / lecteur->sampleRate);
    if (s->secondes > secondesMax)
        return s;
    const int n = (int) std::min<juce::int64> (lecteur->lengthInSamples, (juce::int64) (2.0 * lecteur->sampleRate));
    juce::AudioBuffer<float> b (juce::jmin (2, (int) lecteur->numChannels), n);
    if (! lecteur->read (&b, 0, n, 0, true, true))
        return nullptr;
    std::vector<float> mono ((size_t) n);
    float crete = 0.0f;
    for (int i = 0; i < n; ++i)
    {
        float v = b.getSample (0, i);
        if (b.getNumChannels() > 1)
            v = 0.5f * (v + b.getSample (1, i));
        mono[(size_t) i] = std::isfinite (v) ? juce::jlimit (-8.0f, 8.0f, v) : 0.0f;
        crete = std::max (crete, std::abs (mono[(size_t) i]));
    }
    if (crete < 1.0e-4f)
        return s; // silence : laisse de cote
    size_t debut = 0;
    while (std::abs (mono[debut]) < crete * 0.01f)
        ++debut;
    mono.erase (mono.begin(), mono.begin() + (std::ptrdiff_t) debut);
    std::vector<float> a48 ((size_t) (timbre::secondes * 48000.0));
    const double pas = lecteur->sampleRate / 48000.0;
    for (size_t i = 0; i < a48.size(); ++i)
    {
        const double q = (double) i * pas;
        const auto k = (size_t) q;
        if (k + 1 >= mono.size())
            break;
        const auto w = (float) (q - (double) k);
        a48[i] = mono[k] + (mono[k + 1] - mono[k]) * w;
    }
    s->e = timbre::mesurerSon (a48.data(), a48.data(), (int) a48.size());
    const size_t vus = std::min (mono.size(), (size_t) (0.4 * lecteur->sampleRate));
    for (size_t c = 0; c < 48; ++c)
    {
        float bas = 0.0f, haut = 0.0f;
        for (size_t i = vus * c / 48; i < vus * (c + 1) / 48; ++i)
        {
            bas = std::min (bas, mono[i]);
            haut = std::max (haut, mono[i]);
        }
        s->onde[2 * c] = (int8_t) std::lround (127.0f * bas / crete);
        s->onde[2 * c + 1] = (int8_t) std::lround (127.0f * haut / crete);
    }
    s->famille = dit != Machine::nb ? dit : familleALOreille (s->e, percussion);
    placer (*s);
    lireStyles (*s);
    return s;
}

//==============================================================================
std::map<juce::String, EchantillonPtr> Dossiers::lireIndex() const
{
    std::map<juce::String, EchantillonPtr> r;
    juce::FileInputStream f (dossierDonnees().getChildFile ("samples.idx"));
    if (! f.openedOk())
        return r;
    juce::BufferedInputStream b (f, 1 << 16);
    if (b.readInt() != magie)
        return r;
    const bool memeCarte = b.readInt() == signatureCarte();
    const int n = b.readInt();
    for (int i = 0; i < n && i < 2 * nbMax && ! b.isExhausted() && ! threadShouldExit(); ++i)
    {
        auto s = std::make_shared<Echantillon>();
        s->chemin = b.readString();
        s->nom = b.readString();
        s->racine = b.readString();
        s->sous = b.readString();
        const int famille = b.readByte();
        s->secondes = b.readFloat();
        s->taille = b.readInt64();
        s->date = b.readInt64();
        const bool entier = b.read (s->e.data(), (int) s->e.size()) == (int) s->e.size() && b.read (s->onde.data(), (int) s->onde.size()) == (int) s->onde.size();
        s->x = b.readFloat();
        s->y = b.readFloat();
        if (! entier || b.readByte() != 77 || famille < 0 || famille > nbMachines || ! juce::File::isAbsolutePath (s->chemin))
            break; // fichier abime : le reste sera relu
        s->famille = (Machine) famille;
        s->finir();
        for (auto& v : s->e)
            v = std::min<uint8_t> (v, 63);
        if (! memeCarte || ! std::isfinite (s->x) || ! std::isfinite (s->y))
            placer (*s);
        lireStyles (*s);
        r[s->chemin] = s;
    }
    return r;
}

void Dossiers::ecrireIndex (const std::map<juce::String, EchantillonPtr>& connus)
{
    const auto cible = dossierDonnees().getChildFile ("samples.idx");
    cible.getParentDirectory().createDirectory();
    juce::TemporaryFile t (cible);
    {
        juce::FileOutputStream f (t.getFile(), 1 << 16);
        if (! f.openedOk())
            return;
        f.writeInt (magie);
        f.writeInt (signatureCarte());
        f.writeInt ((int) connus.size());
        for (const auto& [chemin, s] : connus)
        {
            for (const auto* c : { &s->chemin, &s->nom, &s->racine, &s->sous })
                f.writeString (*c);
            f.writeByte ((char) s->famille);
            f.writeFloat (s->secondes);
            f.writeInt64 (s->taille);
            f.writeInt64 (s->date);
            f.write (s->e.data(), s->e.size());
            f.write (s->onde.data(), s->onde.size());
            f.writeFloat (s->x);
            f.writeFloat (s->y);
            f.writeByte (77);
        }
        f.flush();
        if (f.getStatus().failed())
            return;
    }
    t.overwriteTargetFileWithTemporary();
}

//==============================================================================
void Dossiers::run()
{
    while (! threadShouldExit())
    {
        if (demande.exchange (false))
        {
            scanner();
            if (! demande)
            {
                enCours = false;
                ++version;
            }
        }
        else
            wait (-1);
    }
}

void Dossiers::scanner()
{
    const juce::ScopedNoDenormals sansDenormaux;
    std::vector<juce::String> voulues;
    {
        const juce::ScopedLock l (verrou);
        voulues = racines;
    }
    faits = 0;
    aFaire = 0;
    plein = false;
    auto anciens = lireIndex();
    std::map<juce::String, EchantillonPtr> connus;
    std::set<juce::String> absentes;
    struct Travail { juce::File f; juce::String racine; };
    std::vector<Travail> travaux;
    auto arret = [this] { return threadShouldExit() || demande.load(); };
    for (const auto& r : voulues)
    {
        const juce::File dossier (r);
        if (! dossier.isDirectory()) // disque debranche : on garde ce qu'on sait
        {
            absentes.insert (r);
            for (const auto& [c, s] : anciens)
                if (s->racine == r)
                    connus[c] = s;
            continue;
        }
        std::map<juce::String, EchantillonPtr> siens;
        std::vector<Travail> aLui;
        for (const auto& i : juce::RangedDirectoryIterator (dossier, true, motifs, juce::File::findFiles | juce::File::ignoreHiddenFiles, juce::File::FollowSymlinks::noCycles))
        {
            if (arret())
                return;
            const auto f = i.getFile();
            if (f.getFileName().startsWith ("._"))
                continue;
            if ((int) (connus.size() + travaux.size() + siens.size() + aLui.size()) >= nbMax)
            {
                plein = true;
                break;
            }
            const auto a = anciens.find (f.getFullPathName());
            if (a != anciens.end() && a->second->racine == r && a->second->taille == i.getFileSize() && a->second->date == i.getModificationTime().toMilliseconds())
                siens[a->first] = a->second;
            else
                aLui.push_back ({ f, r });
        }
        if (! dossier.isDirectory()) // le disque est parti pendant la lecture
        {
            absentes.insert (r);
            aLui.clear();
            for (const auto& [c, s] : anciens)
                if (s->racine == r)
                    siens[c] = s;
        }
        connus.merge (siens);
        travaux.insert (travaux.end(), aLui.begin(), aLui.end());
    }
    const size_t prevus = connus.size() + travaux.size();
    publier (connus, voulues, absentes, prevus);
    aFaire = (int) travaux.size();
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    auto dernier = juce::Time::getMillisecondCounter();
    int neufs = 0;
    for (const auto& t : travaux)
    {
        if (arret())
            break;
        if (const auto s = analyser (t.f, t.racine, formats))
            connus[s->chemin] = s;
        ++faits;
        ++neufs;
        if (juce::Time::getMillisecondCounter() - dernier > 900 + (juce::uint32) connus.size() / 4) // l'interface refait tout a chaque fois
        {
            publier (connus, voulues, absentes, prevus);
            dernier = juce::Time::getMillisecondCounter();
        }
    }
    if (neufs > 0 || connus.size() != anciens.size())
        ecrireIndex (connus); // meme interrompu : ce qui est fait ne se refait pas
    if (! arret())
        publier (connus, voulues, absentes, prevus);
}

void Dossiers::publier (const std::map<juce::String, EchantillonPtr>& connus, const std::vector<juce::String>& voulues, const std::set<juce::String>& absentes, size_t prevus)
{
    auto l = std::make_shared<Liste>();
    l->plein = plein;
    std::map<juce::String, size_t> rang;
    for (const auto& r : voulues)
    {
        rang[r] = l->racines.size();
        l->racines.push_back ({ r, absentes.count (r) != 0, {}, 0, 0 });
    }
    // Une case par point, les sons d'usine d'abord : personne ne se cache derriere un autre
    const auto& usineCarte = timbre::carte();
    const double cases = 5.0 * (double) (std::max (prevus, connus.size()) + usineCarte.size()) /* prevus : la grille ne bouge pas pendant la lecture */;
    const int w = juce::jmax (40, (int) std::sqrt (cases * 1.35)), h = juce::jmax (30, (int) std::sqrt (cases / 1.35));
    std::vector<bool> prise ((size_t) (w * h));
    auto colonne = [w] (float x) { return juce::jlimit (0, w - 1, (int) std::lround (x * (float) (w - 1))); };
    auto ligne = [h] (float y) { return juce::jlimit (0, h - 1, (int) std::lround (y * (float) (h - 1))); };
    for (const auto& p : usineCarte)
        prise[(size_t) (ligne (p.y) * w + colonne (p.x))] = true;
    for (const auto& [chemin, s] : connus)
    {
        const auto r = rang.find (s->racine);
        if (r == rang.end())
            continue;
        auto& racine = l->racines[r->second];
        if (s->famille == Machine::nb)
        {
            ++racine.ecartes;
            continue;
        }
        ++racine.nb;
        ++racine.sous[s->sous];
        const int cx = colonne (s->x), cy = ligne (s->y);
        int mieux = -1, dist = 1 << 30;
        for (int d = 0; d < w + h && (mieux < 0 || d * d < dist); ++d) // anneau par anneau
            for (int j = std::max (0, cy - d); j <= std::min (h - 1, cy + d); ++j)
                for (int i = cx - d; i <= cx + d; i += std::abs (j - cy) == d ? 1 : std::max (1, 2 * d))
                    if (const int q = (i - cx) * (i - cx) + (j - cy) * (j - cy); i >= 0 && i < w && q < dist && ! prise[(size_t) (j * w + i)])
                    {
                        dist = q;
                        mieux = j * w + i;
                    }
        if (mieux < 0)
            continue;
        prise[(size_t) mieux] = true;
        l->v.push_back ({ s, (float) (mieux % w) / (float) (w - 1), (float) (mieux / w) / (float) (h - 1) });
    }
    {
        const juce::ScopedLock v (verrou);
        publiee = l;
    }
    ++version;
}
} // namespace ddm
