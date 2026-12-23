// Search: win model, endgame solver, opponent-rack inference, rollouts, controller.
#pragma once
#include "engine.hpp"
#include <string>
static const int WS_=300; static std::vector<u16> WT; // win table [unseen 0..100][spread+300], mover to act, 0..65535
static float winP(int unseen,float s){ if(WT.empty()){ return 1/(1+std::exp(-s/(8+6*std::sqrt((float)unseen)*.7f))); } unseen=std::min(unseen,100); s=std::max(-299.f,std::min(298.99f,s)); int i=(int)std::floor(s); float f=s-i; const u16*w=&WT[unseen*(2*WS_+1)+i+WS_]; return (w[0]*(1-f)+w[1]*f)/65535.f; }

struct Pos{ u8 sq[NS]; Rack me; int oppN=7, spread=0, zeros=0; // spread from the mover's side
  bool hasLast=false; Move last; // opponent's previous move
  void unseen(Rack&u)const{ u=Rack(); for(int t=0;t<=cfg.A;t++){u.c[t]=cfg.count[t]-me.c[t];} for(int i=0;i<NS;i++)if(sq[i])u.c[sq[i]&BLANK?0:sq[i]]--; for(int t=0;t<=cfg.A;t++)u.n+=(int8_t)u.c[t]; } };

// ---------- endgame: perfect information alpha-beta ----------
struct TTE{ u64 key; u32 mv; int16_t v; int8_t depth; u8 fl; }; // fl: 0 exact 1 lower 2 upper ; +4 horizon was hit
struct Endgame{
  std::vector<TTE> tt; std::vector<std::vector<Move>> ml; long nodes=0; double deadline=0; long nodeLimit=0; bool abort_=false,horizon=false; int width=0; Gen g; int depthDone=0; bool solved=false; std::vector<std::pair<int,Move>> rootv,byDepth;
  void init(int bits){ tt.assign((size_t)1<<bits,TTE{0,0,0,-1,0}); ml.resize(48); }
  static u32 mh(const Move&m){ u32 h=m.type*7+m.dir+m.line*31+m.start*997; for(int i=0;i<m.len;i++)h=h*131+m.t[i]; return h|1; }
  static u64 rh(const Rack&r,int s){ u64 h=0; for(int t=0;t<=cfg.A;t++)if(r.c[t])h^=ZR[s][t][r.c[t]]; return h; }
  int playout(const Board&b0,const Rack&a,const Rack&o,bool passed){ // greedy to the end; mover's final spread change
    Board b=b0; Rack r[2]={a,o}; int s=0,sg=1,turn=0; bool ps=passed; for(int i=0;i<40;i++){ g.subsets(r[turn],0,rackPts(r[!turn])); g.run(b,0); if(g.best.type){ if(ps)return s+sg*(rackPts(r[!turn])-rackPts(r[turn])); ps=true; } else { ps=false; s+=sg*g.best.score; takeTiles(r[turn],g.best); if(!r[turn].n)return s+sg*2*rackPts(r[!turn]); b.place(g.best);} turn^=1; sg=-sg; } return s; }
  int nega(const Board&b,const Rack&me,const Rack&op,int depth,int al,int be,bool passed,int ply){
    if(((++nodes)&31)==0&&deadline&&nowMs()>deadline)abort_=true; if(nodeLimit&&nodes>nodeLimit)abort_=true; if(abort_)return 0;
    if(depth==0||ply>44){ horizon=true; return playout(b,me,op,passed); }
    u64 key=b.hash^rh(me,0)^rh(op,1)^(passed?ZS[0]:0)^ZS[1]; TTE&e=tt[key&(tt.size()-1)]; u32 hm=0;
    if(e.key==key){ hm=e.mv; if(e.depth>=depth||(e.depth>=0&&!(e.fl&4))){ int f=e.fl&3; if(f==0||(f==1&&e.v>=be)||(f==2&&e.v<=al)){ if(e.fl&4)horizon=true; return e.v; } } }
    bool hsave=horizon; horizon=false; auto&v=ml[ply]; v.clear(); int opp=rackPts(op); g.subsets(me,0,opp); g.run(b,&v); if(v.size()>1)v.back().eq=-(1<<27);
    for(auto&m:v)if(hm&&mh(m)==hm)m.eq+=1<<28; int cnt=v.size(); if(width&&cnt>width){ std::partial_sort(v.begin(),v.begin()+width,v.end(),[](const Move&x,const Move&y){return x.eq>y.eq;}); cnt=width; } else if(!width&&depth<=2&&cnt>(depth==1?12:40)){ cnt=depth==1?12:40; std::partial_sort(v.begin(),v.begin()+cnt,v.end(),[](const Move&x,const Move&y){return x.eq>y.eq;}); }
    else std::sort(v.begin(),v.end(),[](const Move&x,const Move&y){return x.eq>y.eq;});
    int bestv=-30000,a0=al; u32 bm=0;
    for(int i=0;i<cnt;i++){ Move m=v[i]; int s;
      if(m.type==2){ if(passed)s=opp-rackPts(me); else { s=-nega(b,op,me,depth-1,-be,-al,true,ply+1); } }
      else { Rack r=me; takeTiles(r,m); if(!r.n)s=m.score+2*opp; else { Board nb=b; nb.place(m); if(i==0)s=m.score-nega(nb,op,r,depth-1,m.score-be,m.score-al,false,ply+1); else { s=m.score-nega(nb,op,r,depth-1,m.score-al-1,m.score-al,false,ply+1); if(!abort_&&s>al&&s<be)s=m.score-nega(nb,op,r,depth-1,m.score-be,m.score-al,false,ply+1);} } }
      if(abort_)return 0; if(s>bestv){bestv=s;bm=mh(m);} if(s>al)al=s; if(al>=be)break; }
    if(cnt<(int)v.size())horizon=true;
    e.key=key;e.mv=bm;e.v=bestv;e.depth=depth;e.fl=(bestv<=a0?2:bestv>=be?1:0)|(horizon?4:0); horizon|=hsave; return bestv; }
  // iterative deepening at the root; returns best move with final spread change
  int solve(const Board&b,const Rack&me,const Rack&op,bool passed,double ms,Move&bestm,int maxDepth=30,int part=0,int parts=1){
    nodes=0;abort_=false;nodeLimit=0;width=0;deadline=ms>0?nowMs()+ms:0; solved=false;depthDone=0; std::vector<Move> v; int opp=rackPts(op); g.subsets(me,0,opp); g.run(b,&v); if(v.size()>1)v.back().eq=-(1<<27);
    std::sort(v.begin(),v.end(),[](const Move&x,const Move&y){return x.eq>y.eq;}); if(parts>1){ std::vector<Move> w; for(size_t i=part;i<v.size();i+=parts)w.push_back(v[i]); v=w; } std::vector<std::pair<int,Move>> cur; int bv=-30000; rootv.clear(); byDepth.clear(); if(v.empty()){solved=true;bestm.type=2;return bv;} bestm=v[0];
    for(int d=1;d<=maxDepth;d++){ horizon=false; int al=-30000; cur.clear(); int cb=-30000; Move cm=v[0];
      for(size_t i=0;i<v.size();i++){ Move&m=v[i]; int s; if(m.type==2){ s=passed?opp-rackPts(me):-nega(b,op,me,d-1,-30000,-al,true,1); }
        else { Rack r=me; takeTiles(r,m); if(!r.n)s=m.score+2*opp; else { Board nb=b; nb.place(m); if(i<1)s=m.score-nega(nb,op,r,d-1,-30000,30000,false,1); else { s=m.score-nega(nb,op,r,d-1,m.score-al-1,m.score-al,false,1); if(!abort_&&s>al)s=m.score-nega(nb,op,r,d-1,-30000,m.score-al,false,1);} } }
        if(abort_)break; cur.push_back({s,m}); if(s>al)al=s; if(s>cb){cb=s;cm=m;} }
      if(abort_){ if(cb>-30000&&cur.size()>=1&&cur[0].first<cb&&d>1){bestm=cm;bv=cb;} break; }
      bestm=cm;bv=cb;depthDone=d;byDepth.push_back({cb,cm}); std::stable_sort(cur.begin(),cur.end(),[](auto&x,auto&y){return x.first>y.first;}); rootv=cur; for(size_t i=0;i<v.size();i++)v[i]=cur[i].second; if(!horizon){solved=true;break;} }
    return bv; }
  int quick(const Board&b,const Rack&me,const Rack&op,bool passed,int depth,int w,long lim){ nodes=0;abort_=false;deadline=0;nodeLimit=0;width=w; int v=0; for(int d=1;d<=depth;d++){horizon=false; int x=nega(b,me,op,d,-30000,30000,passed,0); if(abort_)break; v=x; nodeLimit=lim; if(!horizon)break;} abort_=false; nodeLimit=0; return v; }
};

// ---------- simulation ----------
struct Arm{ Move m; std::vector<float> u; double su=0,ssp=0,sopp=0,sown=0; bool alive=true; float prior=0; };
struct Sample{ float u; float sp,opp,own; };
struct Sim{
  Pos p; Board b0; Rack un; int bag=0; Endgame eg; Gen g; int plies=2; int egDepth=0,egWidth=8; long egNodes=0; bool useInfer=true;
  // --- what the opponent holds ---
  // Every sampled holding is weighted by how likely it makes the play we saw, compared with every other play it allowed.
  // Several kinds of player are considered at once: soft choosers (temperature tau, in points) and players who
  // overlook plays (each better play is missed with probability 1-f). The mix is learned during the game.
  static const int NK=11; static double tauOf(int k){ static const double T[7]={1,2.2,4.5,8,15,30,80}; return T[k]; } static double findOf(int k){ static const double F[4]={0.75,0.45,0.2,0.07}; return F[k]; }
  struct Skill{ double cnt[NK]; double p[NK]; Skill(){reset();} void reset(){ static const double I[NK]={.10,.16,.18,.12,.07,.04,.03,.08,.08,.08,.06}; for(int k=0;k<NK;k++){p[k]=I[k];cnt[k]=0;} } } skill, skill0;
  struct Part{ u8 t[7]; }; std::vector<Part> parts; std::vector<float> cum; int partN=0; double ess=0;
  // likelihood ratio (posterior/prior) of what they kept last turn, used as evidence about the next rack
  std::vector<std::pair<u32,float>> prev; int prevK=0; float prevTile[32][8]; double meanW=1; bool useCarry=true,useSkill=true,oldModel=false; double carryPow=0.8; Rack inferPlayed; Board inferB; int inferBag=0;
  void newGame(){ prev.clear(); prevK=0; if(!useSkill)skill.reset(); }
  float prevRho(const u8*c)const{ u32 r=leaveRank(c); auto it=std::lower_bound(prev.begin(),prev.end(),r,[](const std::pair<u32,float>&a,u32 b){return a.first<b;}); if(it!=prev.end()&&it->first==r)return it->second; double x=1; for(int t=0;t<=cfg.A;t++)if(c[t])x*=prevTile[t][std::min<int>(c[t],7)]; return (float)std::min(20.0,std::max(0.02,x)); }
  double carryOf(const Rack&R)const{ // mean over the ways last turn's kept tiles sit inside this rack
    if(!prevK||!useCarry)return 1; u8 l[7]; int n=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<R.c[t];j++)if(n<7)l[n++]=t; if(n!=7)return 1; double s=0; int c=0; for(int m=0;m<128;m++)if(__builtin_popcount(m)==prevK){ u8 q[32]={0}; for(int i=0;i<7;i++)if(m>>i&1)q[l[i]]++; s+=prevRho(q); c++; } return std::pow(s/c,carryPow); }
  std::vector<Move> iv; Gen ig;
  // What a play concedes: average best reply over a fixed set of racks, relative to the board average. Shared by all racks that allow the play.
  bool autoRep=true; int repN=0; double leafBlend=0.02, skillA=25; float lambda=0.4f; std::vector<Rack> repR; std::vector<Gen> repG; std::vector<std::pair<u64,float>> repC; float repBase=0; long repUsed=0;
  void repliesReady(u64 seed){ if(repN<=0)return; repR.clear(); if((int)repG.size()<repN)repG.resize(repN); repC.assign(1<<14,{0,0}); Rack pool=un; for(int t=0;t<=cfg.A;t++)for(int j=0;j<inferPlayed.c[t];j++)pool.add(t); u8 a[100]; int n=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<pool.c[t];j++)a[n++]=t; for(int t=0;t<=cfg.A;t++)for(int j=0;j<p.me.c[t];j++)a[n++]=t; Rng r(seed); 
    for(int i=0;i<repN;i++){ Rack q; for(int j=0;j<7;j++){std::swap(a[j],a[j+r.below(n-j)]);q.add(a[j]);} repR.push_back(q); repG[i].subsets(q,20,0); } repBase=concede(inferB); }
  float concede(const Board&b){ float s=0; for(int i=0;i<repN;i++){repG[i].run(b,0); s+=repG[i].best.eq/256.f;} return s/repN; }
  float concedeOf(const Move&m){ if(m.type)return 0; u64 h=inferB.hash|1; for(int i=0;i<m.len;i++)if(m.t[i]){int c=m.start+i;h+=ZB[m.dir?c*N+m.line:m.line*N+c][m.t[i]];} h|=1; auto&e=repC[(h>>30)&(repC.size()-1)]; if(e.first==h)return e.second; Board b=inferB; b.place(m); e={h,concede(b)-repBase}; repUsed++; return e.second; }
  // probability of the observed play under each player type; for exchanges also picks which tiles were kept
  void playProbs(const Rack&R,int obsEq,double*p,Rng*r,Part*pt){ iv.clear(); ig.subsets(R,inferBag,0); ig.run(inferB,&iv); if(repN>0){ const int K=6; if(iv.size()>K)std::partial_sort(iv.begin(),iv.begin()+K,iv.end(),[](const Move&x,const Move&y){return x.eq>y.eq;}); for(size_t i=0;i<iv.size()&&i<(size_t)K;i++)iv[i].eq-=(int)(lambda*256*concedeOf(iv[i])); if(p_last.type==0)obsEq-=(int)(lambda*256*concedeOf(p_last)); } static float H[600]; memset(H,0,sizeof H); int bestE=-(1<<28); for(auto&m:iv)if(m.eq>bestE)bestE=m.eq; int nb=0; double pe[NK]; const bool ex=p_last.type==1; 
    static float ET[7][600]; static bool init=false; if(!init){init=true; for(int k=0;k<7;k++)for(int g=0;g<600;g++)ET[k][g]=std::exp(-(g+0.5)/2/tauOf(k));}
    int pick=-1; if(ex){ double tot=0; for(size_t i=0;i<iv.size();i++)if(iv[i].type==1&&iv[i].np==p_last.np){ double w=std::exp((iv[i].eq-bestE)/(256.0*4)); tot+=w; if(r->unit()*tot<w)pick=i; } if(pick<0){for(int k=0;k<NK;k++)p[k]=0;return;} obsEq=iv[pick].eq; }
    for(auto&m:iv){ int g=(bestE-m.eq)>>7; if(g<600)H[g]++; if(m.eq>obsEq)nb++; } int g0=std::max(0,std::min(599,(bestE-obsEq)>>7));
    for(int k=0;k<7;k++){ double Z=0; for(int g=0;g<600;g++)if(H[g])Z+=H[g]*ET[k][g]; p[k]=ET[k][g0]/Z; } for(int k=0;k<4;k++){ double f=findOf(k); p[7+k]=f*std::pow(1-f,nb); }
    for(int k=0;k<NK;k++)p[k]=p[k]*(1-leafBlend)+leafBlend/iv.size();
    if(pt&&ex){ Rack q=R; takeTiles(q,iv[pick]); int z=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<q.c[t];j++)pt->t[z++]=t; } }
  Move p_last;
  bool inferSetup(){ if(!p.hasLast||p.last.type==2||un.n<=7)return false; p_last=p.last; inferPlayed=Rack(); inferB.clear(); memcpy(inferB.sq[0],p.sq,NS); if(p.last.type==0){ const Move&m=p.last; for(int i=0;i<m.len;i++)if(m.t[i]){int c=m.start+i; inferB.sq[0][m.dir?c*N+m.line:m.line*N+c]=0; inferPlayed.add(m.t[i]&BLANK?0:m.t[i]);} } inferB.rebuild(); inferBag=p.last.type==0?un.n+inferPlayed.n-7:un.n-7; return true; }
  double weightOf(const Rack&R,const Rack&kept,Rng*r,Part*pt,double*pk){ int e=p.last.type==0?p.last.score*UNIT+(inferBag>0&&kept.n<=6?leaveVal(kept.c):0):0; playProbs(R,e,pk,r,pt); if(oldModel&&p.last.type==0){int b=-(1<<28);for(auto&m:iv)b=std::max(b,m.eq);return std::exp(-std::max(0,b-e)/1280.0)+0.004;} double w=0; for(int k=0;k<NK;k++)w+=skill.p[k]*pk[k]; return w*carryOf(R); }
  double logRatio(const Rack&kept){ Rack R=kept; for(int t=0;t<=cfg.A;t++)for(int j=0;j<inferPlayed.c[t];j++)R.add(t); double pk[NK]; Skill now=skill; skill=skillBefore; auto pv=prev; prev=prevOld; int k=prevK; prevK=prevKOld; std::swap(prevTile,prevTileOld); double w=weightOf(R,kept,0,0,pk); std::swap(prevTile,prevTileOld); prev=pv; prevK=k; skill=now; return std::log2(std::max(1e-9,w)/meanW); }
  Skill skillBefore; std::vector<std::pair<u32,float>> prevOld; int prevKOld=0; float prevTileOld[32][8];
  void infer(double ms,u64 seed,int maxN=100000){
    if(!useInfer||!inferSetup()){ prevK=0; prev.clear(); return; } const bool play=p.last.type==0; int k=7-p.last.np; skillBefore=skill; prevOld=prev; prevKOld=prevK; memcpy(prevTileOld,prevTile,sizeof prevTile);
    Rng r(seed); if(autoRep)repN=ms>=250?8:0; repliesReady(seed^0x77); u8 a[100]; int n=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<un.c[t];j++)a[n++]=t; double end=nowMs()+ms,tot=0,tot2=0; double ev[NK]={0}; std::vector<std::pair<u32,float>> raw; double pc[32][8]={},qc[32][8]={}; if(k<=0)maxN=std::min(maxN,60);
    int cnt=0; for(int it=0;it<maxN&&((it&3)||nowMs()<end);it++){ int need=play?k:7; for(int i=0;i<need;i++)std::swap(a[i],a[i+r.below(n-i)]); Rack q=inferPlayed,kept; Part pt; for(int i=0;i<need;i++){q.add(a[i]); if(play){kept.add(a[i]);pt.t[i]=a[i];}} double pk[NK]; double w=weightOf(q,kept,&r,&pt,pk), cr=carryOf(q); for(int z=0;z<NK;z++)ev[z]+=pk[z]*cr; if(!play){kept=Rack();for(int i=0;i<k;i++)kept.add(pt.t[i]);}
      tot+=w;tot2+=w*w;cnt++; parts.push_back(pt);cum.push_back(tot); if(k>0&&k<=6){ raw.push_back({leaveRank(kept.c),(float)w}); for(int t=0;t<=cfg.A;t++){int c=std::min<int>(kept.c[t],7);pc[t][c]+=1;qc[t][c]+=w;} } }
    meanW=tot/std::max(1,cnt); ess=tot2>0?tot*tot/tot2:0; partN=std::max(0,k); if(cnt<30||k<=0||tot<=0){parts.clear();cum.clear();partN=0;}
    // learn what kind of player this is
    if(cnt>=20){ double z=0; for(int i=0;i<NK;i++)z+=skill.p[i]*ev[i]; if(z>0){ double tt=0; for(int i=0;i<NK;i++){skill.cnt[i]=skill.cnt[i]*0.985+skill.p[i]*ev[i]/z;tt+=skill.cnt[i];} for(int i=0;i<NK;i++)skill.p[i]=(skillA*skill0.p[i]+skill.cnt[i])/(skillA+tt); } }
    prev.clear(); prevK=0; if(k>0&&k<=6&&cnt>=100&&tot>0){ prevK=k; std::sort(raw.begin(),raw.end()); for(size_t i=0;i<raw.size();){ size_t j=i; double s=0; while(j<raw.size()&&raw[j].first==raw[i].first){s+=raw[j].second;j++;} prev.push_back({raw[i].first,(float)(s/(j-i)/meanW)}); i=j; } for(int t=0;t<32;t++)for(int c=0;c<8;c++)prevTile[t][c]=(float)((qc[t][c]/tot*cnt+3)/(pc[t][c]+3)); } }
  Gen gp[2]; std::vector<std::pair<u64,int>> memo; long memoHit=0,memoMiss=0;
  void set(const Pos&q){ p=q; b0.clear(); memcpy(b0.sq[0],p.sq,NS); b0.rebuild(); p.unseen(un); bag=std::max(0,un.n-p.oppN); parts.clear();cum.clear();partN=0; if(eg.tt.empty())eg.init(17); if(memo.empty())memo.assign(1<<16,{0,0}); }
  u8 sbag[100]; int sbn=0; Rack sopp;
  bool oracle=false; Rack oracleRack;
  void deal(u64 seed){ Rng r(seed); Rack rem=un; sopp=Rack(); if(oracle){sopp=oracleRack;for(int t=0;t<=cfg.A;t++){rem.c[t]-=sopp.c[t];}rem.n-=sopp.n;} else if(partN){ double x=r.unit()*cum.back(); size_t i=std::lower_bound(cum.begin(),cum.end(),(float)x)-cum.begin(); if(i>=parts.size())i=parts.size()-1; for(int j=0;j<partN&&sopp.n<p.oppN;j++){sopp.add(parts[i].t[j]);rem.sub(parts[i].t[j]);} }
    sbn=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<rem.c[t];j++)sbag[sbn++]=t; for(int i=sbn-1;i>0;i--)std::swap(sbag[i],sbag[r.below(i+1)]); while(sopp.n<p.oppN&&sbn)sopp.add(sbag[--sbn]); }
  Sample roll(const Move&m,const Board&after,u64 seed){
    Rng r(seed^0x55); u8 bg[100]; int bn=sbn; memcpy(bg,sbag,sbn); Rack k[2]={p.me,sopp}; Board b=after; int sp=p.spread, turn=0; int zeros=p.zeros; Sample o{0,0,0,0}; int lv[2]={0,0};
    auto finish=[&](int s){ o.sp=s; o.u=(s>0?1.f:s==0?.5f:0.f)+s*0.00004f; return o; };
    const Move*cm=&m; 
    for(int ply=0;;ply++){
      // apply *cm for player turn
      int sg=turn?-1:1; if(ply)if(cm->type==0)b.place(*cm); sp+=sg*cm->score; if(ply==1)o.opp=cm->score; if(ply==2)o.own=cm->score; takeTiles(k[turn],*cm); zeros=cm->type==0?0:zeros+1;
      if(!k[turn].n&&!bn)return finish(sp+sg*2*rackPts(k[!turn])); lv[turn]=bn>0&&k[turn].n<=6?leaveVal(k[turn].c):0; int ex=cm->type==1?cm->np:0; while(k[turn].n<7&&bn)k[turn].add(bg[--bn]); for(int i=0;i<ex;i++){bg[bn++]=cm->t[i];std::swap(bg[bn-1],bg[r.below(bn)]);}
      if(zeros>=6)return finish(sp-rackPts(k[0])+rackPts(k[1])); turn^=1; sg=-sg;
      if(!bn){ int v; if(egDepth){ u64 key=b.hash^Endgame::rh(k[turn],0)^Endgame::rh(k[!turn],1)^(zeros?ZS[0]:0)^(egDepth*0x9E3779B97F4A7C15ull); auto&e=memo[key&(memo.size()-1)]; if(e.first==key){v=e.second;memoHit++;} else { v=eg.quick(b,k[turn],k[!turn],zeros>0,egDepth,egWidth,egNodes); e={key,v}; memoMiss++; } } else v=eg.playout(b,k[turn],k[!turn],zeros>0); return finish(sp+sg*v); }
      if(ply>=plies&&bn>=7){ float s=sg*sp+(lv[turn]-lv[!turn])/(float)UNIT; float w=winP(bn+7,s); o.u=turn?1-w:w; o.sp=sg*s; o.u+=o.sp*0.00004f; return o; }
      Gen&G2=gp[turn]; G2.subsets(k[turn],bn,0); G2.run(b,0); cm=&G2.best; } }
};

// ---------- controller: decides which candidates get more simulations, and how deep ----------
// Level 0 looks at every candidate shallowly. Each further level keeps the survivors, searches them deeper and
// uses the previous level's estimate as its prior, so depth refines a verdict instead of restarting it.
struct Controller{
  std::vector<Arm> arms; int n=0; int bag=0; int level=0,maxLevel=0; double z=3.0,zMid=2.4,n0=60; int lateCap=30; bool lateFast=false; double lateZ=3.0,midZ=0; double coreS=0; bool done=false; long totalSims=0; int deepest=0;
  static int levels(int bag,double coreSec){ if(bag<=2)return 5; if(bag<=4)return 4; if(bag<=7)return 3; return coreSec<4?0:coreSec<60?1:coreSec<300?2:3; }
  void init(Sim&s,int maxArms,double coreSec=0){ arms.clear(); n=0;level=0;done=false;totalSims=0; bag=s.bag; std::vector<Move> v; s.g.subsets(s.p.me,s.bag,rackPts(s.un)); s.g.run(s.b0,&v); std::sort(v.begin(),v.end(),[](const Move&a,const Move&b){return a.eq>b.eq;});
    zMid=coreSec<4?2.4:3.0; z=lateFast?2.4:lateZ; if(midZ>0)zMid=midZ; int cap=lateFast&&bag<=7?std::min(maxArms+30,45):maxArms+(bag<=7?30:0), ex=0; int top=v[0].eq; for(auto&m:v){ if((int)arms.size()>=cap)break; if(m.type==1&&++ex>8)continue; if(m.type==2&&bag>2&&v.size()>1)continue; if(arms.size()>=12&&bag>7&&top-m.eq>30*UNIT)break; arms.push_back({m,{}}); }
    if(bag<=2)for(auto&m:v)if(m.type==2){bool h=false; for(auto&a:arms)h|=a.m.type==2; if(!h)arms.push_back({m,{}});} coreS=coreSec; maxLevel=levels(bag,coreSec); n0=bag>7?60:bag>2?12:3; for(auto&a:arms)a.prior=priorOf(s,a.m); if(arms.size()<2)done=true; }
  static float priorOf(Sim&s,const Move&m){ float e=s.p.spread+m.eq/(float)UNIT; return 1-winP(s.un.n,-e)+e*0.00004f; }
  double score(const Arm&a)const{ return (a.su+n0*a.prior)/(n+n0); }
  void add(int cnt,const std::vector<int>&ids,const Sample*r){ for(size_t j=0;j<ids.size();j++){ Arm&a=arms[ids[j]]; if(!a.alive)continue; for(int i=0;i<cnt;i++){ const Sample&x=r[j*cnt+i]; a.u.push_back(x.u); a.su+=x.u; a.ssp+=x.sp; a.sopp+=x.opp; a.sown+=x.own; } } n+=cnt; totalSims+=cnt*(long)ids.size(); }
  int leader(){ int b=0; double bv=-9; for(size_t i=0;i<arms.size();i++)if(arms[i].alive&&score(arms[i])>bv){bv=score(arms[i]);b=i;} return b; }
  int best(){return leader();}
  // frac: share of the time budget already used
  void prune(double frac){ if(n<(bag>7?12:24))return; int b=leader(),left=0; bool close=true; const bool mid=bag>7, deeper=mid&&level<maxLevel;
    for(size_t i=0;i<arms.size();i++){ Arm&a=arms[i]; if(!a.alive||(int)i==b)continue; double s=0,ss=0; const float*x=arms[b].u.data(),*y=a.u.data(); for(int j=0;j<n;j++){double d=x[j]-y[j];s+=d;ss+=d*d;} double m0=s/n, var=(ss-n*m0*m0+(mid?20*0.09:0))/(n+(mid?20:0)), mean=(s+n0*(arms[b].prior-a.prior))/(n+n0), se=std::sqrt(std::max(var,1e-9)/(n+(level?0:n0)));
      if(mean>(mid?zMid:z)*se+(deeper?0.010:0.0005))a.alive=false; else {left++; if(mean+2*se>0.0015)close=false;} }
    if(!left){done=true;return;}
    if(level>=maxLevel){ if(close&&n>=400)done=true; return; }
    if(mid?(frac>(level+1.0)/(maxLevel+1)||(close&&n>=2000)):(n>=(level?160:bag>2?400:240)||(lateFast&&bag>2&&n>=(level?40:120)&&frac>0.22*(level+1))||(close&&n>=100)))nextLevel(); }
  void nextLevel(){ level++; std::vector<int> o; for(size_t i=0;i<arms.size();i++)if(arms[i].alive)o.push_back(i); std::sort(o.begin(),o.end(),[&](int a,int b){return score(arms[a])>score(arms[b]);}); static const size_t K[6]={0,14,8,6,5,4}; for(size_t i=K[level];i<o.size();i++)arms[o[i]].alive=false; if(o.size()<2){done=true;return;}
    for(auto&a:arms)if(a.alive){ a.prior=score(a); a.u.clear(); a.su=a.ssp=a.sopp=a.sown=0; } n=0; n0=bag>7?500:bag>2?160:50; }
  static void levelParams(Sim&s,int level){ static const int P[4]={2,4,7,100},D[6]={1,2,3,5,7,10},W[6]={8,10,12,16,20,30}; static const long L[6]={300,800,2000,5000,12000,30000}; s.plies=s.bag>7?P[std::min(level,3)]:100; if(s.bag>7){s.egDepth=0;return;} const int e=s.bag>2?level-1:level; if(e<0){s.egDepth=0;return;} s.egDepth=D[e];s.egWidth=W[e];s.egNodes=L[e]; }
};
static void runBatch(Sim&s,const std::vector<Move>&ms,int level,u64 seed,int cnt,std::vector<Sample>&out){ // seeds consecutive
  Controller::levelParams(s,level); static std::vector<Board> bs; bs.assign(ms.size(),s.b0); for(size_t j=0;j<ms.size();j++)if(ms[j].type==0)bs[j].place(ms[j]); out.resize(cnt*ms.size()); for(int i=0;i<cnt;i++){ u64 sd=(seed+i)*0x9E3779B97F4A7C15ull^0xABCDEF; s.deal(sd); for(size_t j=0;j<ms.size();j++)out[j*cnt+i]=s.roll(ms[j],bs[j],sd); } }
// single threaded convenience used in native matches
struct Player{ Sim s; Controller c; Endgame eg; bool infer=true; int maxArms=40; int forceLevel=-1; double inferFrac=0.12; long sims=0; int egSolved=0,egTotal=0;
  bool opt(const std::string&k,double v){ if(k=="carry")s.useCarry=v; else if(k=="old")s.oldModel=v; else if(k=="rep")s.autoRep=v; else if(k=="ifrac")inferFrac=v; else if(k=="late")c.lateFast=v; else if(k=="latez")c.lateZ=v; else if(k=="midz")c.midZ=v; else return false; return true; }
  Move think(const Pos&p,double ms,u64 seed){ double t0=nowMs(); s.useInfer=infer; s.set(p); if(s.bag==0){ if(eg.tt.empty())eg.init(18); Move m; eg.solve(s.b0,p.me,s.un,p.zeros>0,ms,m); egTotal++;egSolved+=eg.solved; return m; }
    c.init(s,maxArms,ms/1000); if(forceLevel>=0&&s.bag>7)c.maxLevel=forceLevel; if(c.done)return c.arms[0].m; s.infer(ms*inferFrac,seed); std::vector<Sample> o; int cnt=16; u64 sd=seed*1000003;
    while(!c.done&&nowMs()-t0<ms){ std::vector<int> ids; std::vector<Move> mv; for(size_t i=0;i<c.arms.size();i++)if(c.arms[i].alive){ids.push_back(i);mv.push_back(c.arms[i].m);} int k=std::max(4,std::min(64,(int)(600/ids.size()))); if(s.bag<=7)k=c.level?2:s.bag>2?24:8; runBatch(s,mv,c.level,sd,k,o); sd+=k; c.add(k,ids,o.data()); c.prune((nowMs()-t0)/ms); }
    sims+=c.totalSims; return c.arms[c.best()].m; } };
