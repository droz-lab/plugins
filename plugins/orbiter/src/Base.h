#pragma once

#include <string>

namespace compost
{
struct Base;
}

namespace gen
{
/** La base de Compost (chargee au premier appel, quelques Mo : jamais depuis le fil audio). */
const compost::Base& base();

/** Point decimal "C" le temps d'un calcul (le lecteur JSON du moteur suit la langue de l'hote). */
class LocaleC
{
public:
    LocaleC();
    ~LocaleC();
    LocaleC (const LocaleC&) = delete;
    LocaleC& operator= (const LocaleC&) = delete;

private:
#if defined(_WIN32)
    std::string ancienne;
    int mode = 0;
#else
    void* neuve = nullptr;
    void* precedente = nullptr;
#endif
};
} // namespace gen
