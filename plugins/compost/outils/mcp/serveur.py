"""Serveur MCP de Compost (paliers/PALIER-1.md, etape 7), transport stdio.

Sept outils : generer_progression, analyser_suite, expliquer_regle, catalogue_progressions, navigateur_progressions,
formes_du_morceau, critiquer_composition (etape AJ). Ils sont ecrits dans compost_outils.py
(bibliotheque standard seulement) ; ce fichier ne fait que les declarer avec le SDK officiel, `mcp` 2.3.0 (MIT),
fige dans requirements.txt. Installation et declaration dans Claude : LISEZMOI.md.

stdout est reserve au protocole : rien d'autre n'y est ecrit. Les journaux vont sur stderr.
"""

from __future__ import annotations

import sys
from pathlib import Path
from typing import Annotated, Literal

from pydantic import Field

from mcp.server import MCPServer
from mcp.server.mcpserver.exceptions import ToolError

sys.path.insert(0, str(Path(__file__).resolve().parent))
import compost_outils as outils  # noqa: E402

serveur = MCPServer(
    "compost",
    version="0.1.0",
    instructions=(
        "Compost : generateur harmonique de Fx (Droz Lab). Les accords s'ecrivent en chiffrage classique, lus dans "
        "le mode de la recette : en la mineur, VII = sol si re, i7 = la do mi sol ; V54 = quarte et quinte, V4-3 = "
        "retard. Styles : classique-savante, rock-pop-folk, jazz-funk-hiphop, electro, perso. Chaque regle a un "
        "identifiant, une source et un niveau (P prouve, C convention, I imaginaire) : expliquer_regle les lit."),
)

Tonique = Annotated[str, Field(description="Nom de note en francais ou en anglais : la, sib, fa#, F#.")]
Mode = Annotated[str, Field(description="Identifiant ou alias d'un mode de la base : ionien, eolien, dorien, "
                                        "mineur-harmonique, fx-mineur-plus, pentatonique-majeure...")]
Style = Annotated[str, Field(description="Profil de style : classique-savante, rock-pop-folk, jazz-funk-hiphop, "
                                         "electro ou perso. Seul rock-pop-folk a des tables mesurees ; les autres "
                                         "tirent a egalite, le rapport le dit.")]
Sons = Annotated[int, Field(ge=3, le=4, description="3 : vocabulaire de triades (un V7 y compte comme V). 4 : "
                                                    "triades et accords de quatre sons. Mettre 4 des que la suite "
                                                    "a des septiemes, sinon leur contenu d'information est lu en "
                                                    "triades.")]
Voix = Annotated[Literal["auto"] | Annotated[int, Field(ge=2, le=16)],
                 Field(description="\"auto\" (Compost propose et dit pourquoi) ou un nombre de 2 a 16.")]
Texture = Annotated[str, Field(description="independantes (regles de Huron 2001) ou fusion (pads, power chords : "
                                           "paralleles permises).")]
Dossier = Annotated[str | None, Field(description="Dossier ou ecrire les fichiers. Defaut : COMPOST_SORTIE, "
                                                  "sinon ~/Compost.")]


def _appel(fonction, **arguments) -> str:
    try:
        return fonction(**arguments)
    except outils.ErreurCompost as e:
        raise ToolError(str(e)) from None


@serveur.tool()
def generer_progression(
    tonique: Tonique = "", mode: Mode = "", style: Style = "",
    graine: Annotated[int, Field(ge=0, description="Graine du hasard. Meme recette, meme graine : memes fichiers.")] = 0,
    mesures: Annotated[int, Field(ge=1, le=256, description="Nombre de mesures de la section.")] = 8,
    accords: Annotated[int, Field(ge=1, le=256, description="Longueur du cycle tire au hasard ; divise mesures.")] = 4,
    surprise: Annotated[float, Field(ge=0, le=1, description="0 : la plus probable. 0,5 : le style tel qu'il est "
                                                             "mesure. 1 : tout a egalite.")] = 0.5,
    sons: Sons = 3,
    tempo: Annotated[int, Field(ge=20, le=400)] = 120,
    mesure: Annotated[str, Field(description="2/4, 3/4 ou 4/4.")] = "4/4",
    progression: Annotated[list[str] | None, Field(description="Cycle ecrit a la main, \"?\" pour une case libre. "
                                                               "Absent : tirage de \"accords\" cases.")] = None,
    emprunts: Annotated[list[str] | None, Field(description="Accords permis hors du mode, en chiffrage.")] = None,
    voix: Voix = "auto",
    texture: Texture = "independantes",
    ecriture: Annotated[str | None, Field(description="Profil d'ecriture : ecriture-libre (defaut) ou "
                                                      "ecriture-satb-omt.")] = None,
    pistes: Annotated[str, Field(description="une (une piste Harmonie) ou voix (une piste par voix).")] = "une",
    titre: str | None = None,
    recette: Annotated[dict | None, Field(description="Recette complete (format de savoir/FORMAT.md, \"La "
                                                      "recette\") : remplace tous les reglages ci-dessus.")] = None,
    dossier: Dossier = None,
    nom: Annotated[str | None, Field(description="Nom des fichiers, sans extension.")] = None,
    basse: Annotated[str | None, Field(description="Pose une ligne de basse liee aux accords, jeu : motif, tenue, "
                                                   "pulsee, fondamentale-quinte, octaves, marchante, croches, contretemps, pedale, "
                                                   "fondamentale-quinte-octave, arpege-1-3-5, poussee, reggae, tumbao, funk, shuffle, "
                                                   "roulante, psytrance, pointee, galop, slap, dub, drum-and-bass, hip-hop, bossa, "
                                                   "afrobeat ou deux-doubles.")] = None,
    approche: Annotated[str | None, Field(description="Note avant chaque changement d'accord : aucune, diatonique, "
                                                      "quinte, chromatique ou corpus (poids de FiloBass).")] = None,
    arpege: Annotated[str | None, Field(description="Pose un arpege des voix d'accord, ordre : montant, descendant, "
                                                    "montant-descendant, montant-descendant-repete, convergent, "
                                                    "divergent, pivot-grave, pivot-aigu, alberti ou melange.")] = None,
    vitesse: Annotated[str | None, Field(description="Pas de l'arpege : 1/4, 1/8, 1/16, 1/32, suivi ou non de t "
                                                     "(triolet) ou . (pointe). Defaut 1/16.")] = None,
    motif: Annotated[str | None, Field(description="Jeu d'accords (savoir/motifs/), par exemple motif-croches.")] = None,
    melodie: Annotated[str | None, Field(description="Pose une melodie liee aux accords, densite : blanches, noires "
                                                     "ou croches.")] = None,
    elastiques: Annotated[bool, Field(description="Voix elastiques : le nombre de voix d'accord suit les roles poses "
                                                  "(trois sous la melodie ; une basse jouee a part libere la voix grave). "
                                                  "Avec voix auto.")] = False,
    sorties: Annotated[str | None, Field(description="Avec des roles : roles (basse 1, accords 2, arpege 3, melodie 4), "
                                                     "un-canal (tout canal 1, la batterie au 10) ou voix-separees (une voix "
                                                     "monophonique par canal, sans le 10).")] = None,
    batterie: Annotated[str | None, Field(description="Pose une batterie sur le canal 10 (General MIDI) : un style "
                                                      "(house, techno, rock, funk, boom-bap, trap, drum-and-bass, reggae, "
                                                      "dembow, bossa, shuffle, jazz) ou un patron (batterie-...).")] = None,
    densite: Annotated[int | None, Field(ge=1, le=8, description="Avec un style de batterie : 1 = le patron le plus "
                                                                 "simple du style, puis de plus en plus dense.")] = None,
    basse_kick: Annotated[str | None, Field(description="Basse et kick : suit (la basse sur les kicks), evite (entre les "
                                                        "kicks, coupee au kick) ou libre. Defaut : celui du patron.")] = None,
    remplissage: Annotated[str | None, Field(description="Remplissage de batterie : aucun, 4, 8 (fin de phrase de 4 ou "
                                                         "8 mesures) ou section.")] = None,
) -> str:
    """Genere une progression d'accords et sa realisation a plusieurs voix, dans un mode et un style.

    tonique, mode et style sont necessaires, sauf avec une recette complete.

    Ecrit dans le dossier : la recette (.json), le fichier MIDI (.mid, a glisser dans Live), la partition
    (.musicxml, pour MuseScore) et le rapport (.rapport.txt). Rend le rapport : accords, contenu d'information en
    bits, voix, verdicts du critique. Une recette refusee n'ecrit rien et le message nomme le champ.

    Avec basse, arpege ou melodie : une piste MIDI et une partie de partition par role (basse canal 1, accords 2,
    arpege 3, melodie 4), et le rapport donne la regle de chaque note de basse et de melodie. Avec une melodie, le
    rapport donne aussi les avis du critique "melodie contre accords" (doublure, croisement, seconde mineure, densite)
    et ses propositions, chacune avec le nombre d'avis avant et apres : il signale et propose, ne corrige rien.

    Avec une batterie : une piste Batterie sur le canal 10 (General MIDI), patron source par style ; la basse posee se
    cale sur le kick (suit ou evite) selon le style, et le rapport donne le patron, sa source et sa grille."""
    return _appel(outils.generer_progression, tonique=tonique, mode=mode, style=style, graine=graine,
                  mesures=mesures, accords=accords, surprise=surprise, sons=sons, tempo=tempo, mesure=mesure,
                  progression=progression, emprunts=emprunts, voix=voix, texture=texture, ecriture=ecriture,
                  pistes=pistes, titre=titre, recette=recette, dossier=dossier, nom=nom, basse=basse,
                  approche=approche, arpege=arpege, vitesse=vitesse, motif=motif, melodie=melodie,
                  elastiques=elastiques, sorties=sorties, batterie=batterie, densite=densite,
                  basse_kick=basse_kick, remplissage=remplissage)


@serveur.tool()
def analyser_suite(
    accords: Annotated[list[str], Field(min_length=1, max_length=256,
                                        description="La suite, un chiffrage classique par accord, lu dans le mode : "
                                                    "[\"i\", \"iv\", \"V7\", \"i\"].")],
    tonique: Tonique, mode: Mode, style: Style,
    sons: Sons = 3,
    boucle: Annotated[bool, Field(description="Vrai : la suite se rejoue, le dernier accord mene au premier.")] = False,
    mesure: Annotated[str, Field(description="2/4, 3/4 ou 4/4. Un accord par mesure.")] = "4/4",
    voix: Voix = "auto",
    texture: Texture = "independantes",
    ecriture: Annotated[str | None, Field(description="Profil d'ecriture : ecriture-libre (defaut) ou "
                                                      "ecriture-satb-omt.")] = None,
    dossier: Annotated[str | None, Field(description="Si donne, y ecrit aussi analyse.json, .mid, .musicxml et "
                                                     ".rapport.txt.")] = None,
) -> str:
    """Analyse une suite d'accords avec le modele de style et le critique de Compost.

    Pour chaque accord : contenu d'information en bits dans le style (ce qui surprend), entropie, etiquettes de
    fonction si le profil en a. Puis la realisation la moins couteuse a plusieurs voix et les verdicts du critique
    (identifiant de regle, accord, voix, gravite). Un accord illisible : le message dit lequel."""
    return _appel(outils.analyser_suite, accords=accords, tonique=tonique, mode=mode, style=style, sons=sons,
                  boucle=boucle, mesure=mesure, voix=voix, texture=texture, ecriture=ecriture, dossier=dossier)


@serveur.tool()
def expliquer_regle(
    identifiant: Annotated[str, Field(description="Identifiant d'une regle (voix-paralleles, surprise-inclinaison, "
                                                  "export-armature...), d'un profil ou d'une table. Vide : la "
                                                  "liste.")] = "",
) -> str:
    """Explique une regle de la base de Compost : titre, niveau (P prouve, C convention, I imaginaire signe),
    famille, source et licence, signature, profils, nom du test qui la verifie, fichier. Inconnue : les voisines."""
    return _appel(outils.expliquer_regle, identifiant=identifiant)


@serveur.tool()
def catalogue_progressions(
    mode: Mode, style: Style,
    accords: Annotated[int, Field(ge=1, le=256, description="Longueur du cycle, en cases libres.")] = 4,
    sons: Sons = 3,
    k: Annotated[int, Field(ge=1, le=500, description="Nombre de progressions listees, de la plus probable a la "
                                                     "moins (500 au plus, comme la liste du plugin).")] = 50,
    progression: Annotated[list[str] | None, Field(description="Cycle ecrit a la main, \"?\" pour une case libre : "
                                                               "remplace accords.")] = None,
    emprunts: Annotated[list[str] | None, Field(description="Accords permis hors du mode, en chiffrage.")] = None,
    boucle: Annotated[bool, Field(description="Vrai : la progression se rejoue, le dernier accord mene au "
                                              "premier.")] = True,
    depart_tonique: Annotated[bool, Field(description="Vrai : la premiere case libre prend un accord pose sur le "
                                                      "premier degre.")] = True,
    graine: Annotated[int, Field(ge=0, description="Graine du tirage dans la queue (hors de la liste).")] = 0,
    tonique: Annotated[str, Field(description="Sans effet sur le catalogue (les chiffrages sont lus dans le mode).")] = "do",
    famille: Annotated[str, Field(description="Famille de fonctions a garder (andalouse, axe, annees-50, anatole, "
                                              "ii-v-i, double-plagale, eolienne, navette, marche, cadence-parfaite, "
                                              "cadence-plagale, cadence-rompue, demi-cadence, cadence-phrygienne, quintes, "
                                              "dominante-secondaire, emprunt, sans-dominante) ; vide : toutes.")] = "",
) -> str:
    """Catalogue des progressions d'un style : les k progressions permises les plus probables, de la plus commune a
    la plus rare, chacune avec sa part du style (probabilite du modele, pas un nombre de morceaux) et son contenu
    d'information en bits ; le nombre de progressions permises, la masse couverte par la liste, et une progression
    tiree au hasard hors de la liste (la queue). Chaque ligne porte ses familles de fonctions entre crochets. Le
    classement est exact et ne depend que de la demande. N'ecrit aucun fichier."""
    return _appel(outils.catalogue_progressions, mode=mode, style=style, accords=accords, sons=sons, k=k,
                  progression=progression, emprunts=emprunts, boucle=boucle, depart_tonique=depart_tonique,
                  graine=graine, tonique=tonique, famille=famille)


Etiquettes = Annotated[list[str] | None, Field(description="Etiquettes de style allumees, chacune a 100 % : rock-pop-folk, "
                                                          "style-jazz, style-blues, style-latin, style-folk, style-soul-funk, "
                                                          "style-classique, style-electro, style-hip-hop, style-reggae, "
                                                          "style-metal, style-punk. Vide : tous les styles.")]


@serveur.tool()
def navigateur_progressions(
    mode: Mode,
    etiquettes: Etiquettes = None,
    accords: Annotated[int, Field(ge=1, le=256, description="Longueur du cycle, en cases libres.")] = 4,
    sons: Sons = 3,
    k: Annotated[int, Field(ge=1, le=500, description="Nombre de lignes, de la plus commune a la plus rare.")] = 50,
    progression: Annotated[list[str] | None, Field(description="Cycle ecrit a la main, \"?\" pour une case libre : "
                                                               "remplace accords.")] = None,
    emprunts: Annotated[list[str] | None, Field(description="Accords permis hors du mode, en chiffrage.")] = None,
    boucle: Annotated[bool, Field(description="Vrai : la progression se rejoue.")] = True,
    depart_tonique: Annotated[bool, Field(description="Vrai : la premiere case libre est sur le premier degre.")] = True,
    graine: Annotated[int, Field(ge=0, description="Graine du tirage pres de la position (bouton de).")] = 0,
    rang: Annotated[float | None, Field(ge=0, le=1, description="Position dans la liste, 0 la plus commune, 1 la plus "
                                                                 "rare : la progression la et un tirage pres d'elle.")] = None,
    identifiant: Annotated[str, Field(description="Identifiant stable d'une progression (\"p1:I V vi IV\") : son rang "
                                                  "et sa position dans cette liste.")] = "",
) -> str:
    """Navigateur de progressions unifie de Compost : une seule liste, de la plus commune a la plus rare pour les
    etiquettes de style allumees, chaque ligne avec sa part du style, son segment, son identifiant stable, ses
    etiquettes de style (non hermetiques : une progression peut en porter plusieurs) et ses familles de fonctions.
    N'ecrit aucun fichier."""
    return _appel(outils.navigateur_progressions, mode=mode, etiquettes=etiquettes, accords=accords, sons=sons, k=k,
                  progression=progression, emprunts=emprunts, boucle=boucle, depart_tonique=depart_tonique,
                  graine=graine, rang=rang, identifiant=identifiant)


@serveur.tool()
def formes_du_morceau(etiquettes: Etiquettes = None) -> str:
    """Formes du morceau (boucle, couplet-refrain avec pont, AABA, strophique, blues, electro...), de la plus
    courante a la plus rare d'apres des donnees lues (Summach, de Clercq, Hit Songs Deconstructed...), avec leurs
    parties, leurs emplacements, leurs styles, leur niveau et leur source. Etiquettes : d'abord les formes de ces
    styles."""
    return _appel(outils.formes_du_morceau, etiquettes=etiquettes)


@serveur.tool()
def critiquer_composition(
    recette: Annotated[dict | None, Field(description="Une recette complete (savoir/FORMAT.md, \"La recette\"). Ou "
                                                       "bien `chemin`.")] = None,
    chemin: Annotated[str | None, Field(description="Chemin d'un fichier de recette .json (par exemple celui que "
                                                    "generer_progression a ecrit). Ou bien `recette`.")] = None,
    appliquer: Annotated[bool, Field(description="Vrai : la reparation conseillee (ou `reparation`) est posee dans une "
                                                 "nouvelle recette, composee et rangee dans le dossier. La recette "
                                                 "donnee n'est jamais modifiee.")] = False,
    reparation: Annotated[str | None, Field(description="Identifiant d'une reparation proposee (voix-elastiques, "
                                                        "autre-graine, texture-en-bloc...) a appliquer a la place de "
                                                        "la conseillee.")] = None,
    dossier: Dossier = None,
    nom: Annotated[str | None, Field(description="Nom des fichiers de la recette reparee. Defaut : celui de la recette "
                                                 "suivi de -reparee.")] = None,
) -> str:
    """Critique une composition entiere : remarques par role (Accords : conduite des voix ; Basse : ligne posee contre
    les accords ; Melodie : contre la basse et contre les accords), chacune avec sa case, son accord, sa regle, son
    niveau de savoir (P prouve, C convention, I imaginaire perso) et sa source ; puis les reparations, de la plus douce
    a la plus forte, mesurees en refaisant la piece, la conseillee marquee. Avec appliquer, ecrit la piece reparee."""
    return _appel(outils.critiquer_composition, recette=recette, chemin=chemin, appliquer=appliquer,
                  reparation=reparation, dossier=dossier, nom=nom)


if __name__ == "__main__":
    serveur.run()  # transport stdio par defaut
