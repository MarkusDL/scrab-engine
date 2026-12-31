import numpy as np
m=np.load('mix2.npy'); m=m*.99+.01/35; m/=m.sum(1,keepdims=True)
s=open('search.hpp').read()
i=s.index("static const double M[NC][NK]={"); j=s.index("}; return M[c]; }",i)
s=s[:i]+"static const double M[NC][NK]={\n      "+",\n      ".join("{"+",".join("%.4f"%x for x in r)+"}" for r in m)+s[j:]
import re
s=re.sub(r"  // Player classes, each a mix.*?static const int NC=\d+;","  // Player classes, each a mix of decision styles fitted on recorded games: 0 strong engine, 1 strong human (real games), 2 best simple\n  // move, 3 slightly erratic, 4 expert with small gaps, 5 knows all words but chases points, 6 overlooks 60%, 7 regular player,\n  // 8 occasional player, 9 beginner, 10 overlooks 90%, 11 beginner with a tiny vocabulary\n  static const int NC=12;",s,flags=re.S)
s=re.sub(r"static const double I\[NC\]=\{[^}]*\}","static const double I[NC]={.18,.12,.08,.08,.09,.06,.07,.12,.09,.05,.03,.03}",s)
s=re.sub(r"static const double M\[NC\]=\{0,0[^}]*\},A\[NC\]=\{[^}]*\}","static const double M[NC]={0,.05,0,.25,.3,0,.6,.65,.8,.9,.9,.95},A[NC]={1,1,1,1,.9,0,1,.6,.25,.1,1,.1}",s)
s=re.sub(r"static const double L\[NC\]=\{[^}]*\}","static const double L[NC]={0,1,0,3,3,4,5,8,13,18,13,21}",s)
open('search.hpp','w').write(s)
pri=np.array([.18,.12,.08,.08,.09,.06,.07,.12,.09,.05,.03,.03]); L=np.array([0,1,0,3,3,4,5,8,13,18,13,21]); print('prior loss',(pri*L).sum(),pri.sum())
