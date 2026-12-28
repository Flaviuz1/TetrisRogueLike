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
