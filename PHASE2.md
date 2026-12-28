# Phase 2: the map and enemy moves

Combat (phase 1, step 3) works. This replaces phase 1, step 4.
No money, shop items, events, relics or rewards yet.
Do part 1, stop, then part 2.

# Part 1: the map

## A. Generation (`map.cpp`, no drawing code)
Like Slay the Spire: routes split, run side by side and sometimes rejoin.
- 7 columns, 12 floors, then 1 boss node above them.
- Walk 6 paths from floor 1 to floor 12. Each step goes to column -1, 0 or +1.
  The first two paths start in different columns.
- Paths that reach the same node share it (that is how they merge and split).
  Edges must never cross.
- Keep only nodes that a path visits. All floor 12 nodes link to the boss.
- Only three floors are fixed: floor 1 = Fight, floor 12 = Rest (campfire),
  then the boss. Everything else is random.
- Weights: Fight 55, Event 20, Shop 10, Rest 10, Lab 5.
- No Shop, Rest or Lab directly after the same type on a path, and no Rest
  on floor 11.
- The whole map has at least 2 Shops, 2 Labs and 2 random Rests. If not,
  turn random Fight nodes into the missing type.
- Use `game.rng`. All numbers are named constants. The map lives in `Game`.

## B. Scene (`map_scene.cpp`)
- The bottom scene, right of the side panel. Floor 1 at the bottom.
- Lines between linked nodes, a small random offset per node so it doesn't
  look like a grid, a letter or word per type, and a legend.
- Only nodes linked to the current one are clickable; mark the visited route.
- Fight and Boss push the board scene; winning returns to the map.
- Lab pushes the lab scene (stop showing it when fighting). Shop and Event: "Coming soon" and Continue.
- Rest: heal 30% of 5000, capped at 5000.
- Lose: new run. Beat the boss: "Run won", then new run.

## C. Changes to existing code
- `BoardScene` must not call `newRun`. Each fight gathers all pieces,
  reshuffles and draws. HP and lab upgrades carry over.
- The lab from the map offers every piece (draw pile, hand, discard), and
  applying an upgrade must find the piece in any of the three.
- Keep the testing shortcuts.
- When fighting enemies layout the pieces in hand right underneath the board, not below and to the left, but down the middle.

# Part 2: enemy moves

## D. Data (`data/enemies.json`)
Read it with nlohmann/json (one third-party file, `json.hpp`, never edited).

```json
{
  "enemies": {
    "grunt": {
      "hp": 1000, "start": [0, 1],
      "moves": [
        { "name": "Hit",    "effects": [ { "type": "attack", "amount": 400 } ] },
        { "name": "Harden", "effects": [ { "type": "block",  "amount": 300 } ] },
        { "name": "Rubble", "effects": [ { "type": "attack", "amount": 200 },
                                         { "type": "block_squares", "amount": 1 } ] }
      ]
    }
  },
  "fights": {
    "easy": [ ["grunt", "grunt"] ],
    "hard": [], "boss": []
  }
}
```

- An `EnemyMove` is a name plus a list of effects.
- `start` lists allowed first moves. Pick one at random when the fight
  begins, then follow `moves` in order and loop back to index 0.
- Unknown types or enemy names must give a clear error at startup.

## E. Effect types - for enemies
| type | does |
|---|---|
| `attack` | damage to the player |
| `block` | absorbs that much damage on this enemy until its next move, 'target': self or all |
| `buff` | +amount attack, `target`: self or all, lasts the fight |
| `heal` | restores HP, `target`: self or all |
| `draw_less` | player draws `amount` fewer next turn |
| `no_rotate` | no rotating or flipping next turn |
| debuff squares | `amount` random squares will become debuffed for the next turn - this effect will be picked from the board tile negative effects list |
| `summon` | adds enemy `name`, at most 3 enemies alive |

## F. Turn order
1. Each living enemy shows its next move (icon or text, with numbers).
2. The player arranges and presses End turn.
3. Score blocks the shown attacks; leftover damage goes to enemies (existing
   rule). Block absorbs before HP.
4. Enemies still alive apply their other effects. A killed enemy's attack
   still counts, but its other effects don't happen.
5. A summoned enemy first acts on the following turn.

Blocked squares need their own storage in `Board` so `clear()` keeps them.
A row or column with one cannot be full, and neither can the board.

## G. Fight pools
- The first 3 fights of a run come from `easy`, later ones from `hard`.
- A fight is picked when its node is entered and removed for the rest of the
  run. Only if a pool runs empty, refill it.
- Make at least 4 easy, 8 hard and 1 boss fight, using at least 6 different
  enemies and every effect type.