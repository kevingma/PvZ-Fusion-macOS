# PvZ Fusion for Mac: 4.2, with hotkeys and quality-of-life changes

This is a fork of [ganiyevuz/PvZ-Fusion-macOS](https://github.com/ganiyevuz/PvZ-Fusion-macOS), Jakhongir Ganiev's native Mac port of **Plants vs. Zombies Fusion** (PvZ Fusion, English translation). The original runs game version 4.0.5. This fork runs 4.2 and adds keys for picking plants, faster game speeds and a few other things that make a level easier to play.

![A level with a Peashooter held: every square where it can fuse is lit up and names the result](screenshots/fusion-helper.jpg)

## Install

You need a Mac with Apple silicon (M1 or later), macOS 12 or later and about 2 GB of free space.

1. Download **[PvZ-Fusion-Installer.zip](https://github.com/kevingma/PvZ-Fusion-macOS/releases/latest/download/PvZ-Fusion-Installer.zip)** and double-click it to unzip it.
2. Open **Install PvZ Fusion**. The first time, macOS says it can't check the app, because it isn't registered with Apple:
   - **macOS 15 or later:** click **Done**, open **System Settings → Privacy & Security**, scroll down and click **Open Anyway**.
   - **macOS 12 to 14:** right-click the app, choose **Open**, then **Open** again.
3. Click **Install**, then **Play**.

The installer downloads the game (about 730 MB) from where its English translators posted it, changes it to run on a Mac and puts **PvZ Fusion 4.2** in Applications. The game's files belong to their authors, so they aren't in this repository or in the installer.

To update, quit the game and run the newest installer. It downloads only what changed and keeps your saves.

**If you also play the original Mac port:** 4.2 installs beside it as a separate app, but both use the same saves, in `~/Library/Application Support/pvzf/pvzf-macos`. The first time, the installer puts a copy of them in `~/Library/Application Support`, in a folder called **PvZ Fusion save backup** and the date.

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

## Known limits

- It has been played on one Mac, mostly in the early Adventure levels. Later levels and the special modes are less tested. In a mini-game without seed packets, the number keys and C are left alone.
- The original port's **View → Fusion Shortcuts** (hold Option or Shift while planting) is greyed out, because it only works on 4.0.5.
- **View → Fan Music** has no tracks for the main menu and the Zen Garden, which the original port has.
- The update check at start is turned off for this app, because it would offer the original 4.0.5.
- This fork is for the Mac only. For iPhone, use the original.

## Build it yourself

Only needed if you want to change the mod. You need [Homebrew](https://brew.sh), Apple's command line tools and about 3 GB of free space.

```bash
xcode-select --install
brew install sdl2
git clone https://github.com/kevingma/PvZ-Fusion-macOS.git
cd PvZ-Fusion-macOS
./build.sh
```

This makes `build/PvZ Fusion 4.2.app`. `./release.sh` also makes the installer, `build/PvZ-Fusion-Installer.zip`.

## How it works

`build.sh` does four things:

1. Downloads the parts it needs of the English Android version of 4.2, and the fan music, and checks each file's checksum (`tools/fetch.py`, `tools/sources.json`).
2. Converts the game's engine. Android code uses a processor register that macOS keeps for itself, so `tools/convert_engine.py` rewrites each use of it.
3. Points the original launcher at the places that moved in 4.2 and makes it load the add-on (`tools/patch_launcher.py`), and writes the new keys into the game's labels (`tools/relabel.py`).
4. Compiles the add-on in `src/`. It finds the game's functions by name, so if a later version drops something it needs, that part turns itself off.

`release.sh` compares the finished app with the downloads and keeps only the differences, as small patches. The installer downloads the same files, applies the patches and checks that every file matches the finished app, so it needs no developer tools.

| File | What's in it |
|---|---|
| `src/keys.c` | Keys, game speed, automatic upgrades, pausing |
| `src/extras.h` | Everything drawn on screen, picking the next plant, the Settings box |
| `src/layout.h` | Which keys moved, and the sizes and positions of what's drawn |
| `installer/` | The installer: `Setup.swift` does the work, `Window.swift` is its window |
| `port/` | The original port's launcher, its libraries (SDL2 and ANGLE), and their licenses and credits |
| `test/run.sh` | Plays the built app out of sight in its own save folder: `test/run.sh test/enter.txt test/speed.txt`. The steps in `enter.txt` expect a save that already has a player name. |
| `test/installer.sh` | Runs the installer in throwaway folders, with and without internet |

## Credits

- **Mac port**: Jakhongir Ganiev ([jakhongir.dev](https://jakhongir.dev), [@ganiyevuz](https://github.com/ganiyevuz)), [PvZ-Fusion-macOS](https://github.com/ganiyevuz/PvZ-Fusion-macOS). The launcher this fork builds on is theirs.
- **PvZ Fusion**: the original Chinese fan-made game, by its authors. All game content and assets belong to them.
- **English translation**: the 4.2 Android version is from [Tproplay/Pvz-Fusion-Translation-Lite](https://github.com/Tproplay/Pvz-Fusion-Translation-Lite), with text from [Teyliu/PVZF-Translation](https://github.com/Teyliu/PVZF-Translation), which is under [CC BY-NC 4.0](https://creativecommons.org/licenses/by-nc/4.0/). This fork changes the key names in that text.
- **ELF loader** in the port: based on the Nintendo Switch port [ChanseyIsTheBest/pvz_fusion_en_nx](https://github.com/ChanseyIsTheBest/pvz_fusion_en_nx), with code by Andy Nguyen and fgsfds.
- **Fan music**: by Xabdi, with the original game's soundtrack by Laura Shigihara, downloaded from [Teyliu/PVZF-Translation](https://github.com/Teyliu/PVZF-Translation). [The full list](port/FanMusicCredits.txt).
- **The View menu extras** in the port: see [the original's credits](https://github.com/ganiyevuz/PvZ-Fusion-macOS#credits).

## License

The code here is under the [MIT license](LICENSE), like the port it comes from. SDL2 and ANGLE have [their own](port/Licenses). None of these cover PvZ Fusion, its game files or its assets, which belong to their authors.

**This is an unofficial fan project, free and not for profit.** It isn't made, endorsed or supported by EA or PopCap. Plants vs. Zombies, its characters and its trademarks belong to Electronic Arts.
