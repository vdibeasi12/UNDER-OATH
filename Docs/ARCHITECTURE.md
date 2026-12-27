# Architecture

Master architecture document. Update it whenever a system is added or its
boundaries change.

## Principles

1. **One persistent state.** Everything that must survive between missions
   lives in `FUOPersistentState`, owned by `UUOGameInstance`. Systems read and
   write through the game instance. Nothing keeps a private copy.
2. **Data-driven story.** Missions, dialogue and decisions will be data assets
   and tables. No system hardcodes a specific story decision; it asks the state
   "was choice X made for decision Y?".
3. **Independent variables, no morality meter.** Eight reputation stats change
   separately. Consequences are rules over those stats plus the decision history.
4. **Performance rating is separate from integrity.** A mission can score an A
   and still trigger discipline.
5. **Code first, assets replaceable.** Gameplay is C++. Anything visual is a
   placeholder behind a class boundary so real assets drop in without touching
   logic.
6. **Moddable by design.** Story content (dialogue, cases, evidence, missions,
   side jobs, organizations) is defined in plain data files that the game loads
   at startup, first from the base game and then from a `Mods` folder. The base
   campaign is authored in the same format mods use. Anything a mod can change
   must therefore never be hardcoded in C++.

## Module

A single runtime module, `UnderOath`. It will be split (for example
`UnderOathCore`, `UnderOathUI`) only when compile times or team size call for it.

## Systems

Status: BUILT = in the repository and exercised by Phase 1. PLANNED = designed, no code.

| System | Status | Home | Notes |
| --- | --- | --- | --- |
| Persistent state | BUILT | `Core/UOGameTypes` | Reputation x8, decision history, discoveries. |
| Save | BUILT (single slot) | `Core/UOSaveGame`, `UUOGameInstance` | Versioned. Multiple slots and autosave in Phase 4. |
| Character | BUILT (placeholder body) | `Player/UOPlayerCharacter` | Walk, run, sprint, crouch, jump, camera. Cover and vehicles later. |
| Player controller | BUILT | `Player/UOPlayerController` | Menu/game flow, HUD messages. |
| Interaction | BUILT | `Interaction/` | Interface + focus component. Blueprint-implementable. |
| UI | BUILT (menu, HUD overlay) | `UI/` | Slate. Case board, reputation dashboard etc. are PLANNED. |
| World | BUILT (greybox) | `World/UOPrecinctBuilder` | Replaced by hand-built levels in Phase 6. |
| Character customization | PLANNED (Phase 2) | `Player/` | Needs a character art pipeline decision first. |
| State rules | BUILT | `Core/UOStateRules` | Conditions and effects parsed from JSON. The only way data touches the state. |
| Dialogue | BUILT | `Dialogue/`, `UI/SUODialoguePanel` | JSON files in `Content/Data/Dialogue`, overridable from `Mods/`. Flow lives in the player controller. |
| Data files | BUILT | `Core/UODataFiles` | Reads base-game then mod JSON for any content type. |
| Cases and evidence | BUILT | `Investigation/`, `UI/SUOCaseFilePanel` | Cases defined in JSON; evidence ids held in the persistent state. Board links and warrants are PLANNED. |
| Reputation manager | PARTIAL | `Core/` | Storage and clamping exist. Thresholds and reactions are PLANNED (Phase 3). |
| Missions | BUILT | `Missions/`, `UI/SUOMissionResultPanel` | JSON missions. Objectives and completion are pure functions of the persistent state; the player controller polls four times a second. |
| Rating | BUILT | `Missions/UOMissionTypes` | Performance lines give S-F. Conduct lines are reported separately and never change the grade. Campaign career rating is PLANNED. |
| Undercover manager | PLANNED (Phase 3) | `Undercover/` | Per-organization trust and suspicion. |
| Organizations | BUILT (data and trust) | `Organizations/` | JSON definitions revealed by conditions; trust per organization in the persistent state. Territory control and organization-specific activities are PLANNED. |
| Suspects and hunters | BUILT (on foot only) | `Investigation/UOSuspectCharacter` | Flee a route or chase the player. Outcomes are written to the persistent state as flags. |
| Story presence | BUILT | `Interaction/UOInteractableActor` | World actors take a list of conditions and are only in the scene while they pass. Placement is still in C++ (`World/UOPrecinctBuilder`); moving it to data is PLANNED. |
| Combat | PLANNED (Phase 3) | `Combat/` | Aim, cover, reload, use-of-force tracking. |
| AI (police, civilian, enemy) | PLANNED (Phase 2-3) | `AI/` | Behavior Trees or State Trees. |
| Vehicles | PLANNED (Phase 3) | `Vehicles/` | Chaos Vehicles plugin. |
| Audio manager | PLANNED (Phase 7) | `Audio/` | |
| Ending calculator | PLANNED (Phase 5) | `Missions/` | Pure function over the persistent state; unit-testable. |

## Runtime flow (Phase 1)

```
Engine start
  -> UUOGameInstance created (holds FUOPersistentState)
  -> AUOGameMode::InitGame
       -> FUOPrecinctBuilder::Build  (lighting, exterior, precinct, PlayerStart)
  -> Player logs in: AUOPlayerController, AUOHUD, AUOPlayerCharacter spawn
  -> Controller opens the main menu (Slate, UI-only input)
  -> New Game / Continue -> game input
  -> Character input -> UUOInteractionComponent picks a focus
       -> E -> IUOInteractable::Interact
            -> records discovery in the game instance
            -> controller shows the message on the HUD
```

## Persistent state

`FUOPersistentState` (in `Core/UOGameTypes.h`):

- `Reputation` - eight ints, each 0 to 100: PoliceIntegrity, CriminalInfluence,
  DepartmentTrust, PublicReputation, InternalAffairsSuspicion, UndercoverTrust,
  PartnerLoyalty, WitnessConfidence.
- `DecisionHistory` - append-only list of (MissionId, DecisionId, ChoiceId).
  A decision id can be recorded once and never rewritten.
- `OrgTrust` - the player's standing with each criminal organization, 0 to 100.
- `CompletedMissions` - mission id, points and grade for each finished mission.
- `Evidence` - ids of collected evidence. Names and descriptions come from the
  case library, never from the save.
- `Discoveries` - ids of things the player has found. Phase 1 uses it for the
  orientation counter; later it backs evidence and intel flags.

Still to add as their systems arrive: character appearance, mission states,
per-organization trust and status, relationships, evidence inventory, undercover
status, ending eligibility.

Saves live in four slots owned by `UUOGameInstance`: three manual slots and one
autosave slot written when a mission completes. Player options
(`FUOUserSettings`) are stored in their own slot, separate from progress.

`UUOSaveGame` wraps the state with a `SaveVersion`. When the state layout
changes, bump `CurrentSaveVersion` and add migration in
`UUOGameInstance::LoadFromSlot`.

## Conventions

- Class prefix `UO` after the Unreal type letter: `AUOGameMode`, `UUOGameInstance`,
  `FUOPersistentState`, `SUOMainMenu`.
- Folders by system under `Source/UnderOath/`. Includes are written from the
  module root, for example `#include "Core/UOGameInstance.h"`.
- File-local helpers go in an anonymous namespace with names unique across the
  module (Unreal unity builds merge .cpp files).
- Source files are ASCII.
- Content (once assets exist): `Content/UnderOath/<System>/...`.

## Assets and plugins needed

None are required for Phase 1. Later phases need:

| Need | For | Candidate source |
| --- | --- | --- |
| Rigged male and female characters, modular clothing | Customization | MetaHuman, or a modular character pack from Fab |
| Locomotion, crouch, cover, weapon animation sets | Character, combat | Epic's Game Animation Sample (free), Fab packs |
| Urban modular environment kit, interiors | Districts, precinct | Fab packs |
| Vehicles with rigs | Vehicle system | Chaos Vehicles plugin + Fab packs |
| Weapon meshes, VFX, impact decals | Combat | Fab packs |
| UI font and icon set | UI | Licensed font, custom icons |
| Music, ambience, SFX, voice | Audio | Licensed libraries, hired composer / voice talent |

Engine plugins to enable when their phase starts: ChaosVehiclesPlugin, StateTree,
GameplayStateTree, GameplayTags (built in), CommonUI (if the UI moves to UMG).

Every third-party asset must have a licence that allows commercial release.
Record each one in `Docs/ASSET_LICENSES.md` when it is added.
