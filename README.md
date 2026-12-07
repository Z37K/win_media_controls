# Windows Media Controls (win_media_controls)

A lightweight Windows utility that maps **Ctrl+Alt+Right** and **Ctrl+Alt+Left** to **Next Track** and **Previous Track**, for keyboards without dedicated media keys.

It runs in the background and controls whatever is currently playing (Spotify, a browser, etc.), even while you're focused on another app.

## Getting Started

### Download

Download the latest `win_media_controls_global.exe` from the **[Releases](../../releases)** page.

### Build (Optional)

To modify or recompile it yourself. No install needed: the C# compiler ships with Windows. In PowerShell, from the project folder:

```powershell
$fw = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319"; $wm = "C:\Windows\System32\WinMetadata"
& "$fw\csc.exe" /nologo /target:winexe /out:win_media_controls_global.exe /r:"$wm\Windows.Media.winmd" /r:"$wm\Windows.Foundation.winmd" /r:"$fw\System.Runtime.dll" win_media_controls_global.cs
```

## Usage

1. Run `win_media_controls_global.exe` (nothing appears; it runs in the background)
2. Use **Ctrl+Alt+Right** → Next Track
3. Use **Ctrl+Alt+Left** → Previous Track

To stop it, end `win_media_controls_global.exe` in Task Manager.

### Run at Startup
1. Place `win_media_controls_global.exe` in a permanent location (e.g. `C:\Program Files\WinMediaControls\`)
2. Press `Win+R`, type `shell:startup`, and hit Enter
3. Create a shortcut to `win_media_controls_global.exe` in that folder

## How it works

It registers Ctrl+Alt+Left/Right as global hotkeys and, when pressed, asks Windows' media controls (the ones in the volume flyout) to skip on the current media session. It doesn't fake media key presses, so it doesn't depend on which window is focused or which app has grabbed the media keys.

## Original version

`win_media_controls.cpp` is the original C++ version (Ctrl+Left/Right). It sends fake media key presses, which in practice only reach the player reliably when it's focused. The global version above is recommended.

## License

MIT
