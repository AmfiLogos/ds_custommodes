# Changelog

What changed in each version, newest first. Downloads: the GitHub releases of this repo.

## Units Laboratory (custom-modes)

### 0.1.56 (2026-12-21)

- Windows: fixed a startup crash on Update 4 (`27498443` / `DS_B.0.4.41`) caused by reading `Application.version` during `dsl_plugin_init` before Unity finished initializing `PlayerSettings`. Units Laboratory now resolves the game version lazily once the title or world scene is active (and on opening My Units, Unit Builder, or Bring Units).

### 0.1.55 (2026-12-21)

- Unit Builder Inscriptions tab: Extra Skill Trees now follow the Rarity, Kind, and Search filters (disappearing cleanly when Legendary, Rare, Attack, or Survival is selected, because all weapon tree inscriptions are Common/Special and all auxiliary tree inscriptions are Uncommon/Special).
- Unit Builder Inscriptions tab: added a Selected Inscriptions section at the top of the tab whenever any extra skill tree or inscription is active, always visible regardless of active filters with one-click removal.

### 0.1.54 (2026-12-20)

- Unit Builder and Test Fights live wiki cache: fixed parsing of minified `savegen.js` tags and content-hashed `data.js` tags so live updates from `dungeonsettlers.wiki` load cleanly again, and added headless `fillT` support for Update 4 `builder.js`.
- Unit Builder Update 4 options: added the two-option Growth Source selector (Player prayer 1.0x vs Pre-leveled recruit 1.5x with 0 stones) across all 10 languages, added Update 4 natural sub-tree per weapon family switching (`bgsubs`, share-link bit 18), localized new sub-tree names via game text keys, populated `EquipBypassList` (`EquipBypass_All` for Inscription of Mastery and `Equipment_FireStaff` for Fire Battle Mage), and added the 7 Update 4 sub-trees to the Build Gallery filter.
- Refreshed built-in wiki, card, and unit tables for `DS_B.0.4.41` (build `27498443`) with Update 4 natural sub-tree pairings, Spear aptitude, and `WU_OFFER = {1.0, 1.0, 1.5}` (synced across all 21 shared files with Multiplayer).
- Backend cleanup: cached QuickJS objects in `build/libqjs_arm64.a` for faster rebuilds and switched the Test Fights DPS meter buffer to geometric growth.

### 0.1.53 (2026-12-19)

- Mac: added support for game build `27498443` (`DS_B.0.4.41`) alongside `25846389` (`DS_B.0.4.29`) and `27316807` (`DS_B.0.4.38`) in one build.

### 0.1.52 (2026-12-11)

- Mac: added dual-build support for both the current game build (`25846389`, `DS_B.0.4.29`) and Update 4 Beta (`27316807`, `DS_B.0.4.38`) in one build.
- Refreshed built-in wiki, card, and unit tables for Update 4 Beta (`DS_B.0.4.38`), including the 7 new sub skill trees and new items/inscriptions, while guarding older game builds cleanly against newer keys and skill trees.
- Test Fights: updated save-header, save-data, `OutGame.json` record protection (including killed-enemy and trait-obtained records), hover-card context, and save-loader support for `DS_B.0.4.38` alongside `DS_B.0.4.29`, and improved wiki cache switching across builds.

### 0.1.51 (2026-12-07)

- Synced shared code with the Multiplayer mod, including the Foreign Expedition ground-loot fix so items dropped on the ground come home properly.
- Windows: fixed web requests for the Wiki Build Gallery and Test Fights when host names contain non-ASCII characters.
- Hardened save and JSON handling against out-of-memory and malformed data edge cases.

### 0.1.50 (2026-11-02)

My Units:
- Unit and team names with quotes now show their quotes in My Units, on the Test Fights squad cards and in Bring Units
  (they showed as spaces). Names that the units file holds as codes (like \u00ef for "ï", which some other tools
  write) now show the real letters and emoji. The same goes for world names in World Units and for the builder names
  of Gallery teams.

### 0.1.49 (2026-11-02)

Test Fights:
- Next to "Squad: 4 / 4" at the bottom of Test Fights, each unit going into the fight now has a small card: its
  portrait, its in-game look (the character as the game draws it on the map, with its gear), its name and its level.
  Point at a card to see its race and background. It works for My Units, World Units and Wiki Build Gallery builds,
  and changes as soon as you tick or untick a unit.
- "Bring Buffs and Effects from the Save" (World Units) is now on by default: units from your world bring their food
  buffs and other effects into the test. If you turn it off, the window keeps that choice.
- New switch in Test Fights > Advanced: "Start Next to the Scarecrow" (off by default). When it is on, each unit walks
  to its own free tile next to the scarecrow at the start of a DPS Check, and again after "Restart Test Floor". When it
  is off, the units start where the test puts them. A unit with a staff and no torch that attacks the scarecrow from
  a tile at the edge of its range can hit once and then stand still (the cause is not known yet): move it closer, or
  turn the switch on.
- Torch Stands now light the walls of the DPS Check world, at regular intervals. They do not change any damage.

DPS meter:
- 0.1.48 said that every unit first walks next to the scarecrow. It did not: the units stopped 2 to 4 tiles away. With
  the new switch on, they now stand right next to it.
- The DPS meter and the DPS log keep every unit and monster apart in big fights. Before, from the 65th unit or monster
  in one fight, all the later ones shared one row, so a summon's or a monster's damage could count for the wrong one.

### 0.1.48 (2026-11-02)

Test Fights:
- Every Test Fights choice is kept: the test, the room or boss, Magic Saturation, the monsters, the difficulty, the kits,
  the inscription, the time of day and the squad (My Units, World Units or a Wiki Build Gallery build). They stay the
  same for the next test and after the game restarts. <!-- roadmap: test-settings-kept -->
- The hover card of a battle kit opens next to the kit you point at, no longer at the far side of the Test Fights
  window. The inscription's card does the same. <!-- roadmap: test-kit-hover-card -->
- Test units start with Auto Skill off. Turn it on with the unit's own Auto Skill button as usual. Units brought from
  your own world keep the Auto Skill choice they have in that save. <!-- roadmap: test-autoskill-off -->
- New "Time of Day" choice: Day Time (default, the test starts at 8:00) or Night Time (21:00). It is in the new
  "Advanced" section at the bottom of the window. <!-- roadmap: test-time-of-day -->
- Test fights now start in clear weather, also in the boss rooms that had rain (the rain made the map dark). A new
  "Advanced" section (folded until you open it) has a "Weather" choice: Clear (default), Rain or Heavy Rain, with the
  game's own names. The weather you pick stays for the whole test and is remembered like the other choices.
- Every section of the Test Fights window (Squad, What to Test, Which Room, Difficulty, Battle Kits) folds with a
  click on its title, and stays folded the next time, also after a restart. <!-- roadmap: test-sections-fold -->

My Units:
- New "Open in Wiki Builder" button in World Units: the units you tick in one of your worlds (or all of them, up to 8)
  open in the wiki's Character Builder in your web browser, as a new team you can edit there. The team goes to the Build
  Gallery at once, like the builds you save on the wiki; the "Public in the Build Gallery" switch next to the button
  keeps them private instead (the switch is remembered). Your save is not changed. The button keeps working when the
  wiki updates its game data: your units arrive with the same items and skills, and anything the wiki no longer has is
  left out (the window tells you).
  <!-- roadmap: export-team-wiki -->

DPS meter:
- The DPS meter shows a row for every unit in the fight. Before, it showed only 2 rows and hid the other units in a
  list you had to scroll. The meter now grows with its rows (a bit smaller when the screen has no more room); only
  when the screen is full does the list scroll. <!-- roadmap: dps-all-units -->
- "Waiting for the first hit" (and "Stopped" before any hit) now shows centred in the empty unit list, on one line.
  Before, it sat squeezed in the title bar next to the "-" / "+" buttons. <!-- roadmap: dps-waiting-text -->
- The DPS meter's "Stats" and "Settings" blocks fold: click their title. They stay folded for the next test and after
  a game restart. The buttons, the unit list and "Restart Test Floor" always show. <!-- roadmap: test-sections-fold -->
- In a DPS Check, every unit first gets a move order toward the scarecrow (it stopped 2 to 4 tiles away, not next to
  it: see 0.1.49). Before, a unit with a staff and no torch could hit once
  and then stand still, so the DPS meter counted almost nothing. Your own orders after the start are kept.
  <!-- roadmap: dps-start-near -->
- Folding "Stats", "Settings" or the whole DPS meter no longer changes its size. Before, a folded meter was drawn bigger
  (text, buttons and width). Now only its height changes. <!-- roadmap: dps-fold-size -->
- Test Fights > Advanced has a new "DPS Meter" switch for Custom and Boss fights (off by default). When it is on, the
  DPS meter shows in that fight and counts your units' damage to the enemies. A DPS Check always shows the meter.
  <!-- roadmap: dps-meter-arena -->

### 0.1.47 (2026-10-26)

Performance:
- Less stutter while you play: Units Laboratory no longer searches the whole game scene twice every 30 frames to check
  for the title screen. It now reads which screen the game shows, so it costs nothing in a world or while a world loads.
- The icons that load ahead for the Units Laboratory windows load only on the title screen. Before, they went on loading
  in a world, a few milliseconds every 50 ms.
- In a DPS Check world the DPS meter remembers the Inspect window instead of searching for it every 30 frames.
- With a mod loader that has its shared window lookup, Units Laboratory finds the game's title menu and Inspect window
  through it, so it never searches the scene for them.

Test Fights:
- World Units shows four unit cards at once (it showed two): the cards are shorter (the name and the race share one
  line), and the window grows taller when the screen has room.
- Units picked straight from a save keep that save's Auto Skill switch and their per-skill auto-use choices. Before,
  every unit started with Auto Skill on and every skill on auto. Units from My Units, the Gallery and the Unit Builder
  still start with Auto Skill on.
- Test worlds stay out of the Load list and the Steam Cloud backup for good. Before, a test world was only known until
  you went back to the title, so a copy left in the cloud showed up as a normal save, also on another computer. New test
  worlds carry a mark in their save id, and this computer keeps a list of every test world it made.

DPS Check:
- "DPS Log in Chat" acts at once: off takes the log out of the chat, on brings the whole log back, including the hits
  made while it was off. Before, off left every line in the chat and on lost the lines of the off time.
- The DPS meter and the DPS log panel have "-" and "+" buttons at the right end of their title bar. Each click makes the
  panel and its text 10 % smaller or bigger, from 60 % to 150 %. The size is kept for your next game.

### 0.1.43 (2026-10-25)

Windows:
- My Units, the Unit Builder, the Wiki Build Gallery and Test Fights have one window style: a dim backdrop that blocks
  clicks, a centred title, and the game's red X at the top right as the only close control. The My Units "Close" button
  and the Unit Builder "Cancel" button are gone: the X does their job.
- Escape closes the Units Laboratory windows. On a page with a Back button (for example the Gallery's Details page), it
  goes back one level first. In the Unit Builder, unsaved changes ask "Discard your changes?" first.
- The title screen's corner buttons (Roadmap, Wishlist, Discord) hide while a Units Laboratory window is open.
- A click anywhere on a card ticks it: My Units cards, and the world cards and team rows of Test Fights.
- The Delete Team box: Cancel comes first, the whole screen is dimmed, and its red X cancels.
- Text fit: talent tier chips are as wide as their labels, and a boss card shows one stat per row when the names do not
  fit.
- English buttons, rows and headings use Title Case. Better German and Russian wording.
My Units:
- Unit cards show the unit's teams.
- A "Rename Team" button next to "Delete Team".
- Four units per page again: the snapshot's source line is now inside the card (hover it to read all of it).
Test Fights:
- World Units: pick units straight from one of your saves. They bring the save's skill bar and bag. The switch "Bring
  Buffs and Effects from the Save" (off by default) also brings their effects.
- "Pick 1-4" on a world row ticks the save's first four units, in the order of the game's portrait bar.
- Teams and worlds start folded. An arrow opens one.
- Units cast their skills in test fights: Auto Skill is on for every squad unit.
- A renamed unit fights under its My Units name. Default unit names show as names, not as raw text keys.
- A test fight no longer changes the title screen's background or your game records.
- "Restart Test Floor", in every test fight, starts the fight again from its start.
DPS Check:
- The scarecrow's HP shows in full on one line, with your language's thousands separator (for example 997,296 /
  1,000,000).
- The bottom panel and the Inspect window follow the scarecrow's HP while you look at them. With the loader's "Live
  building HP" fix on, that fix updates them.
- A DPS meter panel: Start, Stop and Reset, "Start on First Hit", damage per unit and per skill, a Healing column, an
  Absorbed line and what the scarecrow repaired.
- The DPS log goes into the multiplayer chat (without it, into a small log panel). It shows every damage, heal (+X, in
  green), shield absorb and effect put on, one line per unit and game tick, under the unit's name. A shield absorb never
  counts as damage.
- Basic attacks show as "<name> (basic)".
- A unit's summons count for that unit, in the log ("<name> (summon)") and in the meter.
- An effect writes a line only when it adds stacks: an effect put on again at its cap writes nothing.
- The switches Scarecrow Speech, Scarecrow Heal Numbers (both off by default), DPS Log in Chat and Effects in Log are on
  the meter, not on the start screen, and act at once. "Effects in Log" also hides or shows the effect lines that are
  already in the chat.
- The meter, the Restart panel and the log panel move with a right-click drag and keep their place.
- Unit names in the log use the chat's normal font, in gold.
- New texts in all 10 languages.

### 0.1.16 (2026-10-25)

- My Units, Delete team: a box asks each time: "Team and units", "Team only" or "Cancel", and shows how many units go. A
  unit that is also in another team stays.
- My Units, World units: the worlds of Load Campaign (game saves and modded saves) in one list, newest first, each with
  its newest save and save time. A world's units show as read-only cards. Saves are only read.
- Save snapshot: tick units of a world to keep them as normal My Units units. The card shows where the unit came from
  (world, save, save time).
- Texts in all 10 languages.

### 0.1.14 (2026-10-24)

- The texts of Units Laboratory now look like the game's own menus: the same text style as the title menu, Settings and
  Load Campaign (in every language), and the Units Laboratory buttons in the title menu have the same size as the game's
  own buttons there.

### 0.1.13 (2026-10-21)

- The Gallery, Test Fights and the Unit Builder follow the game's UI scale and fit inside the game window at every size.
- Cancel in the Unit Builder after a change asks "Discard your changes?".
- Gallery card buttons are no longer cut; lists have scroll bars.
- Chinese, Japanese and Korean text is never smaller than 14 pt (design size).
- Better German, Russian and Japanese wording, and the decimal comma in German, Spanish, French, Portuguese and Russian.

### 0.1.12 (2026-10-21)

- PvP and Foreign Expedition can bring units from My Units, and "Build a unit" opens the Unit Builder from the Bring
  Units window. The unit travels with Bring, so other players do not need Units Laboratory.

### 0.1.11 (2026-10-20)

- PvP and the Foreign Expedition hub moved into the Multiplayer mod. Units Laboratory no longer needs Multiplayer, and it
  never blocks joining a friend.

### 0.1.10 (2026-10-20)

- Windows: units you save to My Units from the Gallery now show in My Units.
- The Unit Builder and the Gallery no longer stutter when you click: the icons load ahead while the Units Laboratory page
  is open.

### 0.1.9 (2026-10-20)

- Listed as a launcher feature in the Mods window: it is no longer part of a world's mod set, so worlds saved with or
  without it load the same way.

### 0.1.8 (2026-10-19)

- Works with newer versions of the multiplayer mod.

### 0.1.7 (2026-10-18)

- Built for Dungeon Settlers Modded v0.1.15. Nothing changes in the game.

### 0.1.6 (2026-10-18)

- Built for Dungeon Settlers Modded v0.1.14. Nothing changes in the game.

### 0.1.5 (2026-10-18)

- Custom Modes is now called Units Laboratory. Its title button shows a random recruit, new each time.
- Unit Builder: the look of the character sheet, search and filters (several choices at once), Level-ups and Presets
  tabs. You can start from a Wiki Build Gallery build. It shows the unit's portrait and its character in the game.
- Wiki Build Gallery: Compact Plus and List views, a Details preview, each unit's portrait and sprite. Race, background
  and weapon names are the game's own words.
- Test Fights: pick squad units one by one. Boss card and DPS check card. Battle kit names are translated.
- PvP: the Rules panel fits its text.
- Its texts are in the game's language from the first second.

### 0.1.4 (2026-10-17)

- All its texts follow the game's language: English, French, German, Spanish, Portuguese (Brazil), Russian, Japanese,
  Korean, Chinese (Simplified) and Chinese (Traditional).

### 0.1.3 (2026-10-17)

- The first release under the new version numbers. It plays the same as the Custom Modes in bundle-v0.1.16.

## Old bundles (bundle)

### 0.1.16 (2026-10-16)

- Custom Modes is the same as in bundle-v0.1.15.

### 0.1.15 (2026-10-16)

- Custom Modes adds My Units, the Unit Builder, the Gallery, Test Fights, the Foreign Expedition hub and PvP to Dungeon
  Settlers Modded. It needs the Multiplayer mod.
- We rewrote its menu text and descriptions in plainer words.
