# Changelog

## v0.2.0 — TrueDeath: VISE

- Native VISE edition targeting VISE 0.8.0 / ABI 1.8.
- Black death screen and game-process audio mute with normal respawn behavior preserved.
- Ctrl+Shift+D toggle and recovery shortcut.
- Ctrl+Shift+H hostile test NPC request and Ctrl+Shift+J cleanup.
- Single tracked attacker, three-second cooldown, bounded async polling, pre-existing-NPC exclusion, and cleanup on player death/change when possible.
- Source code, pinned VISE SDK header, build scripts, and offline tests.

VISE and the plugin were confirmed to load on larp-more-better 0.6.3, and the test shortcut was reported working. Automated tests cover death/audio state, VISE integration, and the test-NPC paths. Broader compatibility, capture behavior, and FPS have not been benchmarked.

## v0.1.0 — TrueDeath

The original Kerosene edition, retained in its release and source tag.

- Black overlay and game-process audio mute during death.
- Normal respawn location, timing, and time scale preserved.
- Kerosene settings page and Ctrl+Shift+D recovery toggle.
