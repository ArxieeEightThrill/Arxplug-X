#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "OverlayWindow.h"
#include "HostBridge.h"
#include <BinaryData.h>

ArxProcessor::ArxProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    juce::String err;
    theme = ArxTheme::fromJson ("{}", err);

    installBundledThemes();

    const auto def = getThemesDir().getChildFile ("macos-blue-glass.arx");
    if (def.existsAsFile())
        loadThemeFile (def);

    startTimerHz (4);
}

ArxProcessor::~ArxProcessor()
{
    stopTimer();

    if (overlay != nullptr)
    {
        if (juce::MessageManager::existsAndIsCurrentThread())
            overlay.reset();
        else
        {
            const juce::MessageManagerLock mml;
            overlay.reset();
        }
    }
}

//==============================================================================
bool ArxProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void ArxProcessor::prepareToPlay (double sr, int)
{
    telemetry.sampleRate = sr;
    silentSamples = 1 << 20;
}

void ArxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n   = buffer.getNumSamples();
    const int nch = buffer.getNumChannels();
    if (n <= 0 || nch <= 0)
        return;

    const double sr = getSampleRate() > 0.0 ? getSampleRate() : 44100.0;

    // ---------- transport DAW
    bool gotTransport = false;
    bool hostPlaying = false;

    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            gotTransport = true;
            hostPlaying  = pos->getIsPlaying();

            const double bpm = pos->getBpm().orFallback (120.0);
            double t = 0.0;

            if (auto ts = pos->getTimeInSeconds())          t = *ts;
            else if (auto smp = pos->getTimeInSamples())    t = (double) *smp / sr;
            else if (auto ppq = pos->getPpqPosition())      t = *ppq * 60.0 / bpm;

            telemetry.timeSec = t;
            telemetry.bpm     = bpm;
            telemetry.ppq     = pos->getPpqPosition().orFallback (0.0);

            if (auto sig = pos->getTimeSignature())
            {
                telemetry.sigNum = juce::jmax (1, sig->numerator);
                telemetry.sigDen = juce::jmax (1, sig->denominator);
            }

            bool looping = pos->getIsLooping();
            if (looping)
            {
                if (auto lp = pos->getLoopPoints())
                {
                    telemetry.loopStartSec = lp->ppqStart * 60.0 / bpm;
                    telemetry.loopEndSec   = lp->ppqEnd   * 60.0 / bpm;
                }
                else
                    looping = false;
            }
            telemetry.looping = looping;
        }
    }
    telemetry.hasTransport = gotTransport;

    // ---------- audio -> mono tap (audio tidak diubah sama sekali / passthrough)
    float scratch[512];
    float peak = 0.f;

    for (int start = 0; start < n; start += 512)
    {
        const int c = juce::jmin (512, n - start);
        const float* l = buffer.getReadPointer (0, start);
        const float* r = nch > 1 ? buffer.getReadPointer (1, start) : l;

        for (int i = 0; i < c; ++i)
        {
            const float a = l[i], b = r[i];
            scratch[i] = 0.5f * (a + b);
            peak = juce::jmax (peak, std::abs (a), std::abs (b));
        }
        tap.push (scratch, c);
    }

    silentSamples = peak > 0.0003f ? 0 : juce::jmin (silentSamples + n, 1 << 24);
    const bool signalActive = (double) silentSamples < sr * 0.3;

    telemetry.playing = gotTransport ? hostPlaying : signalActive;
}

//==============================================================================
juce::AudioProcessorEditor* ArxProcessor::createEditor() { return new ArxEditor (*this); }

//==============================================================================
ArxTheme ArxProcessor::getTheme() const              { const juce::ScopedLock sl (lock); return theme; }
ArxSettings ArxProcessor::getSettings() const        { const juce::ScopedLock sl (lock); return settings; }
juce::File ArxProcessor::getThemeFile() const        { const juce::ScopedLock sl (lock); return themeFile; }
juce::String ArxProcessor::getLastError() const      { const juce::ScopedLock sl (lock); return lastError; }

void ArxProcessor::updateSettings (const std::function<void (ArxSettings&)>& fn, bool notify)
{
    { const juce::ScopedLock sl (lock); fn (settings); }
    if (notify) notifyChanged();
}

juce::File ArxProcessor::getThemesDir() const
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("Arsii").getChildFile ("arxplug-X").getChildFile ("themes");
}

void ArxProcessor::installBundledThemes()
{
    auto dir = getThemesDir();
    dir.createDirectory();

    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const char* resName = BinaryData::namedResourceList[i];
        int size = 0;
        const char* data = BinaryData::getNamedResource (resName, size);
        const juce::String orig = BinaryData::getNamedResourceOriginalFilename (resName);

        if (data == nullptr || ! (orig.endsWithIgnoreCase (".arx") || orig.endsWithIgnoreCase (".md")))
            continue;

        auto f = dir.getChildFile (orig);
        if (! f.existsAsFile())          // jangan timpa tema yang sudah diedit pengguna
            f.replaceWithData (data, (size_t) size);
    }
}

bool ArxProcessor::loadThemeFile (const juce::File& f)
{
    const auto text = f.loadFileAsString();
    juce::String err;
    auto t = ArxTheme::fromJson (text, err);

    if (err.isNotEmpty())
    {
        { const juce::ScopedLock sl (lock); lastError = f.getFileName() + ": " + err; }
        notifyChanged();
        return false;
    }

    {
        const juce::ScopedLock sl (lock);
        theme = t;
        themeFile = f;
        themeStamp = f.getLastModificationTime();
        settings.themePath = f.getFullPathName();
        settings.themeJson = text;
        lastError.clear();
    }
    notifyChanged();
    return true;
}

bool ArxProcessor::loadThemeText (const juce::String& text)
{
    juce::String err;
    auto t = ArxTheme::fromJson (text, err);
    if (err.isNotEmpty())
        return false;

    {
        const juce::ScopedLock sl (lock);
        theme = t;
        themeFile = juce::File();
        settings.themeJson = text;
        lastError.clear();
    }
    notifyChanged();
    return true;
}

void ArxProcessor::checkThemeFileChanged()
{
    juce::File f; juce::Time stamp;
    { const juce::ScopedLock sl (lock); f = themeFile; stamp = themeStamp; }

    if (f.existsAsFile() && f.getLastModificationTime() != stamp)
        loadThemeFile (f);                       // hot reload: AI/pengguna edit .arx -> langsung berubah
}

//==============================================================================
void ArxProcessor::refreshAutoTitle()
{
    const auto clean = HostBridge::cleanProjectTitle (HostBridge::getHostWindowTitle());
    bool changed = false;
    {
        const juce::ScopedLock sl (lock);
        if (clean != autoTitle) { autoTitle = clean; changed = true; }
    }
    juce::ignoreUnused (changed);
}

juce::String ArxProcessor::getDisplayTitle() const
{
    const juce::ScopedLock sl (lock);
    if (settings.title.isNotEmpty()) return settings.title;
    if (theme.title.isNotEmpty() && ! theme.title.equalsIgnoreCase ("auto")) return theme.title;
    return autoTitle.isNotEmpty() ? autoTitle : juce::String ("Untitled Project");
}

juce::String ArxProcessor::getDisplayArtist() const
{
    {
        const juce::ScopedLock sl (lock);
        if (settings.artist.isNotEmpty()) return settings.artist;
        if (theme.artist.isNotEmpty() && ! theme.artist.equalsIgnoreCase ("auto")) return theme.artist;
    }
    const juce::String host = juce::PluginHostType().getHostDescription();
    return (host.isEmpty() || host == "Unknown") ? juce::String ("DAW") : host;
}

//==============================================================================
void ArxProcessor::timerCallback()
{
    if (++tick % 4 == 0)
    {
        checkThemeFileChanged();
        refreshAutoTitle();
    }
    updateOverlayVisibility();
}

void ArxProcessor::updateOverlayVisibility()
{
    if (overlay == nullptr)
        return;

    const bool show = ! getSettings().autoHide || HostBridge::isHostProcessForeground();
    if (overlay->isVisible() != show)
        overlay->setVisible (show);
}

void ArxProcessor::setOverlayEnabled (bool on)
{
    { const juce::ScopedLock sl (lock); settings.overlay = on; }

    auto apply = [this, on]
    {
        if (on && overlay == nullptr)
            overlay = std::make_unique<OverlayWindow> (*this);
        else if (! on)
            overlay.reset();
        notifyChanged();
    };

    if (juce::MessageManager::existsAndIsCurrentThread())
        apply();
    else
        juce::MessageManager::callAsync ([weak = juce::WeakReference<ArxProcessor> (this), on]
        {
            if (weak != nullptr)
                weak->setOverlayEnabled (on);
        });
}

void ArxProcessor::notifyChanged()
{
    if (juce::MessageManager::existsAndIsCurrentThread())
        listeners.call ([] (Listener& l) { l.arxChanged(); });
    else
        juce::MessageManager::callAsync ([weak = juce::WeakReference<ArxProcessor> (this)]
        {
            if (weak != nullptr)
                weak->notifyChanged();
        });
}

void ArxProcessor::sendControl (Action a)
{
    const auto t = getTheme();
    if (t.ctlMode == "off")
        return;

    if (t.ctlMode == "media-keys")
    {
        HostBridge::sendMediaKey ((int) a);
        return;
    }

    const juce::String key = a == Action::playPause ? t.keyPlay
                           : a == Action::restart   ? t.keyRestart
                           : a == Action::prev      ? t.keyPrev
                                                    : t.keyNext;
    HostBridge::sendKeyToHost (key);
}

//==============================================================================
void ArxProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    const auto s = getSettings();

    juce::XmlElement xml ("ARXSTATE");
    xml.setAttribute ("overlay",  (int) s.overlay);
    xml.setAttribute ("ghost",    (int) s.ghost);
    xml.setAttribute ("autoHide", (int) s.autoHide);
    xml.setAttribute ("mode",     s.mode);
    xml.setAttribute ("ox",       s.ox);
    xml.setAttribute ("oy",       s.oy);
    xml.setAttribute ("scale",    (double) s.scale);
    xml.setAttribute ("length",   s.lengthSec);
    xml.setAttribute ("title",    s.title);
    xml.setAttribute ("artist",   s.artist);
    xml.setAttribute ("artwork",  s.artworkPath);
    xml.setAttribute ("themePath", s.themePath);
    xml.createNewChildElement ("THEME")->addTextElement (s.themeJson);

    copyXmlToBinary (xml, dest);
}

void ArxProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml == nullptr || ! xml->hasTagName ("ARXSTATE"))
        return;

    {
        const juce::ScopedLock sl (lock);
        settings.overlay     = xml->getBoolAttribute ("overlay", false);
        settings.ghost       = xml->getBoolAttribute ("ghost", false);
        settings.autoHide    = xml->getBoolAttribute ("autoHide", false);
        settings.mode        = juce::jlimit (0, 2, xml->getIntAttribute ("mode", 0));
        settings.ox          = xml->getIntAttribute ("ox", ArxSettings::unsetPos);
        settings.oy          = xml->getIntAttribute ("oy", ArxSettings::unsetPos);
        settings.scale       = juce::jlimit (0.5f, 2.5f, (float) xml->getDoubleAttribute ("scale", 1.0));
        settings.lengthSec   = xml->getDoubleAttribute ("length", 0.0);
        settings.title       = xml->getStringAttribute ("title");
        settings.artist      = xml->getStringAttribute ("artist");
        settings.artworkPath = xml->getStringAttribute ("artwork");
        settings.themePath   = xml->getStringAttribute ("themePath");
        if (auto* th = xml->getChildByName ("THEME"))
            settings.themeJson = th->getAllSubText();
    }

    const auto s = getSettings();
    bool ok = false;

    if (s.themePath.isNotEmpty() && juce::File (s.themePath).existsAsFile())
        ok = loadThemeFile (juce::File (s.themePath));

    if (! ok && s.themeJson.isNotEmpty())
        ok = loadThemeText (s.themeJson);

    if (s.overlay)
        setOverlayEnabled (true);
    else
        notifyChanged();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ArxProcessor(); }
