# Scorecard

All matches: both engines use the same word list and leave values, one thread each, every deal played twice with seats swapped. The margin is a 95% interval.

| Version | Opponent | Time per move | Games | Win rate |
| --- | --- | --- | --- | --- |
| v1 | Best static move (perfect vocabulary, trained leaves) | 0.6 s | 514 | 60.6% ± 4.2 |
| v1 | Highest-scoring move (perfect vocabulary) | 0.6 s | 166 | 72.9% ± 6.8 |
| v1 | Macondo, `go auto`, 40 candidates | 1.5 s | 94 | 51.6% ± 10.1 |
