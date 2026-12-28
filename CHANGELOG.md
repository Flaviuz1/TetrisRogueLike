# Changelog

## M1 — Fix and tidy

- Fixed Charm move consumption and redirected its supported attack/heal effects.
- Cleanse removes enemy buffs including Traitor, while preserving debuffs.
- Kept Cancel limited to cell-triggered effects; Strong, Team Player, and Couple still score.
- Stored permanent tile upgrades at player-chosen coordinates; reward and lab placement now select a tile.
- Added the Not That lock marker and real next-move amounts, with Weak and Enraged applied to attacks.
- Summons reuse dead enemy slots.
- Split reward, effect rule, tooltip, and debug code out of `board_scene.cpp`; F1 toggles debug tools, off by default.
- Ignored generated executable and screenshot files.
- Added initial no-window smoke tests for Charm and Cleanse.
## M2 — Tests and simulator

- Expanded `tests.cpp` into a no-window suite for status application/ticking, Charm, Cleanse, damage modifiers, Block, Traitor, Sleep, scoring, and map generation over 1,000 seeds.
- Added `sim.cpp`, a greedy placement bot that runs fights and complete map routes without a window.
- Baseline over 100 seeds: win rate 100%, 4.04 turns per fight, 393.28 HP lost per simulated act. These early values are provisional; M3/M4 data and M10 balance work will replace the baseline.
## M3 — Enemies as data

- Added the upstream nlohmann single header and `data/enemies.json`; startup validates unknown enemy ids, move types, summon names, start indices, and fight pool sizes before opening a window.
- Added four act pools with six normal enemies, two elites, two bosses, five unique easy fights, eight unique hard fights, and boss phase two loops.
- Enemy moves now hold and execute multiple effects, including damage, healing, block, attack buffs, player draw/rotation pressure, tile debuffs, summons, and statuses.
- Runs draw fights without replacement and refill a pool only after it empties. The first three normal fights use easy pools; later normal fights use hard pools.
- Tests cover data load, every supported effect type, boss phase changes, and pool progression. Game, tests, and simulator compile; game launch succeeds.
## M4 — Acts and elite nodes

- Runs now advance through four maps. Board sizes grow from 4 to 7 after each boss, and each map uses that act's fight pools.
- Map generation adds at least one elite node on floor 5 or later; elite nodes start elite fights and grant a relic token.
- Tile upgrades keep their stored coordinates as the board grows.
- The fourth boss ends the run; earlier bosses return the player to the next act map.
- Tests check elite placement across 1,000 map seeds and act board growth. Game, tests, and simulator compile and launch checks pass.
## M5 — Rewards, money, deck

- Added `data/items.json` with priced, rarified pieces, addons, all current cell/piece/tile effects, and the elite relic token.
- Fight rewards now add $25 and offer three data items; choosing an effect opens a target selector for a piece, cell, or board tile. Skip is available.
- Lab effect controls consume owned effects and tile effects persist at selected coordinates. Addons remain consumable lab materials; the three-action cap remains.
- Added the deck viewer on D and a button on the map and board. It lists every piece in draw pile, hand, and discard with its effects.
- Tests verify catalog load and Couple/Wordle availability. Game, tests, and simulator compile; game launch check passes.
## M6 — Shop, rest, events

- Shops now offer affordable pieces, effects, addons, and relics; one reroll costs $10. Piece removal starts at $75 and rises by $25 per shop removal.
- Rest nodes offer a 30% heal, a player-placed permanent Buff tile, or free piece removal.
- Added 20 data-driven events with two or three choices each, including a weighted gamble, a bargain, an event fight, and a relic-gated event.
- Event item references and relic gates are checked at startup. Tests confirm event count, special event types, and item catalog availability.
- Game, tests, and simulator compile; game launch check passes.
## M7 — Relics

- Added 33 relic definitions with names, tooltips, letter icons, rarity, price, hook category, and values.
- Implemented the specified relics: Ruler, Corner Office, Spare Hand, Tight Fit, Minimalist, Piggy Bank, Thick Skin, Second Wind, Mirror, and Snowball.
- Added arrangement-focused scoring and placement relics, fight-start rewards, turn-end money effects, damage protection, and shop discounts.
- Added the relic collection viewer (G) and relic counts on map/board; shops display relic names and icon letters.
- Elite and boss victories grant a random unowned relic.
- Tests verify relic metadata, scoring effects, Spare Hand, and Second Wind. Game, tests, and simulator compile and launch checks pass.
- Follow-up: relic viewer is also available on the map, and event damage now routes through relic-aware damage handling.

## M8 — Stack, Phantom and Levitate

- Board tiles now hold up to three distinct piece cells through Stack and Phantom capacity rules; every occupant retains its own cell and piece effects.
- Levitate allows a piece to extend one cell beyond an edge when at least one piece cell remains on the board. The outside cell is stored and scored but excluded from board rows, columns, and fullness.
- Shared occupants can be removed independently, and shared tiles display their cell count. Rotation and flipping preserve per-cell effects.
- Added tests for Stack, Phantom, three-cell capacity, independent removal, offboard scoring, and Levitate placement limits.
- Game, tests, and simulator compile; test suite passes and game launch check succeeds.

## M9 — Presentation, menus and saves

- Added main menu, pause, settings (master volume, fullscreen, animation speed), win/loss summary, and ascension selection.
- Added grayscale styling, larger enemy cards, optional point-filtered ssets/enemies/<id>.png art, and a letter placeholder when art is absent.
- End-turn scoring now counts cell chips in scan order; click or Enter skips the animation.
- Continue saves and restores the map node entry, deck, map, fight pools, upgrades, relics, resources, ascension, and exact RNG state.
- Added ascensions 1–8 with one added rule per level. Tests cover save round-trip and exact RNG restore. Game compiles and launches; tests pass.

## M10 — Balance

- Tuned enemy data and early hard fight pools using the simulator; no simulator or combat code was changed.
- Final 100-seed run: 22% full-run wins and 5.42 turns per fight. Act 1 normal pools average about 3 turns with 100% wins in 100-sample checks; act 1 bosses win at 61%.
- Added BALANCE.md with before/after results, item assessment, changes, and simulator limits.
