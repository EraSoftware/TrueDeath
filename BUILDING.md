# Building from source

## Tools

Install Visual Studio 2022 or its Build Tools with **Desktop development with C++** and a Windows SDK. The pinned VISE v0.8.0 C API header is included under `vendor/vise/`.

From a command prompt in the repository:

```bat
test.bat
build.bat
```

The scripts locate Visual Studio using `vswhere`, or use an already configured x64 Native Tools prompt. The build produces `TrueDeath.asi` with a static C++ runtime. It requires no VISE import library, Kerosene header, or ViceHook library: VISE passes its function table into the plugin entry point.

## Source layout

| File | Purpose |
| --- | --- |
| `TrueDeath.cpp` | VISE lifecycle, native death polling, render callback, and recovery key. |
| `death_state.h` | Death/loading/respawn blackout state machine. |
| `game_audio.h` | Windows WASAPI session mute and restoration worker. |
| `test.cpp` | Death-state and mocked audio regression tests. |
| `plugin_test.cpp` | Offline VISE host-table integration tests with a fake audio worker. |
| `test_npc.h` | On-demand hostile test NPC request, identification, combat, and cleanup. |
| `vendor/vise/` | Pinned VISE C API header, license, and source provenance. |

## Runtime integration

This build exports `vise_plugin_init` and `vise_plugin_shutdown`. It checks the VISE ABI and required script-tick, overlay, and keyboard capabilities. The pinned SDK uses ABI 1.8. Hosts with a lower ABI, truncated tables, or missing required callbacks are rejected.

Native calls run only on VISE's script tick thread. The player handle occupies two 64-bit cells. Ordinary death detection makes up to three read-only game-native calls: current player, entity existence, and dead/dying state. Additional calls occur only while the user activates or maintains the test NPC feature. Native readiness may arrive after initialization; the plugin waits for it. A failed native call preserves an active blackout until valid state returns or the recovery shortcut disables it.

The render callback reads atomic state and draws one opaque black rectangle. It does not invoke game natives or audio APIs. Keyboard callbacks use atomics only. The audio worker observes the enable flag independently, allowing a recovery key to request unmuting even when script updates pause.

The original blackout timing is retained: minimum two seconds, then clearing 150 ms after a living player is confirmed. No respawn, teleport, resurrection, time-scale, or save-editing calls are made.

The optional Ctrl+Shift+H test feature uses VISE 0.8.0's `_CREATE_PED` and `_GIVE_ITEM_TO_PED` builtins, and the game's combat task. It snapshots nearby handles before spawning, polls new matching actors at 10 Hz for at most ten seconds, and excludes pre-existing handles. The managed-array snapshot is read with bounds-checked `ReadProcessMemory`. A spawn has a three-second cooldown. Ctrl+Shift+J requests deletion on the script thread. A running test attacker is removed on player death/change when possible. Unloading does not invoke game natives from the shutdown callback, so users should clear the test actor first. VISE's queued spawn is not cancellable and does not provide a definitive spawned-ped handle.

Windows WASAPI discovery and mute changes run on an internal worker. Sessions owned by the host process are cached and discovery repeats every two seconds. Pre-existing mute is preserved; restoration is requested after normal respawn, disabling, or plugin shutdown. Shutdown unregisters callbacks and joins the audio worker. Partial initialization failures release registrations and worker resources.

## Validation

`test.bat` runs both test executables, without starting the game or muting real audio:

- Death/loading/respawn timing, minimum blackout, and disable recovery.
- Session mute/restore, pre-existing mute, external unmute, and failed-operation retry.
- VISE ABI and capability checks, registration-failure rollback, metadata, and delayed native readiness.
- Two-cell entity handles, native argument counts, and a three-native read-only allowlist.
- Render and keyboard thread isolation from game-native calls.
- Recovery shortcut, repeat filtering, native-call failure, audio enable gate, unload, and reload.
- Test-NPC shortcut dispatch, pre-existing-NPC exclusion, async request/pistol/combat argument packing, cooldown, cleanup, deletion failure, player-death cleanup, timeout, ambiguous matches, and unchanged idle native-call count.

The Windows binary's export/import table is checked separately: VISE plugin exports are present, and Kerosene/ViceHook imports are absent. These checks do not establish actual game compatibility, overlay/audio latency, or FPS.

## SDK attribution

See [vendor/vise/LICENSE](vendor/vise/LICENSE) and [vendor/vise/SOURCE.md](vendor/vise/SOURCE.md).

