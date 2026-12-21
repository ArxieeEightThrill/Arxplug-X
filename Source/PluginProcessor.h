#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <atomic>
#include <functional>
#include "Theme.h"
#include "Analyzer.h"

class OverlayWindow;

// Data transport DAW (ditulis audio thread, dibaca UI thread)
struct Telemetry
{
    std::atomic<bool>   playing { false }, hasTransport { false }, looping { false };
    std::atomic<double> timeSec { 0.0 }, bpm { 120.0 }, ppq { 0.0 },
                        loopStartSec { 0.0 }, loopEndSec { 0.0 }, sampleRate { 44100.0 };
    std::atomic<int>    sigNum { 4 }, sigDen { 4 };
};

// Pengaturan yang disimpan di dalam proyek DAW
struct ArxSettings
{
    static constexpr int unsetPos = -100000;

    bool overlay = false, ghost = false, autoHide = false;
    int mode = 0;                       // 0 Lock, 1 Unlock, 2 Free
    int ox = unsetPos, oy = unsetPos;   // posisi jendela overlay
    float scale = 1.0f;
    double lengthSec = 0.0;             // panjang lagu (0 = tidak diketahui)
    juce::String title, artist, artworkPath, themePath, themeJson;
};

class ArxProcessor : public juce::AudioProcessor,
                     private juce::Timer
{
public:
    enum Mode { modeLock = 0, modeUnlock = 1, modeFree = 2 };
    enum class Action { playPause = 0, restart = 1, prev = 2, next = 3 };

    struct Listener
    {
        virtual ~Listener() = default;
        virtual void arxChanged() = 0;
    };

    ArxProcessor();
    ~ArxProcessor() override;

    // --- AudioProcessor
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::addListener;
    using juce::AudioProcessor::removeListener;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "arxplug-X"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- tema & pengaturan (thread-safe, mengembalikan salinan)
    ArxTheme    getTheme() const;
    ArxSettings getSettings() const;
    void updateSettings (const std::function<void (ArxSettings&)>& fn, bool notify = true);
    juce::File  getThemesDir() const;
    juce::File  getThemeFile() const;
    juce::String getLastError() const;
    bool loadThemeFile (const juce::File&);
    bool loadThemeText (const juce::String&);

    juce::String getDisplayTitle() const;
    juce::String getDisplayArtist() const;

    // --- overlay transparan
    void setOverlayEnabled (bool);
    bool isOverlayActive() const noexcept { return overlay != nullptr; }

    void sendControl (Action);

    void addListener (Listener* l)    { listeners.add (l); }
    void removeListener (Listener* l) { listeners.remove (l); }
    void notifyChanged();

    Telemetry telemetry;
    AudioTap  tap;

private:
    void timerCallback() override;
    void installBundledThemes();
    void checkThemeFileChanged();
    void refreshAutoTitle();
    void updateOverlayVisibility();

    mutable juce::CriticalSection lock;
    ArxTheme theme;
    ArxSettings settings;
    juce::File themeFile;
    juce::Time themeStamp;
    juce::String autoTitle, lastError;

    std::unique_ptr<OverlayWindow> overlay;
    juce::ListenerList<Listener> listeners;
    int tick = 0;
    int silentSamples = 1 << 20;

    JUCE_DECLARE_WEAK_REFERENCEABLE (ArxProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArxProcessor)
};
