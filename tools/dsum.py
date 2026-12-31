import sys,glob,math
g=0;S=SS=P=PP=0;H=[[0,0,0] for _ in range(3)]
for f in glob.glob(sys.argv[1]):
    for l in open(f):
        q=l.split()
        if q and q[0]=='D': g+=int(q[3]);S+=float(q[4]);SS+=float(q[5]);P+=float(q[6]);PP+=float(q[7])
        if q and q[0]=='H':
            for i in range(3):
                for j in range(3): H[i][j]+=float(q[1+3*i+j])
print(f'{g} games: new over old per game: win {100*S/g:+.2f}±{196*math.sqrt(SS)/g:.2f} %, points {P/g:+.2f}±{1.96*math.sqrt(PP)/g:.2f} | per move '+', '.join(f'{n} {100*h[1]/max(1,h[0]):+.2f}±{196*math.sqrt(h[2])/max(1,h[0]):.2f}' for n,h in zip(('early','mid','late'),H)))
