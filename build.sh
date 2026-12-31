#!/bin/sh
# Needs g++ and, for the browser build, `pip install ziglang`.
set -e
mkdir -p build
for t in train win match t1 egtest cal regret2 sp simb egb infer idata ieval late duel posdata versus idata2 evdump thr swaptest swapcap choice; do g++ -O3 -march=native -w -fpermissive -std=c++17 tools/$t.cpp -o build/$t -lpthread; done
python3 -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -O3 -mcpu=generic+simd128+bulk_memory+sign_ext -fno-exceptions -fno-rtti -w -std=c++17 src/wasm.cpp -o build/engine.wasm -Wl,-z,stack-size=4194304 -s
python3 tools/pack.py data/leaves.bin data/win.bin
