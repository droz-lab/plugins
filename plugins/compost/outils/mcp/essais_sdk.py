"""Essai de bout en bout du serveur MCP : un client du SDK officiel lance serveur.py en stdio et appelle les trois
outils. Usage : python essais_sdk.py <chemin de la ligne de commande compost>

Lance par ctest (test compost_mcp_sdk). Sans le SDK (`pip install -r requirements.txt`), l'essai est saute : code 77.
"""

from __future__ import annotations

import asyncio
import os
import sys
import tempfile
from pathlib import Path

ICI = Path(__file__).resolve().parent

try:
    from mcp import Client, StdioServerParameters
except ImportError:
    print("SDK mcp absent : essai saute (pip install -r requirements.txt)")
    sys.exit(77)

echecs = 0


def verifier(condition: bool, message: str) -> None:
    global echecs
    if not condition:
        echecs += 1
        print("ECHEC :", message)


def texte(resultat) -> str:
    return "\n".join(getattr(b, "text", "") for b in resultat.content)


async def essais(cli: str, sortie: str) -> None:
    env = dict(os.environ, COMPOST_CLI=cli, COMPOST_SORTIE=sortie)
    env.pop("COMPOST_SAVOIR", None)
    params = StdioServerParameters(command=sys.executable, args=[str(ICI / "serveur.py")], env=env)
    async with Client(params) as client:
        outils = sorted(t.name for t in (await client.list_tools()).tools)
        verifier(outils == ["analyser_suite", "catalogue_progressions", "critiquer_composition", "expliquer_regle",
                            "formes_du_morceau", "generer_progression", "navigateur_progressions"],
                 f"outils : {outils}")

        r = await client.call_tool("navigateur_progressions", {"mode": "ionien", "etiquettes": ["style-jazz"], "k": 3,
                                                               "rang": 0.4, "identifiant": "p1:I vi ii V"})
        verifier(not r.is_error and "styles : style-jazz 1.00" in texte(r) and "p1:I vi ii V" in texte(r),
                 "navigateur : " + texte(r))

        r = await client.call_tool("formes_du_morceau", {"etiquettes": ["style-electro"]})
        verifier(not r.is_error and "Electro : montee et drop" in texte(r), "formes : " + texte(r))

        r = await client.call_tool("catalogue_progressions", {"mode": "ionien", "style": "rock-pop-folk", "k": 3})
        verifier(not r.is_error and "progressions permises : 294 ; listees : 3 ;" in texte(r), "catalogue : " + texte(r))

        r = await client.call_tool("expliquer_regle", {"identifiant": "surprise-inclinaison"})
        verifier(not r.is_error and "niveau : " in texte(r) and "test : progression" in texte(r), texte(r))

        r = await client.call_tool("expliquer_regle", {"identifiant": "export"})
        verifier(r.is_error and "identifiants voisins" in texte(r), "regle inconnue : " + texte(r))

        r = await client.call_tool("analyser_suite", {"accords": ["i", "iv", "V7", "i"], "tonique": "la",
                                                      "mode": "mineur-harmonique", "style": "rock-pop-folk",
                                                      "sons": 4})
        verifier(not r.is_error and "V7" in texte(r) and "cout :" in texte(r), "analyser : " + texte(r))

        r = await client.call_tool("analyser_suite", {"accords": ["i", "X9"], "tonique": "la", "mode": "eolien",
                                                      "style": "rock-pop-folk"})
        verifier(r.is_error and "accord 2 de la suite" in texte(r), "accord illisible : " + texte(r))

        r = await client.call_tool("generer_progression", {"tonique": "re", "mode": "dorien",
                                                           "style": "jazz-funk-hiphop", "graine": 11, "nom": "essai"})
        verifier(not r.is_error and (Path(sortie) / "essai.mid").is_file() and (Path(sortie) / "essai.json").is_file(),
                 "generer : " + texte(r))

        r = await client.call_tool("generer_progression", {"recette": {
            "recette": 1, "tonique": "la", "mode": "eolien", "style": "electro", "tempo": 120, "graine": 1,
            "sections": [{"mesures": 4}]}, "nom": "seule", "voix": "3"})
        verifier(not r.is_error and (Path(sortie) / "seule.mid").is_file(), "recette seule : " + texte(r))

        r = await client.call_tool("analyser_suite", {"accords": ["i", "iv"], "tonique": "la", "mode": "eolien",
                                                      "style": "rock-pop-folk", "voix": "3"})
        verifier(not r.is_error and "Voix : 3" in texte(r), "voix en texte : " + texte(r))

        r = await client.call_tool("critiquer_composition", {"recette": {
            "recette": 1, "tonique": "do", "mode": "ionien", "style": "rock-pop-folk", "tempo": 100, "graine": 3,
            "mesure": "4/4", "harmonie": {"sons": 3, "boucle": False},
            "sections": [{"nom": "A", "mesures": 4, "progression": ["I", "ii", "iii", "IV"]}],
            "voix": {"nombre": 3, "texture": "independantes", "tessitures": [["sol3", "sol5"]]}}})
        verifier(not r.is_error and "voix-paralleles" in texte(r) and "conseillee" in texte(r), "critique : " + texte(r))

        r = await client.call_tool("generer_progression", {"tonique": "re", "mode": "dorien", "style": "aucun"})
        verifier(r.is_error and "style" in texte(r), "style inconnu : " + texte(r))


if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("usage : python essais_sdk.py <chemin de la ligne de commande compost>")
        sys.exit(2)
    with tempfile.TemporaryDirectory(prefix="compost-mcp-") as d:
        asyncio.run(essais(sys.argv[1], d))
    print("serveur MCP :", "ok" if echecs == 0 else f"{echecs} echec(s)")
    sys.exit(1 if echecs else 0)
