# Changelog

## v0.1.0

Initial TrueDeath release, previously named Blackout Death during development.

- Solid black overlay and process-scoped game audio mute during death.
- Restores the screen and audio after normal respawn, with a two-second minimum blackout and a short settling interval.
- Preserves the game's normal respawn location, timing, and time scale.
- Kerosene enable/status page and Ctrl+Shift+D recovery toggle.
- Internal audio worker, source files, and regression tests.

Release validation: MSVC x64 build and death-state/mocked-audio tests. In-game behavior and FPS have not been verified by these tests.
