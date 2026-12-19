# TrueDeath

A drop-in Kerosene addon for the game story mode that hides the death screen behind solid black and temporarily mutes the game's audio.

## Download and install

Download [TrueDeath.asi](https://github.com/EraSoftware/TrueDeath/releases/download/v0.1.0/TrueDeath.asi), or get the packaged download from [Releases](https://github.com/EraSoftware/TrueDeath/releases/latest). The initial release is **v0.1.0**.

1. Close the game.
2. Remove `BlackoutDeath.asi` if you installed the earlier name. Do not run both copies.
3. Copy `TrueDeath.asi` into your mods folder, beside `Kerosene.asi` and `ViceHook.dll`.
4. Start the game normally.

Only the `.asi` is required for installation. No companion program or model download is needed. TrueDeath can be installed alongside other compatible mods.

**Target setup:** Windows x64, larp-more-better 0.6.3, and Kerosene with addon API 1.3. Other setups have not been verified. Kerosene and ViceHook must already be working; neither binary is included here.

## Exactly what it does

- Checks whether the current player is dead or dying.
- Draws a fully opaque black overlay over the game, hiding the WASTED text and visible death animation.
- Mutes Windows audio sessions belonging to the process hosting the addon, normally the game/emulator process.
- Keeps the screen black and game audio muted while the normal death and respawn sequence runs underneath.
- Clears the blackout 150 milliseconds after the player is confirmed alive again, subject to a two-second minimum blackout.

**TrueDeath does not change where or when you respawn.** It does not resurrect or teleport the player, accelerate the respawn timer, change time scale, remove the underlying death UI, or alter saves. Any normal death slow motion still runs underneath the black overlay. If a normal respawn takes longer than two seconds, the blackout lasts longer too.

## Controls and recovery

| Control | Action |
| --- | --- |
| **Ctrl + Shift + D** | Toggle TrueDeath. Disabling it clears the overlay and requests audio restoration. |
| **Kerosene → Addons → TrueDeath → Enabled** | Enable or disable the addon. It starts enabled on each load. |
| **Kerosene → Addons → TrueDeath → Status** | Inspect whether the audio worker is ready and how many game audio sessions it found. |
| **Kerosene → Settings → Hotkeys → Addon Hotkeys** | Rebind the toggle key. |

Kerosene's **Turn Everything Off** also disables TrueDeath.

**Mission retry menus:** the overlay may also hide a Retry/Exit menu that waits for your input. Press **Ctrl + Shift + D** to disable TrueDeath and see that menu. The addon never chooses a retry option or triggers a respawn for you.

## Audio behavior

TrueDeath uses Windows WASAPI session mute. It targets sessions owned by the current process across active render devices, without changing system master volume or other applications' audio. A session that was already muted is left muted. Sessions that TrueDeath muted are restored after respawn, disabling the addon, or normal addon unloading.

Audio discovery and mute calls run on an internal worker thread. Existing sessions are cached and discovery repeats every two seconds. Audio changes are asynchronous and can trail the black overlay slightly. If your emulator outputs sound from a different process, those sessions are outside TrueDeath's scope and may remain audible. Changing Windows audio controls during a blackout can affect restoration; after an abnormal host exit, check the application's Windows volume-mixer mute setting if audio remains muted.

## Performance and limitations

The game-thread callback makes up to three native calls per frame to check the current player/death state and draws one rectangle while blacked out. There are no NPC scans, clothing scans, image processing, GPU readbacks, or AI models. This describes the implementation; it is not an in-game FPS benchmark.

- Death detection happens on an addon update, so a frame of the original death screen may appear before the overlay.
- The overlay cannot protect startup or periods when the addon is not updating.
- A missing player handle during loading keeps an active blackout in place until a living player is detected. Use the toggle hotkey if you need to recover.
- Some capture methods omit overlays. Verify your recording method if capturing video.
- The release was compiled and tested with mocks. Actual the game/larp behavior, audio capture, and FPS were not validated by the build tests.

## Source and building

The source for the addon, tests, and required SDK headers is included in this repository. No game files are included.

Install Visual Studio 2022 Build Tools or Visual Studio with **Desktop development with C++** and a Windows SDK. From a command prompt in this repository:

```bat
test.bat
build.bat
```

`build.bat` produces `TrueDeath.asi` for Windows x64 using a static C++ runtime. The script finds Visual Studio through `vswhere`; it also accepts an already configured x64 Native Tools prompt. No SDK download is required to compile the bundled source.

| File | Purpose |
| --- | --- |
| `TrueDeath.cpp` | Kerosene addon metadata, controls, death polling, and black overlay. |
| `death_state.h` | Death/loading/respawn blackout state machine. |
| `game_audio.h` | Process-scoped WASAPI mute and restoration worker. |
| `test.cpp` | Death-state and mocked audio regression tests. |
| `kerosene_addon.h` | Kerosene addon API header. |
| `vicehook/` | Bundled ViceHook SDK, export definitions, and upstream notices. |

The tests cover death, long normal respawn, loading gaps, minimum blackout duration, disable recovery, mute/restore, pre-existing mute, external unmute, and failed mute/restore retry. They do not mute real audio or launch the game.

## Credits and licenses

TrueDeath's original code is available under the [MIT license](LICENSE).

- [Kerosene](https://github.com/ACDevkit/Kerosene) and its [addon API documentation](https://kerosene.gg/docs/addons/). The bundled API header retains its upstream license in [LICENSE-Kerosene.txt](LICENSE-Kerosene.txt).
- [ViceHook](https://github.com/0x000NULL/vicehook). Its bundled SDK license and third-party attribution are in [vicehook/LICENSE](vicehook/LICENSE) and [vicehook/NOTICE.md](vicehook/NOTICE.md). Native declarations include material attributed under CC BY 4.0 in that notice.

Unofficial fan project. Not affiliated with or endorsed by Rockstar Games or Take-Two Interactive. Intended for offline story-mode use.

