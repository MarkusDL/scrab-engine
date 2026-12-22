# Reads per-game lines "G deal seat margin luck_points luck_win": raw and luck-corrected results. Pairs of games on one deal are kept together.
import sys,glob,math
def load(p):
    d={}
    for f in glob.glob(p):
        for l in open(f):
            q=l.split()
            if l.startswith('G ') and len(q)>=8: p=[float(x) for x in q[3:8]]; d.setdefault((f,q[1]),[]).append((p[0],CM[0]*p[1]+CM[1]*p[3],CW[0]*p[2]+CW[1]*p[4]))
    return d
def ms(x):
    n=len(x); m=sum(x)/n; v=sum((a-m)**2 for a in x)/max(1,n-1); return m,math.sqrt(v/n),v
CM=(0.498,0.349); CW=(0.573,0.277) # fitted on fast games, see fit.py
def report(p,cp=1,cw=1,quiet=False):
    d=load(p); g=[x for v in d.values() for x in v]; n=len(g)
    if not n: print(p,'no games'); return
    W=lambda x:1 if x>0 else .5 if x==0 else 0
    pr=[sum(W(a)for a,_,_ in v)/len(v) for v in d.values()]; pc=[sum(W(a)-cw*c for a,_,c in v)/len(v) for v in d.values()]
    sr=[sum(a for a,_,_ in v)/len(v) for v in d.values()]; sc=[sum(a-cp*b for a,b,_ in v)/len(v) for v in d.values()]
    a,b,c,e=ms(pr),ms(pc),ms(sr),ms(sc)
    if not quiet: print(f'{p}: games {n} | win raw {100*a[0]:.1f}±{196*a[1]:.1f} corrected {100*b[0]:.1f}±{196*b[1]:.1f} | margin raw {c[0]:+.1f}±{1.96*c[1]:.1f} corrected {e[0]:+.1f}±{1.96*e[1]:.1f} | variance cut win x{a[2]/b[2]:.1f} margin x{c[2]/e[2]:.1f}')
    return g
if __name__=='__main__':
    for p in sys.argv[1:]: report(p)
