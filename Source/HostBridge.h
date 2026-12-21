#pragma once
#include <juce_core/juce_core.h>

// Jembatan ke jendela DAW (Windows). Di platform lain semuanya no-op.
namespace HostBridge
{
    // judul jendela utama DAW (mis. "Lagu Saya - FL Studio 21")
    juce::String getHostWindowTitle();

    // ambil nama proyek dari judul jendela (buang nama DAW & ekstensi)
    juce::String cleanProjectTitle (const juce::String& rawWindowTitle);

    // kirim tombol keyboard ke jendela DAW: "space", "home", "f9", "a", dst. "none" = abaikan
    void sendKeyToHost (const juce::String& keyName);

    // 0 = play/pause, 1 = previous (restart), 2 = previous, 3 = next  -> tombol media sistem
    void sendMediaKey (int action);

    // true jika jendela yang aktif milik proses ini (DAW)
    bool isHostProcessForeground();
}
