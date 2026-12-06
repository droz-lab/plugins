#include "GridView.h"
#include "ShaperHost.h"
#include "ui/CCBLookAndFeel.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace shaper
{

namespace
{
    namespace col = ccb::colours;
    using L = ccb::CCBLookAndFeel;

    juce::String fr (const char* t) { return juce::String::fromUTF8 (t); }
    bool nearInt (double v) { return std::abs (v - std::round (v)) < 1.0e-6; }

    const juce::Colour head = col::cyan;
    constexpr float pointRadius = 4.0f, hitRadius = 8.0f;

    /** Petit cadenas (verrou d'un pas). */
    void drawLock (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool closed)
    {
        const float s = juce::jmin (r.getWidth(), r.getHeight());
        auto body = juce::Rectangle<float> (s * 0.62f, s * 0.46f).withCentre ({ r.getCentreX(), r.getCentreY() + s * 0.16f });
        juce::Path shackle;
        const float sw = body.getWidth() * 0.62f;
        const float top = body.getY() - s * 0.32f;
        const float lift = closed ? 0.0f : s * 0.12f;
        shackle.startNewSubPath (body.getCentreX() - sw * 0.5f, body.getY());
        shackle.lineTo (body.getCentreX() - sw * 0.5f, top + sw * 0.5f - lift);
        shackle.addArc (body.getCentreX() - sw * 0.5f, top - lift, sw, sw, -juce::MathConstants<float>::halfPi,
                        juce::MathConstants<float>::halfPi, false);
        if (closed) shackle.lineTo (body.getCentreX() + sw * 0.5f, body.getY());
        g.setColour (c);
        g.strokePath (shackle, juce::PathStrokeType (1.4f));
        if (closed) g.fillRoundedRectangle (body, 1.5f);
        else        g.drawRoundedRectangle (body, 1.5f, 1.2f);
    }
}

juce::Colour hostAccent (const ShaperHost& h)
{
    return h.accent.isTransparent() ? col::magenta : h.accent;
}

GridView::GridView (ShaperHost& p) : proc (p)
{
    setWantsKeyboardFocus (true);
    setMouseClickGrabsKeyboardFocus (true);
    setRepaintsOnMouseActivity (false);
}

const Pattern& GridView::pattern() const { return proc.getStore().editPattern(); }
int GridView::slot() const { return editIndex; }

template <typename F>
void GridView::modify (F&& f)
{
    auto& st = proc.getStore();
    if (! gestureOpen) st.beginEdit();
    f (st.edit());
    st.commit();
    repaint();
    if (onEdited) onEdited();
}

void GridView::beginGesture()
{
    gestureOpen = true;
    proc.getStore().beginEdit();
}

void GridView::endGesture()
{
    gestureOpen = false;
}

//==============================================================================
juce::Rectangle<float> GridView::plotArea() const
{
    auto r = getLocalBounds().toFloat();
    r.removeFromBottom ((float) stripHeight + 4.0f);
    return r.reduced (1.0f, 8.0f);
}

juce::Rectangle<float> GridView::stripArea() const
{
    auto r = getLocalBounds().toFloat();
    return r.removeFromBottom ((float) stripHeight).reduced (1.0f, 0.0f);
}

float GridView::stepWidth() const { return plotArea().getWidth() / (float) juce::jmax (1, pattern().numSteps); }
float GridView::xFor (int step, float local) const { return plotArea().getX() + ((float) step + local) * stepWidth(); }
float GridView::yFor (float level) const { const auto p = plotArea(); return p.getBottom() - level * p.getHeight(); }
float GridView::levelAt (float y) const { const auto p = plotArea(); return juce::jlimit (0.0f, 1.0f, (p.getBottom() - y) / p.getHeight()); }

int GridView::stepAt (float x) const
{
    const int n = pattern().numSteps;
    return juce::jlimit (0, n - 1, (int) std::floor ((x - plotArea().getX()) / stepWidth()));
}

float GridView::localAt (float x, int step) const
{
    return juce::jlimit (0.0f, 1.0f, (x - plotArea().getX()) / stepWidth() - (float) step);
}

float GridView::pointX (int step, const ShapePoint& pt, int rep) const
{
    const int n = juce::jmax (1, pattern().steps[(size_t) step].ratchet);
    return xFor (step, ((float) rep + pt.x) / (float) n);
}

float GridView::snapX (float baseX, int) const
{
    if (! proc.snap) return juce::jlimit (0.0f, 1.0f, baseX);
    return juce::jlimit (0.0f, 1.0f, std::round (baseX * 4.0f) / 4.0f);
}

float GridView::snapY (float level) const
{
    if (! proc.snap) return juce::jlimit (0.0f, 1.0f, level);
    return juce::jlimit (0.0f, 1.0f, std::round (level * 20.0f) / 20.0f);
}

//==============================================================================
GridView::Hit GridView::hitTestAt (juce::Point<float> pos) const
{
    Hit h;
    const auto& p = pattern();
    if (! plotArea().expanded (0.0f, 6.0f).contains (pos))
        return h;
    h.step = stepAt (pos.x);

    float best = hitRadius;
    // Le pas survole d'abord : a egalite (bords communs), son point gagne
    for (int s : { h.step, h.step - 1, h.step + 1 })
    {
        if (s < 0 || s >= p.numSteps) continue;
        const auto& st = p.steps[(size_t) s];
        for (int rep = 0; rep < st.ratchet; ++rep)
            for (int i = 0; i < (int) st.points.size(); ++i)
            {
                const auto& pt = st.points[(size_t) i];
                const float d = pos.getDistanceFrom ({ pointX (s, pt, rep), yFor (pt.y) });
                if (d < best) { best = d; h.point = { s, i }; }
            }
    }
    if (h.point.step >= 0)
        return h;

    // Losange de courbure au milieu des segments du pas survole
    const auto& st = p.steps[(size_t) h.step];
    const int n = juce::jmax (1, st.ratchet);
    const float local = localAt (pos.x, h.step);
    const int rep = juce::jlimit (0, n - 1, (int) (local * (float) n));
    for (int i = 0; i + 1 < (int) st.points.size(); ++i)
    {
        const auto& a = st.points[(size_t) i];
        const auto& b = st.points[(size_t) i + 1];
        if (b.x - a.x < 0.04f || std::abs (b.y - a.y) < 0.02f) continue;
        const float mx = (a.x + b.x) * 0.5f;
        const juce::Point<float> c (xFor (h.step, ((float) rep + mx) / (float) n), yFor (st.evaluateBase (mx)));
        if (pos.getDistanceFrom (c) < hitRadius)
            h.curveHandle = { h.step, i };
    }
    return h;
}

std::vector<int> GridView::targetSteps() const
{
    const int n = pattern().numSteps;
    std::vector<int> r;
    if (selection.empty())
    {
        for (int i = 0; i < n; ++i) r.push_back (i);
        return r;
    }
    int lo = n, hi = -1;
    for (const auto& s : selection)
        if (s.step < n) { lo = juce::jmin (lo, s.step); hi = juce::jmax (hi, s.step); }
    for (int i = lo; i <= hi; ++i) r.push_back (i);
    return r;
}

//==============================================================================
void GridView::mouseDown (const juce::MouseEvent& e)
{
    downPos = lastPos = e.position;
    if (stripArea().contains (e.position))
    {
        stripClick (e);
        return;
    }
    const int s = stepAt (e.position.x);
    if (e.mods.isPopupMenu())
    {
        showContextMenu (s, e.position);
        return;
    }

    beginGesture();
    lastPaintStep = -1;
    if (e.mods.isCommandDown())
    {
        drag = e.mods.isShiftDown() ? Drag::paintRamp : Drag::paintTriangle;
        paintSteps (s, s, snapY (levelAt (e.position.y)), e.position);
        lastPaintStep = s;
        return;
    }
    if (e.mods.isShiftDown())
    {
        drag = Drag::paintFlat;
        paintSteps (s, s, snapY (levelAt (e.position.y)), e.position);
        lastPaintStep = s;
        return;
    }
    if (e.mods.isAltDown())
    {
        drag = Drag::bendSweep;
        return;
    }

    const auto h = hitTestAt (e.position);
    if (h.point.step >= 0)
    {
        if (std::find (selection.begin(), selection.end(), h.point) == selection.end())
            selection = { h.point };
        drag = Drag::movePoints;
        dragStart.clear();
        for (const auto& ref : selection)
        {
            const auto& pts = pattern().steps[(size_t) ref.step].points;
            if (ref.index < (int) pts.size())
                dragStart.push_back ({ ref, pts[(size_t) ref.index].x, pts[(size_t) ref.index].y });
        }
    }
    else if (h.curveHandle.step >= 0)
    {
        drag = Drag::bend;
        dragCurve = h.curveHandle;
    }
    else
    {
        drag = Drag::pendingClick;
    }
    repaint();
}

void GridView::mouseDrag (const juce::MouseEvent& e)
{
    const auto pos = e.position;
    switch (drag)
    {
        case Drag::pendingClick:
            if (pos.getDistanceFrom (downPos) < 4.0f) break;
            drag = Drag::marquee;
            if (! e.mods.isShiftDown()) selection.clear();
            [[fallthrough]];
        case Drag::marquee:
        {
            marquee = juce::Rectangle<float> (downPos, pos);
            selection.clear();
            const auto& p = pattern();
            for (int s = 0; s < p.numSteps; ++s)
            {
                const auto& st = p.steps[(size_t) s];
                for (int i = 0; i < (int) st.points.size(); ++i)
                    for (int rep = 0; rep < st.ratchet; ++rep)
                        if (marquee.contains (pointX (s, st.points[(size_t) i], rep), yFor (st.points[(size_t) i].y)))
                        {
                            selection.push_back ({ s, i });
                            break;
                        }
            }
            repaint();
            break;
        }

        case Drag::movePoints:
        {
            const auto d = pos - downPos;
            const float dy = -d.y / plotArea().getHeight();
            // Ordre de traitement : les voisins sont deja a jour quand on borne
            auto order = dragStart;
            std::sort (order.begin(), order.end(), [right = d.x > 0.0f] (const Start& a, const Start& b)
            {
                if (a.ref.step != b.ref.step) return right ? a.ref.step > b.ref.step : a.ref.step < b.ref.step;
                return right ? a.ref.index > b.ref.index : a.ref.index < b.ref.index;
            });
            modify ([&] (Pattern& p)
            {
                for (const auto& s : order)
                {
                    auto& pts = p.steps[(size_t) s.ref.step].points;
                    if (s.ref.index >= (int) pts.size()) continue;
                    auto& pt = pts[(size_t) s.ref.index];
                    pt.y = snapY (s.y + dy);
                    const bool endpoint = s.ref.index == 0 || s.ref.index == (int) pts.size() - 1;
                    if (! endpoint)
                    {
                        const float w = stepWidth() / (float) juce::jmax (1, p.steps[(size_t) s.ref.step].ratchet);
                        const float x = snapX (s.x + d.x / w, s.ref.step);
                        pt.x = juce::jlimit (pts[(size_t) s.ref.index - 1].x, pts[(size_t) s.ref.index + 1].x, x);
                    }
                }
            });
            break;
        }

        case Drag::bend:
        {
            const float up = lastPos.y - pos.y;
            modify ([&] (Pattern& p)
            {
                auto& pts = p.steps[(size_t) dragCurve.step].points;
                if (dragCurve.index + 1 >= (int) pts.size()) return;
                auto& a = pts[(size_t) dragCurve.index];
                const auto& b = pts[(size_t) dragCurve.index + 1];
                const float dir = b.y >= a.y ? -1.0f : 1.0f;
                a.curve = juce::jlimit (-1.0f, 1.0f, a.curve + dir * up * 0.012f);
            });
            break;
        }

        case Drag::bendSweep:
        {
            const int s = stepAt (pos.x);
            const auto& st = pattern().steps[(size_t) s];
            const float local = localAt (pos.x, s) * (float) st.ratchet;
            bendAt (s, local - std::floor (local), lastPos.y - pos.y);
            break;
        }

        case Drag::paintFlat:
        case Drag::paintTriangle:
        case Drag::paintRamp:
        {
            const int s = stepAt (pos.x);
            paintSteps (lastPaintStep < 0 ? s : lastPaintStep, s, snapY (levelAt (pos.y)), pos);
            lastPaintStep = s;
            break;
        }

        case Drag::none:
            break;
    }
    lastPos = pos;
}

void GridView::mouseUp (const juce::MouseEvent& e)
{
    if (drag == Drag::pendingClick)
    {
        // Clic simple dans le vide : nouveau point
        const int s = stepAt (e.position.x);
        const auto& st = pattern().steps[(size_t) s];
        const int n = juce::jmax (1, st.ratchet);
        const float local = localAt (e.position.x, s) * (float) n;
        const float bx = snapX (local - std::floor (juce::jmin (local, (float) n - 0.0001f)), s);
        const float y = snapY (levelAt (e.position.y));
        int newIndex = -1;
        modify ([&] (Pattern& p)
        {
            auto& pts = p.steps[(size_t) s].points;
            for (int i = 0; i < (int) pts.size(); ++i)
                if (std::abs (pts[(size_t) i].x - bx) < 1.0e-4f)
                {
                    pts[(size_t) i].y = y;
                    newIndex = i;
                    return;
                }
            if ((int) pts.size() >= maxPointsPerStep) return;
            auto it = std::upper_bound (pts.begin(), pts.end(), bx, [] (float x, const ShapePoint& q) { return x < q.x; });
            const float c = it != pts.begin() ? std::prev (it)->curve : 0.0f;
            newIndex = (int) std::distance (pts.begin(), it);
            pts.insert (it, { bx, y, c });
        });
        selection.clear();
        if (newIndex >= 0) selection.push_back ({ s, newIndex });
    }
    drag = Drag::none;
    marquee = {};
    endGesture();
    repaint();
}

void GridView::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto h = hitTestAt (e.position);
    if (h.point.step < 0) return;
    deletePoint (h.point);
}

void GridView::deletePoint (PointRef ref)
{
    modify ([ref] (Pattern& p)
    {
        auto& v = p.steps[(size_t) ref.step].points;
        if (ref.index < 0 || ref.index >= (int) v.size()) return;
        if (v.size() <= 2)
        {
            // Plus que les deux bords : le pas devient plat au niveau de l'autre point
            const float y = v[(size_t) (ref.index == 0 ? 1 : 0)].y;
            v = shapes::flat (y).points;
            return;
        }
        // Bord supprime : le nettoyage (commit) recree un bord au niveau du point
        // suivant (debut) ou precedent (fin)
        v.erase (v.begin() + ref.index);
    });
    selection.clear();
}

void GridView::mouseMove (const juce::MouseEvent& e)
{
    auto h = hitTestAt (e.position);
    if (stripArea().contains (e.position))
        h.step = stepAt (e.position.x);
    if (! (h.point == hover.point) || ! (h.curveHandle == hover.curveHandle) || h.step != hover.step)
    {
        hover = h;
        repaint();
    }
    lastPos = e.position;
    setMouseCursor (h.point.step >= 0 || h.curveHandle.step >= 0 ? juce::MouseCursor::DraggingHandCursor
                                                                 : juce::MouseCursor::CrosshairCursor);
}

void GridView::mouseExit (const juce::MouseEvent&)
{
    hover = {};
    repaint();
}

//==============================================================================
void GridView::paintSteps (int from, int to, float level, juce::Point<float> pos)
{
    if (from > to) std::swap (from, to);
    juce::ignoreUnused (pos);
    modify ([&] (Pattern& p)
    {
        for (int s = from; s <= to; ++s)
        {
            auto& st = p.steps[(size_t) s];
            Step shape;
            if (drag == Drag::paintTriangle)  shape = shapes::triangle (0.5f, level);
            else if (drag == Drag::paintRamp) shape = shapes::decay (0.0f, level);   // toujours descendantes
            else                              shape = shapes::flat (level);
            st.points = shape.points;
        }
    });
}

void GridView::bendAt (int step, float baseX, float deltaUp)
{
    modify ([&] (Pattern& p)
    {
        auto& pts = p.steps[(size_t) step].points;
        for (int i = 0; i + 1 < (int) pts.size(); ++i)
        {
            auto& a = pts[(size_t) i];
            const auto& b = pts[(size_t) i + 1];
            if (baseX < a.x || baseX > b.x || b.x - a.x < 1.0e-4f) continue;
            if (std::abs (b.y - a.y) < 0.01f) continue;
            const float dir = b.y >= a.y ? -1.0f : 1.0f;
            a.curve = juce::jlimit (-1.0f, 1.0f, a.curve + dir * deltaUp * 0.012f);
            break;
        }
    });
}

//==============================================================================
void GridView::stripClick (const juce::MouseEvent& e)
{
    const int s = stepAt (e.position.x);
    const auto strip = stripArea();
    const bool ratchetRow = e.position.y < strip.getY() + strip.getHeight() * 0.5f;
    const bool back = e.mods.isPopupMenu();
    modify ([&] (Pattern& p)
    {
        auto& st = p.steps[(size_t) s];
        if (ratchetRow)
            st.ratchet = back ? (st.ratchet + 2) % 4 + 1 : st.ratchet % 4 + 1;
        else
            st.locked = ! st.locked;
    });
}

void GridView::showContextMenu (int s, juce::Point<float> pos)
{
    const auto& p = pattern();
    const auto& st = p.steps[(size_t) s];
    const auto h = hitTestAt (pos);
    auto& store = proc.getStore();

    juce::PopupMenu m, ratchet, grid;
    m.addSectionHeader ("PAS " + juce::String (s + 1));
    for (int r = 1; r <= 4; ++r)
        ratchet.addItem (100 + r, juce::String::fromUTF8 ("×") + juce::String (r), true, st.ratchet == r);
    m.addSubMenu ("Ratchet", ratchet);
    m.addItem (2, fr ("Verrouiller le pas"), true, st.locked);
    m.addItem (3, fr ("Copier le pas"));
    m.addItem (4, fr ("Coller sur ce pas"), ! store.stepClipboard.empty());
    m.addItem (5, fr ("Plein (100 %)"));
    m.addItem (6, fr ("Silence (0 %)"));
    if (h.point.step >= 0)
        m.addItem (7, fr ("Supprimer le point"));
    if (! selection.empty())
    {
        m.addSectionHeader (fr ("SÉLECTION"));
        m.addItem (20, fr ("Décaler d'un pas à gauche"));
        m.addItem (21, fr ("Décaler d'un pas à droite"));
        m.addItem (22, fr ("Inverser (haut / bas)"));
        m.addItem (23, fr ("Symétriser (gauche / droite)"));
        m.addItem (24, fr ("Copier"));
        m.addItem (25, fr ("Supprimer les points"));
    }
    m.addSeparator();
    grid.addItem (30, "Binaire", true, p.grid == GridMode::binary);
    grid.addItem (31, "Triolet", true, p.grid == GridMode::triplet);
    grid.addItem (32, fr ("Pointé"), true, p.grid == GridMode::dotted);
    m.addSubMenu ("Grille", grid);
    m.addItem (40, "Snap", true, proc.snap);

    juce::Component::SafePointer<GridView> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                         .withTargetScreenArea ({ localPointToGlobal (pos.toInt()), { 1, 1 } }),
                     [safe, s, h] (int r)
    {
        if (safe == nullptr || r == 0) return;
        auto& self = *safe;
        auto& store2 = self.proc.getStore();
        switch (r)
        {
            case 2: self.modify ([s] (Pattern& q) { q.steps[(size_t) s].locked = ! q.steps[(size_t) s].locked; }); break;
            case 3: store2.stepClipboard = { self.pattern().steps[(size_t) s] }; break;
            case 4:
                self.modify ([s, &store2] (Pattern& q)
                {
                    for (size_t k = 0; k < store2.stepClipboard.size() && s + (int) k < q.numSteps; ++k)
                    {
                        const bool lock = q.steps[(size_t) s + k].locked;
                        q.steps[(size_t) s + k] = store2.stepClipboard[k];
                        q.steps[(size_t) s + k].locked = lock;
                    }
                });
                break;
            case 5: self.modify ([s] (Pattern& q) { q.steps[(size_t) s].points = shapes::flat (1.0f).points; }); break;
            case 6: self.modify ([s] (Pattern& q) { q.steps[(size_t) s].points = shapes::off().points; }); break;
            case 7: self.deletePoint (h.point); break;
            case 20: self.shiftSteps (-1); break;
            case 21: self.shiftSteps (1); break;
            case 22: self.invertSteps(); break;
            case 23: self.mirrorSteps(); break;
            case 24: self.copySteps(); break;
            case 25: self.deleteSelection(); break;
            case 30: self.setGridMode (GridMode::binary); break;
            case 31: self.setGridMode (GridMode::triplet); break;
            case 32: self.setGridMode (GridMode::dotted); break;
            case 40: self.proc.snap = ! self.proc.snap; if (self.onEdited) self.onEdited(); break;
            default:
                if (r > 100 && r <= 104)
                    self.modify ([s, r] (Pattern& q) { q.steps[(size_t) s].ratchet = r - 100; });
                break;
        }
    });
}

//==============================================================================
void GridView::shiftSteps (int dir)
{
    const auto t = targetSteps();
    if (t.size() < 2) return;
    const int lo = t.front(), len = (int) t.size();
    modify ([&] (Pattern& p)
    {
        std::vector<Step> copy;
        for (int i : t) copy.push_back (p.steps[(size_t) i]);
        for (int k = 0; k < len; ++k)
            p.steps[(size_t) (lo + ((k + dir) % len + len) % len)] = copy[(size_t) k];
    });
    for (auto& s : selection)
        s.step = lo + ((s.step - lo + dir) % len + len) % len;
    repaint();
}

void GridView::invertSteps()
{
    const auto t = targetSteps();
    modify ([&] (Pattern& p)
    {
        for (int i : t)
            for (auto& pt : p.steps[(size_t) i].points)
                pt.y = 1.0f - pt.y;
    });
}

void GridView::mirrorSteps()
{
    const auto t = targetSteps();
    if (t.empty()) return;
    modify ([&] (Pattern& p)
    {
        std::vector<Step> copy;
        for (int i : t) copy.push_back (p.steps[(size_t) i]);
        std::reverse (copy.begin(), copy.end());
        for (auto& st : copy)
        {
            const auto old = st.points;
            st.points.clear();
            for (int k = (int) old.size() - 1; k >= 0; --k)
            {
                const float c = k > 0 ? -old[(size_t) k - 1].curve : 0.0f;
                st.points.push_back ({ 1.0f - old[(size_t) k].x, old[(size_t) k].y, c });
            }
        }
        for (size_t k = 0; k < t.size(); ++k)
            p.steps[(size_t) t[k]] = copy[k];
    });
    selection.clear();
}

void GridView::duplicateFirstHalf()
{
    modify ([] (Pattern& p)
    {
        const int half = p.numSteps / 2;
        if (half < 1) return;
        for (int i = half; i < p.numSteps; ++i)
        {
            const bool lock = p.steps[(size_t) i].locked;
            p.steps[(size_t) i] = p.steps[(size_t) (i - half)];
            p.steps[(size_t) i].locked = lock;
        }
    });
}

void GridView::copySteps()
{
    auto& store = proc.getStore();
    store.stepClipboard.clear();
    for (int i : targetSteps())
        store.stepClipboard.push_back (pattern().steps[(size_t) i]);
}

void GridView::pasteSteps()
{
    auto& store = proc.getStore();
    if (store.stepClipboard.empty()) return;
    int start = hover.step >= 0 ? hover.step : 0;
    if (! selection.empty())
    {
        start = pattern().numSteps;
        for (const auto& s : selection) start = juce::jmin (start, s.step);
    }
    modify ([&] (Pattern& p)
    {
        for (size_t k = 0; k < store.stepClipboard.size() && start + (int) k < p.numSteps; ++k)
        {
            auto& dst = p.steps[(size_t) start + k];
            const bool lock = dst.locked;
            dst = store.stepClipboard[k];
            dst.locked = lock;
        }
    });
    selection.clear();
}

void GridView::selectAll()
{
    selection.clear();
    const auto& p = pattern();
    for (int s = 0; s < p.numSteps; ++s)
        for (int i = 0; i < (int) p.steps[(size_t) s].points.size(); ++i)
            selection.push_back ({ s, i });
    repaint();
}

void GridView::deleteSelection()
{
    if (selection.empty()) return;
    modify ([&] (Pattern& p)
    {
        std::map<int, std::set<int>> bySteps;
        for (const auto& s : selection) bySteps[s.step].insert (s.index);
        for (auto& [step, idx] : bySteps)
        {
            auto& pts = p.steps[(size_t) step].points;
            if (idx.size() >= pts.size())
            {
                pts = shapes::off().points;      // pas entierement selectionne : silence
                continue;
            }
            for (auto it = idx.rbegin(); it != idx.rend(); ++it)
                if (*it > 0 && *it < (int) pts.size() - 1)
                    pts.erase (pts.begin() + *it);
        }
    });
    selection.clear();
}

void GridView::setGridMode (GridMode mode)
{
    modify ([mode] (Pattern& p)
    {
        if (p.grid == mode) return;
        const double len = p.lengthBeats();
        p.grid = mode;
        const double steps = len / p.stepBeats();
        if (nearInt (steps) && steps >= 1.0 && steps <= (double) maxSteps)
            p.numSteps = (int) std::round (steps);
    });
    selection.clear();
}

void GridView::setRate (Rate r)
{
    modify ([r] (Pattern& p) { p.rate = r; });
}

void GridView::setNumSteps (int n)
{
    modify ([n] (Pattern& p) { p.numSteps = juce::jlimit (1, maxSteps, n); });
    selection.erase (std::remove_if (selection.begin(), selection.end(),
                                     [this] (const PointRef& r) { return r.step >= pattern().numSteps; }),
                     selection.end());
}

//==============================================================================
bool GridView::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    const bool cmd = mods.isCommandDown();
    const int code = key.getKeyCode();
    auto& store = proc.getStore();

    if (code == juce::KeyPress::deleteKey || code == juce::KeyPress::backspaceKey) { deleteSelection(); return true; }
    if (code == juce::KeyPress::escapeKey) { clearSelection(); return true; }
    if (code == juce::KeyPress::leftKey)   { shiftSteps (-1); return true; }
    if (code == juce::KeyPress::rightKey)  { shiftSteps (1); return true; }
    if (! cmd) return false;

    switch (juce::CharacterFunctions::toUpperCase ((juce::juce_wchar) code))
    {
        case 'A': selectAll(); return true;
        case 'C': copySteps(); return true;
        case 'V': pasteSteps(); return true;
        case 'D': duplicateFirstHalf(); return true;
        case 'Z':
            if (mods.isShiftDown()) store.redo(); else store.undo();
            selection.clear();
            if (onEdited) onEdited();
            repaint();
            return true;
        case 'Y':
            store.redo();
            selection.clear();
            if (onEdited) onEdited();
            repaint();
            return true;
        default: break;
    }
    return false;
}

//==============================================================================
void GridView::paint (juce::Graphics& g)
{
    const auto& p = pattern();
    const auto area = plotArea();

    g.setColour (col::background.darker (0.35f));
    g.fillRoundedRectangle (getLocalBounds().toFloat(), ccb::metrics::corner);

    paintGrid (g, p, area);
    paintWaveform (g, area);
    paintCurve (g, p, area);
    paintHandles (g, p);
    paintStrip (g, p);

    if (! marquee.isEmpty())
    {
        g.setColour (hostAccent (proc).withAlpha (0.08f));
        g.fillRect (marquee);
        g.setColour (hostAccent (proc).withAlpha (0.6f));
        g.drawRect (marquee, 1.0f);
    }

    // Tete de lecture
    auto& eng = proc.getEngine();
    const float ph = eng.playhead.load();
    if (ph >= 0.0f && eng.playingSlot.load() == slot())
    {
        const float x = area.getX() + ph * area.getWidth();
        g.setColour (head.withAlpha (0.55f));
        g.drawLine (x, area.getY() - 6.0f, x, area.getBottom() + 6.0f, 1.2f);
        const float y = yFor (p.evaluate (ph));
        g.setColour (head.withAlpha (0.25f));
        g.fillEllipse (x - 7.0f, y - 7.0f, 14.0f, 14.0f);
        g.setColour (head);
        g.fillEllipse (x - 3.5f, y - 3.5f, 7.0f, 7.0f);
    }
}

void GridView::paintGrid (juce::Graphics& g, const Pattern& p, juce::Rectangle<float> area)
{
    const int n = p.numSteps;
    const double sb = p.stepBeats();

    // Un temps sur deux legerement eclaire
    for (int i = 0; i < n; ++i)
    {
        const int beatIndex = (int) std::floor ((double) i * sb + 1.0e-6);
        if (beatIndex % 2 == 1)
        {
            g.setColour (col::panel.withAlpha (0.55f));
            g.fillRect (juce::Rectangle<float> (xFor (i, 0.0f), area.getY(), stepWidth(), area.getHeight()));
        }
        if (p.steps[(size_t) i].locked)
        {
            const auto r = juce::Rectangle<float> (xFor (i, 0.0f), area.getY(), stepWidth(), area.getHeight());
            g.setColour (head.withAlpha (0.05f));
            g.fillRect (r);
            g.saveState();
            g.reduceClipRegion (r.toNearestInt());
            g.setColour (head.withAlpha (0.10f));
            for (float x = r.getX() - r.getHeight(); x < r.getRight(); x += 9.0f)
                g.drawLine (x, r.getBottom(), x + r.getHeight(), r.getY(), 1.0f);
            g.restoreState();
        }
    }

    // Lignes horizontales 25 / 50 / 75 %
    g.setColour (col::line.withAlpha (0.45f));
    for (float lv : { 0.25f, 0.5f, 0.75f })
    {
        const float dashes[] = { 3.0f, 5.0f };
        g.drawDashedLine ({ area.getX(), yFor (lv), area.getRight(), yFor (lv) }, dashes, 2, 1.0f);
    }

    // Lignes verticales : pas, temps, mesures
    for (int i = 0; i <= n; ++i)
    {
        const double beat = (double) i * sb;
        const float x = xFor (i, 0.0f);
        if (i == 0 || i == n || nearInt (beat / 4.0))
            g.setColour (col::line.brighter (0.6f)), g.drawLine (x, area.getY(), x, area.getBottom(), 1.5f);
        else if (nearInt (beat))
            g.setColour (col::line.brighter (0.2f)), g.drawLine (x, area.getY(), x, area.getBottom(), 1.0f);
        else
            g.setColour (col::line.withAlpha (0.5f)), g.drawLine (x, area.getY(), x, area.getBottom(), 1.0f);
    }

    // Subdivisions des ratchets
    g.setColour (hostAccent (proc).withAlpha (0.12f));
    for (int i = 0; i < n; ++i)
        for (int r = 1; r < p.steps[(size_t) i].ratchet; ++r)
        {
            const float x = xFor (i, (float) r / (float) p.steps[(size_t) i].ratchet);
            g.drawLine (x, area.getY(), x, area.getBottom(), 1.0f);
        }
}

void GridView::paintWaveform (juce::Graphics& g, juce::Rectangle<float> area)
{
    auto& eng = proc.getEngine();
    if (eng.playingSlot.load() != slot()) return;

    constexpr int nb = ShaperEngine::numBins;
    const float bw = area.getWidth() / (float) nb;
    juce::Path in, out;
    in.startNewSubPath (area.getX(), area.getBottom());
    out.startNewSubPath (area.getX(), area.getBottom());
    for (int b = 0; b < nb; ++b)
    {
        const float x = area.getX() + (float) b * bw;
        const float vi = juce::jlimit (0.0f, 1.0f, std::sqrt (eng.inBins[b].load (std::memory_order_relaxed)));
        const float vo = juce::jlimit (0.0f, 1.0f, std::sqrt (eng.outBins[b].load (std::memory_order_relaxed)));
        in.lineTo (x, area.getBottom() - vi * area.getHeight() * 0.92f);
        in.lineTo (x + bw, area.getBottom() - vi * area.getHeight() * 0.92f);
        out.lineTo (x, area.getBottom() - vo * area.getHeight() * 0.92f);
        out.lineTo (x + bw, area.getBottom() - vo * area.getHeight() * 0.92f);
    }
    in.lineTo (area.getRight(), area.getBottom());
    out.lineTo (area.getRight(), area.getBottom());
    in.closeSubPath();
    out.closeSubPath();
    g.setColour (col::dim.withAlpha (0.13f));
    g.fillPath (in);
    g.setColour (head.withAlpha (0.10f));
    g.fillPath (out);
}

void GridView::paintCurve (juce::Graphics& g, const Pattern& p, juce::Rectangle<float> area)
{
    const int samples = juce::jmax (64, (int) area.getWidth() * 2);
    juce::Path curve;
    for (int k = 0; k <= samples; ++k)
    {
        const double ph = juce::jmin (0.999999, (double) k / samples);
        const float x = area.getX() + (float) ph * area.getWidth();
        const float y = yFor (p.evaluate (ph));
        if (k == 0) curve.startNewSubPath (x, y);
        else        curve.lineTo (x, y);
    }

    juce::Path fill (curve);
    fill.lineTo (area.getRight(), area.getBottom());
    fill.lineTo (area.getX(), area.getBottom());
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (hostAccent (proc).withAlpha (0.22f), 0.0f, area.getY(),
                                             hostAccent (proc).withAlpha (0.02f), 0.0f, area.getBottom(), false));
    g.fillPath (fill);
    L::strokeGlow (g, curve, hostAccent (proc), 2.0f, 1.0f);
}

void GridView::paintHandles (juce::Graphics& g, const Pattern& p)
{
    for (int s = 0; s < p.numSteps; ++s)
    {
        const auto& st = p.steps[(size_t) s];
        const float repW = stepWidth() / (float) juce::jmax (1, st.ratchet);
        const bool showAll = repW >= 16.0f || s == hover.step;
        for (int rep = 0; rep < st.ratchet; ++rep)
        {
            if (! showAll && rep > 0) break;
            for (int i = 0; i < (int) st.points.size(); ++i)
            {
                const PointRef ref { s, i };
                const bool sel = std::find (selection.begin(), selection.end(), ref) != selection.end();
                const bool hov = hover.point == ref;
                if (! showAll && ! sel && ! hov) continue;
                const auto& pt = st.points[(size_t) i];
                const juce::Point<float> c (pointX (s, pt, rep), yFor (pt.y));
                const float r = hov ? pointRadius + 2.0f : pointRadius;
                g.setColour (sel ? hostAccent (proc) : col::background);
                g.fillEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r);
                g.setColour (sel || hov ? col::text : hostAccent (proc));
                g.drawEllipse (c.x - r, c.y - r, 2.0f * r, 2.0f * r, 1.4f);
            }
        }
    }

    // Losanges de courbure du pas survole
    if (hover.step >= 0 && hover.step < p.numSteps && drag == Drag::none)
    {
        const auto& st = p.steps[(size_t) hover.step];
        const int n = juce::jmax (1, st.ratchet);
        const float local = localAt (lastPos.x, hover.step);
        const int rep = juce::jlimit (0, n - 1, (int) (local * (float) n));
        for (int i = 0; i + 1 < (int) st.points.size(); ++i)
        {
            const auto& a = st.points[(size_t) i];
            const auto& b = st.points[(size_t) i + 1];
            if (b.x - a.x < 0.04f || std::abs (b.y - a.y) < 0.02f) continue;
            const float mx = (a.x + b.x) * 0.5f;
            const juce::Point<float> c (xFor (hover.step, ((float) rep + mx) / (float) n), yFor (st.evaluateBase (mx)));
            const bool hov = hover.curveHandle == PointRef { hover.step, i };
            const float r = hov ? 5.5f : 3.5f;
            juce::Path d;
            d.addQuadrilateral (c.x, c.y - r, c.x + r, c.y, c.x, c.y + r, c.x - r, c.y);
            g.setColour (hov ? col::text : head.withAlpha (0.8f));
            g.fillPath (d);
        }
    }
}

void GridView::paintStrip (juce::Graphics& g, const Pattern& p)
{
    const auto strip = stripArea();
    g.setColour (col::panel);
    g.fillRoundedRectangle (strip, 3.0f);
    const float rowH = strip.getHeight() * 0.5f;
    g.setColour (col::line);
    g.drawHorizontalLine ((int) (strip.getY() + rowH), strip.getX(), strip.getRight());

    const bool compact = stepWidth() < 22.0f;
    for (int s = 0; s < p.numSteps; ++s)
    {
        const auto& st = p.steps[(size_t) s];
        const float x = xFor (s, 0.0f);
        const auto top = juce::Rectangle<float> (x, strip.getY(), stepWidth(), rowH);
        const auto bottom = top.translated (0.0f, rowH);
        const bool hov = hover.step == s;

        g.setFont (L::monoFont (compact ? 10.5f : 12.0f));
        g.setColour (st.ratchet > 1 ? hostAccent (proc) : col::dim.withAlpha (hov ? 0.8f : 0.35f));
        g.drawText ((compact ? juce::String() : juce::String::fromUTF8 ("×")) + juce::String (st.ratchet),
                    top, juce::Justification::centred);
        drawLock (g, bottom.reduced (2.0f), st.locked ? head : col::dim.withAlpha (hov ? 0.8f : 0.3f), st.locked);

        if (s > 0)
        {
            g.setColour (col::line.withAlpha (0.6f));
            g.drawVerticalLine ((int) x, strip.getY() + 3.0f, strip.getBottom() - 3.0f);
        }
    }
}

} // namespace shaper
