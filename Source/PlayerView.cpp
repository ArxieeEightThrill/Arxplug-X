#include "PlayerView.h"

using namespace juce;

namespace
{
    String fmtTime (double s)
    {
        const int t = (int) std::floor (jmax (0.0, s));
        if (t >= 3600)
            return String (t / 3600) + ":" + String ((t / 60) % 60).paddedLeft ('0', 2) + ":" + String (t % 60).paddedLeft ('0', 2);
        return String (t / 60) + ":" + String (t % 60).paddedLeft ('0', 2);
    }
}

//==============================================================================
PlayerView::PlayerView (ArxProcessor& p, bool isOverlay) : proc (p), overlayMode (isOverlay)
{
    setOpaque (false);
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);

    proc.addListener (this);
    arxChanged();
    currentHz = 8;
    startTimerHz (currentHz);
}

PlayerView::~PlayerView()
{
    stopTimer();
    proc.removeListener (this);
}

Point<int> PlayerView::sizeForTheme (const ArxTheme& t, float scale)
{
    return { roundToInt (t.baseW * scale) + 2 * margin, roundToInt (t.baseH * scale) + 2 * margin };
}

//==============================================================================
void PlayerView::arxChanged()
{
    theme    = proc.getTheme();
    settings = proc.getSettings();

    resolveFont();
    computeLayout();
    updateGeometry();
    reloadArtwork();
    repaint();
}

void PlayerView::resolveFont()
{
    const auto names = Font::findAllTypefaceNames();

    for (auto& c : { theme.fontFamily, theme.fontFallback, String ("SF Pro Display"),
                     String ("Segoe UI Variable Display"), String ("Segoe UI"),
                     String ("Helvetica Neue"), String ("Arial") })
    {
        if (c.isNotEmpty() && names.contains (c, true))
        {
            family = c;
            return;
        }
    }
    family = Font::getDefaultSansSerifFontName();
}

Font PlayerView::makeFont (float size, bool bold) const
{
    return Font (FontOptions (family, size, bold ? Font::bold : Font::plain));
}

void PlayerView::reloadArtwork()
{
    String path = settings.artworkPath;

    if (path.isEmpty() && theme.artPath.isNotEmpty())
    {
        File f (File::isAbsolutePath (theme.artPath) ? File (theme.artPath)
                                                     : proc.getThemeFile().getParentDirectory().getChildFile (theme.artPath));
        path = f.getFullPathName();
    }

    if (path == artLoadedPath)
        return;

    artLoadedPath = path;
    artImage = {};

    if (path.isNotEmpty())
    {
        const File f (path);
        if (f.existsAsFile())
        {
            auto img = ImageFileFormat::loadFrom (f);
            if (img.isValid())
            {
                const int maxSide = 640;
                if (jmax (img.getWidth(), img.getHeight()) > maxSide)
                {
                    const float k = (float) maxSide / (float) jmax (img.getWidth(), img.getHeight());
                    img = img.rescaled (roundToInt (img.getWidth() * k), roundToInt (img.getHeight() * k),
                                        Graphics::highResamplingQuality);
                }
                artImage = img;
            }
        }
    }
}

void PlayerView::updateGeometry()
{
    auto b = getLocalBounds().toFloat().reduced ((float) margin);
    scale = (b.getWidth() > 1.f && b.getHeight() > 1.f) ? jmin (b.getWidth() / theme.baseW, b.getHeight() / theme.baseH) : 1.f;
    origin = { b.getCentreX() - theme.baseW * scale * 0.5f, b.getCentreY() - theme.baseH * scale * 0.5f };

    cardPath.clear();
    cardPath.addRoundedRectangle (0.f, 0.f, theme.baseW, theme.baseH, theme.corner);
    cacheDirty = true;
}

void PlayerView::resized()
{
    updateGeometry();
}

void PlayerView::computeLayout()
{
    const float W = theme.baseW, H = theme.baseH, pad = 24.f;

    for (auto& s : slots) s.visible = false;

    auto setBtn = [this] (int id, float cx, float cy, bool vis)
    {
        slots[id].rect = Rectangle<float> (46.f, 46.f).withCentre ({ cx, cy });
        slots[id].visible = vis;
    };

    elapsedRect = remainRect = {};

    if (theme.layout == ArxTheme::Layout::tall)
    {
        const float tpad = 26.f;
        const float side = W - 2 * tpad;
        artRect    = theme.artShow ? Rectangle<float> (tpad, tpad, side, side) : Rectangle<float>();
        const float ty = theme.artShow ? tpad + side + 22.f : tpad + 4.f;
        titleRect  = { tpad, ty, W - 2 * tpad, theme.titleSize * 1.35f };
        artistRect = { tpad, titleRect.getBottom() + 1.f, W - 2 * tpad, theme.artistSize * 1.35f };
        const float bottomArea = jmin (138.f, H * 0.26f);
        const float barY = H - bottomArea;
        barRect    = { tpad, barY, W - 2 * tpad, theme.progressH };
        elapsedRect = { tpad, barY + theme.progressH + 8.f, 100.f, 18.f };
        remainRect  = { W - tpad - 100.f, barY + theme.progressH + 8.f, 100.f, 18.f };
        const float cy = H - bottomArea * 0.44f;
        setBtn (btnPlay, W * .5f, cy, true);
        setBtn (btnPrev, W * .5f - 78.f, cy, theme.showPrev);
        setBtn (btnNext, W * .5f + 78.f, cy, theme.showNext);
        setBtn (btnRestart, tpad + 16.f, cy, theme.showRestart);
        setBtn (btnShare, W - tpad - 16.f, cy, theme.showShare);
    }
    else if (theme.layout == ArxTheme::Layout::pill)
    {
        artRect = theme.artShow ? Rectangle<float> (20.f, 20.f, 56.f, 56.f) : Rectangle<float>();
        const float tx = theme.artShow ? 92.f : 28.f;
        titleRect  = { tx, 14.f, W - tx - 136.f, theme.titleSize * 1.3f };
        artistRect = { tx, titleRect.getBottom(), W - tx - 136.f, theme.artistSize * 1.3f };
        barRect    = { tx, H - 20.f, W - tx - 28.f, theme.progressH };
        const float cy = H * .5f - 5.f;
        setBtn (btnPlay, W - 90.f, cy, true);
        setBtn (btnNext, W - 40.f, cy, theme.showNext);
        setBtn (btnPrev, W - 140.f, cy, theme.showPrev);
        setBtn (btnRestart, W - 190.f, cy, theme.showRestart);
        setBtn (btnShare, W - 190.f, cy, false);
    }
    else // wide
    {
        artRect = theme.artShow ? Rectangle<float> (pad, pad, 78.f, 78.f) : Rectangle<float>();
        const float tx = theme.artShow ? pad + 78.f + 20.f : pad;
        titleRect  = { tx, pad + 2.f, W - tx - pad, theme.titleSize * 1.35f };
        artistRect = { tx, titleRect.getBottom(), W - tx - pad, theme.artistSize * 1.35f };
        const float barY = H - 78.f;
        barRect     = { pad, barY, W - 2 * pad, theme.progressH };
        elapsedRect = { pad, barY - 26.f, 100.f, 20.f };
        remainRect  = { W - pad - 100.f, barY - 26.f, 100.f, 20.f };
        const float cy = H - 34.f;
        setBtn (btnPlay, W * .5f, cy, true);
        setBtn (btnPrev, W * .5f - 64.f, cy, theme.showPrev);
        setBtn (btnNext, W * .5f + 64.f, cy, theme.showNext);
        setBtn (btnRestart, pad + 16.f, cy, theme.showRestart);
        setBtn (btnShare, W - pad - 16.f, cy, theme.showShare);
    }
}

//==============================================================================
void PlayerView::timerCallback()
{
    if (! isShowing())
    {
        if (currentHz != 4) { currentHz = 4; startTimerHz (4); }
        return;
    }

    const auto& tele = proc.telemetry;
    playing = tele.playing.load();
    analyzer.update (proc.tap, tele.sampleRate.load(), playing);

    title  = proc.getDisplayTitle();
    artist = proc.getDisplayArtist();

    const double t = tele.timeSec.load();
    double len = settings.lengthSec, loopStart = 0.0;

    if (len <= 0.0 && tele.looping.load())
    {
        loopStart = tele.loopStartSec.load();
        len = tele.loopEndSec.load() - loopStart;
        if (len < 0.05) len = 0.0;
    }

    if (! tele.hasTransport.load())
    {
        elapsedText = "--:--";
        remainText  = "audio only";
        progress    = 0.f;
    }
    else
    {
        elapsedText = fmtTime (t);

        if (len > 0.0)
        {
            progress   = (float) jlimit (0.0, 1.0, (t - loopStart) / len);
            remainText = "-" + fmtTime (jmax (0.0, loopStart + len - t));
        }
        else
        {
            // panjang lagu tidak diketahui -> bar menunjukkan posisi di dalam birama
            const double beatsPerBar = (double) tele.sigNum.load() * 4.0 / (double) tele.sigDen.load();
            double f = std::fmod (tele.ppq.load(), beatsPerBar) / beatsPerBar;
            if (f < 0.0) f += 1.0;
            progress   = (float) f;
            remainText = String (roundToInt (tele.bpm.load())) + " BPM";
        }
    }

    const int hz = (playing || analyzer.pulse > 0.01f) ? 30 : 8;
    if (hz != currentHz) { currentHz = hz; startTimerHz (hz); }

    repaint();
}

//==============================================================================
void PlayerView::paint (Graphics& g)
{
    if (overlayMode)
    {
        g.saveState();
        g.addTransform (AffineTransform::scale (scale).translated (origin.x, origin.y));
        paintStatic (g);
        paintDynamic (g);
        g.restoreState();
        return;
    }

    const float ps = (float) g.getInternalContext().getPhysicalPixelScaleFactor();
    const int pw = roundToInt (getWidth() * ps), ph = roundToInt (getHeight() * ps);

    if (cacheDirty || cache.isNull() || cache.getWidth() != pw || cache.getHeight() != ph)
        rebuildCache (ps);

    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (cache, getLocalBounds().toFloat());

    g.saveState();
    g.addTransform (AffineTransform::scale (scale).translated (origin.x, origin.y));
    paintDynamic (g);
    g.restoreState();
}

void PlayerView::rebuildCache (float ps)
{
    const int pw = jmax (1, roundToInt (getWidth() * ps)), ph = jmax (1, roundToInt (getHeight() * ps));
    cache = Image (Image::ARGB, pw, ph, true, SoftwareImageType());

    Graphics cg (cache);
    cg.addTransform (AffineTransform::scale (ps));

    if (! overlayMode)
        paintWallpaper (cg);

    cg.addTransform (AffineTransform::scale (scale).translated (origin.x, origin.y));
    paintStatic (cg);

    cacheScale = ps;
    cacheDirty = false;
}

void PlayerView::paintWallpaper (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    Array<Colour> cols = theme.wallpaper;
    if (cols.size() < 2)
    {
        cols.clear();
        cols.add (Colour (0xffa9cdf8), Colour (0xff2f72e6), Colour (0xff0a32c4));
    }

    ColourGradient bg (cols.getFirst(), b.getX(), b.getY(), cols.getLast(), b.getRight(), b.getBottom(), false);
    for (int i = 1; i < cols.size() - 1; ++i)
        bg.addColour ((double) i / (double) (cols.size() - 1), cols[i]);
    g.setGradientFill (bg);
    g.fillRect (b);

    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.35f), b.getWidth() * .15f, b.getHeight() * .05f,
                                       Colours::transparentWhite, b.getWidth() * .75f, b.getHeight() * .05f, true));
    g.fillRect (b);
    g.setGradientFill (ColourGradient (Colour (0xff48d6ff).withAlpha (0.35f), b.getWidth() * .85f, b.getHeight() * .8f,
                                       Colours::transparentWhite, b.getWidth() * .85f, b.getHeight() * .8f - b.getWidth() * .55f, true));
    g.fillRect (b);
}

void PlayerView::paintStatic (Graphics& g)
{
    const float W = theme.baseW, H = theme.baseH;

    // bayangan (bagian di bawah kaca dikeluarkan supaya kaca tetap bening)
    if (theme.shadowOpacity > 0.f)
    {
        if (overlayMode)
        {
            DropShadow (theme.shadowColour.withAlpha (theme.shadowOpacity), roundToInt (theme.shadowRadius),
                        { 0, roundToInt (theme.shadowOffsetY) }).drawForPath (g, cardPath);
        }
        else
        {
            g.saveState();
            Path outside;
            outside.addRectangle (Rectangle<float> (0.f, 0.f, W, H).expanded (140.f));
            outside.addPath (cardPath, AffineTransform::scale (1.012f, 1.012f, W * 0.5f, H * 0.5f));   // sedikit lebih besar: hindari garis putus di tepi
            outside.setUsingNonZeroWinding (false);
            g.reduceClipRegion (outside, {});
            DropShadow (theme.shadowColour.withAlpha (theme.shadowOpacity), roundToInt (theme.shadowRadius),
                        { 0, roundToInt (theme.shadowOffsetY) }).drawForPath (g, cardPath);
            g.restoreState();
        }
    }

    // badan kaca
    g.setGradientFill (ColourGradient (theme.glassTint.withMultipliedAlpha (theme.glassOpacity), 0.f, 0.f,
                                       theme.glassTint2.withMultipliedAlpha (theme.glassOpacity), W, H, false));
    g.fillPath (cardPath);

    // cahaya atas
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (theme.topGlow * 0.30f), 0.f, 0.f,
                                       Colours::transparentWhite, 0.f, H * 0.55f, false));
    g.fillPath (cardPath);

    // kilau spekular
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (theme.topGlow * 0.28f), W * 0.22f, -H * 0.05f,
                                       Colours::transparentWhite, W * 0.22f + W * 0.65f, -H * 0.05f, true));
    g.fillPath (cardPath);

    // pantulan tepi bawah
    g.setGradientFill (ColourGradient (Colours::transparentWhite, 0.f, H * 0.72f,
                                       Colours::white.withAlpha (theme.topGlow * 0.10f), 0.f, H, false));
    g.fillPath (cardPath);

    // garis tepi
    ColourGradient bd (Colours::white.withAlpha (theme.borderOpacity), 0.f, 0.f,
                       Colours::white.withAlpha (theme.borderOpacity * 0.30f), W, H, false);
    bd.addColour (0.5, Colours::white.withAlpha (theme.borderOpacity * 0.08f));
    g.setGradientFill (bd);
    g.strokePath (cardPath, PathStrokeType (1.6f));

    // indikator mode (hanya di overlay)
    if (overlayMode && settings.mode != ArxProcessor::modeLock)
    {
        Path dashed;
        const float dashes[] = { 5.f, 5.f };
        PathStrokeType (1.3f).createDashedStroke (dashed, cardPath, dashes, 2);
        g.setColour (Colours::white.withAlpha (settings.mode == ArxProcessor::modeUnlock ? 0.75f : 0.45f));
        g.fillPath (dashed);

        if (settings.mode == ArxProcessor::modeUnlock)
        {
            g.setColour (Colours::white.withAlpha (0.65f));
            g.fillRoundedRectangle (W * 0.5f - 24.f, 9.f, 48.f, 5.f, 2.5f);
        }
    }
}

//==============================================================================
void PlayerView::paintDynamic (Graphics& g)
{
    g.saveState();
    g.reduceClipRegion (cardPath, {});
    drawViz (g);
    g.restoreState();

    if (theme.artShow)
        paintArt (g);

    g.setColour (theme.text);
    g.setFont (makeFont (theme.titleSize, true));
    g.drawText (title, titleRect, Justification::centredLeft, true);

    g.setColour (theme.textDim);
    g.setFont (makeFont (theme.artistSize, false));
    g.drawText (artist, artistRect, Justification::centredLeft, true);

    // progress
    {
        const auto br = barRect;
        g.setColour (theme.track);
        g.fillRoundedRectangle (br, br.getHeight() * 0.5f);

        const float fw = jlimit (0.f, 1.f, progress) * br.getWidth();
        g.setColour (theme.accent);
        if (fw > 0.5f)
            g.fillRoundedRectangle (br.withWidth (jmax (fw, br.getHeight())), br.getHeight() * 0.5f);

        if (theme.knob)
        {
            const auto k = Rectangle<float> (15.f, 15.f).withCentre ({ br.getX() + fw, br.getCentreY() });
            g.setColour (Colours::black.withAlpha (0.18f));
            g.fillEllipse (k.translated (0.f, 1.2f));
            g.setColour (theme.accent);
            g.fillEllipse (k);
        }
    }

    if (theme.showTime && ! elapsedRect.isEmpty())
    {
        g.setColour (theme.textDim);
        g.setFont (makeFont (theme.timeSize, false));
        g.drawText (elapsedText, elapsedRect, Justification::centredLeft, false);
        g.drawText (remainText,  remainRect,  Justification::centredRight, false);
    }

    for (int i = 0; i < numBtns; ++i)
    {
        if (! slots[i].visible)
            continue;

        const auto c = slots[i].rect.getCentre();
        const bool isHover = (hover == i), isDown = (pressed == i);

        g.saveState();
        if (isDown)
            g.addTransform (AffineTransform::scale (0.90f, 0.90f, c.x, c.y));

        g.setColour (theme.icon.withMultipliedAlpha (isHover || isDown ? 1.0f : 0.88f));
        drawIcon (g, i, c, i == btnPlay ? theme.iconSize + 4.f : theme.iconSize * 0.84f, playing);
        g.restoreState();
    }
}

void PlayerView::drawViz (Graphics& g)
{
    if (theme.vizStyle == "none" || theme.vizOpacity <= 0.f)
        return;

    const float W = theme.baseW, H = theme.baseH;
    const int n = theme.vizBars;
    const auto& bands = analyzer.bands;

    g.setColour (theme.vizColour.withAlpha (theme.vizOpacity));

    auto bandAt = [&] (int i) { return bands[(size_t) (i * (SpectrumAnalyzer::numBands - 1) / juce::jmax (1, n - 1))]; };

    if (theme.vizStyle == "wave")
    {
        Path p;
        p.startNewSubPath (0.f, H);
        for (int i = 0; i < n; ++i)
            p.lineTo (W * (float) i / (float) (n - 1), H - bandAt (i) * H * 0.55f);
        p.lineTo (W, H);
        p.closeSubPath();
        g.fillPath (p.createPathWithRoundedCorners (16.f));
    }
    else
    {
        const float slot = W / (float) n, bw = slot * 0.62f;
        for (int i = 0; i < n; ++i)
        {
            const float h = jmax (2.f, bandAt (i) * H * 0.50f);
            g.fillRoundedRectangle (slot * (float) i + (slot - bw) * 0.5f, H - h, bw, h, bw * 0.5f);
        }
    }
}

void PlayerView::paintArt (Graphics& g)
{
    if (artRect.isEmpty())
        return;

    const float sc = 1.f + theme.artPulse * analyzer.pulse;
    const auto r = artRect.withSizeKeepingCentre (artRect.getWidth() * sc, artRect.getHeight() * sc);
    const float corner = theme.artCorner * jmin (r.getWidth(), r.getHeight());

    Path rp;
    rp.addRoundedRectangle (r, corner);

    if (artImage.isValid())
    {
        g.saveState();
        g.reduceClipRegion (rp, {});
        g.setImageResamplingQuality (Graphics::highResamplingQuality);
        g.drawImage (artImage, r, RectanglePlacement::centred | RectanglePlacement::fillDestination);
        g.restoreState();
    }
    else
    {
        g.setGradientFill (ColourGradient (theme.glassTint.brighter (0.7f), r.getX(), r.getY(),
                                           theme.glassTint2.darker (0.6f), r.getRight(), r.getBottom(), false));
        g.fillPath (rp);

        // ikon not
        const float w = r.getWidth() * 0.72f, cx = r.getCentreX(), cy = r.getCentreY();
        const float headW = w * 0.24f, headH = w * 0.18f;
        const Rectangle<float> head (cx - w * 0.14f - headW * 0.5f, cy + w * 0.16f, headW, headH);
        const float stemW = w * 0.048f;
        const float stemX = head.getRight() - stemW, stemTop = cy - w * 0.24f;

        g.setColour (Colours::white.withAlpha (0.42f));
        g.fillEllipse (head);
        g.fillRoundedRectangle (stemX, stemTop, stemW, head.getCentreY() - stemTop, stemW * 0.5f);

        Path flag;
        flag.startNewSubPath (stemX + stemW * 0.5f, stemTop + stemW * 0.4f);
        flag.cubicTo (stemX + w * 0.22f, stemTop + w * 0.04f, stemX + w * 0.24f, stemTop + w * 0.18f, stemX + w * 0.12f, stemTop + w * 0.27f);
        g.strokePath (flag, PathStrokeType (stemW, PathStrokeType::curved, PathStrokeType::rounded));
    }

    g.setColour (Colours::white.withAlpha (0.12f));
    g.strokePath (rp, PathStrokeType (1.f));
}

void PlayerView::drawIcon (Graphics& g, int id, Point<float> c, float sz, bool isPlaying)
{
    Path p;
    const float h = sz * 0.5f;

    switch (id)
    {
        case btnPlay:
            if (isPlaying)
            {
                const float w = sz * 0.27f;
                p.addRoundedRectangle (c.x - sz * 0.37f, c.y - h, w, sz, w * 0.3f);
                p.addRoundedRectangle (c.x + sz * 0.10f, c.y - h, w, sz, w * 0.3f);
                g.fillPath (p);
            }
            else
            {
                p.addTriangle (c.x - sz * 0.30f, c.y - h, c.x - sz * 0.30f, c.y + h, c.x + sz * 0.48f, c.y);
                g.fillPath (p.createPathWithRoundedCorners (sz * 0.14f));
            }
            break;

        case btnPrev:
        case btnNext:
        {
            if (theme.iconStyle == "double")
            {
                p.addTriangle (c.x - h * 0.02f, c.y - h * 0.82f, c.x - h * 0.02f, c.y + h * 0.82f, c.x - h * 1.02f, c.y);
                p.addTriangle (c.x + h * 0.98f, c.y - h * 0.82f, c.x + h * 0.98f, c.y + h * 0.82f, c.x - h * 0.02f, c.y);
            }
            else
            {
                p.addRoundedRectangle (c.x - h * 0.98f, c.y - h * 0.86f, sz * 0.14f, sz * 0.86f, sz * 0.04f);
                p.addTriangle (c.x + h * 0.92f, c.y - h * 0.86f, c.x + h * 0.92f, c.y + h * 0.86f, c.x - h * 0.50f, c.y);
            }
            if (id == btnNext)
                p.applyTransform (AffineTransform::scale (-1.f, 1.f, c.x, c.y));

            g.fillPath (p.createPathWithRoundedCorners (sz * 0.08f));
            break;
        }

        case btnRestart:
        {
            const float r = h * 0.82f, a0 = 0.45f, a1 = MathConstants<float>::twoPi - 0.20f;
            p.addCentredArc (c.x, c.y, r, r, 0.f, a0, a1, true);
            g.strokePath (p, PathStrokeType (sz * 0.11f, PathStrokeType::curved, PathStrokeType::rounded));

            // kepala panah di ujung awal, mengarah berlawanan jarum jam
            const Point<float> pos (c.x + r * std::sin (a0), c.y - r * std::cos (a0));
            const Point<float> dir (-std::cos (a0), -std::sin (a0)), nrm (std::sin (a0), -std::cos (a0));
            Path head;
            head.addTriangle (pos + dir * (sz * 0.22f), pos + nrm * (sz * 0.17f), pos - nrm * (sz * 0.17f));
            g.fillPath (head);
            break;
        }

        case btnShare:
        {
            const float bw = h * 0.80f;
            p.startNewSubPath (c.x - bw, c.y - h * 0.15f);
            p.lineTo (c.x - bw, c.y + h * 0.92f);
            p.lineTo (c.x + bw, c.y + h * 0.92f);
            p.lineTo (c.x + bw, c.y - h * 0.15f);
            p.startNewSubPath (c.x, c.y + h * 0.35f);
            p.lineTo (c.x, c.y - h * 1.0f);
            p.startNewSubPath (c.x - h * 0.42f, c.y - h * 0.58f);
            p.lineTo (c.x, c.y - h * 1.0f);
            p.lineTo (c.x + h * 0.42f, c.y - h * 0.58f);
            g.strokePath (p, PathStrokeType (sz * 0.09f, PathStrokeType::curved, PathStrokeType::rounded));
            break;
        }

        default: break;
    }
}

//==============================================================================
int PlayerView::hitButton (Point<float> lp) const
{
    for (int i = 0; i < numBtns; ++i)
        if (slots[i].visible && slots[i].rect.contains (lp))
            return i;
    return btnNone;
}

bool PlayerView::canDragAt (Point<float> lp) const
{
    if (! overlayMode || ! Rectangle<float> (0.f, 0.f, theme.baseW, theme.baseH).contains (lp))
        return false;

    if (settings.mode == ArxProcessor::modeFree)   return true;
    if (settings.mode == ArxProcessor::modeUnlock) return lp.y < 34.f;
    return false;
}

void PlayerView::mouseMove (const MouseEvent& e)
{
    const auto lp = toLogical (e.position);
    const int h = hitButton (lp);

    if (h != hover) { hover = h; repaint(); }
    setMouseCursor (h != btnNone ? MouseCursor::PointingHandCursor
                                 : canDragAt (lp) ? MouseCursor::DraggingHandCursor
                                                  : MouseCursor::NormalCursor);
}

void PlayerView::mouseExit (const MouseEvent&)
{
    if (hover != btnNone) { hover = btnNone; repaint(); }
}

void PlayerView::mouseDown (const MouseEvent& e)
{
    const auto lp = toLogical (e.position);
    pressed = hitButton (lp);
    dragging = false;

    if (pressed != btnNone)
    {
        repaint();
        return;
    }

    if (canDragAt (lp))
        if (auto* top = getTopLevelComponent())
        {
            dragging = true;
            dragOffset = top->getPosition() - e.getScreenPosition();
        }
}

void PlayerView::mouseDrag (const MouseEvent& e)
{
    if (! dragging)
        return;

    if (auto* top = getTopLevelComponent())
    {
        auto p = e.getScreenPosition() + dragOffset;
        if (settings.mode == ArxProcessor::modeUnlock)
            p = snapToScreen (p, { top->getWidth(), top->getHeight() });
        top->setTopLeftPosition (p);
    }
}

void PlayerView::mouseUp (const MouseEvent& e)
{
    const int was = pressed;
    pressed = btnNone;
    dragging = false;
    repaint();

    if (was != btnNone && hitButton (toLogical (e.position)) == was)
        doAction (was);
}

void PlayerView::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    if (! overlayMode || settings.mode == ArxProcessor::modeLock || ! e.mods.isCtrlDown())
        return;

    proc.updateSettings ([d = w.deltaY] (ArxSettings& s)
    {
        s.scale = jlimit (0.5f, 2.5f, s.scale + d * 0.25f);
    });
}

Point<int> PlayerView::snapToScreen (Point<int> p, Point<int> size) const
{
    const auto* disp = Desktop::getInstance().getDisplays().getDisplayForPoint (p + size / 2, true);
    if (disp == nullptr)
        return p;

    const auto area = disp->userArea;
    const int gap = 12, thr = 16, m = margin;
    const int cardW = size.x - 2 * m, cardH = size.y - 2 * m;

    if (std::abs ((p.x + m) - (area.getX() + gap)) < thr)                    p.x = area.getX() + gap - m;
    if (std::abs ((p.x + m + cardW) - (area.getRight() - gap)) < thr)        p.x = area.getRight() - gap - cardW - m;
    if (std::abs ((p.y + m) - (area.getY() + gap)) < thr)                    p.y = area.getY() + gap - m;
    if (std::abs ((p.y + m + cardH) - (area.getBottom() - gap)) < thr)       p.y = area.getBottom() - gap - cardH - m;
    return p;
}

void PlayerView::doAction (int btn)
{
    switch (btn)
    {
        case btnPlay:    proc.sendControl (ArxProcessor::Action::playPause); break;
        case btnRestart: proc.sendControl (ArxProcessor::Action::restart);   break;
        case btnPrev:    proc.sendControl (ArxProcessor::Action::prev);      break;
        case btnNext:    proc.sendControl (ArxProcessor::Action::next);      break;
        case btnShare:
            SystemClipboard::copyTextToClipboard ("Now playing: " + title + " - " + artist + " [" + elapsedText + "]");
            break;
        default: break;
    }
}

//==============================================================================
bool PlayerView::isInterestedInFileDrag (const StringArray& files)
{
    for (auto& f : files)
    {
        const auto ext = File (f).getFileExtension().toLowerCase();
        if (ext == ".arx" || ext == ".png" || ext == ".jpg" || ext == ".jpeg")
            return true;
    }
    return false;
}

void PlayerView::filesDropped (const StringArray& files, int, int)
{
    for (auto& path : files)
    {
        const File f (path);
        const auto ext = f.getFileExtension().toLowerCase();

        if (ext == ".arx")
            proc.loadThemeFile (f);
        else if (ext == ".png" || ext == ".jpg" || ext == ".jpeg")
            proc.updateSettings ([path] (ArxSettings& s) { s.artworkPath = path; });
    }
}
