# Nintendall guide

Everything about Nintendall in detail: every menu and setting, how things work,
and how to build it. For a quick start, see the [README](../README.md).

## Home screen

When no game is running, Nintendall shows your games. Across the top are the
consoles in release order (NES, Game Boy, SNES, N64, Game Boy Color, Game Boy
Advance, GameCube, DS, Wii, 3DS, Wii U); click one and its games appear below
with their box covers. Click a game's box to play it. With the keyboard or a
controller: arrow keys / D-pad choose a game, Enter / A plays it, Tab /
Shift+Tab or L / R switch consoles. **Ctrl +** and **Ctrl -** (or the **+** and **-**
buttons beside Open Folder) make the covers bigger or smaller (remembered),
**Ctrl 0** puts them back to normal.

**Game info:** right-click a game's box (or choose it with the keyboard and press
**I**, or with a controller and press the top button) and a panel slides in from
the right with:

- **Add Custom Cover**, **Add Custom Back Cover**: pick a picture on your
  computer (PNG, JPEG, BMP or GIF) and it becomes the game's box cover or the
  back of its box. Nintendall names it like the game and puts it in the
  console's folder in Box Covers and Manuals (the back in its `Back` folder),
  replacing the picture that was there.
- **Import Game Manual**: pick a PDF on your computer and it becomes the game's
  manual, put in the console's `Manuals` folder named like the game (replacing
  the manual that was there).
- **Back of Box**: a picture of the back of the box (click it to see it big).
  It's downloaded once and kept in the `Back` folder
  (`Box Covers and Manuals/NES/Back/Super Mario Bros. (World).jpg`).
- **Manual**: the game's instruction booklet, page by page. Click a page (or
  press Enter / A) to see it big; the arrows, arrow keys or D-pad turn the pages.
  **Open in Browser** opens it on the website it came from. A manual is
  downloaded once and kept as a PDF in the `Manuals` folder
  (`Box Covers and Manuals/NES/Manuals/Super Mario Bros. (World).pdf`), so it
  opens straight away the next time. If a PDF's pages can't be shown in
  Nintendall, **Open File** opens it in your computer's PDF reader.

Tab / Shift+Tab (L / R on a controller) switch between Back of Box and Manual;
**C** is Add Custom Cover; Esc, B, a click beside the panel or the X close it.
Backs of boxes come from the [LaunchBox Games Database](https://gamesdb.launchbox-app.com)
or [TheGamesDB](https://thegamesdb.net). Manuals come from
[Digitpress](https://www.digitpress.com/library/manuals/) (most NES games and
some SNES and Game Boy ones) or are scans from the [Internet Archive](https://archive.org),
looked up by the game's name, so a game can be missing one or, rarely, get
another game's. Games are found by name like box covers, so a game whose file
has an unusual name may have no info.

The games come from the **Games folder**, which has one folder per console:

```
Documents/Nintendall/Games/
  NES/  Game Boy/  SNES/  Nintendo 64/  Game Boy Color/  Game Boy Advance/
  GameCube/  Nintendo DS/  Wii/  Nintendo 3DS/  Wii U/
```

The installer makes it (and can open it at the end); Nintendall also makes any
missing folders when it starts. **File > Open Games Folder** or the **Open
Folder** button go there. Games can be in subfolders, zipped (`.zip`), and
Famicom Disk System games go in `NES/`. New games show up by themselves.
To use another folder, set `games.folder = "D:/My Games"` in `nintendall.cfg`
(and `covers.folder` for the Box Covers and Manuals folder; portable mode uses
`Games/` and `Box Covers and Manuals/` next to the program).

**Box covers and manuals** live in the **Box Covers and Manuals** folder next to
the Games folder (`Documents/Nintendall/Box Covers and Manuals/<console>/`), named
like the game file: `Box Covers and Manuals/NES/Super Mario Bros. (World).png` is
the cover of `Games/NES/Super Mario Bros. (World).nes`. Each console's folder also
has a `Back` folder (backs of the boxes) and a `Manuals` folder (manuals, as PDFs).
To use your own cover, back or manual, use the buttons in the game info panel, or
put a file with the game's name there yourself; it shows up within a few seconds.
**File > Open Box Covers and Manuals Folder** goes there. (Before 1.3.8 this
folder was called Box Covers; Nintendall moves what's in it over by itself.)

Every box on a console's row is the same size, in that console's box shape
(tall for NES, GameCube, Wii and Wii U, wide for SNES and N64, square
for Game Boy); a cover with a slightly different shape is stretched to fit.
Covers are drawn at exactly the size they're shown at, so they stay sharp at
every cover size (Ctrl + / Ctrl -).

When a game has no picture there yet, Nintendall downloads its **USA** cover
from the [libretro thumbnail library](https://thumbnails.libretro.com) (or
its [copy on GitHub](https://github.com/libretro-thumbnails) when that server
doesn't have it) and saves it in that folder. A picture that's already there is never replaced.
Covers are found by matching the game's name (its file name, or the name inside
GameCube / Wii discs and Wii U games) to the library's list of game names:

- Only the USA box is used: `(USA)`, `(USA, Europe)`, `(Japan, USA)`..., or
  `(World)` for games released the same everywhere (`Super Mario Bros. (World)`).
  A plain release beats re-releases (`(Virtual Console)`, `(Collector's Edition)`,
  collections), unless the file is one.
- No-Intro names like `Super Mario Bros. 3 (USA).nes` match exactly; short names
  like `Super Mario Bros.nes` or `Pokemon Red.gb` match too, and so do names
  without the subtitle (`Donkey Kong Country 2.sfc` finds "Donkey Kong Country 2
  - Diddy's Kong Quest").
- A game is never given another game's cover: a sequel (`Super Mario Bros. 2`)
  doesn't count as a close name, and a game that's in the list without a USA
  release gets a plain box with its title (Nintendall looks again a week later).

To see which cover a game gets: `nintendall --covers <game files>`. Only the
game's name is sent, to that one site.

### Saves

Game saves and save states are in the **Saves** folder next to the Games folder,
with a folder per console, and **File > Open Saves Folder** goes there. To change
it, set `saves.folder` in `nintendall.cfg`. Each console's folder has two folders:

- `Saves/<console>/Saves`: the games' own saves (what the game saves itself)
- `Saves/<console>/States`: save states (F5), named like the game file with the
  slot number: `Saves/SNES/States/Super Mario World (USA).state1`

(Saves and save states from older versions of Nintendall move there by themselves.)

- **NES, SNES, N64, Game Boy, Game Boy Color, Game Boy Advance and DS:** each
  game's save is a file named like the game file:
  `Saves/SNES/Saves/Super Mario World (USA).srm` is the save of
  `Games/SNES/Super Mario World (USA).sfc`. Famicom Disk System games keep
  their disk changes as `Saves/NES/Saves/<game>.ips`. Game Boy / Color games
  with a clock (Pokemon Gold, Silver and Crystal...) keep it next to the save,
  as `<game>.rtc`.
- **GameCube:** the memory card's saves (`.gci` files) are in
  `Saves/GameCube/Saves/USA`, `EUR` and `JPN`, like in Dolphin's own `GC` folder.
- **Wii, Wii U and 3DS:** one folder per game, named with the game's name and
  ID (`Saves/Wii/Saves/Mario Kart Wii [524d4345]`), holding just that game's save
  files, laid out like Dolphin's, Cemu's and Citra's own save folders. The
  emulator works on its own copy; when Nintendall starts, before a game starts
  and after it stops, Nintendall brings the two in step, and the newer copy of
  each game's save wins. Wii channel games (`.wad`: Virtual Console, WiiWare)
  have their save folder there too.

**Saves from other emulators:** put the save file in the console's Saves
folder (`Saves/<console>/Saves`), renamed to the game file's name, and start the game. Nintendall uses it
and says so ("Using the save from ..."):

| Console | Files that work |
|---|---|
| NES, Game Boy, Game Boy Color, GBA | `.sav` (Mesen, mGBA, VisualBoyAdvance, SameBoy, BGB...), `.sa1` |
| SNES | `.srm` (Snes9x, RetroArch) or `.sav` |
| N64 | Project64 / Mupen64Plus `.eep`, `.sra`, `.fla`, `.mpk` (several at once is fine), or RetroArch's `.srm` |
| DS | `.sav` (melonDS, no$gba), DeSmuME's `.dsv` |
| Any of these | RetroArch's `.srm` (just replace Nintendall's) |
| GameCube | Dolphin's `.gci` files, in the region's folder (`Saves/GameCube/Saves/USA`...) |

A used file is moved to the `Imported` folder next to it, so it's used only
once, and the save it replaced is kept as `<game>.srm.bak`. N64 emulators
often name saves after the game's internal name (`SUPER MARIO 64.eep`):
rename them to the game file's name.

**Wii, Wii U and 3DS** saves are folders. Copy the game's save folder
from the other emulator into the console's Saves folder (`Saves/Wii/Saves`,
`Saves/Wii U/Saves`, `Saves/Nintendo 3DS/Saves`) and start any game of
that console. Nintendall puts it where its emulator keeps that game's save:

| Console | Folder to copy |
|---|---|
| Wii (Dolphin) | the game's folder in Dolphin's `Wii/title/00010000` (named like `524d4345`; Virtual Console and WiiWare: `Wii/title/00010001`); or a folder named like the game file, or with its ID (`RMCE01`), holding the save's files |
| Wii U (Cemu) | the game's folder in Cemu's `mlc01/usr/save/00050000` (named like `101c9400`) |
| 3DS (Citra, Azahar) | the game's folder in `sdmc/Nintendo 3DS/.../title/00040000` (named like `00030700`) |

A folder named like the emulator's (`524d4345`, `101c9400`, `00030700`) is
used as it is, if it's newer than the save Nintendall has for that game. For
the other names, the save that was there is kept in the `Imported` folder
(as "... (before)"), and the folder you put there is moved to `Imported` too.

**Wii save files (`data.bin`):** the file a Wii makes when a save is copied to
an SD card (Wii Options > Data Management > Save Data, `private/wii/title/<ID>/data.bin`
on the card), which is also how save sites offer Wii saves. Put the file in
`Saves/Wii/Saves` (any name works: `save.bin`, `Mario Kart Wii.bin`), or the
whole `private` folder (or the game's folder from it), then start Nintendall or
any Wii game. If the game already has a save folder there
(`Saves/Wii/Saves/Mario Kart Wii [524d4345]`), the file can go in it too, next
to its `data` folder. The file says which game it's for: Nintendall unpacks it
into that game's save folder and Dolphin's (if it was put in another game's
folder, it still goes to its own game, and Nintendall says so), keeps the save
that was there in `Imported` (as "... (before)"), and moves the file to
`Saves/Wii/Saves/Imported`.

Under the hood it's a **libretro frontend**. The emulation is done by one proven,
open-source emulator "core" per system, bundled in `cores/` next to the program.
Nintendall provides the app around them: game detection, the window and menus,
controller support (via SDL), saves and save states.

## Systems

| System | Bundled emulator | Status |
|---|---|---|
| NES / Famicom | Mesen | **plays** |
| Famicom Disk System | Mesen | plays (needs `disksys.rom` in the system folder) |
| SNES | bsnes | runs (tested with test files only) |
| Game Boy / Game Boy Color | Gambatte | runs (tested with test files only) |
| Game Boy Advance | mGBA | runs (tested with test files only) |
| Nintendo DS | melonDS DS | runs (tested with homebrew) |
| Nintendo 64 | Mupen64Plus-Next | runs, drawn on the GPU (tested with homebrew test ROMs) |
| GameCube / Wii | Dolphin (with a widescreen fix and LAN games added, see `third_party/dolphin/`) | runs, drawn on the GPU (tested with homebrew) |
| 3DS | Azahar | runs, drawn on the GPU (tested with homebrew; needs decrypted games) |
| Wii U | Cemu (with a GamePad input fix, see `third_party/cemu/`) | runs, drawn on the GPU (tested with homebrew; disc images need your own keys) |

## How auto-detection works

`src/detect.cpp` looks at the **contents** of the file first, and only falls back
to the file extension when the contents aren't conclusive. That means renamed or
misnamed games still work.

- NES: `NES\x1A` header; FDS: `FDS\x1A` / `*NINTENDO-HVC*`
- SNES: scores the internal header at the LoROM / HiROM / ExHiROM spots (checksum, map mode, reset vector)
- N64: the 3 byte orders (`.z64`, `.v64`, `.n64`)
- Game Boy / Color: Nintendo logo and header checksum; the CGB flag separates GB from GBC
- GBA: logo and fixed byte at `0xB2`; DS: logo CRC `0xCF56`
- GameCube / Wii: disc magic numbers, plus RVZ, WIA, GCZ, WBFS, CISO, TGC, WAD containers
- 3DS: NCSD, NCCH, CIA, 3DSX; Wii U: WUD, WUX, RPX, WUHB, and unpacked game folders
- `.zip` files are opened and the game inside is detected

Try it from the command line:

```
./build/nintendall --detect path/to/games/*
```

## Building

Needs CMake, a C++17 compiler, Python 3, SDL2, SDL2_ttf and zlib.

```
# Debian/Ubuntu
sudo apt install build-essential cmake python3 libsdl2-dev libsdl2-ttf-dev zlib1g-dev
# macOS
brew install cmake sdl2 sdl2_ttf
```

```
cmake -S . -B build
cmake --build build -j                          # also bundles all emulators into build/cores
./build/nintendall                              # open the window
./build/nintendall "My Game.nes"                # or play a game directly
cmake --install build --prefix dist/Nintendall  # make the shippable folder
```

The build downloads each emulator once (from the official libretro buildbot)
into `cores/` in the project, then copies them next to the program. To pull the
newest versions: `python3 tools/bundle_cores.py --dest build/cores --update`.

## Windows installer

`tools/build_windows.sh` cross-compiles Nintendall for 64-bit Windows from
Linux and builds `dist/Nintendall-<version>-setup.exe` (NSIS). The installer
puts Nintendall in Program Files with all 9 emulators, adds Start Menu (and
optionally desktop) shortcuts and an Apps & features entry. Uninstalling keeps
the user's saves in `%APPDATA%\Nintendall`.

```
sudo apt install mingw-w64 libz-mingw-w64-dev nsis
./tools/build_windows.sh
```

The program only needs `SDL2.dll` and `SDL2_ttf.dll` (shipped beside it); the compiler runtime and
zlib are built in. The setup.exe isn't code-signed yet, so Windows SmartScreen
will warn on first run.

## Controls

Any controller SDL supports works (Xbox, PlayStation, Switch Pro, 8BitDo, most
USB pads), and you can plug controllers in or out at any time. Controllers SDL
doesn't know (e.g. some USB NES pads) still work as **Detected Controller**,
with a guessed button layout you can fix in Button Config. Player 1 is the
first controller, player 2 the second, and so on, unless you pick a controller
for a player from the **Controller** drop-down in **Options > Button Config**
(remembered, and found again when it's plugged back in; "None" makes a player
keyboard-only). All keys and controller buttons can be changed there too (per
player), including the analog stick directions: map them to another stick, a
trigger or a button (by default they're the real sticks). Only the player's own
controller can set its buttons. Extra
controller mappings can go in `gamecontrollerdb.txt` next to the program.

Default keyboard (player 1): arrows = D-pad, X / Z = A / B, S / A = X / Y,
Q / W = L / R, 1 / 3 = L2 / R2, Enter = Start, Right Shift = Select.

| Shortcut | Does |
|---|---|
| Ctrl+O | Open a game |
| Ctrl+W | Close the game |
| Ctrl+P (or Pause key) | Pause / resume |
| Ctrl+R | Reset |
| F5 / F9 | Save / load state |
| F6 / F7 | Previous / next state slot |
| Hold Tab | Fast forward |
| F11 or Alt+Enter | Fullscreen (Esc leaves fullscreen) |
| F12 | Screenshot |
| F10 | Open the menu bar with the keyboard |
| Controller Home, or Select + Start | Pause / resume |

The game pauses automatically when the window loses focus or a menu is open.

### Discord status

While Nintendall is open, your Discord profile shows **Playing Nintendall** with
the game you're playing, its console, its box cover and how long you've been
playing ("Choosing a game" on the home screen; "- Multiplayer" is added during
Multiplayer games). It needs the Discord app running on the same computer;
Nintendall talks to it directly, and starts showing the status by itself when
Discord is opened later. It's always on.

### Send a Coffee

Like Nintendall? **Help > Send a Coffee...** opens its
[Ko-fi page](https://ko-fi.com/exult) in your browser, where you can leave a tip.

### Console Settings

**Options > Console Settings** shows hand-picked settings from the emulator of
the game that's running, with friendly names. Settings marked * apply after
**Restart Game** (in the same window); the rest change right away. On the home
screen it shows the settings of the console you're looking at, for its next game.
Highlights:

| System | Settings |
|---|---|
| N64 | Resolution upscaling (to 4K), widescreen hack, MSAA / FXAA, texture filters and HD texture enhancement (xBRZ, HQ4x), Expansion Pak, Rumble / Controller Pak, stick sensitivity |
| GameCube / Wii | Resolution upscaling (to 8x), widescreen hack, aspect ratio, anti-aliasing, texture filtering, CPU speed, language, rumble |
| Wii U | Graphics API (Vulkan / OpenGL), Resolution (from the game's own resolution graphic pack, like standalone Cemu, so shadows and effects stay right; shown for the ~50 games that have one), smoother frame rate, accurate shader math, Clear Shader Cache, and more. Without a pack, games draw at their native resolution (Cemu's generic resize broke shadows) |
| 3DS | Resolution upscaling (to 10x), texture filters (Anime4K, ScaleForce, xBRZ), stereoscopic 3D, New / Old 3DS, region, language, CPU speed |
| DS | OpenGL renderer with 3D upscaling (to 8x), gap between screens, stylus cursor, sound smoothing |
| SNES | HD Mode 7, run-ahead (less input lag), CPU and Super FX overclock, TV filters, no sprite limit, SNES Mouse |
| NES / FDS | Palettes, TV filters, no sprite limit, hide screen edges, overclock, region, fast disk loading |
| Game Boy / Color | Palettes (Game Boy Color and Super Game Boy colors too), color correction, LCD ghosting, console, rumble |
| GBA | LCD ghosting, color correction, solar sensor, skip BIOS intro |

**Fixes and Speed** has settings that help games that run slowly or look or
sound wrong: for example Dolphin's Store EFB/XFB Copies to Texture Only, Bounding
Box (Paper Mario) and MMU (Rogue Squadron), N64 framebuffer emulation and
screen effects, accurate 3DS sound and shader math, SNES accuracy and SA-1
overclock, and Wii U background shader compiling. Point at one to see when it
helps (at the bottom of the window).

The list lives in `src/consolesettings.cpp`; values are saved per emulator in
the `config/` folder.

### Shaders

The **Shaders** menu changes how the picture looks, chosen per console (the
running game's, or on the home screen the console you're looking at), so NES can
look like an old TV while Game Boy keeps its LCD:

| Shader | Look |
|---|---|
| Off | Sharp pixels (the default) |
| Smooth | Softened pixels |
| CRT: Scanlines | The dark lines between a TV's rows, with a soft glow |
| CRT: Aperture Grille (PVM) | Scanlines plus red / green / blue phosphor stripes, like a Sony PVM / Trinitron |
| CRT: Shadow Mask (TV) | Scanlines plus a slot mask, like a home TV |
| CRT: Curved TV | The shadow mask on curved glass, darker towards the corners |
| LCD Grid | Thin lines between the pixels, like a Game Boy screen |

They are drawn with the same renderer as the rest of Nintendall (Direct3D,
OpenGL, ...), so they work on any graphics card. Scanlines follow the console's
own line count, also for games the emulator draws at a higher resolution, and
fade out when the window is too small to show them cleanly.

### SNES Mouse

Mario Paint and Mario & Wario get the SNES Mouse by themselves: your mouse
moves the game's cursor, and its left and right buttons are the SNES Mouse's.
While the game plays, the window holds the mouse pointer; **Esc** lets go of it
(to use the menus), and a click on the game takes it again. Player 1's
controller works too: the stick or D-pad moves the cursor, B clicks and A is the
right button. **Console Settings > Controls > SNES Mouse** can give every SNES
game the mouse (for games that also take it, such as Lemmings 2 or Civilization)
or turn it off. Not in LAN games.

### Nintendo DS screens

The **Layout** menu arranges the two DS screens: Vertical (like a real DS),
Side by Side, Large + Small Screen, Single Screen, **Separate Windows**, and
two **Sideways** layouts for games played with the DS held like a book (e.g.
Ninja Gaiden: Dragon Sword). **Swap Screens** switches which screen comes
first. The window resizes to fit, and the layout is remembered for each game.

**Separate Windows** puts the top screen in the main window and the bottom
screen in a second window next to it (Swap Screens trades them), so each can
be moved, resized, or put on its own monitor. Closing the second window goes
back to Vertical. Wii U has it too: the TV picture in the main window and the
GamePad in the second one, each at 16:9.

The mouse is the stylus: click and drag on the touch screen, in any layout
(and in either window).

### Nintendo 3DS

3DS games are drawn on the graphics card with OpenGL 4.3 (most PCs from 2013
on). If a PC can't provide that, Nintendall automatically falls back to the
much slower software renderer. The Layout menu has Vertical, Side by Side,
Large + Small Screen, Single Screen, Separate Windows and Swap Screens for 3DS
(no sideways layouts). Controls: the Circle Pad is a controller's left stick or I / J / K / L
on the keyboard, the C-Stick is the right stick, ZL / ZR are the triggers (1 / 3),
and the mouse is the stylus. Games must be decrypted dumps (.3ds / .cci / .cxi / .3dsx).

The 3DS's username (games such as Majora's Mask 3D name your save after it):
the first time you start a 3DS game, Nintendall asks for it ("Nintendall" unless
you type another name, up to 10 letters); **Options > 3DS Username...** changes
it. It replaces the emulator's own name ("AZAHAR") when a 3DS game starts, from
the second 3DS game you ever start on. Saves made before keep the name they were
made with.

### Nintendo 64

N64 games are drawn on the graphics card (GLideN64, OpenGL 3.3 or newer). On
PCs without it, Nintendall falls back to the software renderer (Angrylion).
Controls: N64 A / B are the bottom / left face buttons (keyboard Z / A), Z is the
left trigger (keyboard 1), the Control Stick is the left stick or I / J / K / L,
and the C buttons are the right stick or T / F / G / H. Up to 4 players.

### GameCube and Wii

Both run on Dolphin (OpenGL 3.3+). Nintendall ships Dolphin's `Sys` data folder
in `system/dolphin-emu/Sys` (fetched from Dolphin's source by the build).

**Games on two discs** (Tales of Symphonia, Metal Gear Solid: The Twin Snakes,
Resident Evil 4...) show once on the home screen, with one cover. Put both disc
files in the GameCube folder: they're matched by the game's ID (the same on
both discs) or by their names (`(Disc 1)` / `(Disc 2)`, `- Disc 2`). Starting the
game gives Dolphin both discs, and it puts disc 2 in by itself when the game
asks for it.

GameCube A is the bottom face button (B left, X right, Y top), Z the right bumper,
L / R the triggers, plus Control Stick and C-Stick. Wii defaults to
Wiimote + Nunchuk; Console Settings switches to sideways Wiimote, Wiimote alone or
Classic Controller, and Button Config follows. The Wiimote pointer is the right
stick, or the mouse (Console Settings > Wiimote Pointer). Only players who have a
controller (or keys) are plugged in, so Wii games don't show extra pointers.

**Widescreen Hack** (Console Settings) shows more of the 3D world at the sides,
in 16:9. Most Wii games are already 16:9 on their own. Turn it off for games that
look cut off at the edges (many 2D games only draw their normal width).

Dolphin is shipped with two changes:

- **Widescreen fix:** the libretro Dolphin's widescreen hack didn't widen anything
  (its picture stayed 4:3 wide). Now it really shows more at the sides.
- **LAN games:** the libretro Dolphin contains Dolphin's netplay code but had no
  way to start it. Nintendall's change lets it host or join a netplay session, so
  Multiplayer > Host Game / Join Game work for GameCube and Wii (see LAN games below).

The patches and the exact Dolphin commit they apply to are in `third_party/dolphin/`;
`tools/bundle_cores.py` fetches the patched core from
`exultantliving0/dolphin-libretro-nintendall` (built by GitHub Actions there)
instead of the libretro buildbot.

**Real Wii Remotes:** set Console Settings > Wii Controller to **Real Wii Remote**
(the game restarts), then press a button on each remote to connect it. The remotes
must first be connected to the PC:

- **Mayflash DolphinBar** (easiest): plug it in, set it to mode 4, and sync each
  remote with its red button. It's also the sensor bar.
- **Bluetooth:** choose **Options > Pair Wii Remotes** and press the red sync
  button under each remote's battery cover (like Dolphin's Pair button). Paired
  remotes stay paired: later, any button reconnects them. On Windows, pressing
  1 + 2 during a game also connects a remote for that session. (On Linux, pairing
  uses BlueZ's `bluetoothctl`.)

Games' Wii Remote speaker sounds play on the real remotes (Nintendall switches on
Dolphin's speaker setting). Pointing needs a powered sensor bar (the DolphinBar's, or a USB / battery one; a
Wii's own bar only works plugged into a Wii). On Linux, Dolphin also needs
permission to use the remotes; add this as `/etc/udev/rules.d/51-wiimote.rules`
and reconnect them:

```
SUBSYSTEM=="hidraw*", ATTRS{idVendor}=="057e", ATTRS{idProduct}=="0306", TAG+="uaccess"
SUBSYSTEM=="hidraw*", ATTRS{idVendor}=="057e", ATTRS{idProduct}=="0330", TAG+="uaccess"
```

### LAN games

Play NES, SNES, N64, GameCube and Wii games together on several computers
(Super Mario Kart, Mario Kart 64, Smash 64, Melee, Double Dash!!, Mario Kart
Wii, ...), and link Game Boy, Game Boy Color and Game Boy Advance games with a
virtual link cable (Pokemon trades and battles, ...).

- **Host:** Multiplayer > **Host Game**, pick the game and click **Host**. When everyone
  has joined, click **Start Game**.
- **Join:** Multiplayer > **Join Game**, type the host's address (shown to the host;
  GameCube / Wii games also give a host code), pick the game and click **Join**.

**NES, SNES and N64** use Nintendall's own netplay, the way RetroArch does it:
every computer runs the game and only button presses go over the network (UDP
port 2627). When the host starts, it sends its save state so everyone starts at
the same moment. A friend's press that arrives late is guessed, and if the guess
was wrong the game goes back a few frames and plays them again with the right
press (rollback). N64 save states are too big for that, so N64 games wait for
everyone's presses instead. Friends join with the host's address: on the same
network, or over the internet on one virtual LAN. A friend's Nintendall finds the
same game file in their Games folder by itself.

**Game Boy, Game Boy Color and Game Boy Advance** games link like real
handhelds: everyone plays their own game with their own save (it can be another
game, such as the other version of Pokemon), and only what goes over the link
cable is sent. Game Boy / Color games use Gambatte's network link cable (two
players); Game Boy Advance games run on gpSP, which has one (up to four). gpSP's link cable works with the Pokemon games (link cable
and wireless adapter), other wireless adapter games and Advance Wars. Friends join
with the host's address, like NES / SNES / N64, and can also join after the game
started. Game Boy links send every byte back and forth, so they are fastest on
the same network.

**GameCube and Wii** use Dolphin's own netplay (started through Nintendall's
change to Dolphin, see `third_party/dolphin/`). The host also gets a host code
(from Dolphin's netplay server; no account, no ports to open) that works over
the internet. If a host code won't connect (some routers block it), computers on
one virtual LAN can join with the host's address in it. Real Wii Remotes work
in Wii LAN games too (set Console Settings > Wii Controller to **Real Wii
Remote** before joining or hosting, then press a button on the remote). Dolphin's
netplay only sends emulated Wii Remotes, so the real remote drives the player's
emulated one: buttons, pointer, motion, rumble, Nunchuk and Classic Controller
all work, but the game's speaker sounds play from the PC instead of the remote.

Except for Game Boy links, everyone needs the same game (same region and
version) and plays with the host's save data. Everyone needs the same version of
Nintendall. Each player uses their own
first controller (or keyboard). Pausing, fast forward, save states and Console
Settings are off during LAN games. **Input delay** (set when hosting; GameCube /
Wii also Multiplayer > More / Less Input Delay): lower feels quicker, higher stops
stutter on slow connections.

### Wii U

Wii U games run on Cemu (OpenGL 4.5). The Layout menu shows the TV picture
(Single Screen, the default), the GamePad screen (Single Screen + Swap Screens),
or both: Vertical, Side by Side, or Large + Small (GamePad in a corner).
The GamePad buttons sit where Nintendo puts them (A right, B bottom); ZL / ZR are
the triggers, + / - are Start / Select, and the mouse is the GamePad touch screen:
click and drag on the GamePad picture, so show it with a layout that has it
(Large + Small, Side by Side, Vertical, Separate Windows, or the GamePad alone
with Swap Screens). A click on the TV picture alone says how. **GamePad Motion**
(Console Settings, on by default): tilting player 1's controller tilts the
GamePad, if it has a gyro (DualShock 4, DualSense, Switch Pro Controller), e.g.
for gyro aiming.
Console Settings has resolution (up to 4K), CPU mode, smoother frame rate,
shader cache and more. Save states aren't possible (Cemu can't save them), so use
the game's own saves.

Disc images (.wud / .wux) are encrypted with keys from your own console: put your
`keys.txt` (or `game.key` files) in `Documents/Nintendall/Keys and Firmware/Wii U`
(**File > Open Keys and Firmware Folder**), or add it with **Options > Wii U
Keys...**, which saves it there. A `game.key` next to `game.wux` works too.
Nintendall gives the keys in that folder to Cemu when it starts and before a
Wii U game starts; keys you added before are copied there once.
Decrypted games (.wua, unpacked folders with `code/`, `content/`, `meta/`) and
homebrew (.rpx, .wuhb) don't need keys.

**Updates and DLC:** put a game's update and DLC folders in the Wii U games folder too
(next to the game, in any subfolder). Cemu finds them by title ID and uses them with
the game; the game list shows only the game. Some games need their update: Breath of
the Wild without its latest update (v208) stops with "A system update is required".

Cemu is shipped with two changes: in libretro mode it never told games which GamePad
buttons were *newly* pressed, so most game menus ignored buttons; and it now also
looks for updates and DLC in the Wii U games folder (listed in
`system/Cemu/game_paths.txt`). The patches and where they apply are in `third_party/cemu/`; `tools/bundle_cores.py` fetches the
patched core from `exultantliving0/cemu-libretro-nintendall` (built by GitHub
Actions there) instead of the libretro buildbot.

### GPU rendering

Cores that draw with OpenGL (3DS, N64, GameCube/Wii, Wii U, and DS with its OpenGL renderer) get
their own OpenGL context on a hidden window and render into an offscreen
framebuffer. Nintendall copies each finished frame into the normal window, so
the window itself can use any renderer (Direct3D on Windows). See `src/hwrender.*`.

**Vulkan:** Wii U games draw with Vulkan by default (Cemu with OpenGL draws parts
of some games black on some drivers, e.g. Intel's); **Graphics API** in the Wii U
Console Settings switches to OpenGL. The other consoles use OpenGL. Nintendall creates the Vulkan device through libretro's
negotiation interface (the core asks for what it needs), gives the core a hidden
window's surface, and copies each frame it hands over (`set_image`) into the
window, shrunk on the GPU like the OpenGL path. If Vulkan can't start on a PC,
the game starts with OpenGL and says so. See `src/vkrender.*`.

## New versions

When Nintendall starts, it asks GitHub (in the background) whether a newer
version has been released. If so, a popup shows what's new, with **Update Now**
(**Download** on Linux / Mac, which opens the release page), **Skip**
(not asked again about this version, only an even newer one) and **Later**.

**Update Now** (Windows, installed with the setup): Nintendall downloads the new
setup with a progress bar (Esc cancels), checks it against the SHA-256
fingerprint GitHub publishes for it (a damaged or different file is never run),
then starts it (Windows asks for permission once, as for any install in Program
Files) and closes. The setup waits for Nintendall to close, installs silently
into the same folder and starts the new version, which says
"Nintendall was updated to ...". Silent updates keep your choice of desktop shortcut.

The popup only appears on the home screen right after
launch: if a game is started first (or Nintendall was opened with a game), it
isn't shown that time. Nothing is sent except the request for the release list.
To turn the check off, set `update.check = "false"` in `nintendall.cfg`.

## Where files go

User data lives in `~/.local/share/Nintendall/` (Linux),
`~/Library/Application Support/Nintendall/` (macOS) or `%APPDATA%\Nintendall\`
(Windows). Put a file called `portable.txt` next to the program to keep everything
beside it instead.

- `saves/`: the emulators' own folders (Dolphin's Wii system memory, Cemu's and Azahar's); every game's save files are also in the Saves folder (see Saves)
- `system/`: BIOS / firmware files that some cores need
- `config/`: per-core settings (`<core>.opt`, editable)
- `screenshots/`
- `covers/`: lists of game names for finding covers, and notes of covers that don't exist (the covers themselves are in the Box Covers and Manuals folder)
- `nintendall.cfg`: settings, button mappings and recent games
- `crash.txt`: if Nintendall ever closes unexpectedly, what it was doing (and, on Windows, where it crashed); the next start makes it

Games go in the Games folder (`Documents/Nintendall/Games`, see Home screen), and
saves and save states are in the Saves folder next to it (see Saves).

## Code layout

| File | What it does |
|---|---|
| `src/detect.*` | works out the system from a file / zip / folder |
| `src/systems.*` | the list of systems, extensions and the emulator for each |
| `src/core.*` | loads a libretro core and implements the libretro API |
| `src/hwrender.*` | OpenGL context + framebuffer for GPU-drawn cores (N64, GameCube/Wii, 3DS, Wii U) |
| `src/vkrender.*` | Vulkan device and frame copy for Wii U |
| `src/app.*` | main window, menu actions, game loop, saves |
| `src/discord.*` | Discord status (Rich Presence, through the Discord app's local connection) |
| `src/saves.*` | the Saves folder: other emulators' save files (conversion and Imported folder), Wii save files (data.bin), Wii / Wii U / 3DS save sync |
| `src/aes.*` | AES-128 decryption (for Wii save files) |
| `src/crashlog.*` | crash.txt: what Nintendall was doing when it closed unexpectedly, and where it crashed (Windows) |
| `src/home.*`, `src/library.*`, `src/covers.*`, `src/http.*` | home screen, Games folder scanning (and game IDs), box cover downloads |
| `src/update.*`, `src/selfupdate.*`, `src/sha256.*` | checks GitHub for a new version at startup; Update Now (download, check, install, restart) |
| `src/menubar.*`, `src/buttonconfig.*`, `src/text.*`, `src/filedialog.*` | menu bar, Button Config window, font drawing, system Open dialog |
| `src/consolesettings.*`, `src/settingsdialog.*` | the Console Settings list and window |
| `src/lan.*`, `src/landialog.*` | LAN games: the Host / Join windows, the lobby, and the calls into Nintendall's Dolphin |
| `src/netplay.*` | LAN games for NES / SNES / N64: the network, the shared presses, rollback |
| `src/video.*`, `src/audio.*`, `src/input.*` | SDL window and the Shaders (CRT looks), sound (with rate control) and controllers |
| `src/zip.*`, `src/png.*` | zip reading, screenshots |
| `tools/bundle_cores.py` | build step that bundles the emulator cores |
| `tools/build_windows.sh`, `installer/nintendall.nsi`, `cmake/toolchain-mingw64.cmake` | Windows build and setup.exe |
| `tools/make_icon.py`, `assets/` | app icon and Windows resources |
| `tests/resampler_test.cpp` | checks the audio resampler at every core's sample rate |
| `tests/make_test_files.py` | builds a tiny NES test program plus fake headers for every system |


## Testing

```
python3 tests/make_test_files.py /tmp/nt
./build/nintendall --detect /tmp/nt/*
./build/nintendall /tmp/nt/test.nes --frames 120 --screenshot shot.png            # no window
./build/nintendall /tmp/nt/test.nes --frames 120 --hold a --screenshot shot_a.png # A held: red background
g++ -O2 -std=c++17 -Isrc tests/resampler_test.cpp src/audio.cpp $(pkg-config --cflags --libs sdl2) -o rt && ./rt
```
