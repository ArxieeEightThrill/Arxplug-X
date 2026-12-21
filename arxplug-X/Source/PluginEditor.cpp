#include "PluginEditor.h"

using namespace juce;

namespace
{
    String fmtLength (double s)
    {
        if (s <= 0.0) return {};
        const int t = (int) std::floor (s);
        return String (t / 60) + ":" + String (t % 60).paddedLeft ('0', 2);
    }

    double parseLength (const String& text)
    {
        const auto s = text.trim();
        if (s.isEmpty()) return 0.0;

        if (s.contains (":"))
        {
            StringArray parts;
            parts.addTokens (s, ":", "");
            double r = 0.0;
            for (auto& p : parts)
                r = r * 60.0 + p.getDoubleValue();
            return r;
        }
        return s.getDoubleValue();
    }
}

ArxEditor::Look::Look()
{
    setColourScheme (LookAndFeel_V4::getMidnightColourScheme());
    setColour (TextButton::buttonColourId, Colour (0xff2f6bff));
    setColour (ComboBox::backgroundColourId, Colour (0xff26262b));
    setColour (TextEditor::backgroundColourId, Colour (0xff26262b));
    setColour (TextEditor::outlineColourId, Colour (0x33ffffff));
    setColour (Slider::thumbColourId, Colour (0xff6fa0ff));
    setColour (Slider::trackColourId, Colour (0xff2f6bff));
}

ArxEditor::ArxEditor (ArxProcessor& p)
    : AudioProcessorEditor (&p), proc (p), player (p, false)
{
    setLookAndFeel (&look);

    heading.setText ("arxplug-X", dontSendNotification);
    heading.setFont (Font (FontOptions (20.f, Font::bold)));
    credit.setText ("by Arsii & Claude", dontSendNotification);
    credit.setJustificationType (Justification::centredRight);
    credit.setColour (Label::textColourId, Colour (0xff9aa4b8));

    modeLabel.setText ("Posisi:", dontSendNotification);
    scaleLabel.setText ("Ukuran:", dontSendNotification);
    floatingNote.setText ("Player sedang mengambang di layar (mode transparan).\nGeser lewat mode Unlock / Free, atau matikan mode transparan untuk pratinjau di sini.",
                          dontSendNotification);
    floatingNote.setJustificationType (Justification::centred);
    floatingNote.setColour (Label::textColourId, Colour (0xff9aa4b8));
    errorLabel.setColour (Label::textColourId, Colour (0xffff6b6b));
    errorLabel.setFont (Font (FontOptions (12.f)));

    modeBox.addItem ("Lock - posisi terkunci", 1);
    modeBox.addItem ("Unlock - geser lewat handle", 2);
    modeBox.addItem ("Free - geser bebas", 3);

    scaleSlider.setRange (0.5, 2.5, 0.01);
    scaleSlider.setSliderStyle (Slider::LinearHorizontal);
    scaleSlider.setTextBoxStyle (Slider::TextBoxRight, false, 52, 22);

    titleEdit.setTextToShowWhenEmpty ("Judul lagu (kosong = otomatis dari proyek)", Colour (0xff7a8396));
    artistEdit.setTextToShowWhenEmpty ("Artis (kosong = nama DAW)", Colour (0xff7a8396));
    lengthEdit.setTextToShowWhenEmpty ("Panjang lagu m:ss", Colour (0xff7a8396));

    for (Component* c : std::initializer_list<Component*> { &heading, &credit, &modeLabel, &scaleLabel, &errorLabel,
                                                            &themeBox, &modeBox, &loadButton, &folderButton, &artButton,
                                                            &artClearButton, &overlayToggle, &ghostToggle, &autoHideToggle,
                                                            &scaleSlider, &titleEdit, &artistEdit, &lengthEdit,
                                                            &player, &floatingNote })
        addAndMakeVisible (c);

    // ---- callbacks
    themeBox.onChange = [this] { if (! syncing) pickTheme(); };
    loadButton.onClick   = [this] { chooseThemeFile(); };
    folderButton.onClick = [this] { proc.getThemesDir().revealToUser(); };
    artButton.onClick    = [this] { chooseArtwork(); };
    artClearButton.onClick = [this] { proc.updateSettings ([] (ArxSettings& s) { s.artworkPath.clear(); }); };

    overlayToggle.onClick  = [this] { if (! syncing) proc.setOverlayEnabled (overlayToggle.getToggleState()); };
    ghostToggle.onClick    = [this] { if (! syncing) proc.updateSettings ([v = ghostToggle.getToggleState()] (ArxSettings& s) { s.ghost = v; }); };
    autoHideToggle.onClick = [this] { if (! syncing) proc.updateSettings ([v = autoHideToggle.getToggleState()] (ArxSettings& s) { s.autoHide = v; }); };
    modeBox.onChange       = [this] { if (! syncing) proc.updateSettings ([v = modeBox.getSelectedId() - 1] (ArxSettings& s) { s.mode = v; }); };
    scaleSlider.onValueChange = [this] { if (! syncing) proc.updateSettings ([v = (float) scaleSlider.getValue()] (ArxSettings& s) { s.scale = v; }); };

    titleEdit.onTextChange  = [this] { proc.updateSettings ([v = titleEdit.getText()]  (ArxSettings& s) { s.title = v; }, false); };
    artistEdit.onTextChange = [this] { proc.updateSettings ([v = artistEdit.getText()] (ArxSettings& s) { s.artist = v; }, false); };
    lengthEdit.onTextChange = [this] { proc.updateSettings ([v = parseLength (lengthEdit.getText())] (ArxSettings& s) { s.lengthSec = v; }); };

    proc.addListener (this);
    refreshThemeList();
    syncControls();

    setResizable (true, true);
    setResizeLimits (560, 520, 1400, 1100);
    setSize (620, panelHeight + 380);
}

ArxEditor::~ArxEditor()
{
    proc.removeListener (this);
    setLookAndFeel (nullptr);
}

//==============================================================================
void ArxEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (Colour (0xff1b1c22), 0.f, 0.f, Colour (0xff121317), 0.f, (float) getHeight(), false));
    g.fillAll();
    g.setColour (Colour (0x22ffffff));
    g.drawHorizontalLine (panelHeight - 1, 0.f, (float) getWidth());
}

void ArxEditor::resized()
{
    auto area = getLocalBounds().reduced (16, 12);
    auto top = area.removeFromTop (panelHeight - 24);

    auto row = top.removeFromTop (28);
    credit.setBounds (row.removeFromRight (200));
    heading.setBounds (row);
    top.removeFromTop (6);

    row = top.removeFromTop (28);
    folderButton.setBounds (row.removeFromRight (100));
    row.removeFromRight (6);
    loadButton.setBounds (row.removeFromRight (110));
    row.removeFromRight (6);
    themeBox.setBounds (row);
    top.removeFromTop (6);

    row = top.removeFromTop (26);
    ghostToggle.setBounds (row.removeFromRight (190));
    modeBox.setBounds (row.removeFromRight (190));
    modeLabel.setBounds (row.removeFromRight (52));
    overlayToggle.setBounds (row);
    top.removeFromTop (4);

    row = top.removeFromTop (26);
    autoHideToggle.setBounds (row.removeFromLeft (250));
    scaleLabel.setBounds (row.removeFromLeft (56));
    scaleSlider.setBounds (row);
    top.removeFromTop (8);

    row = top.removeFromTop (28);
    const int w3 = (row.getWidth() - 12) / 3;
    titleEdit.setBounds (row.removeFromLeft (w3));
    row.removeFromLeft (6);
    artistEdit.setBounds (row.removeFromLeft (w3));
    row.removeFromLeft (6);
    lengthEdit.setBounds (row);
    top.removeFromTop (8);

    row = top.removeFromTop (28);
    artButton.setBounds (row.removeFromLeft (130));
    row.removeFromLeft (6);
    artClearButton.setBounds (row.removeFromLeft (120));
    row.removeFromLeft (10);
    errorLabel.setBounds (row);

    auto playerArea = getLocalBounds().withTrimmedTop (panelHeight);
    player.setBounds (playerArea);
    floatingNote.setBounds (playerArea.reduced (30));
}

//==============================================================================
void ArxEditor::arxChanged()
{
    refreshThemeList();
    syncControls();
}

void ArxEditor::refreshThemeList()
{
    themeFiles = proc.getThemesDir().findChildFiles (File::findFiles, false, "*.arx");
    themeFiles.sort();

    const auto current = proc.getThemeFile();
    if (current.existsAsFile() && ! themeFiles.contains (current))
        themeFiles.add (current);

    const juce::ScopedValueSetter<bool> guard (syncing, true);
    themeBox.clear (dontSendNotification);

    int selected = 0;
    for (int i = 0; i < themeFiles.size(); ++i)
    {
        themeBox.addItem (themeFiles[i].getFileNameWithoutExtension(), i + 1);
        if (themeFiles[i] == current)
            selected = i + 1;
    }
    themeBox.setSelectedId (selected, dontSendNotification);
}

void ArxEditor::syncControls()
{
    const juce::ScopedValueSetter<bool> guard (syncing, true);
    const auto s = proc.getSettings();

    overlayToggle.setToggleState (proc.isOverlayActive(), dontSendNotification);
    ghostToggle.setToggleState (s.ghost, dontSendNotification);
    ghostToggle.setEnabled (s.mode == ArxProcessor::modeLock);
    autoHideToggle.setToggleState (s.autoHide, dontSendNotification);
    modeBox.setSelectedId (s.mode + 1, dontSendNotification);
    scaleSlider.setValue (s.scale, dontSendNotification);

    if (! titleEdit.hasKeyboardFocus (true))  titleEdit.setText (s.title, false);
    if (! artistEdit.hasKeyboardFocus (true)) artistEdit.setText (s.artist, false);
    if (! lengthEdit.hasKeyboardFocus (true)) lengthEdit.setText (fmtLength (s.lengthSec), false);

    errorLabel.setText (proc.getLastError(), dontSendNotification);

    const bool floating = proc.isOverlayActive();
    player.setVisible (! floating);
    floatingNote.setVisible (floating);
}

void ArxEditor::pickTheme()
{
    const int i = themeBox.getSelectedId() - 1;
    if (i >= 0 && i < themeFiles.size())
        proc.loadThemeFile (themeFiles[i]);
}

void ArxEditor::chooseThemeFile()
{
    chooser = std::make_unique<FileChooser> ("Pilih tema .arx", proc.getThemesDir(), "*.arx");
    Component::SafePointer<ArxEditor> safe (this);

    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [safe] (const FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (safe != nullptr && f.existsAsFile())
                                  safe->proc.loadThemeFile (f);
                          });
}

void ArxEditor::chooseArtwork()
{
    chooser = std::make_unique<FileChooser> ("Pilih gambar artwork", File(), "*.png;*.jpg;*.jpeg");
    Component::SafePointer<ArxEditor> safe (this);

    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [safe] (const FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (safe != nullptr && f.existsAsFile())
                                  safe->proc.updateSettings ([path = f.getFullPathName()] (ArxSettings& s) { s.artworkPath = path; });
                          });
}
