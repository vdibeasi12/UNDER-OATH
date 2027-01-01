# Modding guide

Blackridge: Under Oath loads its story content from plain text files. The base game uses
the same files and the same format that mods do.

Status: dialogue, cases, evidence, missions and organizations are moddable now.

## Where files go

```
<game folder>/Content/Data/Dialogue/      base game dialogue (do not edit)
<game folder>/Content/Data/Cases/         base game cases (do not edit)
<game folder>/Mods/<YourModName>/Dialogue/   your dialogue files
<game folder>/Mods/<YourModName>/Cases/      your case files
<game folder>/Mods/<YourModName>/Missions/   your mission files
<game folder>/Mods/<YourModName>/Organizations/   your organization files
<game folder>/Mods/<YourModName>/Endings/         your ending files
<game folder>/Mods/<YourModName>/Pedestrians/     your pedestrian files
```

Every `.json` file in those folders is loaded when the game starts. Mods load
after the base game, in alphabetical order of mod folder name.

- A file whose `id` is **new** adds a conversation.
- A file whose `id` **matches** an existing one replaces it.

A file with a mistake is skipped, and the reason is written to the game log
(`Saved/Logs/UnderOath.log`, search for `Dialogue file skipped`).

## Dialogue file format

```json
{
  "id": "desk_sergeant_intro",
  "start": "hello",
  "starts": [
    { "node": "again", "conditions": [ { "type": "discovery", "id": "met_sergeant" } ] }
  ],
  "nodes": [
    {
      "id": "hello",
      "speaker": "Desk Sergeant",
      "text": "Try not to get lost on day one.",
      "effects": [ { "type": "discovery", "id": "met_sergeant" } ],
      "choices": [
        { "text": "Anything I should know?", "next": "advice" },
        { "text": "Thanks, Sergeant." }
      ]
    },
    { "id": "advice", "speaker": "Desk Sergeant", "text": "Sign for everything." },
    { "id": "again",  "speaker": "Desk Sergeant", "text": "Back already?" }
  ]
}
```

| Field | Required | Meaning |
| --- | --- | --- |
| `id` | yes | Unique name of the conversation. |
| `start` | yes | Node shown first when no entry in `starts` applies. |
| `starts` | no | Checked top to bottom. The first entry whose conditions all pass is used. This is how a character remembers you. |
| `nodes` | yes | The lines of the conversation. |

Node fields:

| Field | Required | Meaning |
| --- | --- | --- |
| `id` | yes | Unique within the file. |
| `speaker` | no | Name shown above the line. |
| `text` | yes | The line. |
| `effects` | no | Applied when the line is shown. |
| `choices` | no | Player responses. With none, the player gets Continue (if `next` is set) or Leave. |
| `next` | no | Node to show after a line with no choices. Leave it out to end the conversation. |

Choice fields: `text` (required), `conditions` (the choice is hidden unless all
pass), `effects` (applied when picked), `next` (leave out to end the conversation).

## Case file format

One file per case. The evidence that belongs to the case is listed inside it.

```json
{
  "id": "mymod_dock_fire",
  "title": "Pier 9 Fire",
  "summary": "Shown under the title in the case file.",
  "conditions": [ { "type": "discovery", "id": "mymod_heard_about_fire" } ],
  "evidence": [
    { "id": "mymod_ev_gas_can", "name": "Gas can", "description": "Shown once collected." }
  ]
}
```

- `conditions` is optional. The case only appears on the terminal when they all pass.
- Evidence ids must be unique across the whole game, so prefix them.
- A dialogue can hand over evidence with an `evidence` effect, or react to it
  with an `evidence` condition. Evidence objects placed in the world need a map
  edit, which arrives with the mod kit.

## Mission file format

A mission is a list of objectives. Nothing is scripted: each objective is
complete when its conditions are true, and the mission ends when every
required objective is complete. Drive it with dialogue effects and evidence.

```json
{
  "id": "mymod_M01",
  "title": "Smoke on the Water",
  "chapter": 9,
  "order": 1,
  "briefing": "Shown in future mission lists.",
  "requires": [ { "type": "mission_complete", "mission": "M02" } ],
  "objectives": [
    { "id": "scene", "text": "Search Pier 9",
      "complete": [ { "type": "evidence", "id": "mymod_ev_gas_can" } ] },
    { "id": "extra", "text": "Find the second can", "optional": true,
      "complete": [ { "type": "evidence", "id": "mymod_ev_gas_can_2" } ] }
  ],
  "rating": [
    { "label": "Scene searched", "points": 70,
      "conditions": [ { "type": "evidence", "id": "mymod_ev_gas_can" } ] },
    { "label": "Second can found", "points": 30,
      "conditions": [ { "type": "evidence", "id": "mymod_ev_gas_can_2" } ] },
    { "label": "Lied to the fire marshal", "conduct": true,
      "conditions": [ { "type": "discovery", "id": "mymod_lied" } ] }
  ],
  "on_complete": [ { "type": "reputation", "stat": "DepartmentTrust", "amount": 3 } ]
}
```

- `skip_effects` (optional) is applied instead of playing the mission when a
  player starts at a later mission from the menu. It should set what a normal
  play-through of your mission would set.
- Missions play in `chapter` then `order`. The active mission is the first one
  whose `requires` pass and which is not finished.
- `rating` lines without `"conduct": true` are performance: the points earned
  out of the points available give the grade (S 95%+, A 85%+, B 70%+, C 55%+,
  D 40%+, otherwise F).
- `rating` lines with `"conduct": true` never change the grade. If their
  conditions are true when the mission ends, the label is listed under Conduct
  Review. Use them to record how the player got the result.

## Organization file format

```json
{
  "id": "mymod_dockers",
  "order": 6,
  "name": "The Dockers' Union Local",
  "kind": "Labor racketeering",
  "leader": "Shown on the intelligence screen",
  "business": "What they do",
  "territory": "Where they operate",
  "summary": "One line of character.",
  "known_when": [ { "type": "discovery", "id": "mymod_met_dockers" } ]
}
```

The organization appears on the terminal's intelligence list once `known_when`
passes. The player's standing with it is changed with `org_trust` effects and
tested with `org_trust_min` / `org_trust_max` conditions, using the `id`.

Optional fields make an organization part of the living city. `"type"` is
`family` (the default) or `gang`. `"color"` is what its people wear.
`"districts"` lists the parts of the map it works. A gang also takes
`"parent"` (the organization it answers to), `"rivals"` (a list of ids),
`"partners"` (organizations it does business with without answering to) and
`"member_name"` (what one of its people is called on the street). Gang crime
in a district is carried out by the gang that lists it, in that gang's colour,
so two gangs should not list the same district. Police pressure on an
organization (0-100) is changed with `org_pressure` effects and tested with
`org_pressure_min` conditions.

## Ending file format

An ending is chosen once, when the last mission completes. Endings are checked
in `order`, lowest first, and the first eligible one is used. An ending is
eligible when every condition of at least one of its routes passes. Leave out
`routes` to make a fallback that always applies; the base game has exactly one,
checked last.

```json
{
  "id": "my_ending",
  "order": 3,
  "title": "The Quiet Exit",
  "outcome": "One line shown under the title.",
  "text": "The closing paragraph.",
  "routes": [
    { "conditions": [ { "type": "decision", "decision": "M25_Final", "choice": "WalkAway" },
                      { "type": "discovery", "id": "families_arrested" } ] }
  ]
}
```

A file with the same `id` as a base-game ending replaces it.

## Pedestrian file format

One file per kind of person on the street. `weight` sets how common the kind
is. `manner` is one of `polite` (steps aside), `stubborn` (stops and holds
their ground), `nervous` (hurries away) or `oblivious` (ignores you).

```json
{
  "id": "busker",
  "name": "Busker",
  "color": [0.6, 0.3, 0.5],
  "speed_min": 60,
  "speed_max": 90,
  "height": 1.0,
  "manner": "polite",
  "weight": 6,
  "lines": {
    "bump": ["Mind the guitar!"],
    "car": ["Hey! I'm playing here!"],
    "passing": ["Any requests?"]
  }
}
```

Two optional fields tie a kind to a place. `"districts": ["downtown", "port"]`
keeps them to those parts of the map (`core`, `downtown`, `suburbs`,
`industrial`, `port`, `country`, `chinatown`); leave it out for everywhere.
`"stands": true` makes them hold a street corner instead of walking.

A file with the same `id` as a base-game kind replaces it.

## Conditions

| Type | Fields | Passes when |
| --- | --- | --- |
| `decision` | `decision`, `choice` | That choice was made for that decision. |
| `no_decision` | `decision` | That decision has not been made yet. |
| `discovery` | `id` | That discovery flag is set. |
| `no_discovery` | `id` | That discovery flag is not set. |
| `evidence` | `id` | The player holds that evidence. |
| `no_evidence` | `id` | The player does not hold that evidence. |
| `mission_complete` | `mission` | That mission is finished. |
| `mission_not_complete` | `mission` | That mission is not finished. |
| `org_trust_min` | `org`, `amount` | Standing with that organization is at least `amount`. |
| `org_trust_max` | `org`, `amount` | Standing with that organization is at most `amount`. |
| `gear_on` | `id` | That piece of gear (`radio`, `wire`) is switched on. |
| `gear_off` | `id` | That piece of gear is switched off. |
| `cash_min` | `amount` | The detective has at least that many dollars. |
| `reputation_min` | `stat`, `amount` | The stat is at least `amount`. |
| `reputation_max` | `stat`, `amount` | The stat is at most `amount`. |

## Effects

| Type | Fields | Does |
| --- | --- | --- |
| `reputation` | `stat`, `amount` | Adds `amount` (can be negative). Stats are clamped to 0-100. |
| `decision` | `mission` (optional), `decision`, `choice` | Records a permanent decision. A decision can only be recorded once. |
| `discovery` | `id` | Sets a discovery flag. Use these as your own memory flags. |
| `evidence` | `id` | Gives the player that evidence (for example a witness statement). |
| `org_trust` | `org`, `amount` | Adds `amount` to the player's standing with that organization (0-100). |
| `gear_on` | `id` | Switches a piece of gear on. The phone is the dialogue `phone`, so a mod can add contacts or gear to it. An entry in that dialogue's `starts` is an incoming call: the phone rings while its conditions pass, and opening the phone goes to its node. Have the node set a flag that its own conditions exclude, so it rings once. |
| `gear_off` | `id` | Switches a piece of gear off. |
| `cash` | `amount` | Adds dollars, or takes them away with a negative amount. Cash never goes below zero, so pair a cost with a `cash_min` condition. |

## Reputation stats

`PoliceIntegrity`, `CriminalInfluence`, `DepartmentTrust`, `PublicReputation`,
`InternalAffairsSuspicion`, `UndercoverTrust`, `PartnerLoyalty`, `WitnessConfidence`.

All start at 50 except `CriminalInfluence`, `InternalAffairsSuspicion` and
`UndercoverTrust`, which start at 0.

## Tips

- Prefix your ids with your mod name (`mymod_informant_meet`) so they do not
  collide with the base game or other mods.
- Decisions are permanent and saved. Use `discovery` flags for small things
  like "has met this character".
- Validate your JSON with any online JSON checker before starting the game.
