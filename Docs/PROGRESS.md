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

## How changes are verified

1. Work lands on a branch with a pull request.
2. `Tools\Test.ps1` compiles the branch and runs the automated tests headless.
3. A branch that compiles and passes is merged.
4. The project owner play-tests at milestones (a finished mission, a new system),
   not every change. "Verified" in the tables below means played, not just tested.

## Phase 1 - Foundation

| Feature | Written | Verified | Notes |
| --- | --- | --- | --- |
| Unreal project, module, Windows target | Yes | Compiles | UE 5.9. |
| Folder structure | Yes | n/a | |
| Central persistent state (8 reputation stats, decision history) | Yes | No | Covered by automation tests. |
| Save and load, three manual slots plus an autosave slot | Yes | No | Load and save screens show time and current mission. Slot naming covered by a test. |
| Third-person movement: walk, run, sprint, crouch, jump | Yes | No | |
| Over-the-shoulder camera | Yes | No | Look sensitivity may need tuning. |
| Interaction system | Yes | No | |
| Main menu and pause menu | Yes | No | Load, save and settings pages. Customization shown disabled. |
| Settings (look sensitivity, invert look, mouse and stick separately) | Yes | No | Stored apart from saves, so they apply to every save. |
| On-screen controls guide | Yes | No | On the settings page. |
| HUD: objective, prompt, message box, reticle | Yes | No | |
| Greybox police precinct (6 rooms) | Yes | No | No roof, so the sun lights the interior. |
| Greybox street, warehouse shell, residential row | Yes | No | |
| Automation tests | Yes | No | 3 tests. |

## Phase 2 - Core police gameplay

| Feature | Written | Verified | Notes |
| --- | --- | --- | --- |
| State rules (conditions and effects from data) | Yes | No | Shared by dialogue now, missions later. |
| Dialogue system: branching, choices, conditions, effects | Yes | No | JSON files, moddable. See `MODDING.md`. |
| Dialogue UI (mouse, number keys) | Yes | No | |
| Mod loading for dialogue (`Mods/<Name>/Dialogue`) | Yes | No | |
| Mission 1 attitude decision with Captain Reed | Yes | No | Recorded in decision history; Reed remembers it. |
| Conversations: Reed, Mitchell, desk sergeant, resident | Yes | No | |
| Placeholder colours | Yes | No | Searches engine materials for a colour parameter; result is logged. |
| Evidence collection in the world | Yes | No | Yellow markers at the warehouse. Saved with the game. |
| Cases and evidence defined in data, moddable | Yes | No | `Content/Data/Cases`, `Mods/<Name>/Cases`. |
| Case file screen on the bullpen terminal | Yes | No | Cases, collected evidence, service record (8 reputation values). |
| First investigation: Harbor Street robbery | Yes | No | 4 items at the scene plus a witness statement that depends on how you treat the guard. |
| Evidence board (linking people, places, organizations) | No | No | Planned after missions exist to give it content. |
| Photographing scenes, surveillance review, warrants | No | No | |
| NPC behaviour (idle, look-at) | No | No | |
| Character creation | No | No | Blocked on a character art decision. |

## Phase 4 - First complete missions (started early)

| Feature | Written | Verified | Notes |
| --- | --- | --- | --- |
| Mission system: data-defined, state-driven objectives | Yes | No | `Content/Data/Missions`, moddable. |
| Objective list on the HUD | Yes | No | Replaces the orientation counter. |
| Mission rating S-F, with conduct tracked separately | Yes | No | |
| Mission review screen | Yes | No | |
| Autosave on mission completion | Yes | No | Own slot; never overwrites a manual save. |
| Mission 1 "First Day" | Yes | No | Complete: report in, meet partner, review case, briefing. No opening cinematic. |
| Mission 2 "The Warehouse" | Yes | No | Scene, witness, report, foot pursuit of the driver, and the arrest / keep investigating / unofficial deal decision. The suspect can escape. No vehicle pursuit and no combat. |
| Fleeing suspect (foot pursuit) | Yes | No | Waypoint route, no pathfinding. Not covered by automated tests; needs a play-test. |
| Mission 3 "No Witnesses" | Yes | No | Find the witness, search the apartment, protect / leave / use him, then run from an enforcer to the precinct. The design's ambush is an escape for now; it becomes a firefight when combat exists. The witness does not physically follow the player. |
| Mission 4 "Family Business" | Yes | No | Open house at the Moretti yard. Lawful documents, pressuring the bookkeeper, or taking Moretti's money. Reed reacts to each, including being lied to. |
| Mission 5 "The First Informant" | Yes | No | Eddie Russo: protect, conceal or sell. Ends with the anonymous call. |
| Chapter 1 playable start to finish | Yes | No | Five missions. Milestone: needs a full play-through. |
| Characters and props that appear and leave with the story | Yes | No | Presence conditions on world actors. |
| Hunter (an enemy who chases the player) | Yes | No | Runs straight at the player; no pathfinding. Not covered by automated tests. |
| Start at any mission from the main menu | Yes | No | Earlier missions are filled in from each mission's `skip_effects`. Covered by an automated test. |
| Opening cinematics | No | No | Needs camera and animation assets. |

## Phase 5 - Story and branching (started early)

| Feature | Written | Verified | Notes |
| --- | --- | --- | --- |
| Criminal organizations defined in data | Yes | No | Six files: five families plus the unidentified "Crown". Revealed by the story, none known at the start. |
| Per-organization trust | Yes | No | Independent values in the persistent state, with conditions and effects for data files. |
| Organized crime intelligence on the terminal | Yes | No | Known organizations, leaders, business, territory, your standing. |
| Chapter 2, Missions 6 to 10 | Yes | No | Ironport, Undercover Introduction, The Wrong Place, The Missing Detective, Blood Money. |
| Ironport district (greybox) | Yes | No | Container yard, The Anchor, Brenner's shed, harbor gate. Reached by Ironport Road. |
| Chapter 1 choices carried forward | Partly | No | Selling Eddie Russo gets him killed before Mission 6; the driver's lead opens a line with Orlov; a blown cover changes how Orlov receives you. Kessler's fate is not yet used. |
| Who controls the port | Yes | No | Mission 10 records police, Moretti, Volkov or contested. Read by the Mission 11 briefing. |
| Chapter 3, Missions 11 to 15 | Yes | No | Kingsley Territory, The Informant's Price, Dirty Hands, The Varela Account, The Betrayal. |
| Cars you can drive | Yes | Partly | Arcade model: get in and out, accelerate, brake, reverse, steer, handbrake, chase camera, collisions. Nine parked around the map. No physics suspension, damage or sound. |
| Large map with districts | Yes | Partly | About 1.1 km by 1.2 km, generated from rules: downtown towers (east), suburbs (south), industrial zone and port (north), farmland and a village (west). 43 roads, 233 junction-to-junction segments. Drawn as instanced boxes. |
| Combat, first pass | Yes | No | A pistol you draw, aim and fire; magazine and reserve; health that returns after five seconds; enemies that guard, close in, shoot, and sometimes surrender; arrest of a surrendered enemy; shooting one is recorded. Being shot down returns you to the precinct and resets the fight. Shots are drawn as brief lines, which exist in editor and development builds only. No cover system, melee, other weapons, sound or animation. |
| Undercover suspicion, first pass | Yes | No | At Ironport during Missions 7 and 8, and inside the Meridian Club in Mission 18, a suspicion meter runs under the compass. A drawn weapon, aiming, sprinting or arriving in the police car raises it; walking calmly lowers it. If it fills, the cover is blown: at Ironport the Volkovs remember it in Mission 10, and in the club you have to run for your car. Nobody watches in particular directions and it cannot be talked down. One automated test. |
| Car chases | Yes | No | About one dispatch call in four is a stolen red car on the run. It keeps to the roads, turns away from the player at junctions and is slower than the player's car flat out. Staying within about 16 m for nine seconds, or blocking it for three, makes the driver pull over. It drives through other traffic and turns corners instantly. Dispatch calls now hold off while under cover. One automated test. |
| Phone, police radio and wire | Yes | No | P or D-pad up opens the phone, on foot or in a car: ask dispatch for a call, ring Reed, switch the belt radio on or off, put the wire on or take it off. Dispatch calls only arrive with the belt radio on or in the police car. Under cover, a radio left on raises suspicion; a wire stops suspicion settling but 30 seconds of it earns a recording (department trust), and being found out wearing one costs more. The phone has two contacts and Reed says one thing. Recordings are not yet used by the story. Gear is saved. |
| Street crime | Yes | No | Every minute or two something starts near the detective without any radio call: a mugging, a break-in, a drug deal, a gang shakedown, an armed robbery, or somebody trying to rob the detective on foot. An orange marker and a message appear on coming within about 26 m. Burglars and dealers give up when walked up on; the rest shoot. Stopping one raises public reputation; walking away from one that was seen costs a point. Victims are a still figure. Offenders do not rob moving pedestrians, and nothing is stolen from the player. One automated test. |
| Homeless people, corner dealers and gang members | Yes | No | Three new kinds of pedestrian, each with lines and a conversation. A dealer can be searched and arrested, let go, or robbed. They walk everywhere like other pedestrians; they do not yet keep to particular districts or stand on corners. |
| Districts for people and crime | Yes | No | The map is divided into core, downtown, suburbs, industrial, port and country. Dealers stand on corners downtown, in the industrial zone and the core; gang members keep to the industrial zone, port and core; homeless people to downtown, the core and industrial; executives to downtown; dockhands to the docks. Break-ins, drug deals, gang shakedowns and robberies each happen only where they fit. Missions 8 and 18 note a wire recording on the result screen. One automated test. |
| Lights and siren | Yes | No | In the police car, H or RB turns on two flashing roof lights. Traffic within 45 m pulls to the kerb and stops; a car being chased gives up in about six seconds on its tail instead of nine; and a cover identity is blown in a couple of seconds. There is no sound. Pedestrians do not react. Tests extended. |
| Hitting pedestrians | Yes | No | Driving into someone at about 15 mph or more takes them off the street, panics the people nearby, and costs public reputation, integrity and Internal Affairs suspicion (less on a lights-and-siren run). Sets the flag `road_hit_pedestrian` for the story to use. With the siren on, people within 17 m clear the road edge. There is no body, no ambulance and no investigation; the story does not use the flag yet. One automated test. |
| Incoming phone calls | Yes | No | The phone rings when someone wants the detective: Internal Affairs after shooting someone who had given up or hitting a pedestrian, a Kingsley fixer after keeping a dealer's money, and Reed after each wire recording. Opening the phone answers it; each call has replies that move reputation. Calls wait while under cover and ring again every 40 seconds if ignored. Calls are the `starts` of the phone conversation, so mods can add more. Five calls so far; none changes a mission. |
| Cash | Yes | No | The detective starts with $150, is paid $250 for each finished mission, and the amount shows top right. A quarter is lost when shot down. It can be spent on the street: $20 to a homeless man, $50 or $100 for information from a dealer or a gang kid. Keeping a dealer's money is $400 and the Kingsley envelope is $500. Saved with the game. There are no shops, nothing to buy but information, and the story's own bribes do not pay yet. Tests extended. |
| Shotgun and taser | Yes | No | With a weapon drawn, F or D-pad right moves between pistol, shotgun and taser. The shotgun fires eight pellets in a cone, is strong up close, slow, short-ranged and holds six. The taser reaches 7.5 m, holds one cartridge, is quiet, and puts an enemy down ready to be arrested without wounding; using it on someone who had already given up is recorded. Each weapon has its own ammunition, refilled by getting into the police car. All three use the same placeholder model. No baton, pepper spray, flashlight or weapon wheel. One automated test. |
| Factions: families and named gangs | Yes | No | Organizations now carry a type, a colour, districts, a parent, rivals and a street name for their people. Three gangs: Iron Jackals (industrial and port, under the Volkovs), Northside Reapers (East Borough and downtown, under the Kingsleys) and the Black Cobras Motorcycle Club (country and suburbs, under a new family, the Rourke Outfit). Their members walk their own districts in their colours and each has a conversation; paying one reveals who the gang answers to. A gang shakedown is carried out by the gang whose district it is, and stopping one raises police pressure on that gang, which is saved. Pressure has no effect yet: no leadership changes, turf wars or retaliation. No headquarters. The Cobras have no motorcycles. One automated test. |
| Gangs react to police pressure | Yes | No | A gang's pressure gives it a status: established, under pressure (30), leaderless (60) or broken (90), shown in the case file. Each shakedown stopped adds 15. At 60 Reed rings to say its leader has been arrested. A leaderless gang loses about half its shakedowns to a rival gang, which appears on its streets in its own colours; a broken gang loses all of them, or its streets go quiet if no rival is left. No retaliation against the detective, no reaction from the parent family, no change to who walks the street, and the story does not use the arrests yet. Tests extended. |
| Chinatown | Yes | No | A seventh district north-east of the precinct, between the docks and downtown: eight narrow streets joined to both neighbouring grids, about a hundred shop-houses with awnings and eighteen named shops, a gate, lanterns and a community centre. Three kinds of resident (shopkeeper, restaurant owner, grandmother) with lines and conversations, and the Red Knives, an independent gang under Daniel "Dagger" Wu, kept rare on the street. Greybox only. Shop signs are English: Chinese signage needs a font the project lacks. No building can be entered. No organization above the gang yet. Tests extended. |
| The Jade Serpent | Yes | No | A business-connected organization in Chinatown under Raymond "Silk" Liang, defined as data with its own colour. Organizations can now list partners as well as a parent and rivals; the Red Knives are its partner, not its subordinate. The player learns of it by paying a Red Knife or when Liang rings after Daniel Wu's arrest, with three ways to answer him. A restaurant owner will then talk about it as a victim. It has no people on the street, no headquarters and no crimes of its own yet. Tests extended. |
| City director | Yes | No | Dispatch calls and street crime now ask one system before starting: one incident at a time, and 35 seconds of quiet after each. A call requested on the phone skips the quiet. A street crime nobody has noticed gives way when a radio call comes in. One automated test. |
| Hidden finds | Yes | No | Eleven small dark boxes hidden across all seven districts, none on the compass: cash (log it or keep it), weapons, plates, ledgers, a manifest, photographs of the precinct, a shopkeeper's note. Most raise police pressure on whoever they belong to or reveal an organization. A message gives the tally each time one is found. Their positions were worked out from the road layout and have not been looked at: one may sit inside something. The photographs lead nowhere yet. |
| Human figures | Yes | No | Everyone is now a person made of boxes and a sphere instead of a cylinder: legs, torso, arms, head and hair. The detective, enemies, suspects, story characters, the crime victim and the whole crowd. Legs and arms swing with walking. Enemies and the detective hold an arm out when armed; someone who has given up has both hands in the air (and no longer turns pale). The detective ducks when crouching and wears a small gold badge on the chest. Trousers are dark for everyone. No faces, hands, feet, clothing detail or body types, and nothing is animated beyond the swing. Nobody has looked at it yet: proportions were chosen by arithmetic. One automated test. |
| Stores and store robberies | Yes | No | Six stores that can be walked into: a mini-mart and a liquor store on Gate Street, a grocery and a pawn shop on Lantern Street, a deli on the avenue and a gas station on the western highway. Each has walls, one door, a counter, shelves and someone behind the till to talk to and buy from. About one dispatch call in five is a robbery at one of them: two armed men inside. Afterwards the clerk has three things you can say, from taking a statement to helping yourself to the till. No roofs. Robbers do not flee, take hostages or use a car. Customers do not go in. Four of the six are at the edge of Chinatown because that is where I knew the ground was empty; their positions have not been looked at. One automated test extended. |
| Police computer | Yes | No | In the police car, C or LB opens a terminal: run the plate of the nearest car in traffic, see the current call, and read files on the gangs and organizations met so far. Every car in traffic has a registration record (plate, vehicle, owner, town), the same each time it is checked. About one in fourteen is stolen: the driver bolts and it becomes a chase, unless a call is already running. About one in ten has expired registration, which only says so. No traffic stops, no warrants on people, no way to identify a pedestrian or suspect. The chase car appears at the middle of the road the stolen car was on, so there is a jump. One automated test. |
| Partner riding along | Yes | No | Detective Mitchell can be called on the phone to ride along, once she has been met in the story and unless the story has taken her away. She follows on foot, rides unseen in the car, steps out beside the detective, shoots back at anyone shooting (better for a partner she trusts), remarks on each district once and on what the detective does, and can be talked to; what she says about the partnership depends on her loyalty. Shooting someone who had given up in front of her costs loyalty. She cannot be hurt. She finds her way by walking straight at the detective and is moved beside them when stuck or left behind: there is no pathfinding. She steps out of sight near any scene the story puts her in. She does not question witnesses, make arrests or take part in missions. One automated test. |
| Backup and SWAT | Yes | No | From the phone (Call dispatch) or the police computer (Request units). Patrol backup is two officers in blue, about 14 seconds out, and can be asked for every two minutes. SWAT is four officers in grey who shoot faster and better, about 26 seconds out, and only rolls when at least two armed suspects are within 70 m; asking for less costs a point of department trust. They arrive behind the detective on foot, shoot back, walk up to anyone who has given up and arrest them, and leave after 25 quiet seconds or when the detective drives off. They cannot be hurt, have no vehicles, do not enter in formation or take orders, and like the partner they walk straight and are moved when stuck. Arrests they make are credited to the detective. Tests extended. |
| Narcotics case with an informant | Yes | No | A side case that branches on how an informant is handled. A lead (paying a corner dealer, or two of the hidden finds) brings a call from Sergeant Castillo of Narcotics, who points to Wren, at the back of the North End Grocery. He can be registered and protected (which gets a warrant), squeezed, cut in for half, or sent home. The stash house, Unit 9 Storage, is held by Iron Jackals and can be raided either way; what is found and what can be done with it depends on the paper. Afterwards: a protected Wren leads on to a Volkov foreman at the port; a squeezed one is found in the harbour; a partner in crime rings with another address; a betrayed one tells every corner. Eleven flags are left for later missions to read. The house can be found and raided before any of it. Nothing in the 25 missions reads the flags yet, and the Volkov foreman is a promise, not a mission. No new automated test. |
| Spike strips and the helicopter | Yes | No | Both asked for from the phone or the police computer. A spike strip is laid on the road ahead of a car being chased, once per chase, and takes five seconds to be down: a car that crosses it runs at 45% speed and its driver is most of the way to giving up; one that turns off first, or is through in time, wastes it. Air One flies in for a live call or a chase, circles with a searchlight on it for 100 seconds, and cannot be called again for three minutes: while it is overhead a fleeing car cannot be lost and the chase clock stops, and it calls out where the car is, or how many are still armed, every 16 seconds. The strip is laid only on the stretch of road the car is on. The helicopter is boxes and a light, flies through buildings, has no sound and does not act on its own. Tests extended. |
| Radio calls from dispatch | Yes | No | Every few minutes of play a crime in progress is reported on a road 60 to 160 m away: a mugging, armed robbery, carjacking or shots fired, with one to three armed suspects and a red marker. Clearing it raises public reputation and is counted in the career summary; ignoring it lets another unit take it. Not saved mid-call. One automated test. |
| Ending screen with a career summary | Yes | No | After the last mission's review, the screen turns into the ending: its text, a career grade across every rated mission, the service record, what is to your credit and what is on your file. Two automated tests. No cinematic or credits roll. |
| Character page | Yes | No | Choose the detective's name (from eight), jacket (six), build (four) and background (four, each a small head start on one stat). Used for the next new game and saved with it. No face, voice or typed name. |
| Three more scenes played, not told | Yes | No | Mission 10: if you call both crews in, hold the harbor gate against three who run. Mission 19: if you go after the grey car, fight the two men in it and search it for the evidence. Mission 20: the open call brings three bodyguards out of the club. Other branches of those missions are unchanged. |
| Fights inside the story | Yes | No | Mission 12: two gunmen hold the pool hall if Pike's request leaked or you squeezed him. Mission 24: holding the precinct yourself is now a four-man fight on the plaza, not a paragraph. |
| Pedestrians react to gunfire | Yes | No | Anyone within 40 m runs for the walls and some shout. They still cannot be hit. |
| Lighting pass | Yes | No | Exposure pulled down, warmer sun, less blue sky fill, more varied tower colours. Tuned blind from two screenshots. |
| Stopping and questioning pedestrians | Yes | No | Walk up to anyone and stop them. Each of the nine kinds has its own short conversation: ask what they have seen, check identification, lean on them, or let them go. Leaning costs public reputation. Several point you at the side jobs. |
| Four more side jobs, in the districts | Yes | No | Starlite Motel (south), Northside Auto (north), The Last Chance (west), Avenue Parking (east). Three armed men each, then a search. Listed on the duty board. |
| Side job: the old freight depot | Yes | No | Four armed men north of the precinct, announced on a duty board in reception. First side activity. |
| An armed enemy in a mission | Yes | No | Mission 8: a Kingsley gunman stays in the yard when you go back for the phone. |
| Kinds of pedestrian with their own manner and lines | Yes | Not reported | Nine kinds in `Content/Data/Pedestrians`: clothes colour, height, pace, one of four manners (polite, stubborn, nervous, oblivious) and what they say when bumped, driven at, or passed. Lines show as text over their head. Moddable. One automated test. |
| Speed in mph, and prompts worded for the device in use | Yes | No | Controller or keyboard, whichever was touched last. A driving-controls message shows when you get in a car. |
| Pedestrians | Yes | Partly | 70, kept around the player. They walk the pavements and step aside. Not solid; cannot be spoken to or hurt. |
| Traffic | Yes | Partly | 24 cars, kept around the player. They follow the roads, stop for you and for each other, and are solid. Kept off the two story streets. No traffic lights or lanes at junctions. |
| Compass on the HUD | Yes | Yes | Confirmed from screenshots. | Top centre. North is +X in the world, east is +Y. |
| Automatic waypoint to the current objective | Yes | No | Worked out from the scene: whoever or whatever can advance the objective right now, nearest first. Shows name, distance and direction. No per-mission data needed, so mods get it too. |
| Beacon over the waypoint | Yes | No | A tall yellow pillar visible across the map. |
| Name signs on buildings and districts | Yes | No | Floating text; mirrored when read from behind. |
| Chapter 5, Missions 21 to 25 | Yes | No | The Architect, The Evidence Room, The Last Deal, The City Falls, Under Oath. |
| Seven endings chosen from the whole campaign | Yes | No | Data files in `Content/Data/Endings`. Each ending has several routes built from decisions, evidence, survivors and reputation. Two automated tests. |
| Foot chase after Adrian Cross (Mission 24) | Yes | No | Only if you choose to go to Ironport yourself. |
| Chapter 4, Missions 16 to 20 | Yes | No | Blackout, The Inside Man, The Final Undercover Operation, Collateral Damage, The Fall of the Families. |
| Downtown greybox (substation, Meridian Club, Police Headquarters) | Yes | No | A plaza east of the pool hall. |
| Reception at the Meridian Club depends on your history | Yes | No | Six ways in; an honest detective is admitted but watched. |
| Who the Black Crown attacks depends on earlier play | Yes | No | Pike's sister, Walt Kessler, Mitchell or the desk sergeant. Mitchell and the sergeant leave the precinct if they die. |
| East Borough greybox (corner shop, pool hall, Varela Capital) | Yes | No | North-east along the street, past the Moretti office. |
| Internal Affairs interview that depends on your record | Yes | No | Mission 13 opens differently for a clean and a compromised detective. |
| The leak's identity depends on earlier play | Yes | No | Hale if Alvarez's lead was secured in Mission 9, otherwise Brooks. Evidence in the precinct changes to match. |
| Up to six replies in a conversation on a controller | Yes | No | A, B, X, Y, then LB and RB. |
| Chapters 3 to 5, endings, career rating | No | No | |
| Undercover system: suspicion, exposure, extraction | No | No | Only trust per organization and cover choices in dialogue exist. |

## Incomplete (in the Phase 1 brief, not delivered)

- **Health and armor on the HUD.** No damage system exists yet; arrives with combat in Phase 3.
- **Police status on the HUD.** Arrives with the police systems in Phase 2.
- **Entering and exiting vehicles, cover.** Listed under movement in the brief; scheduled for Phase 3.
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
- The terminal, briefing board, evidence locker, interrogation glass and
  warehouse crate still show single messages rather than dialogue.
- Reputation values are visible only on the terminal's service record.
- Evidence is collected by walking up to it; there is no examine or photo step yet.
- Two story sites have been moved out onto the map: Ironport is at the North
  Docks (Missions 6 to 10 and the Mission 24 chase) and the substation, Meridian
  Club and Police Headquarters are in the first downtown block (Missions 16 to 18,
  20, 21, 23 and 25). The rest of the story is still within walking distance of
  the precinct. The suburbs, the industrial zone and the countryside have no
  story in them yet.
- The world is flat. The car stays at a fixed height, so hills, kerbs and ramps
  need the car model replaced first.
- Colours on the instanced city rely on an engine material being usable with
  instancing. This works in the editor; it must be re-checked in a packaged build.
- The ending has a screen and a career summary but no cinematic or credits roll.
- In Mission 24 only your own choice is played. What your allies do in the other
  two places is decided on the planning table and reported in the rating.
- Chapter 4 is mostly conversation. The diner rescue, the grey-car pursuit in
  Mission 19 and all four endings of Mission 20 are told in text. The only action
  is the escape from the Meridian Club if you are caught photographing the page.
- Chapter 4 outcomes that nothing reads yet: Harlan's fate, what you did at Cross's
  table, who was shot and whether they lived, and what became of the families.
  They feed Chapter 5 and the endings.
- Chapter 3 outcomes that nothing reads yet: who is inside the Kingsley Crew and
  how, what happened to Pike's family, the Internal Affairs result, what became of
  the Varela book, and whether the leak was arrested, killed, bought or missed.
  They feed Chapters 4 and 5.
- In Mission 15 the three possible fates of the leak (arrested, dead, bought) and a
  wrong accusation are told in text. There are no arrest or death scenes.
- Chapter 2 is written without combat or vehicles, like Chapter 1. The port
  fight in Mission 10 happens off screen and is described in text.
- The mission list on the main menu has number keys for the first nine only;
  later missions are click-only.
- A protected witness is described as coming with you but is not shown following.
- Later consequences of Chapter 1 choices (the witness's fate, Eddie's fate) are
  recorded in the decision history but nothing in the game reads them yet; that
  comes with Chapters 2 to 4.
- Suspects run a fixed route and stop when touched. There is no arrest animation,
  no struggle, and no use-of-force system yet.
- Doors do not check for the player in the doorway.

## Changelog

- 0.1.0 (2026-12-27): Phase 1 foundation written. First successful compile on UE 5.9
  after two fixes (module include path, shadowed variable). Low-spec render profile.
  Mod support adopted as a design goal.
- 0.3.0 (2026-12-27): Chapters 1 and 2 compiled and passed 13 automated tests on
  `main`. Demo basics written: three save slots plus autosave, load and save
  screens, settings (sensitivity and invert for mouse and stick), controls guide.
- 0.4.0 (2026-12-27): Demo basics compiled and passed 14 tests. Chapter 3 written:
  Missions 11 to 15, East Borough, three new task force characters.
- 0.5.0 (2026-12-27): Chapter 3 compiled and passed 14 tests; stick direction
  confirmed in play. Chapter 4 written: Missions 16 to 20 and the Downtown plaza.
- 0.6.0 (2026-12-27): Chapter 4 compiled and passed 14 tests. Chapter 5 and the
  endings system written. The full 25-mission story now exists in greybox.
- 0.7.0 (2026-12-27): Chapter 5 and endings compiled and passed 16 tests. Compass,
  automatic waypoints, beacon and building signs written after the first demo
  attempt showed the greybox city could not be navigated.
- 0.8.0 (2026-12-27): Compass and waypoints confirmed in play. Open world, first
  pass: drivable cars, the wider city with four districts, pedestrians and traffic.
- 0.9.0 (2026-12-27): Open world compiled first time, 18 tests. Screenshots confirm
  towers, pedestrians and traffic appear. Driving feel and frame rate not yet
  reported. Ironport and the downtown sites moved into their districts.
- 0.10.0 (2026-12-29): Story sites on the map compiled, 18 tests; driving confirmed
  working by the owner. Pedestrian kinds with manners and lines, mph, and
  device-aware prompts written.
- 0.11.0 (2026-12-29): Street life compiled after one fix (a format string), 19 tests.
  First pass of combat written, with one side job and one mission encounter.
- 0.12.0 (2026-12-29): Combat compiled after one fix (a mixed pointer type), 20 tests.
  Story fights in Missions 12 and 24, gunfire panic, and a lighting pass written.
- 0.13.0 (2026-12-29): Story fights and lighting compiled first time, 20 tests.
  Stopping pedestrians and four district side jobs written.
- 0.14.0 (2026-12-30): Street stops and district side jobs compiled first time, 20 tests.
  Three more story scenes turned from text into fights.
- 0.15.0 (2026-12-30): Played scenes compiled first time, 20 tests. Ending screen with
  career summary, and the character page, written.
- 0.16.0 (2026-12-30): Ending screen and character page compiled first time, 22 tests.
  Radio calls from dispatch written.
- 0.17.0 (2026-12-30): Dispatch calls compiled first time, 23 tests. Undercover
  suspicion written.
- 0.18.0 (2026-12-30): Undercover suspicion compiled first time, 24 tests. Car
  chases written.
- 0.19.0 (2026-12-30): Car chases compiled first time, 25 tests. Phone, radio
  and wire written.
- 0.20.0 (2026-12-30): Phone, radio and wire compiled first time, 25 tests.
  Street crime and three new kinds of people written.
- 0.21.0 (2026-12-31): Street crime compiled first time, 26 tests. Districts
  for people and crime written.
- 0.22.0 (2026-12-31): Districts compiled first time, 27 tests. Lights and
  siren written.
- 0.23.0 (2026-12-31): Lights and siren built after one fix (a variable
  declared twice), 27 tests. Hitting pedestrians written.
- 0.24.0 (2026-12-31): Hitting pedestrians compiled first time, 28 tests.
  Incoming phone calls written.
- 0.25.0 (2026-12-31): Incoming phone calls compiled first time, 28 tests.
  Cash written.
- 0.26.0 (2026-12-31): Cash compiled first time, 28 tests. Vision document
  reviewed. Shotgun and taser written.
- 0.27.0 (2026-12-31): Shotgun and taser compiled first time, 29 tests. City
  and crime brief reviewed against the existing story. Factions written.
- 0.28.0 (2026-12-31): Factions compiled first time, 30 tests. Revised brief
  reviewed; canon audit written (Docs/CANON.md). Gang reactions written.
- 0.29.0 (2026-12-31): Gang reactions compiled first time, 30 tests. Gang
  leaders renamed to Mercer and Briggs. Chinatown written.
- 0.30.0 (2026-12-31): Chinatown compiled first time, 30 tests. The Jade
  Serpent written.
- 0.30.1 (2026-12-31): The Jade Serpent compiled first time, 30 tests. Two
  canon decisions written in: the Rourke Outfit stays and the Black Cobras are
  its partner, not its subordinate; the Northside Reapers keep their name, with
  the cleared Northside as their history.
- 0.31.0 (2026-12-31): Canon decisions merged, 30 tests. City director and
  hidden finds written.
- 0.32.0 (2026-12-31): City director and hidden finds compiled first time, 31
  tests. Human figures written.
- 0.33.0 (2026-12-31): Human figures built after one fix (a parameter that
  hid an engine member), 32 tests, and seen in a screenshot. Stores and store
  robberies written. Sky light raised from 0.55 to 0.95 after the screenshot
  showed shaded sides as black.
- 0.34.0 (2027-01-01): Stores compiled first time, 32 tests. Police computer
  written.
- 0.35.0 (2027-01-01): Police computer compiled first time, 33 tests. Partner
  written.
- 0.36.0 (2027-01-01): Partner compiled first time, 34 tests. Backup and SWAT
  written.
- 0.37.0 (2027-01-01): Backup and SWAT compiled first time, 34 tests.
  Narcotics case written.
- 0.37.1 (2027-01-01): Narcotics compiled first time, 34 tests. Two faults
  reported from play. People walking through buildings: each pedestrian now
  checks every few frames whether they are inside something solid, and if so
  moves in toward the kerb and stops stepping aside. Detective "ending up back
  at the precinct": the only thing that does that is being shot down, and the
  message saying so could be replaced at once by another. It is now locked on
  screen for nine seconds and reworded, losing health shows a red warning,
  street criminals no longer open fire from across the road (sight cut from
  24 m to 13 m), and a mugger starts closer so the warning and the danger
  arrive together. Neither fix has been seen working.
- 0.38.0 (2027-01-01): Walking fixes compiled first time, 34 tests. Spike
  strips and the helicopter written.
