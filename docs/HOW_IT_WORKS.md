# How it works

*[Italiano](COME_FUNZIONA.md)*

Found by studying one unit with software 9.1.3, to make this program work alongside the factory one.

**Starting.** When a volume called `MD` (the USB stick) appears, the factory launcher runs `\MD\ULC2_recovery.exe` if it exists. Under that name homeprova starts in automatic mode: it shows only the Home button and waits for the factory interface.

**One factory program.** Radio, media, phone and settings are not separate apps but pages inside `AppMain.exe`. Each page is an object holding a list of its controls: position, text, state and code.

**Redrawing a page.** About three times a second homeprova reads that list with `ReadProcessMemory` and arranges the texts and buttons in its own layout. A tap posts a mouse press and release to the factory page, at the centre of the matching button. Buttons without text are named from the number of their image.

**Opening a section.** It steps back to the factory home page and presses the real button there. If memory cannot be read, it falls back to window messages.

**Map.** The navigator draws on a separate layer, so the map is always shown in its original form.

**Reversing camera.** 25 times a second it checks whether the window `RVC WND` is visible. If so, all of its own windows are hidden.

**Home button.** Five times a second it checks that the button is really the top window in its corner, and raises it if not. If a launched program closes after starting a copy of itself, it follows the copy.

**Missing functions.** Windows CE functions without a known ordinal are looked up by name at start. If one is missing, that feature is skipped.
