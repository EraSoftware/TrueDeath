# TrueDeath: VISE

**A black screen. Silence. Then your normal respawn.**

TrueDeath: VISE hides the game's usual **WASTED** screen. When your character dies, the screen goes black and game audio is muted. The picture and sound return after the game finishes its normal respawn.

It runs directly through [VISE](https://github.com/letilav0/VISE), the script extender that loads the mod and draws its black screen. Kerosene and ViceHook are not required for this edition.

## Choose your edition

Both editions are available on this GitHub page. Install one at a time.

| Edition | Requires | Download |
| --- | --- | --- |
| **TrueDeath: VISE v0.2.0** | VISE 0.8.0 / ABI 1.8 | [v0.2.0 release](https://github.com/EraSoftware/TrueDeath/releases/tag/v0.2.0) |
| **TrueDeath v0.1.0** | A working Kerosene installation with addon API 1.3 and ViceHook | [v0.1.0 release](https://github.com/EraSoftware/TrueDeath/releases/tag/v0.1.0) |

The instructions below are for **TrueDeath: VISE v0.2.0**. The Kerosene edition remains available with its original release and source tag.

## How it works

The mod watches for your character's death. When it detects one, it puts a solid black layer over the game and temporarily mutes the game application's sound. The normal death sequence continues behind that black layer.

Once your character is alive again, the black layer is removed and the audio is restored. The blackout lasts at least two seconds; it lasts longer if the game's normal respawn takes longer.

**Your usual respawn location and waiting time stay the same.** The mod changes what you see and hear during death. It does not skip the respawn process or change any slow motion running underneath the blackout.

## Requirements

- Windows 64-bit.
- Story mode, build **1.0.2.1**, running through a VISE-supported runner such as larp-more-better.
- **VISE 0.8.0 / ABI 1.8**, with its core overlay enabled. This build targets the v0.8.0 SDK; a VISE 0.9.0 upgrade is not required.

VISE, the runner, and the game are not included. VISE and this plugin were confirmed to load on larp-more-better 0.6.3, and the test shortcut was reported working. Other setups, recording behavior, and FPS have not been benchmarked.

## Download and install

1. Install [VISE](https://github.com/letilav0/VISE) and confirm it starts with your game.
2. Download [TrueDeath.asi](https://github.com/EraSoftware/TrueDeath/releases/download/v0.2.0/TrueDeath.asi) from the [v0.2.0 release](https://github.com/EraSoftware/TrueDeath/releases/tag/v0.2.0).
3. Close the game. If using the Kerosene edition, remove its `TrueDeath.asi` from the mods folder first.
4. Put the new `TrueDeath.asi` in VISE's **plugins** folder, alongside plugins such as `vise-menu.asi`.
5. Start the game normally. TrueDeath: VISE starts enabled.

For larp-more-better, this is normally the **bin/plugins** folder:

```text
larp-more-better/
└── bin/
    ├── larp.exe
    ├── vise_core.dll
    ├── xinput1_4.dll
    ├── vise.ini
    └── plugins/
        ├── vise-menu.asi
        └── TrueDeath.asi
```

The ZIP uses a `plugins/TrueDeath.asi` layout. Extract it into the folder containing `vise_core.dll` (`bin` in the example above). There is no companion program to run.

### If the shortcuts do nothing

Check the current `vise.log` next to `vise_core.dll`. A fresh startup should include `loaded plugin 'TrueDeath.asi'` and a `TrueDeath: VISE 0.2.0` message.

Having VISE files on disk does not mean VISE is running. A standalone ViceHook loader can replace VISE's `xinput1_4.dll`, preventing VISE and its plugins from loading. Follow VISE's installation instructions to restore its loader if the log is stale or VISE never starts. Changing the loader requires closing the game first. Keep a backup when changing loader files.

## Controls

| Shortcut | Action |
| --- | --- |
| **Ctrl + Shift + D** | Toggle the death blackout. Disabling it clears the black screen and requests audio restoration. |
| **Ctrl + Shift + H** | Request one hostile test NPC nearby. |
| **Ctrl + Shift + J** | Remove the tracked test NPC or stop waiting for a pending spawn. |

The mod starts enabled each time it loads. It has no Kerosene menu page. Audio restoration happens on its internal worker, normally within 250 ms of disabling.

## Testing the death screen

Close the menus, find an open area, and press **Ctrl+Shift+H**. The mod requests a test NPC about seven metres ahead, requests a pistol, and orders the new matching NPC to attack the player. Turn off god mode if you want to test dying. **Ctrl+Shift+J** removes the tracked attacker.

Holding a shortcut does not repeat it. Spawns have a three-second cooldown, and a tracked attacker must be removed before another is requested. The attacker is also removed when the player dies or changes character, when deletion succeeds. The testing shortcuts work even with the death blackout disabled.

Spawning is asynchronous and may take several seconds. Existing nearby NPCs are excluded from selection; multiple new matches cause the request to stop. Identification is best effort because VISE 0.8.0 does not return a definitive spawned-NPC handle. Avoid simultaneous same-model spawns from other mods.

The wait expires after ten seconds. Queued game spawns cannot be cancelled, so a late ordinary NPC can still appear after a timeout or cleanup request. If the pistol grant fails, the attacker may fight unarmed. Clear the attacker with **Ctrl+Shift+J before unloading** the mod. Diagnostics are written to `vise.log`.

## Things to know

- **Mission retry menus:** some missions wait for a Retry/Exit choice instead of automatically respawning. The blackout can cover that menu. Press **Ctrl+Shift+D** to reveal it and make your choice.
- **Sound:** only audio sessions belonging to the game/runner process are muted. Other apps keep playing. Game sound produced by another process may remain audible, and audio changes can trail the overlay slightly.
- **First frame:** a frame of the normal death screen may appear before detection.
- **Overlay:** VISE's core overlay must be enabled (`enable_overlay = true`).
- **Recording:** some capture methods omit overlays. Check a recorded clip if you want the blackout in videos.

If sound remains muted after a crash, check the game's mute setting in the Windows volume mixer. If the black screen gets stuck, use **Ctrl+Shift+D** to disable it.

## Source and license

The source, SDK header, build scripts, and tests are included. See [Building from source](BUILDING.md). Normal death detection checks only the current player; the extra NPC work runs only when the test feature is used.

TrueDeath's original code uses the [MIT license](LICENSE). The bundled [VISE SDK](https://github.com/letilav0/VISE) retains its [MIT license](vendor/vise/LICENSE); see [SDK provenance](vendor/vise/SOURCE.md).

Unofficial fan project for offline story mode. Not affiliated with or endorsed by Rockstar Games or Take-Two Interactive.
