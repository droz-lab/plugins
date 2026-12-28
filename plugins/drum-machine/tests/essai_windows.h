// Essai temporaire : un lecteur d'accessibilite (UIA) branche sur la fenetre, comme en branchent des utilitaires Windows.
#pragma once
#if JUCE_WINDOWS
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <uiautomation.h>
#pragma comment(lib, "uiautomationcore.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")

namespace essai
{
struct Oreille final : IUIAutomationStructureChangedEventHandler, IUIAutomationPropertyChangedEventHandler, IUIAutomationFocusChangedEventHandler, IUIAutomationEventHandler
{
    std::atomic<long> n { 0 }, structure { 0 };
    HRESULT STDMETHODCALLTYPE QueryInterface (REFIID r, void** o) override
    {
        if (r == __uuidof (IUnknown) || r == __uuidof (IUIAutomationStructureChangedEventHandler)) *o = static_cast<IUIAutomationStructureChangedEventHandler*> (this);
        else if (r == __uuidof (IUIAutomationPropertyChangedEventHandler)) *o = static_cast<IUIAutomationPropertyChangedEventHandler*> (this);
        else if (r == __uuidof (IUIAutomationFocusChangedEventHandler)) *o = static_cast<IUIAutomationFocusChangedEventHandler*> (this);
        else if (r == __uuidof (IUIAutomationEventHandler)) *o = static_cast<IUIAutomationEventHandler*> (this);
        else { *o = nullptr; return E_NOINTERFACE; }
        return S_OK;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
    ULONG STDMETHODCALLTYPE Release() override { return 2; }
    HRESULT STDMETHODCALLTYPE HandleStructureChangedEvent (IUIAutomationElement*, StructureChangeType, SAFEARRAY*) override { ++n; ++structure; return S_OK; }
    HRESULT STDMETHODCALLTYPE HandlePropertyChangedEvent (IUIAutomationElement*, PROPERTYID, VARIANT) override { ++n; return S_OK; }
    HRESULT STDMETHODCALLTYPE HandleFocusChangedEvent (IUIAutomationElement*) override { ++n; return S_OK; }
    HRESULT STDMETHODCALLTYPE HandleAutomationEvent (IUIAutomationElement*, EVENTID) override { ++n; return S_OK; }
};

struct Lecteur
{
    explicit Lecteur (HWND h) : fil ([this, h] { tourner (h); }) {}
    ~Lecteur() { fin = true; fil.join(); }
    void tourner (HWND h)
    {
        CoInitializeEx (nullptr, COINIT_MULTITHREADED);
        IUIAutomation* a = nullptr;
        if (FAILED (CoCreateInstance (__uuidof (CUIAutomation), nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS (&a)))) { std::printf ("  pas de UIA\n"); return; }
        IUIAutomationElement* racine = nullptr;
        a->ElementFromHandle (h, &racine);
        static Oreille o;
        PROPERTYID p[] = { UIA_RangeValueValuePropertyId, UIA_ValueValuePropertyId, UIA_NamePropertyId, UIA_ToggleToggleStatePropertyId };
        const HRESULT r1 = a->AddStructureChangedEventHandler (racine, TreeScope_Subtree, nullptr, &o);
        const HRESULT r2 = a->AddPropertyChangedEventHandlerNativeArray (racine, TreeScope_Subtree, nullptr, &o, p, 4);
        a->AddFocusChangedEventHandler (nullptr, &o);
        a->AddAutomationEventHandler (UIA_LayoutInvalidatedEventId, racine, TreeScope_Subtree, nullptr, &o);
        std::printf ("  lecteur branche %08lx %08lx\n", (unsigned long) r1, (unsigned long) r2);
        IUIAutomationCondition* tout = nullptr;
        a->CreateTrueCondition (&tout);
        double pire = 0.0;
        int tours = 0, nb = 0;
        while (! fin && racine != nullptr)
        {
            const double t = juce::Time::getMillisecondCounterHiRes();
            IUIAutomationElementArray* v = nullptr;
            racine->FindAll (TreeScope_Descendants, tout, &v);
            if (v != nullptr)
            {
                v->get_Length (&nb);
                for (int i = 0; i < nb && ! fin; ++i)
                {
                    IUIAutomationElement* e = nullptr;
                    v->GetElement (i, &e);
                    if (e != nullptr) { BSTR s = nullptr; RECT q; e->get_CurrentName (&s); SysFreeString (s); e->get_CurrentBoundingRectangle (&q); e->Release(); }
                }
                v->Release();
            }
            pire = std::max (pire, juce::Time::getMillisecondCounterHiRes() - t);
            ++tours;
            Sleep (500);
        }
        std::printf ("  lecteur : %d elements, %d tours, tour le plus long %.0f ms, %ld avis recus (%ld de structure)\n", nb, tours, pire, o.n.load(), o.structure.load());
        a->RemoveAllEventHandlers();
        if (tout) tout->Release();
        if (racine) racine->Release();
        a->Release();
        CoUninitialize();
    }
    std::atomic<bool> fin { false };
    std::thread fil;
};

/** La main : elle tourne des reglages et change de page, comme Zomban. */
struct Main final : juce::Timer
{
    Main (PluginProcessor& proc, PluginEditor& ed, double s) : p (proc), e (ed), finMs (juce::Time::getMillisecondCounterHiRes() + s * 1000.0) { startTimer (10); }
    void timerCallback() override
    {
        const double t = juce::Time::getMillisecondCounterHiRes();
        if (avant > 0.0) { trou = std::max (trou, t - avant); if (t - avant > 200.0) { ++trous; somme += t - avant; } }
        if (t > finMs) { stopTimer(); fini = true; return; }
        ++n;
        if (n % 150 == 0) e.ouvrir ((n / 150) % 3);
        if (n % 40 == 0) e.choisirPiste ((n / 40) % 16);
        if (n % 97 == 0) e.montrer ((n / 97) % 4);
        auto* q = p.getParameters()[(n / 20 * 7) % p.getParameters().size()];
        if (n % 20 == 0) q->beginChangeGesture();
        q->setValueNotifyingHost ((float) (n % 20) / 19.0f);
        if (n % 20 == 19) q->endChangeGesture();
        const double d = juce::Time::getMillisecondCounterHiRes() - t;
        pire = std::max (pire, d);
        avant = juce::Time::getMillisecondCounterHiRes();
    }
    PluginProcessor& p;
    PluginEditor& e;
    double finMs, avant = 0.0, trou = 0.0, pire = 0.0, somme = 0.0;
    int n = 0, trous = 0;
    bool fini = false;
};

/** La boucle de messages de l'hote. */
inline void pomper (const std::function<bool()>& encore)
{
    while (encore())
    {
        MSG g;
        while (PeekMessage (&g, nullptr, 0, 0, PM_REMOVE)) { TranslateMessage (&g); DispatchMessage (&g); }
        MsgWaitForMultipleObjects (0, nullptr, FALSE, 5, QS_ALLINPUT);
    }
}

inline int lancer()
{
    for (const int cas : { 0, 1, 2 })
    {
        std::printf ("== %s\n", cas == 0 ? "sans lecteur" : cas == 1 ? "avec lecteur" : "avec lecteur, fenetre muette pour lui");
        PluginProcessor p;
        p.setRateAndBufferSizeDetails (48000.0, 512);
        p.prepareToPlay (48000.0, 512);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditorAndMakeActive());
        if (cas == 2) ed->setAccessible (false);
        ed->addToDesktop (0);
        ed->setVisible (true);
        {
            std::unique_ptr<Lecteur> l;
            if (cas > 0) l = std::make_unique<Lecteur> ((HWND) ed->getWindowHandle());
            Main m (p, dynamic_cast<PluginEditor&> (*ed), 45.0);
            pomper ([&] { return ! m.fini; });
            std::printf ("  %d gestes en 45 s, geste le plus long %.0f ms, trou le plus long %.0f ms, %d trous de plus de 200 ms (%.1f s)\n", m.n, m.pire, m.trou, m.trous, m.somme / 1000.0);
            // le lecteur peut attendre une reponse de ce fil : on continue a le servir pendant qu'il s'arrete
            if (l != nullptr)
            {
                l->fin = true;
                std::atomic<bool> parti { false };
                std::thread att ([&] { l->fil.join(); parti = true; });
                pomper ([&] { return ! parti.load(); });
                att.join();
                l->fil = std::thread ([] {});
            }
        }
        p.editorBeingDeleted (ed.get());
        ed = nullptr;
    }
    return 1; // toujours rouge : ctest montre alors tout ce qui est ecrit
}
} // namespace essai
#endif
