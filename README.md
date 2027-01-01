# MN2-alt-launcher: a new home screen for Renault MediaNav

*[Italiano](README.it.md)*

`homeprova` is an alternative home screen and app launcher for the **Renault MediaNav Evolution, software 9.1.3** (Windows CE 6, MIPS). It starts from a USB stick and writes only to that stick.

Other MediaNav versions and models have not been tried. The redrawn pages and most links depend on this exact version.

![Home](docs/img/home.png)

> **Experimental.** Developed on one car, a Renault Clio IV. Use it only while parked, at your own risk. Not affiliated with or endorsed by Renault.

## What it does

- **New home screen** with Map, Audio, Phone, Car, a clock and your own apps.
- **"+" button** to add any `.exe` found on the unit or on the stick and launch it.
- **Redrawn pages.** Radio, Media, Phone, Car and Renault settings appear in a new, original design. The factory program keeps running underneath and does the work.
- **Home button** that stays on top of other apps, in the corner you choose.
- **Accent colour**: 11 presets or your own mix. Day and night themes.
- **Windows CE desktop** from the settings.
- **Reversing camera**: everything of ours hides while the camera is on screen.

| Radio | Media |
|---|---|
| ![Radio](docs/img/radio.png) | ![Media](docs/img/media.png) |
| **Phone** | **Colours** |
| ![Phone](docs/img/phone.png) | ![Colours](docs/img/colours.png) |

The screenshots come from an emulator and show made-up data. The interface is in Italian only for now.

## Status

| Feature | Status |
|---|---|
| Autostart from the stick, home screen, floating Home button | Seen working in the car |
| Redrawn pages (version 7) | Tried in the car, first impression good, not every page checked |
| Colours, Home button that survives apps restarting themselves (version 8) | Emulator only |
| Windows CE desktop (version 9) | Emulator only |

Not covered by the new design: map, reversing camera, on-screen keyboard, album art, progress bars, eco drawings. For these use the button **"Vista Renault"**, which shows the factory page.

## Build

You need a Linux or Mac computer with a normal clang that supports MIPS, and Python 3. No Microsoft SDK.

```bash
sudo apt install clang python3      # Debian / Ubuntu
brew install llvm                   # macOS
```

```bash
git clone https://github.com/Alex2610/MN2-alt-launcher
cd MN2-alt-launcher
./build.sh homeprova
```

The result is `build/homeprova.exe`.

## Install on a USB stick

1. Copy `build/homeprova.exe` to the **top folder** of a FAT32 stick and name the copy **`ULC2_recovery.exe`**. The factory launcher runs a file with that name when a stick is inserted. If your stick already has such a file, keep a backup.
2. Park, switch the unit on and insert the stick.
3. A grey Home button appears. When it takes the accent colour, about 20 seconds after the factory interface has started, tap it.

**To remove it**, take the stick out, delete the file and restart the unit. Nothing is installed in the unit.

## First check

Do this parked, with your foot on the brake:

1. Select reverse and make sure the camera picture is completely free.
2. Open Map, Audio, Phone and Car, and return with the Home button each time.
3. Have someone call you while the home screen is showing.

If anything is wrong, remove the stick and restart.

## Settings

| Group | What you find there (Italian label) |
|---|---|
| Schermo | Day/night theme, corner of the Home button, Renault settings, new or factory page design, colour |
| App | Manage apps, open the Windows CE desktop, show it on the home screen, add an app |
| Collegamenti | Link Map, Audio, Phone, Car and Android Auto to a program or window |
| Avanzate | Information, report, closing when idle, reset links, exit |

Settings are saved in `homeprova.cfg` on the stick. `homeprova_diario.txt` is a log of the last start. **Read the log and the report before sharing them:** they list programs and windows on your unit.

## Safety

- It never writes to the unit's memory, firmware or registry, and does not replace factory files.
- It refuses to launch programs whose names suggest an update, flash, format or reset.
- It reads the memory of the factory program `AppMain.exe` but never writes to it. The addresses are valid for 9.1.3 only, and are used only if the file has the expected size.
- Programs you launch yourself, and the Windows CE desktop, have no such limits. Do not delete or move anything in `\Windows` or `\Storage Card`.

How it works: [docs/HOW_IT_WORKS.md](docs/HOW_IT_WORKS.md).

## Contributing

Reports are welcome, especially with the unit's software version and the log. Please **do not upload** Renault programs, firmware or images. Buttons shown as "Altro" are ones it could not name; the log lists their image number.

## ☕ Support the project

If this project is useful to you, you can [buy me a coffee on Ko-fi](https://ko-fi.com/alex2610).

This project is built with the tools of [cluth17](https://github.com/cluth17), author of [window-ce-mips-carplay-starter](https://github.com/cluth17/window-ce-mips-carplay-starter). We have not found a public donation link for them, but you can support their work with a star or a contribution. If you know of a link, please open an issue and it will be added here.

## Credits and licence

MIT, see [LICENSE](LICENSE). The build system, linker and Windows CE headers come from [cluth17/window-ce-mips-carplay-starter](https://github.com/cluth17/window-ce-mips-carplay-starter) (MIT). Icons and layout are original. No Renault code, images or firmware are included. Renault and MediaNav are trademarks of their owners.
