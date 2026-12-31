import numpy as np,sys
from collections import defaultdict
def load(p):
    a=np.loadtxt(p); return a
def feats(a):
    eq,sc,lv,ln,npl,fm,fc,con,ty=a[:,5],a[:,6],a[:,7],a[:,8],a[:,9],a[:,10],a[:,11],a[:,12],a[:,4]
    ids=a[:,0].astype(int); u,st=np.unique(ids,return_index=True); inv=np.searchsorted(u,ids)
    best=np.maximum.reduceat(eq,st)[inv]; gap=best-eq
    con=con.copy(); m=con>-90; s=np.bincount(inv,con*m)/np.maximum(1,np.bincount(inv,m)); con[~m]=s[inv][~m]; con-=s[inv]
    play=(ty==0)
    X=np.column_stack([-np.minimum(gap,4),-np.clip(gap-4,0,10),-np.clip(gap-14,0,60), sc/10., -con*play/5., play*(fm==0), play*((fm==1)|(fm==2)), play*(fc==0), (npl==7)&play, (ty==1), (ty==2), play*(npl<=2), play*(ln>=6)*(npl<7), (npl==7)*play*(fm==0)]).astype(float)
    return X,inv,a[:,3]==1,a[st,1].astype(int),st
NAMES=['gap<4','gap4-14','gap>14','score/10','conceded/5','unknown word','rare word','unknown cross','bonus','swap','pass','1-2 tiles','long','bonus unknown']
def ll(b,X,inv,y,n,w=None):
    u=X@b; mx=np.full(n,-1e9); np.maximum.at(mx,inv,u); e=np.exp(u-mx[inv]); Z=np.bincount(inv,e,n); P=e/Z[inv]; l=np.log(P[y]+1e-300); return l,P
def fit(X,inv,y,n,mask,lam=1.0,it=30,w=None,b0=None):
    b=np.zeros(X.shape[1]) if b0 is None else b0.copy(); w=np.ones(n) if w is None else w; w=w*mask
    for _ in range(it):
        l,P=ll(b,X,inv,y,n); W=w[inv]; g=X[y].T@w[inv[y]]-X.T@(P*W); M=np.zeros((n,X.shape[1]))
        for j in range(X.shape[1]): M[:,j]=np.bincount(inv,P*X[:,j],n)
        H=(X*(P*W)[:,None]).T@X-(M*w[:,None]).T@M; s=np.linalg.solve(H+lam*np.eye(len(b)),g-lam*b); 
        t=1.; base=(l*w).sum()-lam/2*b@b
        while t>1e-3 and (ll(b+t*s,X,inv,y,n)[0]*w).sum()-lam/2*(b+t*s)@(b+t*s)<base: t/=2
        b=b+t*s
        if abs(t*s).max()<1e-4: break
    return b
if __name__=='__main__':
    for p in sys.argv[1:]:
        X,inv,y,g,st=feats(load(p)); n=len(st); assert y.sum()==n,(y.sum(),n)
        gu=np.unique(g); fold=np.random.RandomState(1).permutation(len(gu))%6; gf=fold[np.searchsorted(gu,g)]
        def cv(cols,lam=1.):
            o=np.zeros(n)
            for k in range(6): b=fit(X[:,cols],inv,y,n,(gf!=k).astype(float),lam); o[gf==k]=ll(b,X[:,cols],inv,y,n)[0][gf==k]
            return o
        base=cv([0,1,2]); print(p,'turns',n,'held-out log2 likelihood per choice: equity only %.3f'%(base.mean()/np.log(2)))
        for nm,c in (('+score',[0,1,2,3]),('+concession',[0,1,2,3,4]),('+familiarity',[0,1,2,3,4,5,6,7,13]),('all',list(range(14)))):
            o=cv(c); d=(o-base)/np.log(2); print('   %-14s %+.3f ±%.3f'%(nm,d.mean(),1.96*d.std()/n**.5))
        b=fit(X,inv,y,n,np.ones(n)); print('  ',{k:round(v,2) for k,v in zip(NAMES,b)})
