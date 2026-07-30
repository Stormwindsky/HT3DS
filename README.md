# HT3DS

**HT3DS** is a lightweight homebrew HTML viewer for the Nintendo 3DS family of systems. It allows you to browse and read local HTML pages directly on your console using a split-screen layout with touchscreen navigation.

---

## Features

- **Split-Screen Interface:** Top screen displays rendered HTML content; bottom screen provides terminal output and touch controls.
- **Local File Browser:** Automatically scans your SD card for `.html` and `.htm` files.
- **HTML & CSS Rendering:** Supports headings (`<h1>`, `<h2>`), paragraphs, unordered lists (`<ul>`, `<li>`), horizontal rules (`<hr>`), and basic inline CSS colors (`style="color: red"` or hex `#RRGGBB`).
- **Smooth Scrolling:** Vertical scrolling using the D-Pad or Circle Pad.
- **Touchscreen Navigation:** Interactive touch buttons on the bottom screen for opening files, reloading, and returning to the menu.

---

## Directory Setup & Installation

Before launching the app, you **must create the required folder structure** on your SD card (or emulator SD root).

### 1. Folder Paths

Create the following folder:

```text
sdmc:/3ds/HT3DS/
```

Place all your `.html` or `.htm` files inside this directory.

### 2. Physical 3DS (Modded / Custom Firmware)

**Requirements:** A Nintendo 3DS family system running Luma3DS or equivalent custom firmware, with the Homebrew Launcher installed.

Copy `HT3DS.3dsx` to the `3ds/` folder on your SD card:

```text
SD Card/
└── 3ds/
    ├── HT3DS.3dsx
    └── HT3DS/
        ├── index.html
        └── page2.html
```

Insert your SD card back into your 3DS. Open Homebrew Launcher and start HT3DS.

### 3. PC Emulators (Citra / Lime3DS / PabloMK7 Citra)

Open your emulator and locate your virtual SD card folder:

**Citra / Lime3DS default path:**
- Windows: `%APPDATA%\Citra\sdmc\` (or `%APPDATA%\Lime3DS\sdmc\`)
- Linux: `~/.local/share/citra-emu/sdmc/`
- macOS: `~/Library/Application Support/Citra/sdmc/`

Create the `3ds/HT3DS/` folder inside the virtual sdmc directory:

```text
sdmc/
└── 3ds/
    └── HT3DS/
        └── your_file.html
```

Open your emulator, click **File > Load File...**, and select `HT3DS.3dsx` (or drag and drop `HT3DS.3dsx` into the emulator window).

---

## Controls

| Action                  | Physical Controls                  | Touch Screen                       |
|--------------------------|-------------------------------------|-------------------------------------|
| Navigate Menu            | D-Pad Up / Down                    | —                                    |
| Open Selected File       | Button A                           | Tap menu area                        |
| Scroll Page              | D-Pad Up / Down, Circle Pad        | —                                    |
| Reload Page               | Button X                           | Tap `[ RELOAD FILE ]`               |
| Back to File Browser     | Button B                           | Tap `[ BACK TO FILE MENU ]`         |
| Exit Application          | START                              | —                                    |
