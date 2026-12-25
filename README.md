# Saturalia v1.0.0 — *The Twelve Gifts of Saturalia*

> **Part 12 (Grand Finale!) of the 12 Mods of Christmas**  
> **License:** `GPL-3.0-or-later` (see [`LICENSE`](LICENSE)) — 100% clean-room original code & plugin.  
> **ESL-Flagged ESP · Zero-Papyrus · Zero-Hook · Multi-Runtime (SE 1.5.97 / AE 1.6.x / VR 1.4.15)**

*"...and a Snow-Pear in a Whiterun tree!"*

**Saturalia** brings Tamriel's midwinter festival to life with a 12-day gift unwrapping ritual, 3 wearable festive relics, 3 original holiday books (including *The Ledger of Twelve Miracles* commemorating the whole 12-mod marathon!), 6 collectible keepsakes, toggleable gentle Saturalia snowfall, and a Hearth Cheer goodwill aura inside friendly inns and halls.

## Controls
- **`Shift + F10`**: Unwrap the next Day's gift (`Day 1 → Day 12`) and recite its festive verse (prints your Festival summary after Day 12).
- **`Ctrl + Shift + F10`**: Toggle gentle **Saturalia Snowfall** (dynamically selects the calmest snow weather in your load order and cleanly restores natural weather when toggled off).

## What's Inside (`Saturalia.esp` — ESL, Form Version 44)
- **3 Wearable Festive Relics (`ARMO` + Forge Replica Recipes):**
  - *Saturalia Wreath of the Pear Tree* (Circlet — Day 12 finale gift!)
  - *Mantle of Old Saturalia* (Crimson velvet & gold robes — Day 11)
  - *Starlight Signet of Evening Star* (Ring — Day 10)
- **3 Original Festive Books (`BOOK`):**
  - *The Twelve Days of Saturalia*, *Almanac of Evening Star*, *The Ledger of Twelve Miracles*
- **6 Collectible Keepsakes (`MISC`):**
  - *Golden Snow-Pear Keepsake*, *Snowberry Hearth-Tin*, *Carved Silver Skeever*, *Painted Frost-Troll Figurine*, *Five Golden Septims Pouch*, *Sovngarde Star-Lantern*

## Spirit of Saturalia Blessing (SKSE Co-Save `'SATR'`)
Scales cleanly from `1/12` to `12/12` unwrapped gifts (up to `+15` Speechcraft, `+15%` Stamina/Magicka/Health Regen, and `+25` Carry Weight), tracked by delta so disabling or uninstalling leaves zero permanent stat drift.

## Verification Status (Honest Separation)
- **Automated Offline Verification:** `tools/generate_esp.py` + `SaturaliaTests` (Catch2) verify ESL `.esp` structure (`FV44`, `HEDR 1.70`, 3 `ARMO`, 3 `BOOK`, 6 `MISC`, 3 `COBJ`), all 12 unique unwraps + Day 13 stop guard, seasonal greeting detection, calm snow weather scoring, Hearth Cheer cooldown/hall rules, and `dumpbin` checks.
- **Manual In-Game Verification (Requires User Launch):** Enable `Saturalia.esp`, press `Shift + F10` to unwrap gifts 1–12, toggle snowfall with `Ctrl + Shift + F10`, visit an inn for Hearth Cheer, and test save/load round-trip.

## License
Released under the **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)**. See [`LICENSE`](LICENSE).
