# PvZ Fusion for Mac: 4.2, with hotkeys and quality-of-life changes

This is a fork of [ganiyevuz/PvZ-Fusion-macOS](https://github.com/ganiyevuz/PvZ-Fusion-macOS), Jakhongir Ganiev's native Mac port of **Plants vs. Zombies Fusion** (PvZ Fusion, English translation). The original runs game version 4.0.5. This fork runs 4.2 and adds keys for picking plants, faster game speeds and a few other things that make a level easier to play.

![A level with a Peashooter held: every square where it can fuse is lit up and names the result](screenshots/fusion-helper.jpg)

There is no ready-made app to download here. The game's files belong to its authors, so this repository holds only the code, and one script builds the app on your Mac from the official downloads.

## What it adds

- **Number keys pick plants.** Each seed packet has its own key. Press the key again to put the plant back.
- **Pick the next plant early.** Press the key of a packet that is still recharging and it is marked **NEXT**. You get the plant as soon as it's ready. Press the key again to cancel.
- **Recharge countdown.** Each recharging packet shows the seconds left.
- **Game speed.** **C** steps through 1.5x, 2x, 3x, 5x and back to 1x. The speed in use is shown at the bottom left. Every level starts at 1x.
- **Fusion helper.** While you hold a plant, every square where it can fuse lights up and names the plant you would get.
- **Elemental Repeaters and Split Peas upgrade by themselves.** This covers the Snow, Cherry, Hypno, Blaze and Garlic kinds. In the original game you click each one when its 15 seconds are up. Plain Repeaters and Split Peas stay as they are.
- **Keep elemental Split Peas.** A new box at the top of the game's Settings stops Split Peas turning into Gatling Peas, for levels where zombies come from behind.
- **Pause when you switch apps.**
- **The held plant follows the cursor.** In the Mac port it stayed on the last square you clicked.
- **Fewer buttons on screen.** The buttons for Slow Mode, Switch Glove, plant and zombie health and the main menu are hidden, because each has a key.

## Keys

The number keys now pick plants, so the tools that used them have moved. The game's own on-screen labels show the new keys.

| Key | What it does |
|---|---|
| **1** to **9**, **0**, **-**, **=**, **[**, **]** | Pick the plant in packets 1 to 14 |
| **C** | Next game speed (also ends slow mode) |
| **X** | Shovel (was 1) |
| **G** | Gloves (was 2) |
| **~** | Slow mode (was 3) |
| **M** | Mallet (was 4) |
| **N** | Wheelbarrow (was 5) |
| **L** | Look up the plant under the mouse in the Almanac (was C) |

These are the game's own and haven't changed:

| Key | What it does |
|---|---|
| **V** | Switch gloves |
| **Q** | Show plant health |
| **W** / **R** | Show zombie health |
| **E** | Coffee Bean |
| **H** | Show the stats of the plant under the mouse |
| **T** | Show projectile damage (turn it on in the game's settings first) |
| **F** | Full screen |
| **Esc** | Menu |

## Build it

You need a Mac with Apple silicon, macOS 12 or later, about 5 GB of free space and [Homebrew](https://brew.sh).

1. Download version **4.0.5-release-4** of the original port from [its releases page](https://github.com/ganiyevuz/PvZ-Fusion-macOS/releases/tag/v4.0.5-release-4) and drag **PvZ Fusion** into Applications. The script takes the launcher, libraries and music from it and leaves it as it is.
2. Install Apple's command line tools and SDL2:

   ```bash
   xcode-select --install
   brew install sdl2
   ```

3. Get this repository and run the script. The first time, it downloads about 1.6 GB.

   ```bash
   git clone https://github.com/kevingma/PvZ-Fusion-macOS.git
   cd PvZ-Fusion-macOS
   ./build.sh
   ```

4. Drag `build/PvZ Fusion 4.2.app` into Applications.

It installs beside the original as a separate app, but **both use the same saves**, in `~/Library/Application Support/pvzf/pvzf-macos`. Copy that folder somewhere safe before you first open 4.2.

If the original isn't in Applications, give its place: `./build.sh "/path/to/PvZ Fusion.app"`.

## Known limits

- It has been played on one Mac, mostly in the early Adventure levels. Later levels and the special modes are less tested. In a mini-game without seed packets, the number keys and C are left alone.
- The original port's **View → Fusion Shortcuts** (hold Option or Shift while planting) is greyed out, because it only works on 4.0.5.
- The update check at start is turned off for this app, because it would offer the original 4.0.5.
- This fork is for the Mac only. For iPhone, use the original.

## How it works

`build.sh` does four things:

1. Downloads the Android version of 4.2 and the English text, and checks each file's checksum.
2. Converts the game's engine. Android code uses a processor register that macOS keeps for itself, so `tools/convert_engine.py` rewrites each use of it.
3. Points the original launcher at the places that moved in 4.2 and makes it load the add-on (`tools/patch_launcher.py`), and writes the new keys into the game's labels (`tools/relabel.py`).
4. Compiles the add-on in `src/`. It finds the game's functions by name, so if a later version drops something it needs, that part turns itself off.

| File | What's in it |
|---|---|
| `src/keys.c` | Keys, game speed, automatic upgrades, pausing |
| `src/extras.h` | Everything drawn on screen, picking the next plant, the Settings box |
| `src/layout.h` | Which keys moved, and the sizes and positions of what's drawn |
| `test/` | Plays the built app out of sight in its own save folder: `test/run.sh test/enter.txt test/speed.txt`. The steps in `enter.txt` expect a save that already has a player name. |

## Credits

- **Mac port**: Jakhongir Ganiev ([jakhongir.dev](https://jakhongir.dev), [@ganiyevuz](https://github.com/ganiyevuz)), [PvZ-Fusion-macOS](https://github.com/ganiyevuz/PvZ-Fusion-macOS). The launcher this fork builds on is theirs.
- **PvZ Fusion**: the original Chinese fan-made game, by its authors. All game content and assets belong to them.
- **English translation**: [silvershadowkat/pvzf-android-translation](https://github.com/silvershadowkat/pvzf-android-translation), and for the 4.2 text [Tproplay/Pvz-Fusion-Translation-Lite](https://github.com/Tproplay/Pvz-Fusion-Translation-Lite).
- **ELF loader** in the port: based on the Nintendo Switch port [ChanseyIsTheBest/pvz_fusion_en_nx](https://github.com/ChanseyIsTheBest/pvz_fusion_en_nx), with code by Andy Nguyen and fgsfds.
- **Music and the View menu extras** in the port: see [the original's credits](https://github.com/ganiyevuz/PvZ-Fusion-macOS#credits).

## License

The code here is under the [MIT license](LICENSE), like the port it comes from. It doesn't cover PvZ Fusion, its game files or its assets, which belong to their authors.

Plants vs. Zombies is a trademark of Electronic Arts. This is an unofficial fan project and is not affiliated with PopCap or EA.
