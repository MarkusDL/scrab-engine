# Scorecard

How to read this: every deal is played twice with seats swapped. The margin is a 95% interval. Both engines get the same word list and the same leave values, run on the same machine (2 vCPU Xeon at 2.1 GHz), and use one thread each. "Time used" is the measured average per move, since both engines may stop early.

## Against Macondo

Macondo is built from its public source (Zig engine, December 2026) with its word map enabled, a 256 MB endgame table and its elite-bot mode `go auto`: rack inference, a simulation 5 moves deep with best-arm stopping at 99%, an exact pre-endgame with one tile in the bag, and an exact endgame.

| Our version | Macondo settings | Limit per move (ours / theirs) | Time used (ours / theirs) | Games | Our win rate | Average margin |
| --- | --- | --- | --- | --- | --- | --- |
| v1 | `go auto`, 40 candidates | 1.5 s / 1.5 s | 1.05 s / 1.36 s | 94 | 51.6% ± 10.1 | +3.6 |
| v2 | `go auto`, 40 candidates | 1.5 s / 1.5 s | 1.07 s / 1.37 s | 54 | 59.3% ± 13.1 | +29.7 |
| *v2 shown Macondo's real tiles (cheating, to find the ceiling)* | `go auto`, 40 candidates | 1.5 s / 1.5 s | 0.91 s / 1.38 s | 54 | *79.6% ± 10.7* | *+87.1* |
| v3 | `go auto`, all defaults (up to 100 candidates, 1000 mini-simulation inference) | 5 s / 5 s | 3.17 s / 4.29 s | 78 | 60.9% ± 10.8 | +16.0 |
| v4 | `go auto`, all defaults | 5 s / 5 s | 3.14 s / 4.19 s | 78 | 54.5% ± 11.1 | +17.7 |
| v5 | `go auto`, all defaults | 5 s / 5 s | 3.38 s / 4.42 s | 196 | 57.4% ± 5.9 (luck-corrected 57.6% ± 5.3) | +22.8 (corrected +24.4 ± 9.7) |
| v6 | `go auto`, all defaults | 5 s / 5 s | 2.94 s / 4.17 s | 228 | 52.6% ± 5.6 (luck-corrected 52.1% ± 4.9) | +14.5 (corrected +12.4 ± 8.1) |
| v7 (corrected word list for both) | `go auto`, all defaults | 5 s / 5 s | not recorded, match stopped early | 88 | 55.1% ± 10.3 (luck-corrected 51.6% ± 7.5) | +10.6 (corrected +2.8 ± 13.6) |
| **v3 to v7 together** | `go auto`, all defaults | 5 s / 5 s | about 3.2 s / 4.3 s | 668 | **55.5% ± 3.3** | |

v3 to v7 are not distinguishable on this many games. v6 scored lower than v5, so its changes were checked one by one on the same positions: reading a strong player as slightly weaker costs nothing (+0.02% ± 0.11, 513 positions), Macondo was never treated as weak, and the new depth weighting makes no measurable difference (-0.06% ± 0.13, 119 positions). At these settings the chance that this engine is the stronger one is about 99.9%.

### Same positions, both engines

Both engines choose a move in the same position without being told the previous play, so this leaves out tile inference. Where they differ, both moves are played out thousands of times against sampled racks. The number is the win chance our move is worth above theirs, per move.

| Limit per move (ours / theirs) | Time used | Positions | Moves that differ | Our advantage per move |
| --- | --- | --- | --- | --- |
| 5 s / 5 s | 3.4 s / 4.9 s | 344 | 42% | **+0.50% ± 0.17** |
| 20 s / 20 s | 10.1 s / 8.4 s | 102 | 25% | +0.14% ± 0.32 |
| 20 s / 20 s, with v7 positions added | 11.0 s / 11.3 s | 305 | 26% | +0.10% ± 0.16 |

At 20 s there is no clear difference in move choice, so the lead measured at 5 s should not be assumed at longer times. No full match at 20 s or more has been played yet. The play-outs use our own simple player, which could favour our way of choosing.

The goal is 75%. The cheating run suggests that is close to what is possible even with full sight of the opponent's tiles, so it is probably out of reach for a fair engine in single games.

Not tested yet: Macondo with several threads or its default 180 s limit, and its neural-network bot (its model file is not in the public repository).

## Against Quackle

Quackle's library, "Championship Player" at its standard 66 s setting, one thread, its own tournament (Collins) leave values and strategy files, on our word list. It stops well before its limit. When we exchange, it is told only that no word was played.

| Our version | Limit per move (ours / theirs) | Time used (ours / theirs) | Games | Our win rate | Average margin |
| --- | --- | --- | --- | --- | --- |
| v4 | 5 s / 66 s | 3.35 s / 7.77 s | 46 | 71.7% ± 13.0 | +73.3 |

## Against simpler players

| Our version | Opponent | Limit per move | Games | Our win rate |
| --- | --- | --- | --- | --- |
| v1 | Best static move (perfect vocabulary, trained leaves) | 0.6 s | 514 | 60.6% ± 4.2 |
| v1 | Highest-scoring move (perfect vocabulary) | 0.6 s | 166 | 72.9% ± 6.8 |
| v4 | Knows every word but overlooks 60% of its plays, then takes the best it saw | 0.6 s | 52 | 78.8% ± 11.1 |
| v4 | Same, overlooking 90% | 0.6 s | 50 | 96.0% ± 5.4 |

## Tile inference

Average information about the tiles the opponent kept, in bits (0 = knows nothing beyond the unseen tiles).

| Opponent | v1 | v2 |
| --- | --- | --- |
| Search engine | 1.20 | 1.95 |
| Best static move | 1.39 | 2.36 |
| Small errors | 1.15 | 1.20 |
| Misses 60% of plays | 0.38 | 1.50 |
| Weak, erratic | -0.49 | 0.02 |

Measured on 691 recorded Macondo turns (1.2 s per move), every variant on the same positions:

| Model | Bits |
| --- | --- |
| v1: gap to the best play | 0.85 |
| v2: compared with every alternative, fixed skill per player | 0.79 |
| v4: skill varies from turn to turn | 0.91 |
| v4: also counts what a play concedes | 0.93 |

## Speed

| | v1 | v3 |
| --- | --- | --- |
| Two-ply simulations per second, one thread, busy machine | 4,840 | 9,040 |

## Versions

- **v1** simulation with trained leaves, win model, simple inference, endgame solver
- **v2** inference from plays not made, tiles kept, earlier turns and learned skill; progressive depth; anagram-based best-play finder
- **v3** cached row geometry and tighter bounds (1.9x faster), frontier pruning in endgames
- **v4** inference tuned on real Macondo games, concession-aware; late-game levels keep earlier evidence; random seeding fixed
- **v5** faster complete move listing in endgames (66% of endings solved within 2 s, was 59%, same endings)

## Ideas tested and rejected

Played as fast games between two versions of the simple player, so the intervals are tight.

| Idea | Games | Win rate against the current version |
| --- | --- | --- |
| Tile values retrained on 4x more data | 58,778 | 50.0% ± 0.4 |
| Positional term (opened triple-word lanes, covered bonus squares, 24 features) | 22,516 | 50.6% ± 0.7 |
| Learned value of leaving 1 to 4 tiles in the bag | 44,838 | 50.3% ± 0.5 |
| Quackle's published bag-timing table | 43,114 | 49.4% ± 0.5 |

Search settings, compared on the same positions (win chance per move against the current version):

| Idea | Positions | Result |
| --- | --- | --- |
| Quicker pruning with 3 to 7 tiles in the bag | 439 | -0.43% ± 0.24, worse |
| Slower pruning with 1 to 7 tiles in the bag | 404 | -0.07% ± 0.28, no effect |
| Slower pruning in the midgame | 134 | +0.01% ± 0.09, no effect |

## Luck correction

From v5 on, matches also record how lucky every draw was: the drawn rack is compared with 14 redraws from the same bag, each judged by its best play and by ten short playouts. The expected value of that difference is zero, so subtracting it cannot favour either side. It reduces the variance of the win rate about 2.4 times and of the margin about 2.9 times. See `Luck` in `tools/match.cpp` and `tools/stat.py`.

## Version 6

- **Player classes.** Ten classes from strong engine to beginner, each a mix of 16 decision styles fitted on recorded games. The class is identified from the plays, including the ones not made, and carried from game to game.
- **Skill used in the lookahead.** Simulated replies come at the opponent's level, and the points they are likely to give up later count beyond the last simulated move.
- **Depth.** Levels of 2 moves, 4 moves, 10 moves and the end of the game, combined by precision.
- **Threads.** The native engine uses any number of cores for inference, simulation and endgames (1.75x the simulations on 2 cores).

### Tile inference by player type (bits, games not used for the fit)

| Opponent | Single style mix (v5) | Fitted class |
| --- | --- | --- |
| Chases points | 0.04 | 1.40 |
| Casual player, limited vocabulary | -0.16 | 0.27 |
| Overlooks 90% of plays | 0.23 | 0.69 |
| Beginner | -0.61 | 0.44 |
| Expert human stand-in | 1.38 | 1.33 |
| Macondo | 0.81 | 0.80 |

These are single turns with the class known. In live play the class has to be recognised first, so early turns do less well.

### What each idea is worth (win chance per move, same positions)

| Idea | Positions | Result |
| --- | --- | --- |
| Weaker simulated replies against a casual player | 164 | -0.02% ± 0.10, nothing |
| The same, plus points given up beyond the lookahead | 325 | +0.09% ± 0.09 (+0.19% ± 0.16 when behind) |
| Cost of taking a perfect player for one who misses 40% | 214 | -0.03% ± 0.06, nothing |
| 10 moves and end of game, first version, against 4 moves (10 s) | 410 | -0.07% ± 0.05, worse |
| 10 moves and end of game, weighted by precision (10 s) | 438 | +0.02% ± 0.04, no difference |

### Against stand-ins for human players

Fixed random vocabularies (longer words less known), words also overlooked, a preference for points over good leaves. These are models, not real people. Our limit was 0.6 s per move.

| Stand-in | Games | Our win rate | Average margin |
| --- | --- | --- | --- |
| Expert | 46 | 73.9% ± 12.1 | +49 |
| Club player | 44 | 90.9% ± 8.2 | +129 |
| Casual player | 40 | 97.5% ± 4.9 | +165 |
| Beginner | 34 | 100% (34 of 34) | +273 |

## Version 7

- **Word list.** Checked against Collins Scrabble Words 2024 (280,887 words). The old list missed 11,714 of them, including OK, EW, ZE, ZEN and VAX, and had 697 that are not valid. The new one has 270,476 words, none invalid, and every two- and three-letter word. 10,411 longer words are still missing. Leave values and win table were retrained on it (+0.21 points a game ± 0.16, 190,713 pairs of fast games).
- **Rack estimation.** Twelve player classes built from 35 decision styles, using score, value, points conceded, and how familiar a word is. Fitted on Macondo, on stand-in players and on 50 player-games by strong people.
- **Swaps.** The estimate now counts every swap of the size it saw, knows that tiles we threw back were not on the opponent's rack, and never looks at which letters were swapped. The best four swaps are always searched when their simple value is within 15 points of the best move.

### Tile inference, old and new (bits, higher is better)

The player has to be recognised from the plays. The styles were fitted on the same recordings, so expect slightly less on new players.

| Player | v6 | v7 |
| --- | --- | --- |
| Strong people, real games | 0.70 | **0.84** |
| Macondo, first set | 0.93 | **1.03** |
| Macondo, second set | 0.78 | 0.79 |
| Regular player, everyday words | 0.82 | **1.05** |
| Occasional player | 0.44 | 0.51 |
| Beginner | 0.43 | 0.45 |
| Limited vocabulary | 1.11 | **1.35** |
| Overlooks 90% of plays | 0.39 | **0.70** |
| Always takes the most points | 1.13 | 1.03 |

Each number has an interval of about ± 0.12 to 0.18. The two versions see the same turns.

### Does it win more? v6 against v7, move by move

Both choose a move with only public information. Where they differ, both moves are played out from the real position.

| Opponent | Games | Win chance gained per game | Points per game |
| --- | --- | --- | --- |
| Macondo, 1.5 s a move | 58 | -0.34% ± 3.45 | -2.26 ± 6.75 |
| Macondo, 0.5 s a move | 131 | -0.7% ± 4.1 | -1.7 ± 5.8 |
| Macondo, last 16 tiles in the bag and fewer | 331 | +0.3% ± 1.6 | +0.4 ± 2.3 |
| Regular player, everyday words | 182 | +1.0% ± 2.2 | -0.4 ± 4.1 |

So the better estimates have not been shown to win more games. Any gain is smaller than these tests can see.

### Swaps and the 50-point bonus

| Check | Result |
| --- | --- |
| Plays scored again by a separate checker, bonus included | 751,524, no errors |
| Legal swaps, tile counts, swap only with 7 or more tiles in the bag | 15,576 positions, no errors |
| Chance given to racks we know are impossible after our own swap | 11.4% before, 0% now |
| Kept tiles guessed after an opponent's swap | 25%, against 20% by chance (95 swaps) |
| Best swap ranked past 8th among swaps | 0 of 312 long searches that chose a swap |
| Best swap ranked past the 40th move, so v6 never looked at it | 17 of 312 |

## How far away is 75%?

Measured on 31 December 2026 on a 2.8 GHz Xeon, both engines rebuilt for it. "Luck-corrected" is the best estimate.

### Against a player that never looks ahead

It knows every word and always takes the best simple value (points plus the value of the tiles kept).

| Engine | Limit per move | Games | Win rate | Luck-corrected | Margin, luck-corrected |
| --- | --- | --- | --- | --- | --- |
| Ours, v7 | 5 s | 74 | 59.5% ± 9.9 | 63.6% ± 9.3 | +24.4 ± 12.1 |
| Ours, v7 | 1.5 s | 192 | 64.6% ± 6.0 | 62.6% ± 4.0 | +16.3 ± 6.5 |
| Macondo, all defaults | 5 s | 104 | 56.7% ± 8.9 | 58.0% ± 6.7 | +9.3 ± 12.4 |
| Macondo, all defaults | 1.5 s | 136 | 39.7% ± 7.8 | 40.6% ± 4.5 | -51.9 ± 11.0 |

Neither engine wins 75% even against this simple player, so 75% against another strong engine is not realistic in single games.

**Macondo needs time.** With all its defaults and only 1.5 s it plays worse than the simple player (`tools/maccheck.cpp`: it gives up 3.3 to 5.1 points of simple value a move, against 1.6 to 2.6 at 5 s). No match in this file used those settings. The older 1.5 s matches used 40 candidates, but may flatter us for the same reason.

### What each kind of improvement could add

Played move by move against Macondo (0.3 s, 40 candidates), judged from the real position.

| Our engine gets | Games | Win chance added per game |
| --- | --- | --- |
| Perfect knowledge of the tiles the opponent kept (the most any inference can reach) | 114 | +1.6% ± 2.8 |
| Sight of the whole rack, freshly drawn tiles included (cheating) | 34 | +27.8% ± 11.0 |
| Ten times more thinking time (0.6 s to 6 s) | 58 | +1.2% ± 4.0 |

Almost all the value of the hidden rack is in tiles just drawn from the bag, which no play can reveal.

### Tried: simulating the opponent's own choice

For each possible rack, simulate the options the opponent had and ask whether it would have chosen the play we saw. On 326 recorded Macondo turns this adds +0.19 ± 0.10 bits to 0.78 (held out). It costs several seconds a move, and perfect knowledge of the same tiles is worth only a point or two, so it was not added. See `tools/simev.cpp`.

### Matches instead of games

At 55.5% a game, the chance of winning a best-of-37 match is 75%. Best of 7 gives 62%, best of 15 gives 67%.
