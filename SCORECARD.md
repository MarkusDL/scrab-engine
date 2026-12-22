# Scorecard

How to read this: every deal is played twice with seats swapped. The margin is a 95% interval. Both engines get the same word list and the same leave values, run on the same machine (2 vCPU Xeon at 2.1 GHz), and use one thread each. "Time used" is the measured average per move, since both engines may stop early.

## Against Macondo

Macondo is built from its public source (Zig engine, December 2026) with its word map enabled, a 256 MB endgame table and its elite-bot mode `go auto`: rack inference, a simulation 5 moves deep with best-arm stopping at 99%, an exact pre-endgame with one tile in the bag, and an exact endgame.

| Our version | Macondo settings | Limit per move (ours / theirs) | Time used (ours / theirs) | Games | Our win rate | Average margin |
| --- | --- | --- | --- | --- | --- | --- |
| v1 | `go auto`, 40 candidates | 1.5 s / 1.5 s | 1.05 s / 1.36 s | 94 | 51.6% ± 10.1 | +3.6 |
| v2 | `go auto`, 40 candidates | 1.5 s / 1.5 s | 1.07 s / 1.37 s | 54 | 59.3% ± 13.1 | +29.7 |
| *v2 shown Macondo's real tiles (cheating, to find the ceiling)* | `go auto`, 40 candidates | 1.5 s / 1.5 s | 0.91 s / 1.38 s | 54 | *79.6% ± 10.7* | *+87.1* |
| v3 | `go auto`, all defaults (up to 100 candidates, 1000 mini-simulation inference) | 5 s / 5 s | 3.02 s / 4.27 s | 77 | 60.4% ± 10.9 | +14.6 |

## Against simpler players

| Our version | Opponent | Limit per move | Games | Our win rate |
| --- | --- | --- | --- | --- |
| v1 | Best static move (perfect vocabulary, trained leaves) | 0.6 s | 514 | 60.6% ± 4.2 |
| v1 | Highest-scoring move (perfect vocabulary) | 0.6 s | 166 | 72.9% ± 6.8 |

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
