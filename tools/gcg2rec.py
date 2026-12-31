# Converts two-player GCG games into inference records: board before is rebuilt by the reader from the board after minus the play.
import re,glob,struct,sys
def key(t): return 0 if t=='?' else ord(t)-64
def pack_rack(s):
    c=[0]*32
    for t in s: c[key(t)]+=1
    return bytes(c)+struct.pack('<i',len(s))
def games(paths):
    for p in paths:
        try: T=open(p,encoding='utf8').read()
        except: T=open(p,encoding='latin1').read()
        if 'malformed' in p or 'polish' in p or 'multiplayer' in p or 'crossword-super' in T.lower(): continue
        P=dict(re.findall(r'#player([12]) (\S+)',T)); L=[]
        for l in T.replace('\r','').split('\n'):
            if l.startswith('>'):
                m=re.match(r'>([^:]+):\s+(\S+)\s+(.*)$',l)
                if m: L.append((m[1],m[2],m[3].split()))
        # drop withdrawn plays together with the play they cancel
        i=0; K=[]
        for t in L:
            if t[2] and t[2][0]=='--' and K: K.pop(); continue
            if t[2] and (t[2][0].startswith('(') or t[2][0]=='(challenge)' or t[1].startswith('(')): continue
            K.append(t)
        yield p,P,K
BOT=set('quackle macondo bot Maven compy'.split()); REC={};  n=0; seen=set(); g=0
paths=sorted(glob.glob('/home/claude/ext/quackle/**/*.gcg',recursive=True)+glob.glob('/home/claude/ext/macondo/**/*.gcg',recursive=True))
for p,P,K in games(paths):
    sig=' '.join(t[0]+t[2][0] for t in K[:6])
    if sig in seen or len(set(t[0] for t in K))!=2: continue
    seen.add(sig); bd=[0]*225; g+=1; bad=False
    for i,(who,rack,a) in enumerate(K):
        mv=dict(type=2,dir=0,line=0,start=0,len=0,np=0,score=0,t=[0]*15); played=''
        if a[0]=='-' or a[0]=='--': pass
        elif a[0].startswith('-'):
            x=a[0][1:]; mv['type']=1; mv['np']=int(x) if x.isdigit() else len(x); played='' if x.isdigit() else x
            if not x.isdigit():
                for j,c in enumerate(x): mv['t'][j]=key(c)
        else:
            m=re.match(r'(\d+)([A-O])$|([A-O])(\d+)$',a[0])
            if not m or len(a)<3: bad=True; break
            if m[1]: r,c,d=int(m[1])-1,ord(m[2])-65,0
            else: r,c,d=int(m[4])-1,ord(m[3])-65,1
            w=re.sub(r'[()]','',a[1]); mv.update(type=0,dir=d,line=c if d else r,start=r if d else c,len=len(w)); 
            for j,ch in enumerate(w):
                s=(r+j)*15+c if d else r*15+c+j
                if s>224: bad=True; break
                if bd[s]: continue
                if ch=='.': bad=True; break
                v=(ord(ch.upper())-64)|(64 if ch.islower() else 0); mv['t'][j]=v; bd[s]=v; mv['np']+=1; played+='?' if ch.islower() else ch
            if bad: break
            mv['score']=int(a[2])
        nxt=next((t for t in K[i+1:i+2] if t[0]!=who),None); rk=''.join(sorted(rack))
        if nxt is None or not re.fullmatch(r'[A-Z?]{1,7}',rack) : continue
        if len(rk)!=7 or not re.fullmatch(r'[A-Z?]{0,7}',nxt[1]): continue
        kept=list(rk); 
        try: [kept.remove(c) for c in played]
        except ValueError: continue
        if mv['type']==1 and played=='' : continue
        if mv['type']==2: continue
        eq=0; b=struct.pack('<iH2xBBBBBBB15x'[:0]+'<ihBBBBBBB',eq,mv['score'],mv['type'],mv['dir'],mv['line'],mv['start'],mv['len'],mv['np'],0)+bytes(mv['t'])
        REC.setdefault((g,who),[]).append((bytes(bd)+pack_rack(nxt[1])+b.ljust(28,b'\0')+pack_rack(''.join(kept)),f'{who}\t{p.split("/")[-1]}\t{rack}\t{" ".join(a)}\n')); n+=1
for kind,sel in (('human',lambda w:w not in BOT),('humanbots',lambda w:w in BOT)):
    o=open(kind+'.bin','wb'); t=open(kind+'.txt','w'); q=0; m=0
    for (g_,w),v in REC.items():
        if not sel(w): continue
        q+=1
        for r,x in v: o.write(struct.pack('<i',q)+r); t.write(f'{q}\t'+x); m+=1
    print(kind,q,'player-games',m,'turns')
print(g,'games',n,'records')
