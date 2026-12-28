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
