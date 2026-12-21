#include "OverlayWindow.h"

#if defined (_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

using namespace juce;

OverlayWindow::OverlayWindow (ArxProcessor& p) : proc (p), view (p, true)
{
    setOpaque (false);
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
    addAndMakeVisible (view);

    proc.addListener (this);
    apply();
}

OverlayWindow::~OverlayWindow()
{
    proc.removeListener (this);
    if (isOnDesktop())
        removeFromDesktop();
}

void OverlayWindow::resized()
{
    view.setBounds (getLocalBounds());
}

void OverlayWindow::moved()
{
    if (inApply || ! isOnDesktop())
        return;

    const auto pos = getPosition();
    proc.updateSettings ([pos] (ArxSettings& s) { s.ox = pos.x; s.oy = pos.y; }, false);
}

void OverlayWindow::apply()
{
    if (inApply)
        return;

    const juce::ScopedValueSetter<bool> guard (inApply, true);

    const auto theme = proc.getTheme();
    const auto s     = proc.getSettings();
    const auto size  = PlayerView::sizeForTheme (theme, s.scale);

    const bool ghost = s.ghost && s.mode == ArxProcessor::modeLock;
    const bool firstTime = ! isOnDesktop();

    // posisi: pakai yang tersimpan, kalau belum ada taruh di kanan atas layar utama
    Point<int> topLeft;
    if (firstTime)
    {
        if (s.ox != ArxSettings::unsetPos && s.oy != ArxSettings::unsetPos)
            topLeft = { s.ox, s.oy };
        else
        {
            const auto area = Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
            topLeft = { area.getRight() - size.x - 40, area.getY() + 80 };
        }

        // jaga agar tidak keluar dari semua layar (mis. ganti monitor)
        const auto* disp = Desktop::getInstance().getDisplays().getDisplayForPoint (topLeft + size / 2, true);
        if (disp == nullptr)
        {
            const auto area = Desktop::getInstance().getDisplays().getPrimaryDisplay()->userArea;
            topLeft = { area.getRight() - size.x - 40, area.getY() + 80 };
        }
    }
    else
    {
        // ukuran berubah (skala/tema): pertahankan titik tengah
        topLeft = juce::Rectangle<int> (size.x, size.y).withCentre (getBounds().getCentre()).getPosition();
    }

    if (firstTime || (int) ghost != appliedGhost)
    {
        const bool wasVisible = isVisible();
        if (isOnDesktop())
            removeFromDesktop();

        setSize (size.x, size.y);

        int winFlags = ComponentPeer::windowIsTemporary
                  | ComponentPeer::windowIgnoresKeyPresses
                  | ComponentPeer::windowIsSemiTransparent;
        if (ghost)
            winFlags |= ComponentPeer::windowIgnoresMouseClicks;     // tembus klik ke DAW

        addToDesktop (winFlags);
        setTopLeftPosition (topLeft);

       #if defined (_WIN32)
        if (auto* peer = getPeer())
        {
            auto hwnd = (HWND) peer->getNativeHandle();
            auto ex = GetWindowLongPtrW (hwnd, GWL_EXSTYLE);
            // jangan pernah merebut fokus dari DAW saat overlay diklik
            SetWindowLongPtrW (hwnd, GWL_EXSTYLE, ex | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW);
        }
       #endif

        setAlwaysOnTop (true);
        setVisible (firstTime ? true : wasVisible);
        appliedGhost = (int) ghost;
    }
    else
    {
        setBounds (juce::Rectangle<int> (topLeft.x, topLeft.y, size.x, size.y));
    }

    const auto pos = getPosition();
    proc.updateSettings ([pos] (ArxSettings& st) { st.ox = pos.x; st.oy = pos.y; }, false);
}
