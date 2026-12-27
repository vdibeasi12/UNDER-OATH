# Modding guide

Blackridge: Under Oath loads its story content from plain text files. The base game uses
the same files and the same format that mods do.

Status: dialogue, cases and evidence are moddable now. Missions and
organizations will follow the same pattern as those systems are built.

## Where files go

```
<game folder>/Content/Data/Dialogue/      base game dialogue (do not edit)
<game folder>/Content/Data/Cases/         base game cases (do not edit)
<game folder>/Mods/<YourModName>/Dialogue/   your dialogue files
<game folder>/Mods/<YourModName>/Cases/      your case files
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

## Conditions

| Type | Fields | Passes when |
| --- | --- | --- |
| `decision` | `decision`, `choice` | That choice was made for that decision. |
| `no_decision` | `decision` | That decision has not been made yet. |
| `discovery` | `id` | That discovery flag is set. |
| `no_discovery` | `id` | That discovery flag is not set. |
| `evidence` | `id` | The player holds that evidence. |
| `no_evidence` | `id` | The player does not hold that evidence. |
| `reputation_min` | `stat`, `amount` | The stat is at least `amount`. |
| `reputation_max` | `stat`, `amount` | The stat is at most `amount`. |

## Effects

| Type | Fields | Does |
| --- | --- | --- |
| `reputation` | `stat`, `amount` | Adds `amount` (can be negative). Stats are clamped to 0-100. |
| `decision` | `mission` (optional), `decision`, `choice` | Records a permanent decision. A decision can only be recorded once. |
| `discovery` | `id` | Sets a discovery flag. Use these as your own memory flags. |
| `evidence` | `id` | Gives the player that evidence (for example a witness statement). |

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
