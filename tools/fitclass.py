import numpy as np,zlib,sys
K=35
rows=[l.split() for f in ('ev2_a.txt','ev2_b.txt') for l in open(f)]
nm=lambda f:'engine' if f[0]=='d' else 'human' if f[0]=='h' else f.split('_')[1]
name=np.array([nm(r[0]) for r in rows]); game=np.array([r[0]+':'+r[1] for r in rows]); ok=np.array([int(r[4]) for r in rows])==1; typ=np.array([int(r[3]) for r in rows])
E=np.array([[float(x) for x in r[5:5+K]] for r in rows])+1e-9; T=np.array([[float(x) for x in r[5+K:5+2*K]] for r in rows])+1e-9
half=np.array([zlib.crc32(g.encode())%4 for g in game])
def em(sel,a=.25,it=300):
    m=np.ones(K)/K; 
    for _ in range(it): q=E[sel]*m; q/=q.sum(1,keepdims=True); m=q.sum(0)+a; m/=m.sum()
    return m
# true racks tell more than averages when we have them: use both
def em2(sel,a=.25,it=300,w=1.0):
    m=np.ones(K)/K; S=sel&ok
    for _ in range(it): q=T[S]*m; q/=q.sum(1,keepdims=True); m=q.sum(0)+a; m/=m.sum()
    return m
names=['engine','human','static','noise3','vocab1','greedy','miss60','folk1','folk2','folk3','miss90','vocab4']; M=[]
B=lambda m,s:np.log2((T[s]@m)/(E[s]@m))
for n in names:
    s=name==n; r={}
    for lab,f in (('from plays',em),('from true racks',em2)):
        b=[]
        for h in range(4): m=f(s&(half!=h)); b+=list(B(m,s&(half==h)&ok))
        r[lab]=(np.mean(b),1.96*np.std(b)/len(b)**.5)
    M.append(em2(s)); print(f'{n:7s} n {(s&ok).sum():4d}',' '.join(f'{k}: {v[0]:.2f} ±{v[1]:.2f}' for k,v in r.items()))
np.save('mix2.npy',np.array(M))
L=np.log(np.stack([E@m for m in M],1))
for n in names:
    p=np.zeros(len(names)); gs=np.unique(game[name==n])
    for g in gs: l=.7*L[game==g].sum(0); l-=l.max(); q=np.exp(l); p+=q/q.sum()
    print(f'{n:7s} read as',{names[i]:round(float(x),2) for i,x in enumerate(p/len(gs)) if x>.05})
