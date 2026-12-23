import sys,glob,math
R=[]
for p in sys.argv[1:]:
    for f in glob.glob(p):
        for l in open(f):
            if l.startswith('V '): q=l.split(); R.append((int(q[1]),int(q[3]),float(q[4]),float(q[5]),float(q[7]),float(q[8]),l))
def show(n,r):
    if not r: return
    k=len(r); m=sum(x[2] for x in r)/k; s=(sum((x[2]-m)**2 for x in r)/k/k)**.5
    print(f'{n:16s} n {k:4d} differ {100*sum(x[1] for x in r)/k:3.0f}% ours minus theirs, win% per move {100*m:+.2f} ±{196*s:.2f} points {sum(x[3] for x in r)/k:+.2f} time {sum(x[4] for x in r)/k/1000:.1f}/{sum(x[5] for x in r)/k/1000:.1f}s')
show('all',R)
for a,b in((61,100),(31,60),(15,30),(8,14),(3,7),(1,2)): show(f'bag {a}-{b}',[x for x in R if a<=x[0]<=b])
if '-w' in sys.argv or 1:
    for x in sorted(R,key=lambda x:x[2])[:12]: print('  worst %.3f %s'%(x[2],x[6].strip()[2:140]))
