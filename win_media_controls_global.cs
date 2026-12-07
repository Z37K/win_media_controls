// win_media_controls_global
// Ctrl+Alt+Right -> Next Track, Ctrl+Alt+Left -> Previous Track.
//
// Works with the player in the background: instead of faking media key
// presses (which another app, e.g. Chrome, can grab first), it asks Windows'
// media controls - the ones in the volume flyout - to skip on whatever is
// currently playing.

using System;
using System.Runtime.InteropServices;
using System.Threading;
using Windows.Foundation;
using Windows.Media.Control;

using SessionManager = Windows.Media.Control.GlobalSystemMediaTransportControlsSessionManager;

static class Program
{
    const int HOTKEY_NEXT = 1;
    const int HOTKEY_PREV = 2;

    const uint MOD_ALT = 0x0001;
    const uint MOD_CONTROL = 0x0002;
    const uint MOD_NOREPEAT = 0x4000;
    const uint VK_LEFT = 0x25;
    const uint VK_RIGHT = 0x27;
    const uint WM_HOTKEY = 0x0312;

    [StructLayout(LayoutKind.Sequential)]
    struct MSG
    {
        public IntPtr hwnd;
        public uint message;
        public IntPtr wParam;
        public IntPtr lParam;
        public uint time;
        public int ptX;
        public int ptY;
    }

    [DllImport("user32.dll", SetLastError = true)]
    static extern bool RegisterHotKey(IntPtr hWnd, int id, uint fsModifiers, uint vk);

    [DllImport("user32.dll")]
    static extern int GetMessage(out MSG msg, IntPtr hWnd, uint min, uint max);

    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern int MessageBox(IntPtr hWnd, string text, string caption, uint type);

    static SessionManager manager;

    [MTAThread]
    static int Main()
    {
        try
        {
            manager = Await(SessionManager.RequestAsync());
        }
        catch (Exception e)
        {
            MessageBox(IntPtr.Zero, "Could not connect to Windows media controls.\n\n" + e.Message,
                       "win_media_controls_global", 0x10);
            return 1;
        }

        // MOD_NOREPEAT: holding the keys down skips once, not once per key repeat.
        uint mods = MOD_CONTROL | MOD_ALT | MOD_NOREPEAT;
        if (!RegisterHotKey(IntPtr.Zero, HOTKEY_NEXT, mods, VK_RIGHT) ||
            !RegisterHotKey(IntPtr.Zero, HOTKEY_PREV, mods, VK_LEFT))
        {
            MessageBox(IntPtr.Zero,
                "Could not register Ctrl+Alt+Left/Right.\n" +
                "Another program (or another copy of this one) is already using them.",
                "win_media_controls_global", 0x10);
            return 1;
        }

        MSG msg;
        while (GetMessage(out msg, IntPtr.Zero, 0, 0) > 0)
        {
            if (msg.message != WM_HOTKEY) continue;

            int id = msg.wParam.ToInt32();
            if (id == HOTKEY_NEXT) Skip(true);
            else if (id == HOTKEY_PREV) Skip(false);
        }
        return 0;
    }

    // Block until a Windows async call finishes and return its result.
    static T Await<T>(IAsyncOperation<T> op)
    {
        using (var done = new ManualResetEvent(false))
        {
            op.Completed = (o, status) => done.Set();
            if (op.Status == AsyncStatus.Started) done.WaitOne();
            if (op.Status != AsyncStatus.Completed) throw new Exception("Async call " + op.Status);
            return op.GetResults();
        }
    }

    static void Skip(bool next)
    {
        try
        {
            GlobalSystemMediaTransportControlsSession session = manager.GetCurrentSession();
            if (session == null) return; // nothing playing

            if (next) Await(session.TrySkipNextAsync());
            else Await(session.TrySkipPreviousAsync());
        }
        catch
        {
            // The player closed between lookup and skip, etc. Ignore and keep running.
        }
    }
}
