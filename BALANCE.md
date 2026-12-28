# Balance pass (M10)

## Results

| Measure | Before | Final |
|---|---:|---:|
| Full-run win rate, 100 seeds | 0% | 22% |
| Turns per fight, full-run simulator | 14.41 | 5.42 |
| Act 1 easy normal win rate / turns | 56% / 16.14* | 100% / 3.15 |
| Act 1 hard normal win rate / turns | — | 100% / 3.05 |
| Act 1 boss win rate / turns | 0% / 7.60 | 61% / 8.02 |

Act 1 samples use 100 seeds per pool. The initial act 1 normal sample was the randomly selected easy pool; its long average came from the original high enemy HP and attack values. The final full-run output also reported `hp_lost_per_act=1254.19`; the simulator currently divides total run HP loss by runs, so this is cumulative HP lost per run despite the label.

## What changed

- Lowered enemy HP and attack values across the four acts, with lighter normal pools and separate elite and boss tuning.
- Reduced act 1 hard fight groups from three enemies to two. The eight hard fight entries remain distinct.
- Lowered summon HP and damage so an elite's additional enemy does not undo the lower act 1 fight pacing.
- Kept act 1 boss pressure higher than normal fights to land near the 60% boss target.

## Item read

The simulator does not buy rewards, shop, or select item offers, so item strength is a rules-based assessment rather than a measured simulator result.

- **Strongest:** Second Wind prevents one lethal hit; Spare Hand consistently gives one extra piece each turn; Mirror adds chips to every cell after a flip.
- **Weakest in this bot's route:** Coupon and Merchant Map only help with shops, which the bot skips. Thick Skin is situational because it only counters Thorns.

## Limits

The final 22% is a 100-seed sample with the existing greedy bot and its fixed route choices. It is not a player win-rate estimate. Act 1 pacing and boss rates meet the requested targets; item offers still need a bot that evaluates rewards before their balance can be measured reliably.
