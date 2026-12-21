#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "Analyzer.h"

// Kartu music player "liquid glass". Dipakai di editor (docked) dan di jendela overlay transparan.
class PlayerView : public juce::Component,
                   public juce::FileDragAndDropTarget,
                   private juce::Timer,
                   private ArxProcessor::Listener
{
public:
    PlayerView (ArxProcessor&, bool isOverlay);
    ~PlayerView() override;

    static constexpr int margin = 26;
    static juce::Point<int> sizeForTheme (const ArxTheme&, float scale);

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;

private:
    enum Btn { btnNone = -1, btnRestart = 0, btnPrev, btnPlay, btnNext, btnShare, numBtns };

    struct ButtonSlot
    {
        juce::Rectangle<float> rect;
        bool visible = false;
    };

    void timerCallback() override;
    void arxChanged() override;

    void refreshFromProcessor();
    void resolveFont();
    void reloadArtwork();
    void updateGeometry();
    void computeLayout();
    void rebuildCache (float pixelScale);

    void paintWallpaper (juce::Graphics&);
    void paintStatic (juce::Graphics&);
    void paintDynamic (juce::Graphics&);
    void paintArt (juce::Graphics&);
    void drawIcon (juce::Graphics&, int id, juce::Point<float> c, float size, bool playing);
    void drawViz (juce::Graphics&);

    juce::Font makeFont (float size, bool bold) const;
    int hitButton (juce::Point<float> localPos) const;
    juce::Point<float> toLogical (juce::Point<float> p) const { return (p - origin) / scale; }
    bool canDragAt (juce::Point<float> logicalPos) const;
    juce::Point<int> snapToScreen (juce::Point<int> topLeft, juce::Point<int> size) const;
    void doAction (int btn);

    ArxProcessor& proc;
    const bool overlayMode;

    ArxTheme theme;
    ArxSettings settings;
    juce::String family;
    SpectrumAnalyzer analyzer;

    juce::Image cache, artImage;
    float cacheScale = 0.f;
    bool cacheDirty = true;
    juce::String artLoadedPath;

    float scale = 1.f;
    juce::Point<float> origin;
    juce::Path cardPath;
    juce::Rectangle<float> artRect, titleRect, artistRect, elapsedRect, remainRect, barRect;
    ButtonSlot slots[numBtns];

    int hover = btnNone, pressed = btnNone, currentHz = 0;
    bool playing = false, dragging = false;
    juce::Point<int> dragOffset;
    juce::String title, artist, elapsedText, remainText;
    float progress = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlayerView)
};
