# Decisions

## M1

Permanent tile upgrades are stored by grid coordinate. When a tile reward or lab action grants one, the player clicks an unoccupied tile; each fight reapplies the upgrade at that coordinate. This avoids random relocation and collision loss.
## M3

Enemy data uses `act1` through `act4` pool keys. Every move is a named list of effects. Effect targets currently accept `self` or `all`; summoning points at a named enemy id and may override its HP and attack strength. Pools refill only after they run out, preserving no-repeat selection until then.
