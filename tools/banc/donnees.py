#!/usr/bin/env python3
"""Banc d'essai : fabrique ce que juce_add_binary_data donne au plugin (CompostSavoir, CompostBanque), sans l'outil natif
de JUCE. Usage : donnees.py <plugins/compost> <dossier de sortie>"""
import pathlib
import re
import sys

compost, sortie = pathlib.Path(sys.argv[1]).resolve(), pathlib.Path(sys.argv[2])
sortie.mkdir(parents=True, exist_ok=True)


def ecrire(nom, texte):
    f = sortie / nom
    if not f.exists() or f.read_text(encoding="utf-8") != texte:
        f.write_text(texte, encoding="utf-8")


def identifiant(nom):  # la regle de JUCE : tout ce qui n'est ni lettre ni chiffre devient _, sans doublon
    n = re.sub(r"_+", "_", re.sub(r"[^A-Za-z0-9]", "_", nom))
    return "_" + n if n[0].isdigit() else n


def paquet(espace, entete, fichiers):
    declarations, corps, cas = [], [], []
    for f in fichiers:
        n = identifiant(f.name)
        taille = f.stat().st_size
        declarations.append(f"extern const char* {n}; constexpr int {n}Size = {taille};")
        octets = ",".join(map(str, f.read_bytes()))
        corps.append(f"static const unsigned char d_{n}[] = {{{octets},0}};\nconst char* {n} = (const char*) d_{n};")
        cas.append(f'{{ "{n}", "{f.name}", {n}Size, &{n} }}')
    ecrire(entete + ".h", "#pragma once\nnamespace " + espace + " {\n" + "\n".join(declarations) + f"""
constexpr int namedResourceListSize = {len(fichiers)};
extern const char* namedResourceList[];
extern const char* originalFilenames[];
const char* getNamedResource (const char*, int& taille);
const char* getNamedResourceOriginalFilename (const char*);
}}
""")
    noms = ",".join('"' + identifiant(f.name) + '"' for f in fichiers)
    origines = ",".join('"' + f.name + '"' for f in fichiers)
    ecrire(entete + ".cpp", f'#include "{entete}.h"\n#include <cstring>\nnamespace {espace} {{\n' + "\n".join(corps) + f"""
const char* namedResourceList[] = {{ {noms} }};
const char* originalFilenames[] = {{ {origines} }};
struct R {{ const char* n; const char* o; int t; const char** d; }};
static const R tous[] = {{ {", ".join(cas)} }};
const char* getNamedResource (const char* n, int& t) {{ for (const auto& r : tous) if (! std::strcmp (r.n, n)) {{ t = r.t; return *r.d; }} t = 0; return nullptr; }}
const char* getNamedResourceOriginalFilename (const char* n) {{ for (const auto& r : tous) if (! std::strcmp (r.n, n)) return r.o; return nullptr; }}
}}
""")


savoir = sorted((compost / "savoir").rglob("*.json"))
paquet("CompostSavoir", "CompostSavoir", savoir)
paquet("CompostBanque", "CompostBanque", sorted((compost / "recettes/banque").glob("*.json")))  # le repertoire, et tout ce qui le complete
lignes = "\n".join(f'    {{ "{f.relative_to(compost / "savoir").as_posix()}", "{f.name}" }},' for f in savoir)
ecrire("CompostSavoirNoms.h", "#pragma once\nstatic constexpr const char* compostSavoirNoms[][2] = {\n" + lignes + "\n};\n")
