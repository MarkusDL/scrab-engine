#!/bin/sh
# Plays this engine against Macondo on your own computer (Linux, or Windows with WSL).
#   ./benchmark.sh [seconds per move] [hours] [matches at once] [macondo seconds per move]
# Example: ./benchmark.sh 60 8 6      one minute per move, 8 hours, 6 games side by side
# Needs git, g++ and python3 with pip. Each game uses one core for both engines, which take turns, and about 700 MB of memory.
set -e
SEC=${1:-60}; HOURS=${2:-8}; JOBS=${3:-$(( $(nproc) > 2 ? $(nproc) - 1 : 1 ))}; MSEC=${4:-$SEC}
cd "$(dirname "$0")"; HERE=$PWD; mkdir -p build results/local
export MACONDO_ROOT="$HERE/build/macondo"
python3 -c "import ziglang" 2>/dev/null || python3 -m pip install --user ziglang==0.17.1 || python3 -m pip install --user --break-system-packages ziglang==0.17.1
if [ ! -d "$MACONDO_ROOT" ]; then git clone https://github.com/domino14/macondo.git "$MACONDO_ROOT"; git -C "$MACONDO_ROOT" checkout -q 1efa05249ac95b582087e420352ef3a3454beaec; fi
if [ ! -x "$MACONDO_ROOT/zigcore/zig-out/bin/macondo-zig" ]; then (cd "$MACONDO_ROOT/zigcore" && python3 -m ziglang build -Doptimize=ReleaseFast); fi
mkdir -p "$MACONDO_ROOT/data/lexica/gaddag"; cp data/INTL.klv2 "$MACONDO_ROOT/data/lexica/gaddag/"
if [ ! -f "$MACONDO_ROOT/data/lexica/INTL.wmp" ]; then
  tr a-z A-Z < data/words.txt > build/INTL.txt
  (printf 'siu\nsetoption name DataPath value %s/data\nlexicon make INTL from %s/build/INTL.txt\nwordmap make INTL\n' "$MACONDO_ROOT" "$HERE"; for i in $(seq 60); do sleep 2; [ -f "$MACONDO_ROOT/data/lexica/INTL.wmp" ] && break; done; sleep 5) | "$MACONDO_ROOT/zigcore/zig-out/bin/macondo-zig" > build/setup.log
fi
g++ -O3 -march=native -w -std=c++17 tools/match.cpp -o build/match -lpthread
STAMP=$(date +%Y%m%d-%H%M%S); OUT=results/local/$STAMP-${SEC}s-vs-${MSEC}s
END=$(awk "BEGIN{print int($HOURS*3600)}"); BASE=$(date +%s)
echo "Playing $JOBS matches at once for $HOURS h at $SEC s per move. Progress: python3 tools/stat.py '$OUT-*.games'"
i=0; while [ $i -lt $JOBS ]; do build/match data/words.txt data/leaves.bin data/win.bin ${BASE}$(printf %03d $i)000 $END full,$((SEC*1000)),-1,1 macondo,$((MSEC*1000)),-1,1,0 > $OUT-$i.txt 2> $OUT-$i.games & i=$((i+1)); done
wait; python3 tools/stat.py "$OUT-*.games"
