import sys,re,math,glob
# collect per-game logs into one line per experiment
def stat(files):
    w=n=0;d=[]
    for f in files:
        for l in open(f):
            if l.startswith('G '):
                x=int(l.split()[3]); d.append(x); w+=1 if x>0 else .5 if x==0 else 0; n+=1
    p=w/n; return n,100*p,196*math.sqrt(p*(1-p)/n),sum(d)/n
for a in sys.argv[1:]: print(a,'games %d win %.1f%% ± %.1f spread %+.1f'%stat(glob.glob(a)))
