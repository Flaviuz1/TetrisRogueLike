# Phase 1: one playable fight

Build in this order. Stop after each step so it can be tried.
All mods stay `None`. No relics, map, shop or rewards yet.

## 1. Draw pile, hand, discard
- Starting deck has 8 pieces (add a second T to `CLASSIC_DECK`; give `FUNKY_DECK` its 8 as now).
- Draw 4 each turn (a named variable, it will grow later).
- When a turn ends, the whole hand is discarded and the board is emptied.
- When the draw pile runs out, even mid-draw, shuffle the discards into it.
- One `std::mt19937` with a stored seed for all randomness.
- Rotate and flip are free.

## 2. Scoring (`scoring.cpp`, pure functions)
- Scan the board top-left to bottom-right, row by row. Each unvisited filled
  square starts a group; explore it with **BFS** through edge-adjacent filled
  squares (not DFS, so the distance is always the shortest one).
- A square is worth `10 + 5 * d` chips, where `d` is its number of steps from
  the group's start square. Make 10 and 5 named constants. (the start square is the one where the tl -> br scan reaches, not it's {0,0})
- Mult = 1, +1 per full row, +1 per full column, +3 if the board is full.
- Score = chips * mult.
- Return the visit order and each square's chips, for a counting animation later.
- Show chips x mult live while arranging.

Check these with a small test:

| Board (4x4) | Score |
|---|---|
| empty | 0 |
| one O piece in the top-left | 60 x 1 = 60 |
| top two rows filled | 160 x 3 = 480 |
| whole board filled | 400 x 12 = 4800 |

## 3. Combat
- Player has 5000 HP, kept between fights.
- Each enemy has HP and damage. Show both BEFORE the player arranges.
- "End turn" button:
  1. `incoming` = total damage of living enemies
  2. `hp -= max(0, incoming - score)`
  3. `attack = max(0, score - incoming)`
  4. If `attack > 0`, the player picks: focus one enemy, or split equally.
     Damage beyond what kills an enemy carries to the others.
  5. Discard, empty the board, draw.
- Win when all enemies are dead; lose when HP reaches 0. One small scene for each.

## 4. Test enemies (keep as data, tune by playing)

| Fight | Enemies | HP each | Damage each |
|---|---|---|---|
| 1 | 2 | 1000 | 400 |
| 2 | 3 | 800 | 350 |
| Boss | 1 | 6000 | 1500 |

Enemy buffs and debuffs come later; leave room for them in the enemy struct.

## Balance note
Assuming perfect play on 4x4 with the classic deck (second T included), the best
score for a 4-piece hand ranges from 1280 to 4800, median 1640. Only 10 of the
70 possible hands can fill the board. Real players will score lower.