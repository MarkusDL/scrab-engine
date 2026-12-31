# Scores simulation-based rack weights on the output of simev. Held-out (two folds by turn). "low" counts the true rack in the
# average, which can only understate the gain; "high" leaves it out, which slightly overstates it.
import sys,itertools,collections,numpy as np
T=collections.OrderedDict()
for f in sys.argv[1:]:
    for l in open(f):
        q=l.split()
        if len(q)<8 or q[0] in('missing','bad'): continue
        T.setdefault((f,q[0],q[1],q[2]),[]).append((int(q[3]),float(q[4]),int(q[6]),[tuple(map(float,x.split(':'))) for x in q[7:]]))
V=[v for v in T.values() if v[0][0]==0 and len(v)==25]; n=len(V); C=max(len(r[3]) for v in V for r in v)
E=np.full((n,25,C),np.nan);S=E.copy();O=np.zeros((n,25),int);L=np.zeros((n,25))
for i,v in enumerate(V):
    for j,(h,lr,o,c) in enumerate(v): L[i,j]=lr;O[i,j]=o;E[i,j,:len(c)]=[x for x,_ in c];S[i,j,:len(c)]=[y for _,y in c]
ok=~np.isnan(E); cnt=ok.sum(2); I,J=np.indices(L.shape)
def score(a,b,ts,eps,lam):
    u=np.where(ok,a*np.nan_to_num(E)+b*np.nan_to_num(S),-1e9); u-=u.max(2,keepdims=True); p=0
    for t in ts: w=np.exp(u/t); p=p+w[I,J,O]/w.sum(2)/len(ts)
    r=((1-eps)*p+eps/cnt)/2**L; hi=r[:,0]/r[:,1:].mean(1); lo=r[:,0]/r.mean(1)
    return np.log2(1-lam+lam*hi),np.log2(1-lam+lam*lo)
ms=lambda x:'%+.3f ±%.3f'%(x.mean(),1.96*x.std()/len(x)**.5)
print(n,'turns; current estimate',ms(L[:,0])); G=[g for g in itertools.product((0,.15,.3,.6,1),(0,.15,.3,.6,1),([1],[2],[4],[1,4],[.5,2,8]),(.03,.15,.3),(.3,.6,1)) if g[0]+g[1]>0]
R=[score(*g) for g in G]; fold=np.arange(n)//10%2
for name,keep in(('static values only',[i for i,g in enumerate(G) if g[1]==0]),('simulated values only',[i for i,g in enumerate(G) if g[0]==0]),('both',range(len(G)))):
    d=[np.zeros(n),np.zeros(n)]
    for k in(0,1):
        b=max(keep,key=lambda i:R[i][1][fold!=k].sum()); print('  ',G[b],end='')
        for z in(0,1): d[z][fold==k]=R[b][z][fold==k]
    print('\n',name,'held-out change: low',ms(d[1]),' high',ms(d[0]))
