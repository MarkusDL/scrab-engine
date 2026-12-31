"""Turns a Quackle word file (.dawg) you already have into a plain list for this engine or its page.

  python3 tools/dawg2txt.py path/to/quackle/data/lexica/csw24.dawg mywords.txt

Use it with a word list you are allowed to use. The official Collins and NASPA lists are copyrighted,
so they are not part of this repository and your converted file should stay on your own computer.
In the page: Word list > Use your own list. For the native tools: pass mywords.txt instead of data/words.txt."""
import sys
sys.setrecursionlimit(10000)
def read(path):
    b = open(path, 'rb').read()
    if b[0] != 1: sys.exit('This is not a version 1 Quackle .dawg file.')
    i = 21; letters = []
    for _ in range(b[20]):
        j = b.index(b' ', i); letters.append(b[i:j].decode()); i = j + 1
    d = b[i:]; out = set()
    def node(k):
        o = 7 * k
        return int.from_bytes(d[o:o+3], 'big'), d[o+3] & 63, d[o+3] & 64, int.from_bytes(d[o+4:o+7], 'big')
    def walk(k, pre):
        while True:
            child, c, last, playable = node(k); w = pre + letters[c]
            if playable: out.add(w.lower())
            if child: walk(child, w)
            if last: return
            k += 1
    walk(node(0)[0], '')
    return sorted(w for w in out if 2 <= len(w) <= 15)
if __name__ == '__main__':
    if len(sys.argv) != 3: sys.exit(__doc__)
    w = read(sys.argv[1]); open(sys.argv[2], 'w').write('\n'.join(w) + '\n'); print(len(w), 'words written to', sys.argv[2])
