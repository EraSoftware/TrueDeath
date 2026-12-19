# Building from source

## Tools

Install Visual Studio 2022 or its Build Tools with **Desktop development with C++** and a Windows SDK. The repository includes the required Kerosene and ViceHook SDK headers; neither runtime binary is included.

From a command prompt in the repository:

```bat
test.bat
build.bat
```

The scripts locate Visual Studio using `vswhere`, or use an already configured x64 Native Tools prompt. `build.bat` creates `TrueDeath.asi` for Windows x64 with a static C++ runtime.

## Source layout

| File | Purpose |
| --- | --- |
| `TrueDeath.cpp` | Addon metadata, controls, death detection, and black overlay. |
| `death_state.h` | Tracks death, loading, and return to a living player. |
| `game_audio.h` | Windows WASAPI audio-session mute and restoration worker. |
| `test.cpp` | Death-state tests and mocked audio tests. |
| `kerosene_addon.h` | Kerosene addon API header. |
| `vicehook/` | ViceHook SDK headers, export definitions, and upstream notices. |

## Implementation details

The game-thread callback makes up to three native calls per frame to check the current player and whether they are dead or dying. While covering death, it draws one opaque black rectangle through ViceHook's overlay.

The blackout lasts at least two seconds. After a living player is detected, it waits another 150 milliseconds before clearing, subject to that minimum. A missing player during loading does not count as a completed respawn.

There are no teleport, resurrect, respawn, time-scale, or save-editing calls. The original death screen and death sequence remain underneath the overlay.

Audio work runs on an internal worker thread. It discovers Windows render-device audio sessions owned by the process hosting the addon, caches them, and repeats discovery every two seconds. It mutes those sessions without changing system master volume or other applications. Sessions already muted remain muted; sessions muted by the addon are restored when the blackout ends, the addon is disabled, or it unloads normally. Audio control is asynchronous, and audio produced by another process is outside its scope.

## Validation

The initial release passed MSVC x64 compilation and tests covering:

- Normal play, death, long normal respawn, loading gaps, and respawn settling.
- The minimum blackout duration and immediate disable recovery.
- Mute/restore, preservation of an existing mute, an external unmute, failed mute, and failed-restore retry.

These are state-machine and mocked-audio tests. They do not launch the game, mute real audio, measure FPS, or prove compatibility with a particular game/emulator build.

## SDK attribution

See [LICENSE-Kerosene.txt](LICENSE-Kerosene.txt), [vicehook/LICENSE](vicehook/LICENSE), and [vicehook/NOTICE.md](vicehook/NOTICE.md). The native declarations include material attributed under CC BY 4.0 in the third-party notice.
