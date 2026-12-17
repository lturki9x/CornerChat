# Security and privacy

This page lists everything CornerChat connects to, everything it saves, and what it never does. Every point here can be checked in the source code.

## Servers it connects to

CornerChat only connects to these, and only when you turn the matching feature on:

| Server | Why | When |
| --- | --- | --- |
| `irc-ws.chat.twitch.tv` | Reads Twitch chat (anonymous, read-only, no login) | You connect a Twitch channel |
| `static-cdn.jtvnw.net` | Downloads Twitch emote images | Twitch chat has emotes |
| `decapi.me` | Viewer count and stream time | Twitch is connected and "Viewers" is on |
| `kick.com`, `www.tiktok.com` | Reads Kick and TikTok chat from the chat page, in a WebView2 window | You connect Kick or TikTok |
| `sockets.streamlabs.com` | Follows and donations | You connect Streamlabs |
| `astro.streamelements.com` | Follows and donations | You connect StreamElements |
| `dashboard.twitch.tv`, `www.twitch.tv` | Stream Manager and Twitch chat windows (the real Twitch pages) | You open those windows |
| `127.0.0.1` (your own PC) | OBS control through OBS WebSocket | You connect OBS |
| `api.github.com`, `github.com` | Checks this repository for a new release and downloads it | At start, every 6 hours, or when you click "Check for updates" |

The WebView2 windows (Kick, TikTok, Stream Manager, Twitch chat) open pages like a browser does, so those sites also load their own images and scripts from their own servers.

CornerChat itself sends **nothing** anywhere else. There is no analytics, tracking or telemetry.

## Files it saves

All in the same folder as `CornerChat.exe`, except the WebView2 folder:

| File | What's in it |
| --- | --- |
| `CornerChat.ini` | Your settings: channel names, colors, shortcuts, window positions, and your Streamlabs/StreamElements key and OBS password. **Don't share this file.** |
| `CornerChat-events.log` | Messages received from Streamlabs/StreamElements, to help fix alert problems. Created only when you connect one of them. Your key is never written to it. |
| `CornerChat.new.exe`, `CornerChat.old.exe` | Used for a moment while updating, then deleted |
| `%LOCALAPPDATA%\CornerChat-WebView` | WebView2 data (like a browser profile). Your Twitch login for the Stream Manager and Twitch chat windows is kept here, by Microsoft's WebView2, not by CornerChat. |

## Your keys and passwords

- **Streamlabs / StreamElements key:** saved only in `CornerChat.ini`, and sent only to Streamlabs or StreamElements.
- **OBS password:** saved only in `CornerChat.ini`, and used only to connect to OBS on your own PC. It never leaves your PC.
- **Twitch login** (Stream Manager / Twitch chat windows): you type it into Twitch's own page. CornerChat can't read it.

## What it never does

- It doesn't read or change the memory of games or any other program.
- It doesn't inject code into games or any other program.
- It doesn't move your mouse or press keys for you.
- It doesn't install drivers or services, and it doesn't need administrator rights.
- It doesn't read your files. It only touches the files listed above.
- It doesn't start other programs, except itself after an update or a language change.

The chat is a separate transparent window drawn on top of the screen, like the Discord or Steam overlay. Shortcuts use Windows' standard `RegisterHotKey`, so CornerChat doesn't watch your keyboard.

## Updates

The updater only downloads from the latest release of `lturki9x/CornerChat` on GitHub. It checks that the download looks like a Windows program before replacing the old one. Release files are built by GitHub Actions from this repository's code. See [README.md](README.md#is-it-safe-how-to-check-it-yourself) for how to check them.

## Found a problem?

Contact `tu8` on Discord, or open an issue in this repository.
