# Phase 1: what's left

Already done and working: draw pile, hand, discard, seeded shuffle
(`game.cpp`) and scoring (`scoring.cpp`, `calculateScore`). Reuse them.

All mods stay `None`. No relics, map, shop or rewards yet.

## Screen layout (1920x1080, placeholders only, no art)

| Zone | x | y | Holds |
|---|---|---|---|
| Side panel | 0-400 | 0-1080 | HP, live chips x mult, draw/discard counts, End turn button |
| Enemies | 400-1920 | 0-320 | a box per enemy with HP and damage (later: big heads) |
| Board | 400-1920 | 320-820 | centred at x 1160, y 570; square size 70, so 7x7 fits |
| Hand | 400-1920 | 820-1080 | the drawn pieces |

- Keep these numbers as named constants in one new file, `layout.cpp`.
- Money and settings will go in the side panel later.
- Keep the `L` key lab and drag-to-lab zone for testing; put the zone at the
  right edge of the board area.

## 3. Combat (rules in their own file, no drawing code)
- Player has 5000 HP, kept between fights, reset on a new run.
- Each enemy has HP and damage, visible BEFORE the player arranges.
- "End turn" (button and Enter):
  1. `incoming` = total damage of enemies alive at the start of the turn
  2. `hp -= max(0, incoming - score)`
  3. `attack = max(0, score - incoming)`
  4. If HP is 0, the fight is lost.
  5. If `attack > 0`, the player picks: click one enemy, or "Split equally".
     Damage beyond what kills an enemy carries to the others.
  6. Then `game.endTurn()` (discard, empty board, draw).
- Take the score before the board is cleared. Block other input while picking.
- Win when all enemies are dead. One small scene each for win and lose, with a
  button to continue.

## 4. Test fights (keep as data)

| Fight | Enemies | HP each | Damage each |
|---|---|---|---|
| 1 | 2 | 1000 | 400 |
| 2 | 3 | 800 | 350 |
| Boss | 1 | 6000 | 1500 |

- Winning goes to the next fight; after the boss, show "Run won".
- Each fight starts with the full deck reshuffled. Lab upgrades are kept.
- Leave room in the enemy struct for buffs and debuffs.