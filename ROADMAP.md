# Roadmap: Units Laboratory

What we are working on, what comes next, and where you can help.

Updated: 2026-12-26

Dungeon Settlers Modded is made of three repos. Each item below is listed once, in the repo that does the work:

- **Units Laboratory** (this repo, also called Custom Modes): My Units, the Unit Builder, the Wiki Build Gallery, Test Fights and the DPS Check.
- **Mod loader** ([ds_modloader](https://github.com/AmfiLogos/ds_modloader), [its roadmap](https://github.com/AmfiLogos/ds_modloader/blob/main/ROADMAP.md)): the app, the Mods window, the Load Campaign list, the parts that every mod window shares (moving, the "-" and "+" size buttons), exporting your units to the wiki, the installers.
- **Multiplayer mod** ([ds_multiplayer](https://github.com/AmfiLogos/ds_multiplayer), [its roadmap](https://github.com/AmfiLogos/ds_multiplayer/blob/main/ROADMAP.md)): playing together, the Multiplayer page, the chat, the Foreign Expedition hub and PvP.

## Now

- Nothing is being built right now. New items come here when work starts.

## Next

- Nothing is planned yet.

## Done

- **0.1.58 (2026-12-26, kit v0.1.43).** Built the Debug Spawner strictly into Units Laboratory Test Fights (toggleable, with a docked yellow top-right icon and F8 hotkey) and added Windows support for Dungeon Settlers v0.4.42.
- **0.1.57 (2026-12-22).** Mac: added support for Dungeon Settlers v0.4.42 alongside earlier supported versions, with refreshed built-in unit, skill, and item data.
- **0.1.56 (2026-12-21, kit v0.1.42).** Windows: fixed a crash when starting the game on Update 4.
- **0.1.55 (2026-12-21, kit v0.1.41).** Unit Builder Inscriptions tab now filters Extra Skill Trees by Rarity, Kind, and Search (hiding the section when Legendary, Rare, Attack, or Survival is active) and shows a Selected Inscriptions section at the top with one-click removal.
- **0.1.54 (2026-12-20, kit v0.1.40).** Restored live wiki updates for the Unit Builder and Test Fights, added Update 4 growth choices and natural sub-tree pickers, added the 7 new sub-trees to the Build Gallery filter, and refreshed built-in Update 4 data.
- **0.1.53 (2026-12-19, kit v0.1.37).** Mac: added support for Update 4 on the main Steam branch alongside the previous game version and the beta.
- **0.1.52 (2026-12-11).** Mac: added support for Update 4 Beta alongside the previous game version, with updated built-in data and Test Fights record protection.
- **0.1.51 (2026-12-07, kit v0.1.33).** Brought over the Foreign Expedition ground-loot fix, fixed Windows accented host names, and improved save loading safety.
- **0.1.50 (2026-11-02, kit v0.1.32).** Unit and team names with quotes, accents written as codes (like \u00ef) or emoji now show as written in My Units, on the Test Fights squad cards, in Bring Units, World Units and the Gallery.
- **0.1.49 (2026-11-02, kit v0.1.31).** Test Fights shows a card for each unit of the squad: portrait, in-game look, name and level. "Bring Buffs and Effects from the Save" is on by default. A new Advanced switch, "Start Next to the Scarecrow", puts each unit on its own tile next to the scarecrow in a DPS Check. The DPS meter keeps every unit and monster apart in big fights.
- **0.1.48 (2026-11-02, kit v0.1.30).** Test Fights keep all your choices, also after a restart, and every section folds. A new Advanced section: Time of Day (day by default), Weather (clear by default) and a DPS Meter switch for Custom and Boss fights. Test units start with Auto Skill off. "Open in Wiki Builder" sends your world's units to the wiki's Character Builder. The DPS meter shows every unit, keeps its size when you fold it, and in a DPS Check every unit first gets a move order toward the scarecrow.
- **0.1.47 (2026-10-26, kit v0.1.29).** Less stutter while you play. Test Fights World Units shows four unit cards at once. Units picked from a save keep that save's Auto Skill choices. Test worlds stay out of the Load list and the Steam Cloud backup for good. "DPS Log in Chat" acts at once, and the DPS meter and the DPS log have "-" and "+" size buttons.
- **0.1.43 (2026-10-25, kit v0.1.28).** One window style for all Units Laboratory windows, closed with the game's red X or Escape. The DPS Check: a DPS meter, a hit log in the chat and Restart Test. Units from your saves in Test Fights. Rename Team.
- **0.1.16 (2026-10-25).** Delete Team asks "Team and units" or "Team only". World units: the units of your worlds as read-only cards. Save snapshot.
- **0.1.11 to 0.1.14 (2026-10-20 to 2026-10-24).** PvP and the Foreign Expedition hub moved into the Multiplayer mod, so Units Laboratory never blocks joining a friend. PvP and the hub can bring units from My Units. The texts use the game's own look.
- **Earlier.** My Units, the Unit Builder, the Gallery and Test Fights; plainer text. Every version is in the [CHANGELOG](CHANGELOG.md).

## Needs help / testing

Have you tried one of these? Please open an issue and tell us what happened.

- **An expedition on Windows with a My Units unit.** We tested this on Mac only. On Windows our test could open Bring Units, but it could not tick a unit.
- A real Windows PC, Steam on Windows, and playing over the internet are on the [multiplayer roadmap](https://github.com/AmfiLogos/ds_multiplayer/blob/main/ROADMAP.md).

## Known issues

- **The Unit Builder window does not edit everything.** Hunger or exhaustion and the shortcut bar are not in it. A unit you open from a wiki link keeps these as they are.
- **Gear rolls use the middle value.** In the Unit Builder you pick which stat each random gear roll gives. Its value is the middle of its range, the same default the wiki uses. There is no slider.
