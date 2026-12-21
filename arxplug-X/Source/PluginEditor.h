#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "PlayerView.h"

// Panel kontrol di jendela plugin DAW + pratinjau player (docked).
class ArxEditor : public juce::AudioProcessorEditor,
                  private ArxProcessor::Listener
{
public:
    explicit ArxEditor (ArxProcessor&);
    ~ArxEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Look : public juce::LookAndFeel_V4
    {
        Look();
    };

    void arxChanged() override;
    void refreshThemeList();
    void syncControls();
    void pickTheme();
    void chooseThemeFile();
    void chooseArtwork();

    static constexpr int panelHeight = 236;

    ArxProcessor& proc;
    Look look;

    juce::Label heading, credit, modeLabel, scaleLabel, titleLabel, artistLabel, lengthLabel, errorLabel, floatingNote;
    juce::ComboBox themeBox, modeBox;
    juce::TextButton loadButton { "Muat .arx..." }, folderButton { "Folder tema" },
                     artButton { "Pilih artwork..." }, artClearButton { "Hapus artwork" };
    juce::ToggleButton overlayToggle { "Mode transparan (mengambang di layar)" },
                       ghostToggle { "Tembus klik (saat Lock)" },
                       autoHideToggle { "Sembunyi saat DAW tidak aktif" };
    juce::Slider scaleSlider;
    juce::TextEditor titleEdit, artistEdit, lengthEdit;

    PlayerView player;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Array<juce::File> themeFiles;
    bool syncing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArxEditor)
};
