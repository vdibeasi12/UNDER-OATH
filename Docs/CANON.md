# Canon audit

The game's data files are the authority. This page records what they say, so
new material is written to fit them. Checked against the files on 2026-12-31.
Update it whenever a character, organization or place is added.

## People in the police

| Name | Role in the game | Where |
| --- | --- | --- |
| Captain Marcus Reed | The detective's captain at the 14th Precinct. Speaks more than anyone else in the game. Calls the detective on the phone. | Throughout |
| Commissioner Richard Harlan | Police Commissioner. Has his own scene in Mission 17 ("The Inside Man"), a piece of evidence (`ev_harlan_pass`), a case file, and a part in the Mastermind ending. | M17, M18, endings |
| Inspector Ruth Calloway | Internal Affairs. Secretly the Architect, who runs the Black Crown. First appears in Mission 13. Confronted in the Commissioner's office in Mission 25. Calls the detective about misconduct. | M13, M15, M17, M25 |
| Detective Sarah Mitchell | The detective's partner in the story. Can die (`mitchell_dead`) or break with the detective (`mitchell_estranged`); after either she no longer rides along. | Throughout |
| Lieutenant Victor Hale | Task force. The leak, if the player found the corruption lead in Mission 9. | M9, M15 |
| Sergeant Nora Castillo | Narcotics. New. Runs the detective's narcotics case by phone; cannot work the street herself because her face is known. | Narcotics case |
| Detective Aaron Brooks | Task force. The leak otherwise. | M15 |

## Organizations

| Id | Name | Leader | What it is | Where |
| --- | --- | --- | --- | --- |
| `moretti` | The Moretti Family | Don Carlo Moretti. His son Anthony runs the construction front; Sal Brenner runs the crews. | Traditional organized crime: extortion, gambling, construction kickbacks, political influence. | Downtown contracts, the Ironport Road yard |
| `volkov` | The Volkov Organization | Irina Volkov. Pavel Orlov brokers her business on the docks. | International smuggling. | Ironport container yard |
| `kingsley` | The Kingsley Crew | Marcus Kingsley, called "King". Deacon Vance keeps the money records. | Street-level empire: intimidation, gambling, street crews. | East Borough; pushing into Ironport |
| `varela` | The Varela Syndicate | Elena Varela | Financial and corporate crime: shell companies, fraud, laundering. | Downtown |
| `chen` | The Chen Organization | Victor Chen | Cybercrime and information brokerage. | No fixed territory |
| `black_crown` | "Crown" | Unknown to the player until late. It is Calloway. Adrian Cross, who builds hospitals, is its public face. | Sits above the five families and directs them. It is not a sixth family with streets of its own. | The Meridian Club, downtown (M18) |

## Added since the story was written

| Id | Name | Leader | Status |
| --- | --- | --- | --- |
| `rourke` | The Rourke Outfit | Patrick Rourke | Kept. The regional organization for the suburbs and the country, above the street gangs. Dark green. Partner of the Black Cobras. |
| `iron_jackals` | Iron Jackals | Darius "Rook" Mercer | Gang. Industrial zone and port. Answers to the Volkovs. |
| `northside_reapers` | Northside Reapers | Andre "Dre" Coleman | Gang. East Borough. Answers to the Kingsleys. Named for the Northside, the old workers' neighbourhood north of the precinct that was cleared for the industrial zone; its families were rehoused in the East Borough. Rival of the Iron Jackals, who now hold that ground. |
| `jade_serpent` | The Jade Serpent | Raymond "Silk" Liang | Business-connected organization in Chinatown and the commercial property around it. Emerald, black and gold. Not connected to the Black Crown. Most of the neighbourhood are its victims, not its members. |
| `red_knives` | The Red Knives | Daniel "Dagger" Wu | Gang. Chinatown's outer blocks. Independent: answers to nobody. Does business with the Jade Serpent as a partner, not a subordinate. Rival of the Iron Jackals. |
| `black_cobras` | Black Cobras Motorcycle Club | Calvin "Torque" Briggs | Gang. Country and suburbs. Independent. Does business with the Rourkes as a partner; the relationship is deliberately left open. |

## Places

- X is north and Y is east. The 14th Precinct is at the centre.
- Core: the story streets around the precinct, including the East Borough and the pool hall.
- North: the industrial zone, then the port and Ironport. The part nearest the precinct was once the Northside, a residential neighbourhood; Northside Auto, a chop shop in one of the side jobs, still carries the name.
- East: downtown, including the Meridian Club.
- South: the suburbs.
- West: the country highway and the village of Millbrook.
- North-east, between the docks and downtown: Chinatown. Eight narrow streets, a gate on Gate Street where it leaves downtown, a community centre in the middle block. A working neighbourhood first: most of the people on its streets are shopkeepers, restaurant owners and older residents.
- There is no City Hall yet.

## Names that are free

- William Ashford (proposed mayor): no clash. "Mayor" does not appear anywhere in the game yet.

## Names to avoid

- Harlan, Calloway, Reed, Mitchell, Hale, Brooks for anyone new.
- "Meridian" for anything but the club.
- Victor Chen for anyone but the head of the Chen Organization.
- Bellandi and Calder: dropped as duplicates of the Morettis and the Chen Organization.
- Marcus "Jax" Holloway and Raymond "Razor" Vance: replaced by Darius "Rook" Mercer and Calvin "Torque" Briggs. Do not reuse.
- Marcus, Victor, Vance as names for anyone new.
- The Golden Meridian, the Meridian Society, and Victor "Silk" Liang: rejected. The organization is the Jade Serpent and its leader is Raymond "Silk" Liang.
- "Jade" for any legitimate Chinatown business: a shop sharing the organization's name would look like a front.

## Open questions

- Shop signs in Chinatown are in English only. Chinese-language signs need a font that has the characters, which the project does not have yet.
