# Decisions

## M1

Permanent tile upgrades are stored by grid coordinate. When a tile reward or lab action grants one, the player clicks an unoccupied tile; each fight reapplies the upgrade at that coordinate. This avoids random relocation and collision loss.
## M3

Enemy data uses `act1` through `act4` pool keys. Every move is a named list of effects. Effect targets currently accept `self` or `all`; summoning points at a named enemy id and may override its HP and attack strength. Pools refill only after they run out, preserving no-repeat selection until then.
## M4

Elite wins currently grant the placeholder id `elite_memento`, tracked by the run as a relic token. M7 will replace this temporary reward with the data-driven relic collection and hooked effects.
## M5

Reward offers are sampled uniformly from the non-relic item definitions; rarity affects price and display data but does not weight the offer roll yet. Effect rewards are applied immediately to a player-selected target. Effects acquired as inventory items (such as shop purchases) can be spent in the lab. Couple automatically assigns the chosen cell and one adjacent empty cell as its pair.
## M6

A shop samples only items the player can currently afford; after any purchase, newly unaffordable offers disappear. Reroll costs $10 once per visit. Rest removal is free and does not increase the shop's removal price. Event effect items enter owned inventory so the player can apply them in the lab.
## M7

Relic IDs are unique per run; duplicate grants are ignored. Relic values and descriptions come from `data/relics.json`, while shop prices are mirrored in `data/items.json` and checked at startup. Elite/boss relic rewards sample uniformly from unowned relics. The final boss relic is granted before the current run-reset flow; M9's run summary will preserve the completed run view.

## M8

Stack and Phantom each add one slot of capacity; together they permit three cells. Levitate is limited to one coordinate beyond any board edge, requires at least one inboard cell, and cannot overlap another offboard cell. An offboard cell contributes normal cell scoring and connectivity depth, but not board occupancy, row, column, corner, or full-board checks.

## M9

Ascension rules are cumulative: A1 enemies gain 10% HP; A2 enemies gain 10% base damage; A3 starts at 900 HP (then 100 less per level through A8, with a 400 HP floor); A4 draws one fewer piece per turn; A5 enemies start with 100 Block; A6 shop prices rise 25%; A7 normal fights move to the hard pool after the first fight; A8 enemies start Enraged. A save is written immediately after selecting a map node and before the node scene begins, so Continue replays that node from its exact RNG state. Enemy art is loaded from assets/enemies/<enemy id>.png; absent art uses a letter placeholder. Volume controls Raylib's master volume; animation speed affects hand movement and score timing.

## M10

Enemy HP, attack, heal, block, summon values, and act 1 hard pool composition are tuned in data/enemies.json; combat and simulator code were left unchanged. Item strength notes in BALANCE.md are rules-based because the existing greedy bot skips purchases and rewards. The reported hp_lost_per_act field is cumulative run HP loss divided by runs, not a per-act average.
