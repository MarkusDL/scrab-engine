import numpy as np,glob
K=16
rows=[l.split() for f in ('ev_mac.txt','ev_a.txt','ev_b.txt') for l in open(f)]
name=np.array([('macondo' if r[0][0]=='d' else r[0].split('_')[1]) for r in rows]); game=np.array([r[0]+r[1] for r in rows]); ok=np.array([int(r[4]) for r in rows])
E=np.array([[float(x) for x in r[5:5+K]] for r in rows])+1e-7; T=np.array([[float(x) for x in r[5+K:5+2*K]] for r in rows])+1e-7
def em(sel,a=.6,it=200):
    m=np.ones(K)/K; e=E[sel]
    for _ in range(it): q=e*m; q/=q.sum(1,keepdims=True); m=q.sum(0)+a; m/=m.sum()
    return m
def bits(m,sel): s=sel&(ok==1); x=np.log2((T[s]@m)/(E[s]@m)); return x.mean(),1.96*x.std()/len(x)**.5
half=np.array([hash(g)%2 for g in game])
import zlib; half=np.array([zlib.crc32(g.encode())%2 for g in game])
old=np.array([.10,.16,.18,.12,.07,.04,.03,.08,.08,.08,.06,0,0,0,0,0]); old/=old.sum()
names=['macondo','static','noise3','vocab1','greedy','miss60','vocab2','vocab3','miss90','vocab4']; mix={}
for n in names:
    s=name==n; b=[]
    for h in (0,1):
        m=em(s&(half==h)); q=s&(half!=h)&(ok==1); b+=list(np.log2((T[q]@m)/(E[q]@m)))
    b0=bits(old,s); mix[n]=em(s); print(f'{n:8s} turns {s.sum():4d} bits: old prior {b0[0]:.2f}, own fitted style (held out) {np.mean(b):.2f} ±{1.96*np.std(b)/len(b)**.5:.2f} |',np.round(mix[n],2))
np.save('mix.npy',np.array([mix[n] for n in names]))
# recognise the class from whole games
L=np.log(np.stack([E@mix[n] for n in names],1))
for n in names:
    gs=np.unique(game[name==n]); c=np.zeros(len(names)); p=np.zeros(len(names))
    for g in gs: l=L[game==g].sum(0); l-=l.max(); q=np.exp(l); q/=q.sum(); p+=q
    print(f'{n:8s} read as',{names[i]:round(x,2) for i,x in enumerate(p/len(gs)) if x>.04})
