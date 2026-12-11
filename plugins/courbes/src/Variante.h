#pragma once

/** Biocycles se compile en deux plugins a partir des memes sources :
    - Droz Biocycles (dossier courbes) : instrument, la chaine commence par un synthe ;
    - Droz Biocycles FX (dossier biocycles-fx, BIOCYCLES_FX=1) : effet avec entree audio, la chaine traite
      le son de la piste (audio, instrument ou bus). Sans plugin charge, le son passe tel quel. */
#ifndef BIOCYCLES_FX
 #define BIOCYCLES_FX 0
#endif

namespace variante
{
constexpr bool fx = BIOCYCLES_FX != 0;
constexpr const char* titre = fx ? "Biocycles FX" : "Biocycles";
}
