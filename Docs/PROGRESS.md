# Development progress tracker

Last updated: 2026-12-27. Version 0.1.0.

"Written" means the code is in the repository. "Verified" means it has been
played in Unreal Engine on a real machine.

**Compile status:** the module compiles and links on Unreal Engine 5.9 with
Visual Studio 18 (MSVC 14.52), as of 2026-12-27. Play-testing is still pending,
so the Verified column stays "No" until each feature has been tried in game.

**Dev hardware:** the current dev PC has Intel UHD integrated graphics and
16 GB RAM. The project uses a low-spec rendering profile (see
`Config/DefaultEngine.ini`). Systems work is fine on this machine; art-heavy
phases and packaging need a dedicated GPU and 32 GB or more.

## Phase 1 - Foundation

| Feature | Written | Verified | Notes |
| --- | --- | --- | --- |
| Unreal project, module, Windows target | Yes | Compiles | UE 5.9. |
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

- **Play-test verification.** Compiled on the dev PC; in-game behaviour not yet confirmed.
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

- 0.1.0 (2026-12-27): Phase 1 foundation written. First successful compile on UE 5.9
  after two fixes (module include path, shadowed variable). Low-spec render profile.
  Mod support adopted as a design goal.
