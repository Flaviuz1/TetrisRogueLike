# Effects spec

Build one step at a time (see the end). Keep every number in a named constant.

## 1. Turn order

1. Start of player turn: draw (No Tax), then apply this turn's Not Here / Not That / tile debuffs.
2. Player places pieces and ends the turn.
3. Score (section 2).
4. Apply statuses triggered by scoring, in this order: Cleanse, other debuffs, Sponge last.
5. Score blocks the combined enemy attack. The leftover is damage; player chooses split or focus. Vulnerable is applied to each enemy's share, then Block absorbs, then HP.
6. Living enemies act. Piercing attacks cannot be blocked and ignore the combined total.
7. Status amounts tick down by 1, except those applied during step 6 of this same turn.
8. If turn 75 ended and any enemy is alive, the player loses (Crippling Doom).

## 2. Scoring order

cell chips -> piece bonuses -> tile bonuses -> add mult -> multiply -> Weak/Vulnerable

- Cell chips are the existing (base + per step * depth), then cell effects.
- A piece's bonuses affect only the chips of its own cells, even inside a group shared with other pieces.
- A cell holds at most one cell effect, a piece at most one piece effect, a tile at most one effect.
- Round fractions to the nearest whole number, halves up.

## 3. Statuses

"D" statuses have an amount that ticks down by 1 per turn; applying again adds to the amount.
Their strength does not grow with the amount. Others are on/off.

| Status | Effect |
|---|---|
| Enraged (amount) | damage x (1 + 0.5 * amount), whole fight |
| Block (amount) | absorbs damage before HP, gone after the player's next attack |
| Piercing | the enemy's next attack is unblockable |
| Tricky | next intention is hidden |
| Vulnerable (D) | takes 50% more damage |
| Weak (D) | deals 50% less damage |
| Sponge (D) | cannot receive anything new, good or bad, including Heal and Block. Existing statuses stay and tick normally |
| Sleep | skips its next turn; that move is not lost and will play after sleep dissappears |
| Charmed | like Sleep, but its attack is spread over the OTHER enemies (hits itself if alone) and its heal goes to the player |
| Traitor | when it dies, overkill damage is doubled and spread over the others; lasts until death |
| Cleanse | instant: removes all buffs |

Bosses cannot be put to Sleep or Charmed.

## 4. Enemy moves

- Heal: amount% of the target's max HP, one enemy or all.
- Block: one enemy or all.
- Loving Mother: summons the ally defined for that enemy. Does nothing if 3 enemies are alive.
- Whatever It Takes: self gets 1 Vulnerable, 1 Weak and Piercing.
- Not Here: blocks a random tile next turn (same thing as the Block tile debuff).
- Not That: a random piece in hand cannot be placed next turn; it is discarded normally.
- Maybe Next Time (boss only): all piece, cell and tile effects are off next turn.

## 5. Board tiles

A tile effect triggers when the tile is covered at end of turn.
A tile which already has an effect on it cannot gain another (buffed tiles cannot be debuffed - unless 'Maybe Next Time')

Buffs (permanent):
- Stack: the tile can hold 2 cells from different pieces.
- Buff: the covering piece's chips are doubled.
- Claustrophobic: never on an edge tile. If all 4 orthogonal neighbours are filled: +2 mult if this tile is filled, +5 if it is empty. (Triggers even when empty.)
- Excel: extra mult on top of the normal line bonus: +1 if only this row or only this column is full, +3 if both.
- Hold'em: if covered and at least 2 pieces are unplaced at end turn, keep them; still draw the normal number.
- Big Boy: +1 mult for every 4 cells of the covering piece.
- Mad: 3 Vulnerable to a random enemy.
- Bath: 1 Sponge to all enemies.
- Hard Work: 2 Weak to a random enemy.

Debuffs (one turn unless stated):
- Block: cannot be used.
- Debuff: covering piece scores 50% chips.
- Massive Debuff: covering piece scores 0 chips; its effects still trigger.
- Cancel: the effect of the piece cell on this tile does not trigger.
- Thorns: if filled, player takes 20 damage.

## 6. Piece cell effects

Stay on their square through rotate and flip.

- Levitate: may sit 1 tile outside the board. At least one cell of the piece must be inside. It scores but does not count for rows, columns or a full board.
- Phantom: its tile can also hold 1 cell of another piece. Stack + Phantom = up to 3.
- Strong: double chips.
- Team Player: scores 0; orthogonally adjacent cells of the SAME piece score double.
- Couple: applied to 2 adjacent cells together, counts as one couple. With n couples on the board: +(n*(n-1)) mult.
- Charisma: 10% to Charm a random enemy.
- Bleeding Edge: 1 Vulnerable to all enemies.
- Sleeping Pills: 50% to Sleep a random enemy.
- Pack Of 6: Cleanse all enemies.

"Random enemy" means a living one, chosen with game.rng.

Shared tiles (Stack/Phantom): every cell there scores, all at the same depth; the tile counts once for rows, columns and full board.

## 7. Piece effects

- Magic Family: if every cell has an effect, their numbers are doubled. Yes/no effects are unchanged. Couple is unchanged.
- United: the piece's chips +25%.
- Lazy Genius: the piece scores 0 chips; its cells' numbers effects are x1.5.
- Wordle: only for a straight 5-long piece lying horizontally. Each time it scores, each cell rolls: 70% nothing, 25% +3 chips, 5% +1 mult.
- No Tax: when drawn, draw one more.
- Vodka: Cleanse a random enemy.
- Bribe: Traitor on a random enemy.

## 8. Build order

Each step must compile, play, and include a temporary debug key or panel to put its effects on things, since rewards and shops do not exist yet.

1. Status system, turn order, enemy moves, icons with amounts on enemies, Crippling Doom.
2. Cell effects and piece effects (without Levitate and Phantom), new scoring order, a visible marker on each effect.
3. Board tile buffs (without Stack) and debuffs.
4. Stack, Phantom, Levitate: tiles hold up to 3 cells; update placing, dragging and scoring.