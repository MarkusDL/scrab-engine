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
| **v3 and v4 together** | `go auto`, all defaults | 5 s / 5 s | 3.2 s / 4.2 s | 156 | **57.7% ± 7.8** | +16.9 |

v3 and v4 are not distinguishable on this many games. The late-game changes in v4 and its inference gain are measured separately.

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

## Luck correction

From v5 on, matches also record how lucky every draw was: the drawn rack is compared with 14 redraws from the same bag, each judged by its best play and by ten short playouts. The expected value of that difference is zero, so subtracting it cannot favour either side. It reduces the variance of the win rate about 2.4 times and of the margin about 2.9 times. See `Luck` in `tools/match.cpp` and `tools/stat.py`.
