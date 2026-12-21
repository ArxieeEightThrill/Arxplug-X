#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PlayerView.h"

// Jendela top-level transparan per-pixel yang mengambang di atas layar (di atas DAW).
// Mode: Lock (posisi terkunci), Unlock (geser lewat handle atas + snap tepi layar),
// Free (geser dari mana saja, Ctrl+scroll untuk ukuran). Ghost = tembus klik (hanya saat Lock).
class OverlayWindow : public juce::Component,
                      private ArxProcessor::Listener
{
public:
    explicit OverlayWindow (ArxProcessor&);
    ~OverlayWindow() override;

    void resized() override;
    void moved() override;

private:
    void arxChanged() override { apply(); }
    void apply();

    ArxProcessor& proc;
    PlayerView view;
    bool inApply = false;
    int appliedGhost = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OverlayWindow)
};
