# Blackridge: Under Oath

Third-person crime-action RPG for Windows PC, built in Unreal Engine 5 (C++).
You are a detective on an organized-crime task force in Blackridge City. The
question the game asks is: what is the price of justice?

The first game in the planned Blackridge series. The repository, Unreal module
and class names keep the original working name, `UnderOath` / `UO`.

**Current state: Phase 1 foundation, version 0.1.0.** Everything on screen is
greybox placeholder geometry spawned from code. See `Docs/PROGRESS.md` for
what is done, not done and blocked.

## Requirements

- Windows 10 or 11
- Unreal Engine 5.9 (Epic Games Launcher)
- Visual Studio 2022 with the "Game development with C++" workload

## First build

1. Clone the repository.
2. Right-click `UnderOath.uproject` and choose **Generate Visual Studio project files**.
   If you run a different engine version, first choose **Switch Unreal Engine version**
   and pick your installed version.
3. Double-click `UnderOath.uproject`. When asked to rebuild missing modules, choose **Yes**.
   The first compile takes a few minutes.
4. The editor opens on the engine's empty `Entry` map. Press **Play** (Alt+P).

If the compile fails, open `UnderOath.sln`, build the `UnderOathEditor` target
(Development Editor, Win64), and send the errors from the Output window.

There is no project map yet. The game mode builds the precinct at runtime, so it
works on any empty level. Do not save changes to the engine `Entry` map; if the
editor asks, discard them.

## Controls

| Action | Keyboard and mouse | Gamepad |
| --- | --- | --- |
| Move | W A S D | Left stick |
| Look | Mouse | Right stick |
| Sprint (hold) | Left Shift | RB, RT or left stick click |
| Walk (hold) | Left Alt | - |
| Crouch (toggle) | C or Left Ctrl | B / Circle |
| Jump | Space | A / Cross |
| Interact | E | X / Square |
| Pause menu | Tab (Esc also works in a packaged build) | Start |

In the editor, Esc stops Play-In-Editor, so use Tab there.

Controller button names are Xbox-style. In conversations, A / B / X / Y pick
responses 1 to 4. On menus and screens the button for each action is shown in
square brackets. Xbox controllers (USB or wireless) work without setup. A
PlayStation controller needs Steam Input or similar to appear as an Xbox pad.

## What you can do in this build

- Main menu: New Game, Continue (enabled once a save exists), Credits, Exit.
- Walk from the plaza into the 14th Precinct: reception, bullpen, captain's
  office, briefing room, evidence room, interrogation room.
- Interact with nine points of interest (seven in the precinct, a resident
  and the warehouse). The objective counter tracks them.
- Open and close two sliding doors.
- Pause, save, quit to the main menu, and continue from the save.

## One-command build and test

From the repository folder:

```
powershell -ExecutionPolicy Bypass -File .\Tools\Test.ps1 -Branch <branch>
```

It switches to the branch, compiles, runs the automated tests without opening
the game, and ends with `RESULT: PASS` or `RESULT: FAIL`. Add `-Play` to open
the editor afterwards. Output is also saved under `Saved\TestRun\`.

## Tests

In the editor: **Tools > Session Frontend > Automation**, filter for `UnderOath`,
and run the three tests (reputation, decision history, save round trip).

## Repository layout

```
Config/                 Project settings
Content/Data/           Base game story data (JSON)
Mods/                   Player mods, loaded after the base game
Docs/                   Architecture, roadmap, progress tracker
Source/UnderOath/
  Core/                 Game mode, game instance, persistent state, save game
  Player/               Character and player controller
  Interaction/          Interactable interface, focus component, placeholder actors
  World/                Greybox precinct builder
  Dialogue/             Dialogue data model, parser and library
  Investigation/        Cases, evidence definitions and evidence actors
  Missions/             Mission definitions, objectives and rating
  Organizations/        Criminal organization definitions
  UI/                   HUD host and Slate widgets
  Tests/                Automation tests
```
