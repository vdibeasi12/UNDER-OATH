# Roadmap

## Title and series

The game is titled **Blackridge: Under Oath** (tagline: "What is the price of
justice?"). "Under Oath" alone is already used by a mobile RPG and is the name
of a rock band, so the distinctive city name leads.

Blackridge is planned as a series:

| Game | Working title |
| --- | --- |
| 1 | Blackridge: Under Oath |
| 2 | Blackridge: City of Betrayal |
| 3 | Blackridge: The Last Badge |
| 4 | Blackridge: Empire of Corruption |

Consequences for this project: the city, its districts, the organizations and
the recurring characters are series assets, so they are defined in data and
documented as canon rather than written into one game's code. Note that an
unrelated horror game, "Whispers of Blackridge", has a Steam page; check the
store and trademark listings again before the store page goes up.

## Scope reality check

The design brief describes a game the size of a large studio release: a
25 to 40 hour campaign, six open-world districts, 25 hand-authored missions with
cinematics, full voice acting, vehicles, combat, undercover play and seven
endings. Games of that size are made by teams of dozens to hundreds over several
years.

This project targets a **commercial Steam release by a very small team**, so the
plan below keeps what makes the concept distinctive and cuts what costs the most
for the least return.

What is cheap to build and is the actual selling point:

- Eight independent reputation variables and a permanent decision history
- Internal Affairs that reacts to accumulated behaviour
- Undercover trust and suspicion per organization
- Mission ratings separate from integrity
- Endings calculated from the whole campaign

These are code and data. They can be built and tested fully.

What is expensive and should be cut down or bought:

- Art, animation and level dressing. This is the largest cost in the brief.
  Plan on purchased asset packs and a consistent stylised or grounded-but-simple look.
- Full voice acting for a branching script. Ship text-first; add voice for key
  scenes only if budget allows.
- An open world. A dense hub (precinct plus one or two districts) with mission
  locations reached from it gives the same story at a fraction of the cost.
- Cinematics. Use in-engine staged conversations and simple camera cuts.

## Ambition: GTA-scale play time, and mods

The owner's stated goal is as much gameplay as a Grand Theft Auto title, with
mod support.

Matching a GTA game's hand-made content is not achievable for a small team:
those games are built by thousands of people over most of a decade. What a
small team can do is build a game whose systems generate play time and whose
community adds content. That is the strategy here:

1. **Systemic replayability.** Eight reputation variables, per-organization
   trust, Internal Affairs and seven endings mean one campaign plays very
   differently on a second and third run.
2. **Generated side work.** Dispatch calls, cold cases and surveillance jobs
   assembled from templates give open-ended play between story missions.
3. **Mods as the content multiplier.** Cases, dialogue, missions and whole
   criminal organizations are data files. Players can write new ones with a
   text editor, and share them (Steam Workshop at release). Asset mods
   (maps, characters, vehicles) come later through Unreal's plugin/pak system.

Mod support levels, in delivery order:

| Level | What players can add | Needs | Target |
| --- | --- | --- | --- |
| 1 | Dialogue, cases, evidence, side jobs via data files | Text editor | Built into Phase 2 formats |
| 2 | Full missions and organizations via data files | Text editor | Phase 4-5 |
| 3 | Steam Workshop browsing and install | Steamworks integration | Phase 7 |
| 4 | New maps, models, vehicles | Unreal Editor + a published mod kit | After first release |

## Recommended release shape

**First release (Early Access candidate): "Chapter 1 and 2"**

- Precinct hub plus two districts (Downtown/Old Quarter block, Ironport)
- Missions 1 to 10, covering the Moretti and Volkov arcs and the first undercover job
- All eight reputation variables live, Internal Affairs reactive
- Investigation loop: evidence, interviews, case file, evidence board
- On-foot combat with arrest options; driving limited to patrol and one pursuit type
- Text dialogue with portraits or simple staged shots
- A chapter-end outcome screen instead of the seven final endings

**Later updates:** Chapters 3 to 5, remaining three organizations, the Black
Crown, the seven endings, more districts and side activities.

This keeps the full 25-mission design as the destination while giving a version
that can ship and earn.

## Phases

| Phase | Goal | Deliverable | Status |
| --- | --- | --- | --- |
| 1 Foundation | Project, movement, camera, interaction, menu, greybox precinct | Playable character exploring a basic police environment | Code written; first compile on the dev PC pending |
| 2 Core police gameplay | Dialogue, evidence, investigation UI, terminals, basic NPC AI, character creation | One playable investigation scenario | Not started |
| 3 Gameplay systems | Combat, vehicles, pursuit, undercover, reputation reactions, ratings | Functional prototype | Not started |
| 4 First complete missions | Missions 1 and 2 end to end, multi-slot save, autosave | Playable opening segment | Not started |
| 5 Story and branching | Mission and decision data for the campaign, organizations, endings | Campaign framework | Not started |
| 6 World | Hand-built levels replace the greybox; side activities | Expanded world | Not started |
| 7 Polish and ship | Audio, optimisation, bug fixing, Steam build | Release candidate | Not started |

## Minimum playable prototype (the first thing worth showing anyone)

End of Phase 2: start a new game, talk to Reed and Mitchell through a real
dialogue UI with choices, pick the Mission 1 attitude line (recorded in the
decision history and moving reputation), walk to the warehouse, collect three
pieces of evidence, interview one witness, and see the case file fill in.

## Order of work inside Phase 2

1. Dialogue data format and dialogue UI (choices, conditions, effects on state)
2. Evidence items and inventory in the persistent state
3. Case file and terminal UI
4. NPC base class with idle and look-at behaviour
5. Character art pipeline decision (MetaHuman vs modular pack), then customization
6. A first hand-built map to replace the code-built greybox

## Decisions needed from the project owner

- Art direction and budget for asset packs
- Whether the first release is Early Access (recommended) or a full launch
- Text-first dialogue confirmed, or a voice budget
- Controller support at launch (the input layer already has gamepad bindings)
- Re-check Steam and trademark listings for "Blackridge" before any store page
  or marketing work (owner's search on 2026-12-27 found no trademark listing)
