# scrab-engine

A crossword tile game engine: move generation, simulation, opponent-rack inference, exact endgames, and a page to play it in the browser.

## Layout

- `src/engine.hpp` dictionary index, board, scoring, best-play finder
- `src/search.hpp` win model, simulation, rack inference, endgame solver, search controller
- `src/wasm.cpp` browser bindings
- `web/` the playable page (serve the folder with any web server)
- `tools/` training, tests and match programs
- `data/` word list (public Letterpress list), trained leave values, win table

## Build and test

    ./build.sh
    build/t1 data/words.txt data/leaves.bin        # generator checked against brute force
    build/egtest data/words.txt data/leaves.bin    # endgame solver checked against exhaustive search
    build/match data/words.txt data/leaves.bin data/win.bin <seed> <seconds> full,1500,-1 static,0

See `SCORECARD.md` for measured strength.
