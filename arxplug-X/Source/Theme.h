#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Tema .arx (JSON). Semua field opsional; yang tidak ditulis memakai default.
// Spesifikasi lengkap: docs/ARX_FORMAT.md
struct ArxTheme
{
    enum class Layout { wide, tall, pill };

    juce::String name { "Untitled" }, author;
    Layout layout = Layout::wide;
    float baseW = 440.f, baseH = 210.f, corner = 34.f;

    juce::String fontFamily { "SF Pro Display" }, fontFallback { "Segoe UI" };
    float titleSize = 26.f, artistSize = 21.f, timeSize = 15.f;

    juce::Colour text { 0xffffffff }, textDim { 0xc8ffffff }, accent { 0xffffffff },
                 track { 0x40ffffff }, icon { 0xffffffff };

    juce::Colour glassTint { 0xff2f6bff }, glassTint2 { 0xff1a3fd0 };
    float glassOpacity = 0.55f, topGlow = 0.6f, borderOpacity = 0.6f;

    juce::Colour shadowColour { 0xff000000 };
    float shadowOpacity = 0.30f, shadowRadius = 18.f, shadowOffsetY = 8.f;

    bool artShow = true;
    float artCorner = 0.26f, artPulse = 0.05f;
    juce::String artPath;

    juce::String vizStyle { "bars" };       // bars | wave | none
    float vizOpacity = 0.22f;
    juce::Colour vizColour { 0xffffffff };
    int vizBars = 48;

    float progressH = 6.f;
    bool knob = true;

    juce::String iconStyle { "skip" };      // skip | double
    float iconSize = 26.f;
    bool showRestart = true, showShare = true, showPrev = true, showNext = true, showTime = true;

    juce::String title { "auto" }, artist { "auto" };

    juce::String ctlMode { "host-keys" };   // host-keys | media-keys | off
    juce::String keyPlay { "space" }, keyRestart { "home" }, keyPrev { "none" }, keyNext { "none" };

    juce::Array<juce::Colour> wallpaper;    // hanya untuk tampilan docked

    // error berisi pesan jika JSON tidak valid (hasil = tema default)
    static ArxTheme fromJson (const juce::String& jsonText, juce::String& error);
};
