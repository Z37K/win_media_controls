// win_media_controls_global
// Ctrl+Alt+Right -> Next Track, Ctrl+Alt+Left -> Previous Track.
//
// Difference from win_media_controls.cpp: before sending the media key, the modifiers you are
// physically holding (Ctrl, Alt, ...) are released, so apps listening in the
// background (e.g. Spotify) receive a plain media key instead of
// Ctrl+Alt+MediaKey, which they ignore.

#include <windows.h>

#define HOTKEY_NEXT 1
#define HOTKEY_PREV 2

// Unassigned virtual-key code. Tapping it between Alt/Win down and up stops
// Windows treating the release as a lone Alt (menu bar) or Win (Start menu).
#define VK_MASK_KEY 0xE8

static const WORD MODIFIERS[] = {
    VK_LCONTROL, VK_RCONTROL, VK_LMENU, VK_RMENU,
    VK_LSHIFT, VK_RSHIFT, VK_LWIN, VK_RWIN
};
static const int MODIFIER_COUNT = sizeof(MODIFIERS) / sizeof(MODIFIERS[0]);

static bool IsExtended(WORD vk) {
    return vk == VK_RCONTROL || vk == VK_RMENU || vk == VK_LWIN || vk == VK_RWIN;
}

static INPUT MakeKey(WORD vk, bool up, bool extended) {
    INPUT in = {0};
    in.type = INPUT_KEYBOARD;
    in.ki.wVk = vk;
    in.ki.wScan = (WORD)MapVirtualKeyW(vk, MAPVK_VK_TO_VSC);
    in.ki.dwFlags = (extended ? KEYEVENTF_EXTENDEDKEY : 0) | (up ? KEYEVENTF_KEYUP : 0);
    return in;
}

static void SendMediaKey(WORD mediaKey) {
    INPUT inputs[2 * 8 + 6];
    int n = 0;
    bool held[8] = {false};

    for (int i = 0; i < MODIFIER_COUNT; i++) {
        held[i] = (GetAsyncKeyState(MODIFIERS[i]) & 0x8000) != 0;
    }

    // 1. Mask key, so releasing Alt/Win below doesn't open a menu.
    inputs[n++] = MakeKey(VK_MASK_KEY, false, false);
    inputs[n++] = MakeKey(VK_MASK_KEY, true, false);

    // 2. Release every modifier that is held.
    for (int i = 0; i < MODIFIER_COUNT; i++) {
        if (held[i]) inputs[n++] = MakeKey(MODIFIERS[i], true, IsExtended(MODIFIERS[i]));
    }

    // 3. The plain media key.
    inputs[n++] = MakeKey(mediaKey, false, true);
    inputs[n++] = MakeKey(mediaKey, true, true);

    // 4. Press the modifiers again, so holding Ctrl+Alt and tapping the
    //    arrow repeatedly keeps skipping.
    for (int i = 0; i < MODIFIER_COUNT; i++) {
        if (held[i]) inputs[n++] = MakeKey(MODIFIERS[i], false, IsExtended(MODIFIERS[i]));
    }

    // 5. Mask key again, so your real Alt/Win release afterwards doesn't
    //    open a menu either.
    inputs[n++] = MakeKey(VK_MASK_KEY, false, false);
    inputs[n++] = MakeKey(VK_MASK_KEY, true, false);

    // One call, so your real keystrokes can't land in the middle.
    SendInput(n, inputs, sizeof(INPUT));
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // MOD_NOREPEAT: holding the keys down skips once, not once per key repeat.
    UINT mods = MOD_CONTROL | MOD_ALT | MOD_NOREPEAT;

    bool okNext = RegisterHotKey(NULL, HOTKEY_NEXT, mods, VK_RIGHT);
    bool okPrev = RegisterHotKey(NULL, HOTKEY_PREV, mods, VK_LEFT);

    if (!okNext || !okPrev) {
        MessageBoxW(NULL,
            L"Could not register Ctrl+Alt+Left/Right.\n"
            L"Another program (or another copy of this one) is already using them.",
            L"win_media_controls", MB_ICONERROR);
        return 1;
    }

    MSG msg = {0};
    while (GetMessage(&msg, NULL, 0, 0)) {
        if (msg.message == WM_HOTKEY) {
            if (msg.wParam == HOTKEY_NEXT) {
                SendMediaKey(VK_MEDIA_NEXT_TRACK);
            } else if (msg.wParam == HOTKEY_PREV) {
                SendMediaKey(VK_MEDIA_PREV_TRACK);
            }
        }
    }

    return 0;
}
