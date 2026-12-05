"""Essais des outils du serveur MCP (compost_outils.py), bibliotheque standard seulement.

Usage : python essais.py <chemin de la ligne de commande compost>
Lance par ctest (test compost_mcp). Les recettes et fichiers de reference du depot servent d'attendus : un outil
qui passe par une recette doit redonner, a l'octet, ce que la ligne de commande donne (export-deterministe).
"""

from __future__ import annotations

import json
import re
import os
import sys
import tempfile
import unittest
from pathlib import Path

ICI = Path(__file__).resolve().parent
COMPOST = ICI.parents[1]  # plugins/compost
sys.path.insert(0, str(ICI))
import compost_outils as outils  # noqa: E402


class Regles(unittest.TestCase):
    def test_notice(self):
        t = outils.expliquer_regle("export-armature")
        for attendu in ("identifiant : export-armature", "niveau : I", "source : ", "licence : ", "signe : ",
                        "test : export_musicxml", "fichier : savoir/regles/export.json"):
            self.assertIn(attendu, t)

    def test_notice_perceptive(self):
        t = outils.expliquer_regle("voix-paralleles")
        self.assertIn("famille : perceptive", t)
        self.assertIn("adresse : https://", t)

    def test_notice_profil(self):
        self.assertIn("niveau : P", outils.expliquer_regle("rock-pop-folk"))

    def test_regles_du_serveur(self):
        for r in ("mcp-generer", "mcp-analyser", "mcp-expliquer", "mcp-catalogue", "mcp-navigateur", "mcp-formes"):
            self.assertIn("test : outil_mcp", outils.expliquer_regle(r))

    def test_liste(self):
        liste = outils.expliquer_regle("").split()
        self.assertIn("surprise-inclinaison", liste)
        self.assertIn("mcp-analyser", liste)
        self.assertEqual(len(liste), len(set(liste)))

    def test_inconnue(self):
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.expliquer_regle("export")
        self.assertIn("identifiants voisins", str(e.exception))
        self.assertIn("export-armature", str(e.exception))

    def test_identifiant_refuse(self):
        for mauvais in ("--sortie", "Voix", "a b", "voix/../x", "x" * 81):
            with self.assertRaises(outils.ErreurCompost):
                outils.expliquer_regle(mauvais)


class Generer(unittest.TestCase):
    def setUp(self):
        self.dossier = tempfile.TemporaryDirectory(prefix="compost-essai-")
        self.d = Path(self.dossier.name)

    def tearDown(self):
        self.dossier.cleanup()

    def test_recettes_du_depot(self):
        """Chaque recette du depot, passee par l'outil, redonne ses fichiers de reference a l'octet."""
        for chemin in sorted((COMPOST / "recettes").glob("*.json")):
            recette = json.loads(chemin.read_text(encoding="utf-8"))
            rapport = outils.generer_progression(recette=recette, dossier=str(self.d), nom=chemin.stem)
            self.assertIn("Fichiers ecrits", rapport)
            for ext in (".mid", ".musicxml", ".rapport.txt"):
                reference = (COMPOST / "recettes" / "reference" / (chemin.stem + ext)).read_bytes()
                self.assertEqual((self.d / (chemin.stem + ext)).read_bytes(), reference, chemin.stem + ext)
            self.assertEqual(json.loads((self.d / (chemin.stem + ".json")).read_text(encoding="utf-8")), recette)

    def test_reglages_simples_et_recette_gardee(self):
        a = outils.generer_progression("la", "fx-mineur-plus", "electro", graine=7, dossier=str(self.d), nom="a")
        outils.generer_progression("la", "fx-mineur-plus", "electro", graine=7, dossier=str(self.d), nom="b")
        self.assertEqual((self.d / "a.mid").read_bytes(), (self.d / "b.mid").read_bytes())
        self.assertIn("la fx-mineur-plus, style electro", a)
        # La recette gardee refait le meme fichier.
        gardee = json.loads((self.d / "a.json").read_text(encoding="utf-8"))
        outils.generer_progression(recette=gardee, dossier=str(self.d), nom="c")
        self.assertEqual((self.d / "a.mid").read_bytes(), (self.d / "c.mid").read_bytes())

    def test_roles_basse_arpege(self):
        """Palier 3, etape M : basse et arpege poses par l'outil, memes fichiers que la ligne de commande."""
        r = outils.generer_progression("fa", "ionien", "style-jazz", graine=5, sons=4, progression=["ii", "V", "I", "vi"],
                                       basse="marchante", approche="corpus", arpege="alberti", vitesse="1/8",
                                       motif="motif-charleston", dossier=str(self.d), nom="roles")
        self.assertIn("Basse : jeu marchante, approche corpus", r)
        self.assertIn("basse-approche", r)
        self.assertIn("Arpege : ordre alberti, vitesse 1/8", r)
        recette = json.loads((self.d / "roles.json").read_text(encoding="utf-8"))
        self.assertEqual(recette["roles"]["basse"], {"jeu": "marchante", "approche": "corpus"})
        self.assertEqual(recette["harmonie"]["motif"], "motif-charleston")
        midi = (self.d / "roles.mid").read_bytes()
        for piste in (b"Basse", b"Accords", b"Arpege"):
            self.assertIn(piste, midi)
        outils.generer_progression(recette=recette, dossier=str(self.d), nom="roles2")
        self.assertEqual(midi, (self.d / "roles2.mid").read_bytes())
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.generer_progression("fa", "ionien", "style-jazz", basse="zouk", dossier=str(self.d), nom="non")
        self.assertIn("roles.basse.jeu", str(e.exception))
        self.assertFalse((self.d / "non.mid").exists())

    def test_voix_elastiques(self):
        """Palier 4, etape S : voix elastiques, avis du critique melodie contre accords, sorties en voix separees."""
        r = outils.generer_progression(tonique="sol", mode="ionien", style="rock-pop-folk", graine=3,
                                       progression=["I", "V", "vi", "IV"], basse="fondamentale-quinte",
                                       melodie="croches", elastiques=True, sorties="voix-separees",
                                       dossier=str(self.d), nom="elastiques")
        self.assertIn("voix elastiques : 3 voix d'accord", r)
        self.assertIn("Sorties : voix-separees", r)
        recette = json.loads((self.d / "elastiques.json").read_text(encoding="utf-8"))
        self.assertTrue(recette["voix"]["elastiques"])
        self.assertEqual(recette["export"]["sorties"], "voix-separees")
        sans = outils.generer_progression(tonique="sol", mode="ionien", style="rock-pop-folk", graine=3,
                                          progression=["I", "V", "vi", "IV"], voix=4, basse="fondamentale-quinte",
                                          melodie="croches", dossier=str(self.d), nom="sans")
        # Etape AC (chaine 6) : la melodie se place au-dessus des accords, meme a quatre voix imposees : plus de
        # croisement ni de doublure a proposer de reparer.
        self.assertNotIn("critique-croisement", sans)
        self.assertNotIn("critique-doublure", sans)

    def test_batterie(self):
        """Palier 4, etape T : batterie par style, basse sur le kick, piste Batterie au canal 10, refus nomme."""
        r = outils.generer_progression(tonique="la", mode="eolien", style="electro", graine=3,
                                       progression=["i", "VI", "III", "VII"], basse="motif", batterie="house",
                                       remplissage="4", dossier=str(self.d), nom="batterie")
        self.assertIn("Batterie (canal 10", r)
        self.assertIn("batterie-house-simple", r)
        recette = json.loads((self.d / "batterie.json").read_text(encoding="utf-8"))
        self.assertEqual(recette["roles"]["batterie"], {"style": "house", "remplissage": "4"})
        midi = (self.d / "batterie.mid").read_bytes()
        self.assertIn(b"Batterie", midi)
        self.assertIn(bytes([0x99, 36]), midi)  # un kick (36) au canal 10
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.generer_progression("fa", "ionien", "style-jazz", batterie="polka", dossier=str(self.d), nom="non")
        self.assertIn("roles.batterie.style", str(e.exception))

    def test_role_melodie(self):
        """Palier 3, etape O : melodie posee par l'outil, chaque note avec sa regle, memes fichiers que la recette."""
        r = outils.generer_progression("sol", "ionien", "rock-pop-folk", graine=7, progression=["I", "V", "vi", "IV"],
                                       basse="fondamentale-quinte", melodie="croches", dossier=str(self.d), nom="melodie")
        self.assertIn("Melodie : densite croches", r)
        self.assertIn("melodie-squelette", r)
        self.assertIn("melodie-cadence", r)
        recette = json.loads((self.d / "melodie.json").read_text(encoding="utf-8"))
        self.assertEqual(recette["roles"]["melodie"], {"densite": "croches"})
        midi = (self.d / "melodie.mid").read_bytes()
        self.assertIn(b"Melodie", midi)
        outils.generer_progression(recette=recette, dossier=str(self.d), nom="melodie2")
        self.assertEqual(midi, (self.d / "melodie2.mid").read_bytes())
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.generer_progression("sol", "ionien", "rock-pop-folk", melodie="doubles", dossier=str(self.d), nom="non")
        self.assertIn("roles.melodie.densite", str(e.exception))

    def test_nom_par_defaut(self):
        outils.generer_progression("fa#", "dorien", "rock-pop-folk", graine=3, dossier=str(self.d))
        outils.generer_progression("fa#", "dorien", "rock-pop-folk", graine=3, surprise=0.9, dossier=str(self.d))
        noms = sorted(p.name for p in self.d.glob("*.mid"))
        self.assertEqual(len(noms), 2, noms)  # deux recettes differentes : deux noms, rien d'ecrase
        self.assertTrue(all(n.startswith("fad-dorien-rock-pop-folk-g3-") for n in noms), noms)

    def test_noms_de_fichier(self):
        self.assertEqual(outils._nom_de_fichier("Ré mineur"), "re-mineur")
        self.assertEqual(outils._nom_de_fichier("CON"), "con-")
        self.assertEqual(outils._nom_de_fichier("../x"), "x")
        self.assertFalse(outils._nom_de_fichier("a" * 79 + "-b").endswith("-"))

    def test_dossier_relatif_et_voix_en_texte(self):
        ancien = os.getcwd()
        os.chdir(self.d)
        try:
            r = outils.generer_progression("la", "eolien", "electro", voix="3", dossier="ici", nom="v")
        finally:
            os.chdir(ancien)
        self.assertIn(str((self.d / "ici" / "v.mid").resolve()), r)
        self.assertIn("Voix : 3", r)

    def test_progression_imposee(self):
        r = outils.generer_progression("do", "ionien", "rock-pop-folk", progression=["I", "?", "V", "?"],
                                       mesures=8, dossier=str(self.d), nom="p")
        self.assertIn("cycle de 4 accords joue 2 fois", r)

    def test_refus_sans_fichier(self):
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.generer_progression("la", "inconnu", "electro", dossier=str(self.d), nom="x")
        self.assertIn("mode", str(e.exception))
        self.assertNotIn("compost-", str(e.exception))  # pas de chemin provisoire dans le message
        self.assertEqual(list(self.d.iterdir()), [])

    def test_reglages_manquants(self):
        with self.assertRaises(outils.ErreurCompost):
            outils.generer_progression("la", "", "electro", dossier=str(self.d))


class Analyser(unittest.TestCase):
    def test_suite(self):
        r = outils.analyser_suite(["I", "IV", "V7", "I"], "do", "ionien", "rock-pop-folk", sons=4)
        self.assertIn("cycle de 4 accords joue 1 fois", r)
        self.assertIn("V7           5.43 bits", r)  # mesure du modele de style, vocabulaire a quatre sons
        self.assertIn("cout : 0 erreur(s)", r)

    def test_texte_et_triades(self):
        r = outils.analyser_suite("I IV V7 I", "do", "ionien", "rock-pop-folk")
        self.assertIn("V7           1.86 bits", r)  # en triades, V7 compte comme V

    def test_critique(self):
        """Les verdicts du critique arrivent dans l'analyse : la suite de la recette perso du depot, a trois voix,
        en boucle, garde des avertissements de note commune (recettes/reference/perso.rapport.txt)."""
        r = outils.analyser_suite(["i", "ii°", "VI"], "mi", "eolien", "perso", voix=3, boucle=True)
        self.assertIn("Verdicts du critique", r)
        self.assertIn("avertissement voix-note-commune", r)

    def test_accord_illisible(self):
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.analyser_suite(["i", "X9", "V"], "la", "eolien", "rock-pop-folk")
        self.assertIn("accord 2 de la suite", str(e.exception))
        self.assertNotIn("sections[0]", str(e.exception))

    def test_suite_vide(self):
        for vide in ([], "", ["i", ""]):
            with self.assertRaises(outils.ErreurCompost):
                outils.analyser_suite(vide, "la", "eolien", "rock-pop-folk")

    def test_dossier(self):
        with tempfile.TemporaryDirectory(prefix="compost-essai-") as d:
            outils.analyser_suite(["i", "iv", "v", "i"], "la", "eolien", "rock-pop-folk", dossier=d)
            self.assertTrue((Path(d) / "analyse.mid").is_file())
            self.assertTrue((Path(d) / "analyse.json").is_file())


class Catalogue(unittest.TestCase):
    def test_liste_complete(self):
        """4 cases en triades, ionien, en boucle : 186 progressions permises sans reprise, 294 avec les reprises du pop
        rock (etape AD, regle progression-repetition), toutes listees (regle catalogue-k-meilleures, verifiee contre
        l'enumeration dans le test du moteur)."""
        r = outils.catalogue_progressions("ionien", "rock-pop-folk", accords=4, k=500)
        self.assertIn("progressions permises : 294 ; listees : 294 (toutes) ; masse couverte : 100.00 %", r)
        lignes = [l for l in r.splitlines() if l[:4].strip().isdigit()]
        self.assertEqual(len(lignes), 294)
        # Chaque ligne finit par les deux styles ou la progression est la plus courante (regle style-score), puis ses
        # familles de fonctions entre crochets s'il y en a (regles famille-...).
        self.assertTrue(all(re.search(r"  \([^()]+ \d+\.\d\d, [^()]+ \d+\.\d\d\)(  \[[^\[\]]+\])?$", l) for l in lignes))
        self.assertTrue(any(l.endswith("I V vi IV  (" + l.rsplit("  (", 1)[1].split(")")[0] + ")  [axe, plagale, rompue]")
                            for l in lignes))
        lignes = [l.rsplit("  (", 1)[0] for l in lignes]
        self.assertTrue(lignes[0].endswith("I I IV V"))  # etape AD : une reprise (I tenu deux cases) en tete
        self.assertIn("vide, la liste est complete", r)

    def test_filtre_famille(self):
        """Filtre par famille (regle famille-filtre) : seulement les lignes qui la portent, rang de la liste entiere."""
        r = outils.catalogue_progressions("ionien", "rock-pop-folk", accords=4, k=500, famille="axe")
        lignes = [l for l in r.splitlines() if l[:4].strip().isdigit()]
        self.assertEqual(len(lignes), 1)
        self.assertIn("I V vi IV", lignes[0])
        self.assertIn("filtre : famille Axe I V vi IV", r)
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.catalogue_progressions("ionien", "rock-pop-folk", famille="nulle-part")
        self.assertIn("famille-andalouse", str(e.exception))

    def test_meme_demande_meme_liste(self):
        a = outils.catalogue_progressions("eolien", "rock-pop-folk", accords=8, sons=4, k=20, graine=3)
        b = outils.catalogue_progressions("eolien", "rock-pop-folk", accords=8, sons=4, k=20, graine=3)
        self.assertEqual(a, b)
        self.assertIn("listees : 20 ;", a)
        self.assertRegex(a, r"queue \(graine 3, 64 essais au plus\) : \S")

    def test_cases_imposees_et_emprunts(self):
        r = outils.catalogue_progressions("ionien", "rock-pop-folk", progression=["I", "?", "?", "V"],
                                          emprunts=["bVII"], k=5)
        lignes = [l.rsplit("  (", 1)[0] for l in r.splitlines() if l[:4].strip().isdigit()]
        self.assertEqual(len(lignes), 5)
        self.assertTrue(all(l.split()[-4] == "I" and l.split()[-1] == "V" for l in lignes))

    def test_refus(self):
        with self.assertRaises(outils.ErreurCompost):
            outils.catalogue_progressions("ionien", "rock-pop-folk", k=0)
        with self.assertRaises(outils.ErreurCompost):
            outils.catalogue_progressions("ionien", "rock-pop-folk", k=501)
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.catalogue_progressions("ionien", "rock-pop-folk", progression=["I", "X9"])
        self.assertIn("case 2 de la progression", str(e.exception))
        with self.assertRaises(outils.ErreurCompost) as e:
            outils.catalogue_progressions("nulle-part", "rock-pop-folk")
        self.assertIn("mode", str(e.exception))


class Navigateur(unittest.TestCase):
    def test_meme_liste_que_le_catalogue(self):
        """Regle navigateur-liste : memes progressions, meme ordre, memes parts que le catalogue du meme style."""
        cat = outils.catalogue_progressions("ionien", "rock-pop-folk", accords=4, k=500)
        nav = outils.navigateur_progressions("ionien", ["rock-pop-folk"], accords=4, k=500)
        a = [l for l in cat.splitlines() if l[:4].strip().isdigit()]
        b = [l for l in nav.splitlines() if l[:4].strip().isdigit()]
        self.assertEqual(len(a), 294)
        self.assertEqual(len(b), 294)
        for x, y in zip(a, b):
            self.assertEqual(x.split(" %")[0], y.split(" %")[0])  # rang et part
            suite = x.rsplit("  (", 1)[0].split("  ")[-1]
            self.assertIn("  " + suite + "  p1:", y)
        self.assertIn("styles : rock-pop-folk 1.00", nav)

    def test_identifiant_et_rang(self):
        r = outils.navigateur_progressions("ionien", ["rock-pop-folk"], k=500, rang=0.5, identifiant="p1:I V vi IV",
                                           graine=2)
        self.assertRegex(r, r"identifiant p1:I V vi IV : rang \d+, position 0\.\d{6}")
        self.assertRegex(r, r"position 0\.5000 : .+ \(rang \d+\)")
        self.assertRegex(r, r"de \(graine 2, position tiree 0\.\d{4}\) : .+  p1:")
        self.assertEqual(r, outils.navigateur_progressions("ionien", ["rock-pop-folk"], k=500, rang=0.5,
                                                           identifiant="p1:I V vi IV", graine=2))

    def test_tous_les_styles(self):
        r = outils.navigateur_progressions("eolien", None, accords=4, k=10)
        self.assertIn("style-punk 1.00", r)
        self.assertIn("style-jazz 1.00", r)

    def test_refus(self):
        with self.assertRaises(outils.ErreurCompost):
            outils.navigateur_progressions("ionien", ["style-polka"])
        with self.assertRaises(outils.ErreurCompost):
            outils.navigateur_progressions("ionien", ["--k"])
        with self.assertRaises(outils.ErreurCompost):
            outils.navigateur_progressions("ionien", None, rang=1.5)
        with self.assertRaises(outils.ErreurCompost):
            outils.navigateur_progressions("ionien", None, k=501)
        with self.assertRaises(outils.ErreurCompost):
            outils.navigateur_progressions("ionien", None, identifiant="--rang")

    def test_alias_et_doublons(self):
        a = outils.navigateur_progressions("ionien", ["rock-pop-folk"], k=500, identifiant="p1:I V I vii°")
        b = outils.navigateur_progressions("ionien", ["rock-pop-folk", "rock-pop-folk"], k=500, identifiant="p1:I V I viio")
        self.assertRegex(a, r"identifiant p1:I V I vii° : rang \d+")
        self.assertEqual(a, b)


class Formes(unittest.TestCase):
    def test_liste(self):
        r = outils.formes_du_morceau()
        numeros = re.findall(r"^(\d+)\. ", r, re.M)
        self.assertEqual(sorted(numeros, key=int), [str(i) for i in range(11)])
        self.assertEqual(numeros[:3], ["0", "2", "1"])  # sans pont avant avec pont
        self.assertIn("emplacements : Intro, Couplet, Refrain, Pont, Outro", r)
        self.assertIn("202 des 700", r)

    def test_style(self):
        r = outils.formes_du_morceau(["style-jazz"])
        self.assertEqual(re.findall(r"^(\d+)\. ", r, re.M)[:3], ["0", "4", "9"])
        with self.assertRaises(outils.ErreurCompost):
            outils.formes_du_morceau(["style-polka"])


class Critique(unittest.TestCase):
    """Etape AJ (regles mcp-critiquer, critique-piece, critique-reparation)."""
    PARALLELES = {"recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3,
                  "mesure": "4/4", "harmonie": {"sons": 3, "accords_par_mesure": 1, "depart_tonique": True, "boucle": False},
                  "sections": [{"nom": "A", "mesures": 4, "progression": ["I", "ii", "iii", "IV"]}],
                  "voix": {"nombre": 3, "texture": "independantes", "tessitures": [["sol3", "sol5"]]}}

    def test_remarques_et_reparations(self):
        r = outils.critiquer_composition(recette=self.PARALLELES)
        self.assertIn("1 erreur(s)", r)
        self.assertRegex(r, r"case 4 \(IV\).*voix-paralleles \[C convention\]")
        self.assertIn("source : Huron 2001", r)
        self.assertRegex(r, r"- texture-en-bloc : .*jamais conseillee.*voix\.texture = \"fusion\"")
        self.assertIn("- laisser <- conseillee", r)  # les cases sont ecrites : rien d'autre ne corrige

    def test_appliquer(self):
        with tempfile.TemporaryDirectory() as d:
            source = Path(d) / "paralleles.json"
            source.write_text(json.dumps(self.PARALLELES), encoding="utf-8")
            avant = source.read_text(encoding="utf-8")
            r = outils.critiquer_composition(chemin=str(source), appliquer=True, dossier=d, reparation="texture-en-bloc")
            self.assertIn("Reparation \"texture-en-bloc\" appliquee : nouvelle recette, 0 erreur(s), 0 avertissement(s)", r)
            self.assertEqual(source.read_text(encoding="utf-8"), avant)  # la recette donnee n'est jamais modifiee
            reparee = json.loads((Path(d) / "paralleles-reparee.json").read_text(encoding="utf-8"))
            self.assertEqual(reparee["voix"]["texture"], "fusion")
            for ext in (".mid", ".musicxml", ".rapport.txt"):
                self.assertTrue((Path(d) / f"paralleles-reparee{ext}").is_file())
            r = outils.critiquer_composition(recette=self.PARALLELES, appliquer=True, dossier=d)  # la conseillee : laisser
            self.assertIn("Rien d'ecrit", r)

    def test_refus(self):
        with self.assertRaises(outils.ErreurCompost):
            outils.critiquer_composition()
        with self.assertRaises(outils.ErreurCompost):
            outils.critiquer_composition(recette=self.PARALLELES, chemin="x.json")
        with self.assertRaises(outils.ErreurCompost):
            outils.critiquer_composition(chemin="/nulle/part.json")
        with self.assertRaises(outils.ErreurCompost):
            outils.critiquer_composition(recette=self.PARALLELES, appliquer=True, reparation="voix-elastiques")
        with self.assertRaises(outils.ErreurCompost):
            outils.critiquer_composition(recette={**self.PARALLELES, "mode": "aucun"})

    def test_appliquer_chemins(self):
        r = outils._appliquer({"voix": {"tessitures": [["do3", "do5"]], "texture": "x"}, "graine": 1},
                              {"voix.tessitures": None, "voix.elastiques": True, "graine": 9, "a.b": 1})
        self.assertEqual(r, {"voix": {"texture": "x", "elastiques": True}, "graine": 9, "a": {"b": 1}})


class Cli(unittest.TestCase):
    def test_introuvable(self):
        ancien = os.environ["COMPOST_CLI"]
        os.environ["COMPOST_CLI"] = str(ICI / "nulle-part")
        try:
            with self.assertRaises(outils.ErreurCompost):
                outils.expliquer_regle("export-midi")
        finally:
            os.environ["COMPOST_CLI"] = ancien


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("usage : python essais.py <chemin de la ligne de commande compost>")
        sys.exit(2)
    os.environ["COMPOST_CLI"] = str(Path(sys.argv.pop(1)).resolve())
    unittest.main(verbosity=1)
