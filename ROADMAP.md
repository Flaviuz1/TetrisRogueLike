# Roadmap

A plan, not a contract. Change anything once you have played it.

## Build and run

Compile **only `main.cpp`**; it includes the other files. Do not compile `*.cpp`.

```powershell
g++ -std=c++20 main.cpp -o game -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
```

## Done

| File | What is in it |
|---|---|
| `piece.cpp` | shape, rotate, flip, dragging, drawing |
| `board.cpp` | grid: place, remove, overlap check, sizes 4 to 7 |
| `game.cpp` | the current run: deck, addons, board |
| `scene.cpp` | scene stack and buttons |
| `board_scene.cpp` | hand, board, lab drop zone |
| `lab_scene.cpp` | attaching addons, also the "random lab" version |
| `decks.h` | classic deck, funky deck, test addons |

## What similar games teach

- **Balatro** ([overview](https://en.wikipedia.org/wiki/Balatro)): score is chips x mult. A run is a ladder of antes, each with a small, big and boss blind. Bosses add a rule, the shop sells the things that change scoring, and you can skip a blind for a reward.
- **Drop Duchy** ([overview](https://en.wikipedia.org/wiki/Drop_Duchy), [review](https://monstervine.com/2025/05/drop-duchy-review/)): Tetris-style placement plus deckbuilding, three acts with bosses, upgrades along a route. Liked for the combination and chained combos. Criticised for unclear explanations, too many systems, difficulty spikes and bad draws.
- **Slay the Spire** ([how they balanced it](https://gamedeveloper.com/design/how-i-slay-the-spire-i-s-devs-use-data-to-balance-their-roguelike-deck-builder)): they logged what was offered, picked and present in winning runs, and combined that with player feedback.
- **Polyomino** ([Steam](https://store.steampowered.com/app/4167650/Polyomino/)): a falling-block roguelike already on Steam. Your angle is different: no falling, a small board, and arranging at your own pace.

My conclusions from these: keep one scoring rule that fits on screen, show the score breakdown before the player commits, and add one system at a time.

## Still to build, in order

### 1. A playable round (do this before anything else)
- [ ] **Draw pile and hand.** `Deck` becomes draw pile, hand and discard. Draw up to 4. (able to improve this as the game progresses)
- [ ] **End turn button** in `BoardScene`.
- [ ] **Scoring** in `scoring.cpp`, a pure function with no drawing: `Score scoreBoard(const Board&, const std::vector<Piece>&)`.
  - Starting rule to test: chips = 10 per filled square. Mult = 1, +1 per full row or column, +3 if the board is full. (balancing up for changes)
  - Scoring also starts as following: from the top left to the right bottom, when it finds a piece it uses a dfs algorithm to score all of the pieces from the respective piece, then continues the search, skipping over already counted cells.
- [ ] **Live preview**: show chips x mult while arranging.
- [ ] **Round limits**: a target score, a number of turns and a few discards. Without a turn limit nothing is at stake.
- [ ] Win and lose screens (two small scenes).

Then play it. If arranging is not fun with no upgrades, change this part first.

### 2. A run
- [ ] A procedurally generated map with pathways to choose from, enemies drawn from a limited enemypool.            |
- [ ] A boss at the end of each path - much alike to 'Slay the spire' - paths also reach the same point at the end. | - for these 2 see #4
- [ ] Board grows after each boss (`board.size++`).
- [ ] Money, and a `ShopScene`: buy pieces, addons, upgrades; remove a piece.
- [ ] Reward choice after a round, either: 
* Pick a full piece of 3 (these pieces - based on rarities - may have piece buffs or combo opportunities)
* Pick an addon of 3 (same as before all of those cells may have buffs or combo opportunities)
* Pick one board buff of 3 (see previous 2)
* Harder fights also reward a relic (DO NOT INTRODUCE YET)

### 3. Upgrades and combos (- functionality I will explain after the first 2 work perfectly, before that simply have all mods as None)
- [ ] `SquareMod` 
- [ ] `PieceMod`
- [ ] **Relics** (your version of jokers), limited slots. These will likely give the most variety for the effort.
- [ ] Combos from neighbours: collect adjacent piece ids, then check conditions such as "two pieces of 5+ squares touch".
- [ ] Removing squares in the lab (the piece must stay in one part; check with a flood fill).

Apply effects in a fixed order: squares, pieces, combos, relics, boss.

### 4. Path and events
- [ ] `MapScene` with a branching path: round, shop, lab, random event, boss.
- [ ] The lab already works as a node: `scenes.push(std::make_unique<LabScene>(game));`
- [ ] Events as data: a text and two or three choices.

### 5. Boss debuffs
Start with rules that are a few lines each: blocked squares, no rotating, one colour scores nothing, smaller hand, pieces cannot be moved once placed.

### 6. Balance and replay
- [ ] One seeded random generator (`std::mt19937`) for the whole run, so a bug can be replayed. Do this early, with the draw pile.
- [ ] Log each run to a text file: offered, picked, round reached.
- [ ] Ascension levels: one extra rule per level.
- [ ] Save and load, unlockable decks, cards, relics - based on quests or achievements

### 7. Polish
- [ ] Preview of where a piece will land, red if it cannot.
- [ ] Sounds, score counting up, screen shake.
- [ ] Menu and settings.

## Open questions
1. Do pieces stay on the board between turns, or does each turn start empty? - empty, decks start with 8 pieces and may increase (base draw is 4), then drawing with an empty deck is randomized

2. Do used pieces go to a discard pile, or return to the deck? - discard, when draw pile empties at any point the dicarded pieces are reshufuled into it

3. Is flipping free, or something you unlock? - free, just as rotating
