# scrab-engine

A crossword tile game engine: move generation, simulation, opponent-rack inference, exact endgames, and a page to play it in the browser.

## Layout

- `src/engine.hpp` dictionary index, board, scoring, best-play finder
- `src/search.hpp` win model, simulation, rack inference, endgame solver, search controller
- `src/wasm.cpp` browser bindings
- `web/` the playable page (serve the folder with any web server)
- `tools/` training, tests and match programs
- `data/` word list, word familiarity, trained leave values, win table (sources below)

## Build and test

    ./build.sh
    build/t1 data/words.txt data/leaves.bin        # generator checked against brute force
    build/egtest data/words.txt data/leaves.bin    # endgame solver checked against exhaustive search
    build/swaptest data/words.txt data/leaves.bin data/win.bin   # swap rules, and what a swap reveals
    build/match data/words.txt data/leaves.bin data/win.bin <seed> <seconds> full,1500,-1 static,0

## Benchmark against Macondo on your own computer

    ./benchmark.sh 60 8 6     # one minute per move, 8 hours, 6 games side by side

It downloads and builds Macondo, gives both engines the same word list and leave values, and prints the raw and luck-corrected result. It runs on Linux, or on Windows with WSL.

See `SCORECARD.md` for measured strength.

## Word list

`data/words.txt` has 270,476 words: the public Letterpress, ENABLE and YAWL lists merged, every word that Collins Scrabble Words 2024 rejects removed, and all two- and three-letter words complete. It covers 96.3% of the official 280,887. The official list is copyrighted, so it is not included.

To play with the exact official list, convert the file from your own copy of Quackle and keep it on your computer:

    python3 tools/dawg2txt.py <quackle>/data/lexica/csw24.dawg mywords.txt

Load `mywords.txt` in the page under Word list (it is remembered in your browser), or pass it to the native tools instead of `data/words.txt`. The native tools then run without the word-familiarity data.

`data/fam.bin` says how familiar each word is, from 0 to 7, derived from word frequencies in [wordfreq](https://github.com/rspeer/wordfreq) (data under CC BY-SA 4.0, which applies to this file too).
