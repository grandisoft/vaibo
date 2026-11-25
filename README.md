# Vaibo

Vaibo is a small Windows 64-bit GUI utility that visits a configured URL immediately when launched, then repeats the visit after a random interval (default 1–300 seconds). Settings are saved in `Vaibo.ini` next to the executable.

[简体中文说明 (Simplified Chinese documentation)](README.zh-CN.md)

## Features

- Native Win32 GUI; single executable with no external runtime dependencies
- Random visit interval with configurable lower/upper bounds (1–86400 seconds)
- Optional run-at-Windows-startup, with an option to start minimized to the tray
- System tray icon with a context menu (show / start / stop / about / exit)
- Hide to tray on close or minimize
- Simplified Chinese and English UI; defaults to the system language (any Chinese locale selects Chinese, otherwise English)
- Chrome-like `User-Agent`, `Accept`, and `Accept-Language` request headers
- Self-signed Authenticode signature (`CN=Grandisoft`)
- Optional automatic start of visiting on launch

## Files

| File | Purpose |
| --- | --- |
| `Vaibo.exe` | Prebuilt Win64 executable |
| `Vaibo.cpp` | Application source code |
| `Vaibo.rc`, `resource.h`, `Vaibo.ico` | Resources (icon, About dialog, version info) |
| `build.bat` | Rebuild script (MinGW-w64 x86_64) |
| `sign.ps1`, `sign.bat` | Self-signing script (Windows SDK `signtool`) |
| `make_icon.py` | Regenerates the multi-size icon |
| `Vaibo.ini` | Runtime settings (example is not committed) |

## Build

1. Install MinGW-w64 (x86_64) and the Windows SDK signing tools.
2. Edit `MINGWDIR` in `build.bat` if your toolchain lives elsewhere.
3. Run `build.bat` to produce `Vaibo.exe`.
4. Run `sign.bat` to create/use the self-signed certificate and sign the executable.

The self-signed certificate is not in the system trust store, so Windows will still report an unknown publisher. That is expected; import the certificate into *Trusted Root Certification Authorities* only if you want that warning suppressed.

## Configuration

Edit `Vaibo.ini` or use the GUI (settings are saved by **Save Settings**):

```ini
[Settings]
Url=https://example.com
MinDelay=1
MaxDelay=300
AutoVisit=0
MinimizeToTray=0
RunAtBoot=0
StartMinAtBoot=0
```

`Language` is optional: omit it to follow the system locale, or set `0` (Chinese) / `1` (English) to override it.

## Clone

```bat
git clone https://gitlab.com/wknet1988/vaibo.git
```

## Copyright

© 2026 Grandisoft
