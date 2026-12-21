#if defined (_WIN32)
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
#endif

#include "HostBridge.h"
#include <cstring>

namespace HostBridge
{
#if defined (_WIN32)

    namespace
    {
        struct FindCtx { DWORD pid = 0; HWND best = nullptr; long long area = 0; };

        BOOL CALLBACK enumCb (HWND h, LPARAM lp)
        {
            auto* c = reinterpret_cast<FindCtx*> (lp);
            DWORD pid = 0;
            GetWindowThreadProcessId (h, &pid);

            if (pid != c->pid || ! IsWindowVisible (h) || GetWindow (h, GW_OWNER) != nullptr)
                return TRUE;
            if ((GetWindowLongPtrW (h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) != 0)
                return TRUE;
            if (GetWindowTextLengthW (h) == 0)
                return TRUE;

            RECT r {};
            GetWindowRect (h, &r);
            const long long a = (long long) (r.right - r.left) * (long long) (r.bottom - r.top);
            if (a > c->area) { c->area = a; c->best = h; }
            return TRUE;
        }

        HWND findHostWindow()
        {
            FindCtx c;
            c.pid = GetCurrentProcessId();
            EnumWindows (enumCb, (LPARAM) &c);
            return c.best;
        }

        UINT vkFromName (juce::String n)
        {
            n = n.trim().toLowerCase();
            if (n.isEmpty() || n == "none") return 0;
            if (n == "space")    return VK_SPACE;
            if (n == "home")     return VK_HOME;
            if (n == "end")      return VK_END;
            if (n == "enter")    return VK_RETURN;
            if (n == "left")     return VK_LEFT;
            if (n == "right")    return VK_RIGHT;
            if (n == "up")       return VK_UP;
            if (n == "down")     return VK_DOWN;
            if (n == "pageup")   return VK_PRIOR;
            if (n == "pagedown") return VK_NEXT;

            if (n.startsWith ("f") && n.length() <= 3 && n.substring (1).containsOnly ("0123456789"))
            {
                const int k = n.substring (1).getIntValue();
                if (k >= 1 && k <= 12) return (UINT) (VK_F1 + k - 1);
            }

            if (n.length() == 1)
            {
                const auto c = n.toUpperCase()[0];
                if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) return (UINT) c;
            }
            return 0;
        }
    }

    juce::String getHostWindowTitle()
    {
        if (auto h = findHostWindow())
        {
            wchar_t buf[512] = {};
            GetWindowTextW (h, buf, 511);
            return juce::String (buf);
        }
        return {};
    }

    void sendKeyToHost (const juce::String& keyName)
    {
        const UINT vk = vkFromName (keyName);
        if (vk == 0) return;

        if (auto h = findHostWindow())
        {
            const UINT sc = MapVirtualKeyW (vk, MAPVK_VK_TO_VSC);
            const LPARAM down = (LPARAM) (1u | (sc << 16));
            const LPARAM up   = (LPARAM) (1u | (sc << 16) | (1u << 30) | (1u << 31));
            PostMessageW (h, WM_KEYDOWN, (WPARAM) vk, down);
            PostMessageW (h, WM_KEYUP,   (WPARAM) vk, up);
        }
    }

    void sendMediaKey (int action)
    {
        const BYTE vk = action == 0 ? (BYTE) VK_MEDIA_PLAY_PAUSE
                      : action == 3 ? (BYTE) VK_MEDIA_NEXT_TRACK
                                    : (BYTE) VK_MEDIA_PREV_TRACK;
        keybd_event (vk, 0, KEYEVENTF_EXTENDEDKEY, 0);
        keybd_event (vk, 0, KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP, 0);
    }

    bool isHostProcessForeground()
    {
        DWORD pid = 0;
        if (auto fg = GetForegroundWindow())
            GetWindowThreadProcessId (fg, &pid);
        return pid == GetCurrentProcessId();
    }

#else

    juce::String getHostWindowTitle()            { return {}; }
    void sendKeyToHost (const juce::String&)     {}
    void sendMediaKey (int)                      {}
    bool isHostProcessForeground()               { return true; }

#endif

    juce::String cleanProjectTitle (const juce::String& raw)
    {
        if (raw.isEmpty()) return {};

        static const char* hosts[] = { "fl studio", "ableton", "reaper", "cubase", "nuendo", "studio one",
                                       "bitwig", "reason", "cakewalk", "pro tools", "ardour", "lmms",
                                       "waveform", "tracktion", "mixcraft", "samplitude", "garageband" };
        static const char* exts[]  = { ".flp", ".als", ".rpp", ".cpr", ".song", ".bwproject", ".ptx",
                                       ".logicx", ".mmp", ".mmpz", ".reason", ".cwp" };

        auto text = raw.replace (" - ", "\n").replace (juce::String::fromUTF8 (" \xE2\x80\x93 "), "\n");
        const auto parts = juce::StringArray::fromLines (text);

        for (auto part : parts)
        {
            part = part.trim();
            if (part.isEmpty()) continue;

            bool isHost = false;
            for (auto* h : hosts)
                if (part.containsIgnoreCase (h)) { isHost = true; break; }
            if (isHost) continue;

            part = part.trimCharactersAtStart ("*[ ").trimCharactersAtEnd ("]* ");
            for (auto* e : exts)
                if (part.endsWithIgnoreCase (e)) { part = part.dropLastCharacters ((int) std::strlen (e)); break; }

            part = part.trim();
            if (part.isNotEmpty()) return part;
        }
        return {};
    }
}
