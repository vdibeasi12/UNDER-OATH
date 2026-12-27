# Development progress tracker

Last updated: 2026-12-27. Version 0.1.0.

"Written" means the code is in the repository. "Verified" means it has been
compiled and played in Unreal Engine. Nothing is marked verified until that
has happened on a real machine.

## Phase 1 - Foundation

| Feature | Written | Verified | Notes |
| --- | --- | --- | --- |
| Unreal project, module, Windows DX12 target | Yes | No | Targets UE 5.6; switch engine version if newer. |
| Folder structure | Yes | n/a | |
| Central persistent state (8 reputation stats, decision history) | Yes | No | Covered by automation tests. |
| Save and load, single slot | Yes | No | Covered by an automation test. |
| Third-person movement: walk, run, sprint, crouch, jump | Yes | No | |
| Over-the-shoulder camera | Yes | No | Look sensitivity may need tuning. |
| Interaction system | Yes | No | |
| Main menu and pause menu | Yes | No | Load Game, Customization, Settings shown disabled. |
| HUD: objective, prompt, message box, reticle | Yes | No | |
| Greybox police precinct (6 rooms) | Yes | No | No roof, so the sun lights the interior. |
| Greybox street, warehouse shell, residential row | Yes | No | |
| Automation tests | Yes | No | 3 tests. |

## Incomplete (in the Phase 1 brief, not delivered)

- **Health and armor on the HUD.** No damage system exists yet; arrives with combat in Phase 3.
- **Police status on the HUD.** Arrives with the police systems in Phase 2.
- **Entering and exiting vehicles, cover.** Listed under movement in the brief; scheduled for Phase 3.
- **Settings screen.** Button is present and disabled.
- **A saved project map.** The world is built in code because map files are
  binary and can only be authored inside the Unreal Editor.
- **Precinct rooms not yet present:** Internal Affairs, locker rooms, garage,
  tactical operations room.

## Blocked

- **Compile verification.** The code was written without access to Unreal
  Engine, so it has not been compiled. Expect a small number of compile errors
  on the first build; send the error list and they will be fixed.
- **All art, animation, audio and voice.** These cannot be generated as text.
  Each needs purchased or commissioned assets (see `ARCHITECTURE.md`).
- **Packaged Windows build.** Needs the dev PC.

## Known limitations

- The player and NPCs are cylinders and spheres.
- Placeholder colours assume the engine's BasicShapeMaterial exposes a `Color`
  parameter. If shapes appear white, that assumption is wrong and a project
  material is needed.
- NPC lines are single messages, not dialogue.
- Doors do not check for the player in the doorway.
- One save slot, no autosave.
- If Left Shift is held while the pause menu opens, sprint can stay latched
  until Shift is pressed again.

## Changelog

- 0.1.0 (2026-12-27): Phase 1 foundation written.
