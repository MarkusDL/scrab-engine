import numpy as np,sys
from fitchoice import *
K=16
def old(path,choice,mixes):
    # current model on the same turns: probability of the play from the true rack
    pass
mixN=['macondo','static','noise3','vocab1','greedy','miss60','vocab2','vocab3','miss90','vocab4']; mix=np.load('mix.npy')
def oldll(f,sel=None):
    r=[l.split() for l in open(f)]; g=np.array([int(x[1]) for x in r]); ok=np.array([int(x[4]) for x in r])==1; T=np.array([[float(z) for z in x[5+K:5+2*K]] for x in r])
    best=max((np.log2(T[ok]@m+1e-9).mean(),n) for n,m in zip(mixN,mix)); return ok.sum(),best
def em(P,it=200,a=.3):
    m=np.ones(P.shape[1])/P.shape[1]
    for _ in range(it): q=P*m; q/=q.sum(1,keepdims=True); m=q.sum(0)+a; m/=m.sum()
    return m
SC=[.12,.3,.6,1,1.8,3.5,8]
def run(p,ev,cols=(0,1,2,3,4,5,6,7,8,9,10,11,12,13),lam=3.):
    X,inv,y,g,st=feats(load(p)); cols=list(cols); X=X[:,cols]; n=len(st); gu=np.unique(g); fold=np.random.RandomState(1).permutation(len(gu))%6; gf=fold[np.searchsorted(gu,g)]
    typ=load(p)[y][:,4]
    def styles(b): return np.stack([np.exp(ll(b*s,X,inv,y,n)[0]) for s in SC],1)
    def train(mask):
        b=fit(X,inv,y,n,mask.astype(float),lam); m=None
        for _ in range(12): # EM: mixture of scales with a shared direction
            P=styles(b); m=em(P[mask]); q=P*m; q/=q.sum(1,keepdims=True)
            # refit direction with responsibilities (weighted sum over scales)
            Xs=[X*s for s in SC]; bb=b.copy()
            for _ in range(3):
                G=-lam*bb; H=lam*np.eye(len(b))
                for k,s in enumerate(SC):
                    w=q[:,k]*mask; _,PP=ll(bb,Xs[k],inv,y,n); M=np.stack([np.bincount(inv,PP*Xs[k][:,j],n) for j in range(len(b))],1); G=G+Xs[k][y].T@w[inv[y]]-Xs[k].T@(PP*w[inv]); H=H+(Xs[k]*(PP*w[inv])[:,None]).T@Xs[k]-(M*w[:,None]).T@M
                bb=bb+np.clip(np.linalg.solve(H,G),-.5,.5)
            b=bb
        return b,m
    o=np.zeros(n)
    for k in range(6): b,m=train(gf!=k); o[gf==k]=np.log2(styles(b)[gf==k]@m+1e-9)
    sel=typ==0; print(p,'new model held-out log2 per play %.3f ±%.3f (n %d) | current model, best class, in sample'%(o[sel].mean(),1.96*o[sel].std()/sel.sum()**.5,sel.sum()),oldll(ev))
    b,m=train(np.ones(n,bool)); return b,m
if __name__=='__main__':
    for p,e in (('ch_human.txt','ev_human.txt'),('ch_mac.txt','ev_mac.txt')):
        b,m=run(p,e); print({k:round(float(v),2) for k,v in zip(NAMES,b)}); print('precision mix',dict(zip(SC,m.round(2))))
