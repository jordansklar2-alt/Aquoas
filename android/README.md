# Aqua Phone 10 — Windows Phone UI with live tiles (Android APK)

A self-contained Android app that recreates the **Windows Phone / Metro**
experience: a dark Start screen of panning tile columns with **live tiles**
(clock/calendar flips, weather rotation, mail & message counters, photo
slideshow), the signature **tile tilt** press effect, WP toasts, a WP-style
**on-screen keyboard** (shift, `&123` symbol page, key-click sound and
haptics), a lock screen, search, messaging you can actually type in, and a
pivot-style app pane — all built as one dependency-free WebView app.

## Layout

```
android/
├── AndroidManifest.xml        minSdk 21 · targetSdk 34 · package com.aquaos.winphone
├── assets/www/index.html      the entire Metro UI (no frameworks, no network)
├── java/com/aquaos/winphone/MainActivity.java   thin fullscreen WebView host
├── res/                       Material dark theme + generated launcher icons
├── tools/gen_icons.py         stdlib-only launcher icon generator
└── build-apk.sh               full aapt2→javac→d8→zipalign→apksigner pipeline
```

The UI lives entirely in `assets/www/index.html` (vanilla HTML/CSS/JS), so it
can also be opened directly in a desktop or mobile browser for development.

## Building the APK

You need a JDK (11+), Android build-tools (35 recommended), and a platform
`android.jar` (35 recommended):

```sh
ANDROID_BUILD_TOOLS=$HOME/Android/Sdk/build-tools/35.0.0 \
ANDROID_PLATFORM=$HOME/Android/Sdk/platforms/android-35/android.jar \
./build-apk.sh
```

The script produces `dist/AquaPhone10-debug.apk`, zipaligned and signed with
a generated debug keystore (`~/.aquaos/debug.keystore`) — sideload-ready:

```sh
adb install dist/AquaPhone10-debug.apk
```

`chmod +x build-apk.sh` if needed. A prebuilt `dist/AquaPhone10-debug.apk`
is committed for convenience.

## Interactions to try

- **Swipe up** on the lock screen (or press Enter) to unlock.
- **Drag a tile** — it tilts under your finger like a real Windows Phone tile.
- Open **Messaging** and tap the compose bar: type with the on-screen
  keyboard (try shift and `&123`), send, and watch the typing indicator,
  reply toast, and live-tile badge update.
- Tap the **search circle** in the app bar for instant app search.
- **Settings → Accent color** re-themes every tile, key and bubble.
- The clock, weather, calendar and mail tiles flip/slide on their own.
