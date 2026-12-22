import glob,sys
import numpy as np
r=[l.split() for f in glob.glob(sys.argv[1]) for l in open(f) if l.startswith('G ')]
a=np.array([[float(x) for x in q[3:8]] for q in r]); y=a[:,0]; w=(y>0)+.5*(y==0)
for nm,t in (('margin',y),('win',w)):
    for cols in ([1],[3],[1,3],[2],[4],[2,4],[1,2,3,4]):
        X=a[:,cols]; Xc=X-X.mean(0); c,*_=np.linalg.lstsq(Xc,t-t.mean(),rcond=None); res=(t-t.mean()-Xc@c).var(); print(nm,cols,np.round(c,4),'cut x%.2f'%(t.var()/res))
print(len(y), a.mean(0).round(3))
