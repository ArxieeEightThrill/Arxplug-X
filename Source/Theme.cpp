#include "Theme.h"

namespace
{
    using juce::var;

    juce::Colour col (const var& v, juce::Colour def)
    {
        if (! v.isString())
            return def;

        auto s = v.toString().trim().trimCharactersAtStart ("#");

        if (s.length() == 3)
        {
            juce::String e;
            for (int i = 0; i < 3; ++i)
                e += juce::String::charToString (s[i]) + juce::String::charToString (s[i]);
            s = e;
        }

        if (! s.containsOnly ("0123456789abcdefABCDEF"))
            return def;

        // format CSS: RRGGBB atau RRGGBBAA
        if (s.length() == 6) return juce::Colour::fromString ("ff" + s);
        if (s.length() == 8) return juce::Colour::fromString (s.substring (6) + s.substring (0, 6));
        return def;
    }

    bool has (const var& o, const char* k)           { return o.isObject() && o.hasProperty (juce::Identifier (k)); }
    float num (const var& o, const char* k, float d) { return has (o, k) ? (float) o[juce::Identifier (k)] : d; }
    bool flag (const var& o, const char* k, bool d)  { return has (o, k) ? (bool) o[juce::Identifier (k)] : d; }
    juce::String str (const var& o, const char* k, const juce::String& d)
    {
        return has (o, k) ? o[juce::Identifier (k)].toString() : d;
    }
    juce::Colour colourOf (const var& o, const char* k, juce::Colour d)
    {
        return has (o, k) ? col (o[juce::Identifier (k)], d) : d;
    }
    var sub (const var& o, const char* k) { return has (o, k) ? o[juce::Identifier (k)] : var(); }
}

ArxTheme ArxTheme::fromJson (const juce::String& jsonText, juce::String& error)
{
    ArxTheme t;
    error.clear();

    var root;
    auto r = juce::JSON::parse (jsonText, root);

    if (r.failed() || ! root.isObject())
    {
        error = r.failed() ? r.getErrorMessage() : juce::String ("Isi .arx harus berupa objek JSON");
        return t;
    }

    t.name   = str (root, "name", "Untitled");
    t.author = str (root, "author", "");

    // ---- layout + default per layout
    const auto lay = str (root, "layout", "wide").toLowerCase();

    if (lay == "tall")
    {
        t.layout = Layout::tall;
        t.baseW = 300.f; t.baseH = 432.f; t.corner = 40.f;
        t.titleSize = 22.f; t.artistSize = 19.f; t.timeSize = 13.f;
        t.progressH = 6.f; t.knob = false;
        t.iconStyle = "double"; t.iconSize = 30.f;
        t.showRestart = false; t.showShare = false;
    }
    else if (lay == "pill")
    {
        t.layout = Layout::pill;
        t.baseW = 420.f; t.baseH = 96.f; t.corner = 48.f;
        t.titleSize = 18.f; t.artistSize = 15.f; t.timeSize = 12.f;
        t.progressH = 4.f; t.knob = false;
        t.iconStyle = "double"; t.iconSize = 24.f;
        t.showRestart = false; t.showShare = false; t.showPrev = false; t.showTime = false;
        t.artCorner = 0.3f;
    }

    if (auto s = sub (root, "size"); s.isObject())
    {
        t.baseW = juce::jlimit (120.f, 1200.f, num (s, "w", t.baseW));
        t.baseH = juce::jlimit (60.f,  1200.f, num (s, "h", t.baseH));
    }

    t.corner = juce::jlimit (0.f, 200.f, num (root, "corner", t.corner));

    if (auto f = sub (root, "font"); f.isObject())
    {
        t.fontFamily   = str (f, "family", t.fontFamily);
        t.fontFallback = str (f, "fallback", t.fontFallback);
        t.titleSize    = juce::jlimit (8.f, 80.f, num (f, "titleSize",  t.titleSize));
        t.artistSize   = juce::jlimit (8.f, 80.f, num (f, "artistSize", t.artistSize));
        t.timeSize     = juce::jlimit (8.f, 60.f, num (f, "timeSize",   t.timeSize));
    }

    if (auto c = sub (root, "colors"); c.isObject())
    {
        t.text    = colourOf (c, "text",    t.text);
        t.textDim = colourOf (c, "textDim", t.textDim);
        t.accent  = colourOf (c, "accent",  t.accent);
        t.track   = colourOf (c, "track",   t.track);
        t.icon    = colourOf (c, "icon",    t.icon);
    }

    if (auto g = sub (root, "glass"); g.isObject())
    {
        t.glassTint     = colourOf (g, "tint",  t.glassTint);
        t.glassTint2    = colourOf (g, "tint2", t.glassTint);
        t.glassOpacity  = juce::jlimit (0.f, 1.f, num (g, "opacity", t.glassOpacity));
        t.topGlow       = juce::jlimit (0.f, 1.f, num (g, "topGlow", t.topGlow));
        t.borderOpacity = juce::jlimit (0.f, 1.f, num (g, "borderOpacity", t.borderOpacity));
    }
    else
        t.glassTint2 = t.glassTint;

    if (auto s = sub (root, "shadow"); s.isObject())
    {
        t.shadowColour  = colourOf (s, "color", t.shadowColour);
        t.shadowOpacity = juce::jlimit (0.f, 1.f, num (s, "opacity", t.shadowOpacity));
        t.shadowRadius  = juce::jlimit (0.f, 60.f, num (s, "radius", t.shadowRadius));
        t.shadowOffsetY = juce::jlimit (-30.f, 40.f, num (s, "offsetY", t.shadowOffsetY));
    }

    if (auto a = sub (root, "art"); a.isObject())
    {
        t.artShow   = flag (a, "show", t.artShow);
        t.artCorner = juce::jlimit (0.f, 0.5f, num (a, "corner", t.artCorner));
        t.artPulse  = juce::jlimit (0.f, 0.3f, num (a, "pulse", t.artPulse));
        t.artPath   = str (a, "path", "");
    }

    if (auto v = sub (root, "viz"); v.isObject())
    {
        t.vizStyle   = str (v, "style", t.vizStyle).toLowerCase();
        t.vizOpacity = juce::jlimit (0.f, 1.f, num (v, "opacity", t.vizOpacity));
        t.vizColour  = colourOf (v, "color", t.vizColour);
        t.vizBars    = juce::jlimit (8, 96, (int) num (v, "bars", (float) t.vizBars));
    }

    if (auto p = sub (root, "progress"); p.isObject())
    {
        t.progressH = juce::jlimit (2.f, 20.f, num (p, "height", t.progressH));
        t.knob      = flag (p, "knob", t.knob);
    }

    if (auto i = sub (root, "icons"); i.isObject())
    {
        t.iconStyle = str (i, "style", t.iconStyle).toLowerCase();
        t.iconSize  = juce::jlimit (12.f, 60.f, num (i, "size", t.iconSize));
    }

    if (auto s = sub (root, "show"); s.isObject())
    {
        t.showRestart = flag (s, "restart", t.showRestart);
        t.showShare   = flag (s, "share",   t.showShare);
        t.showPrev    = flag (s, "prev",    t.showPrev);
        t.showNext    = flag (s, "next",    t.showNext);
        t.showTime    = flag (s, "time",    t.showTime);
    }

    if (auto m = sub (root, "meta"); m.isObject())
    {
        t.title  = str (m, "title",  t.title);
        t.artist = str (m, "artist", t.artist);
    }

    if (auto c = sub (root, "control"); c.isObject())
    {
        t.ctlMode    = str (c, "mode",    t.ctlMode).toLowerCase();
        t.keyPlay    = str (c, "play",    t.keyPlay);
        t.keyRestart = str (c, "restart", t.keyRestart);
        t.keyPrev    = str (c, "prev",    t.keyPrev);
        t.keyNext    = str (c, "next",    t.keyNext);
    }

    if (auto w = sub (root, "wallpaper"); w.isArray())
        for (auto& c : *w.getArray())
            t.wallpaper.add (col (c, juce::Colours::blue));

    return t;
}
