# CornerChat

**Twitch, Kick and TikTok LIVE chat on top of your game, in a corner of your screen.**
Made for streamers with one monitor: see chat, alerts and your stream status without leaving the game.

[⬇️ Download the latest version](https://github.com/lturki9x/CornerChat/releases/latest) · [🔒 Security and privacy](SECURITY.md) · discord: `tu8`

---

## Features

- **Chat from Twitch, Kick and TikTok LIVE** in one small, transparent window that stays on top of your game
- **Alerts:** follows, subs, gifted subs, bits, raids and donations (follows and donations through Streamlabs or StreamElements)
- **Twitch emotes, mod and VIP badges**, and your name highlighted when someone mentions you
- **Chat history:** open the last 400 messages with a shortcut and scroll through them
- **Viewer count and stream time** above the chat
- **OBS control:** start or stop your stream, start or stop recording, mute your mic and switch scenes with shortcuts. Stopping the stream needs two presses, so you can't stop it by accident. A warning appears if your stream drops frames.
- **Stream Manager and the real Twitch chat** in their own windows, opened with a shortcut
- **Filters:** hide bots and words
- **4 themes**, English and Arabic, and shortcuts you can change
- **Updates itself** from this page, and keeps your settings

## Install

1. Download `CornerChat.exe` from [Releases](https://github.com/lturki9x/CornerChat/releases/latest).
2. Put it in any folder and run it. Nothing is installed. Your settings are saved in `CornerChat.ini` next to it.
3. If Windows SmartScreen shows a warning, click **More info**, then **Run anyway**. It shows this for any new program that isn't signed with a paid certificate.

Kick, TikTok, Stream Manager and Twitch chat need **Microsoft Edge WebView2**, which is already on most Windows PCs.
In games, use **Windowed Fullscreen** (borderless) so the chat can show on top.

---

## Is it safe? How to check it yourself

Everything that makes CornerChat is in this repository. You don't have to trust the author. You can check it:

### 1. The exe is built by GitHub, not on the author's PC

The `CornerChat.exe` in every release is built by **GitHub Actions** from the code in this repository. You can see the build in the [Actions tab](https://github.com/lturki9x/CornerChat/actions): which code was used, every step, and the test results.

Each release also has a `SHA256SUMS.txt` file. To check that your download is the exact file GitHub built, open PowerShell in the download folder and run:

```powershell
Get-FileHash CornerChat.exe -Algorithm SHA256
```

The hash must be the same as the one in `SHA256SUMS.txt` and in the Actions build log.

### 2. Build it yourself and compare

The build is reproducible: the same code always gives a byte-for-byte identical `CornerChat.exe`. On Ubuntu 24.04, or WSL2 on Windows:

```sh
sudo apt update && sudo apt install -y gcc binutils python3-pip nodejs
pip install --break-system-packages Pillow==13.0.0
python3 build.py      # makes CornerChat.exe
sh test.sh            # runs the tests
sha256sum CornerChat.exe
```

Your hash will match the release.

### 3. Scan it

Upload `CornerChat.exe` to [VirusTotal](https://www.virustotal.com) to scan it with about 70 antivirus engines.

### What the program does and doesn't do

Short version: it reads chat and alerts, and shows them. It doesn't touch your games, your files or your passwords. See [SECURITY.md](SECURITY.md) for every server it talks to and everything it saves.

---

## Source code

| File | What it does |
| --- | --- |
| `app.c` | Starts the app, the Twitch chat connection, the settings window and its buttons |
| `web.h`, `reader.js` | Kick and TikTok chat (read from the page in WebView2), Stream Manager and Twitch chat windows |
| `streamlabs.h` | Follows and donations from Streamlabs or StreamElements |
| `obs.h` | OBS control through OBS WebSocket (on your own PC only) |
| `extras.h` | Alerts, sounds, filters, chat history, emotes, viewer count, shortcuts |
| `updater.h` | Checks this page for a newer release and updates |
| `render.h`, `typography.h` | Draws the chat window over your game |
| `panel.h`, `popup.h` | The settings window, themes and pickers |
| `json.h` | Reads JSON |
| `build.py`, `iconresource.py` | Builds `CornerChat.exe` with gcc and adds the icon |
| `chatfont.ttf` | Cairo Regular font ([SIL Open Font License](assets/Cairo-OFL.txt)) |
| `icons.h`, `badges.py` | Platform badges |
| `test.sh` and the test files | Tests: chat parsing, alerts, OBS, settings, and a startup check |

The program is written in plain C with no outside libraries. It only uses parts of Windows itself (WinHTTP, GDI, WebView2).

---

## بالعربي

**CornerChat** يعرض شات Twitch وKick وTikTok فوق اللعبة في زاوية الشاشة، مع التنبيهات والتحكم في OBS. مصنوع للستريمر اللي عنده شاشة وحدة.

**هل هو آمن؟** كل الكود موجود هنا، وتقدر تتأكد بنفسك:
- ملف `CornerChat.exe` في كل إصدار يبنيه **GitHub Actions** من الكود اللي هنا، مو من جهاز صاحب البرنامج. تقدر تشوف البناء كامل في تبويب Actions.
- كل إصدار فيه ملف `SHA256SUMS.txt`. شغّل `Get-FileHash CornerChat.exe` في PowerShell، ولازم الرقم يطابق.
- تقدر تبني البرنامج بنفسك بالأوامر اللي فوق، ويطلع لك نفس الملف بالضبط.
- البرنامج ما يلمس الألعاب، ولا يقرأ ملفاتك، ولا ياخذ باسوراتك. التفاصيل كاملة في [SECURITY.md](SECURITY.md).

discord: `tu8`
