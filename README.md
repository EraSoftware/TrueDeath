# TrueDeath

**A black screen. Silence. Then your normal respawn.**

TrueDeath is a small story-mode mod that hides the usual **WASTED** screen. When your character dies, the screen goes black and the game's audio is muted. Once the game finishes respawning you, the picture and sound return.

It runs as an addon for [Kerosene](https://kerosene.gg/), the mod menu that loads and manages it.

## How it works

TrueDeath watches for your character's death. When it detects one, it places a solid black layer over the game and temporarily mutes the game application's sound. The normal death sequence continues behind that black layer.

When your character is alive again, TrueDeath removes the black layer and restores the audio. The blackout lasts at least two seconds, and lasts longer if the game's normal respawn takes longer.

**Your usual respawn location and waiting time stay the same.** TrueDeath changes what you see and hear during death; it does not skip the game's respawn process or change its slow-motion timing underneath the blackout.

## Requirements

- Windows 64-bit.
- Story mode running through **larp-more-better 0.6.3** — the setup this version targets.
- A working installation of **Kerosene with addon API 1.3**, including its ViceHook loader.

Other setups have not been verified. Kerosene, the emulator, and the game are not included in the download.

## Download and install

1. Download [TrueDeath.asi](https://github.com/EraSoftware/TrueDeath/releases/download/v0.1.0/TrueDeath.asi) from the [latest release](https://github.com/EraSoftware/TrueDeath/releases/latest).
2. Close the game.
3. Put `TrueDeath.asi` in your **mods** folder, alongside `Kerosene.asi` and `ViceHook.dll`.
4. Start the game normally. TrueDeath is enabled automatically.

That's it. You only need the `.asi` file. There is no separate application to run.

## Controls

| Control | What it does |
| --- | --- |
| **Ctrl + Shift + D** | Turn TrueDeath on or off. Turning it off clears the black screen and restores sound. |
| **Kerosene → Addons → TrueDeath → Enabled** | Turn the mod on or off from the menu. |
| **Kerosene → Settings → Hotkeys → Addon Hotkeys** | Change the keyboard shortcut. |

The mod starts enabled each time it loads. Kerosene's **Turn Everything Off** also disables it.

## Things to know

- **Mission retry screens:** some missions wait for you to choose Retry or Exit instead of automatically respawning. The black screen can cover that menu too. Press **Ctrl + Shift + D** to see it and make your choice.
- **Sound:** TrueDeath mutes the game application, not your entire computer. Other apps keep playing. If the emulator plays sound through a different process, that sound may remain audible. Muting happens separately from drawing the black screen, so a brief delay is possible.
- **First frame:** a frame of the normal death screen may appear before the mod detects death.
- **Recording:** some capture methods leave out mod overlays. Check a recorded clip if you want the blackout to appear in your videos.

If sound stays muted after a crash, check the game's mute setting in the Windows volume mixer. If the blackout gets stuck, use **Ctrl + Shift + D** to disable the mod. The **Status** row under **Kerosene → Addons → TrueDeath** can help diagnose audio issues.

## Source code

The source files, build scripts, tests, and required SDK headers are included in this repository. See [Building from source](BUILDING.md) for instructions and validation details.

The addon checks only the current player, rather than scanning the world. Audio work runs on a separate thread inside the mod. No companion program is launched. Actual FPS impact and compatibility still need to be checked on your setup; automated tests do not run the game.

## Credits and license

TrueDeath's original code uses the [MIT license](LICENSE).

Built with [Kerosene](https://github.com/ACDevkit/Kerosene) and [ViceHook](https://github.com/0x000NULL/vicehook). Their bundled SDK headers retain their respective licenses and attribution: [Kerosene license](LICENSE-Kerosene.txt), [ViceHook license](vicehook/LICENSE), and [third-party notices](vicehook/NOTICE.md).

Unofficial fan project for offline story mode. Not affiliated with or endorsed by Rockstar Games or Take-Two Interactive.
