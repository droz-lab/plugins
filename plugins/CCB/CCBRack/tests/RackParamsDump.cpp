// CCBTests --params : liste tous les parametres de CCB Rack (ID, plage, defaut).
#include "RackHost.h"
#include <cstdio>

int dumpRackParams()
{
    ccbtest::RackHost h;
    for (auto* p : h.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            const auto r = rp->getNormalisableRange();
            juce::String extra;
            if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (rp)) extra = c->choices.joinIntoString ("|");
            std::printf ("%-22s %10.2f %10.2f  def %8.2f  %s\n", rp->getParameterID().toRawUTF8(), r.start, r.end,
                         r.convertFrom0to1 (rp->getDefaultValue()), extra.toRawUTF8());
        }
    return 0;
}
