// Search: win model, endgame solver, opponent-rack inference, rollouts, controller.
#pragma once
#include "engine.hpp"
#include <string>
#include "styles.hpp"
static const int WS_=300; static std::vector<u16> WT; // win table [unseen 0..100][spread+300], mover to act, 0..65535
static float winP(int unseen,float s){ if(WT.empty()){ return 1/(1+std::exp(-s/(8+6*std::sqrt((float)unseen)*.7f))); } unseen=std::min(unseen,100); s=std::max(-299.f,std::min(298.99f,s)); int i=(int)std::floor(s); float f=s-i; const u16*w=&WT[unseen*(2*WS_+1)+i+WS_]; return (w[0]*(1-f)+w[1]*f)/65535.f; }

struct Pos{ u8 sq[NS]; Rack me; int oppN=7, spread=0, zeros=0; // spread from the mover's side
  Rack thrown; // tiles we put back in the bag on our previous turn: the opponent's last rack cannot have held them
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
  void setDrift(){ drift=0; if(oLoss>=0)drift=oLoss; else if(useLevel){ for(int c=0;c<NC;c++)drift+=skill.q[c]*lossOf(c); drift=std::max(0.0,drift-5.2)*driftK; } }
  Pos p; Board b0; Rack un; int bag=0; Endgame eg; Gen g; int plies=2; int egDepth=0,egWidth=8; long egNodes=0; bool useInfer=true;
  // --- what the opponent holds ---
  // Every sampled holding is weighted by how likely it makes the play we saw, compared with every other play it allowed.
  // Several kinds of player are considered at once: soft choosers (temperature tau, in points) and players who
  // overlook plays (each better play is missed with probability 1-f). The mix is learned during the game.
  // Decision styles. 0..27: four learned ways of weighing a play (strong human, engine, regular player, beginner), each at seven
  // degrees of precision. 28..31 overlook plays (by value), 32..34 overlook plays and chase points.
  static const int NK=35; static double findOf(int k){ static const double F[4]={0.75,0.45,0.2,0.07}; return F[k]; }
  // Player classes, each a mix of decision styles fitted on recorded games: 0 strong engine, 1 strong human (real games), 2 best simple
  // move, 3 slightly erratic, 4 expert with small gaps, 5 knows all words but chases points, 6 overlooks 60%, 7 regular player,
  // 8 occasional player, 9 beginner, 10 overlooks 90%, 11 beginner with a tiny vocabulary
  static const int NC=12; static const double*mixOf(int c){ static const double M[NC][NK]={
      {0.0007,0.0010,0.0024,0.0073,0.0098,0.0065,0.0046,0.0007,0.0011,0.0053,0.2153,0.1193,0.1267,0.0272,0.0007,0.0007,0.0008,0.0010,0.0028,0.0084,0.0140,0.0007,0.0007,0.0007,0.0008,0.0010,0.0015,0.0019,0.0793,0.0394,0.1053,0.1294,0.0790,0.0024,0.0015},
      {0.0025,0.0058,0.0115,0.0121,0.0250,0.0628,0.0333,0.0031,0.0088,0.0182,0.0231,0.0281,0.0142,0.0129,0.0021,0.0023,0.0030,0.0061,0.0345,0.0388,0.0213,0.0020,0.0021,0.0024,0.0029,0.0053,0.0312,0.0277,0.1909,0.0684,0.2050,0.0318,0.0369,0.0138,0.0101},
      {0.0014,0.0015,0.0016,0.0019,0.0026,0.0050,0.0295,0.0014,0.0015,0.0018,0.0023,0.0032,0.0051,0.0097,0.0014,0.0014,0.0015,0.0016,0.0020,0.0028,0.0037,0.0014,0.0014,0.0014,0.0014,0.0015,0.0016,0.0016,0.8953,0.0031,0.0018,0.0015,0.0019,0.0016,0.0015},
      {0.0024,0.0040,0.0181,0.2023,0.0899,0.0153,0.0109,0.0025,0.0048,0.0513,0.1502,0.0326,0.0168,0.0128,0.0020,0.0022,0.0026,0.0036,0.0078,0.0078,0.0059,0.0020,0.0021,0.0023,0.0025,0.0032,0.0043,0.0038,0.2314,0.0218,0.0125,0.0165,0.0419,0.0067,0.0034},
      {0.0014,0.0016,0.0021,0.0027,0.0040,0.0081,0.0192,0.0015,0.0017,0.0026,0.0037,0.0058,0.0094,0.0126,0.0014,0.0014,0.0015,0.0017,0.0027,0.0067,0.0521,0.0014,0.0014,0.0014,0.0015,0.0018,0.0023,0.0029,0.6802,0.0690,0.0626,0.0033,0.0219,0.0042,0.0021},
      {0.0013,0.0013,0.0016,0.0020,0.0033,0.0080,0.0331,0.0013,0.0014,0.0018,0.0026,0.0041,0.0063,0.0089,0.0013,0.0013,0.0013,0.0015,0.0024,0.0058,0.0177,0.0013,0.0013,0.0013,0.0013,0.0015,0.0020,0.0028,0.0064,0.0026,0.0017,0.0014,0.8652,0.0018,0.0014},
      {0.0014,0.0015,0.0019,0.0027,0.0045,0.0066,0.0084,0.0014,0.0016,0.0024,0.0038,0.0061,0.0087,0.0100,0.0014,0.0014,0.0015,0.0017,0.0030,0.0080,0.0145,0.0014,0.0014,0.0014,0.0015,0.0017,0.0024,0.0033,0.0359,0.8345,0.0125,0.0026,0.0049,0.0024,0.0017},
      {0.0008,0.0009,0.0010,0.0012,0.0016,0.0021,0.0022,0.0009,0.0009,0.0011,0.0015,0.0019,0.0021,0.0022,0.0008,0.0008,0.0009,0.0011,0.0020,0.0111,0.4660,0.0008,0.0008,0.0008,0.0009,0.0013,0.0043,0.0585,0.0062,0.1978,0.1367,0.0043,0.0787,0.0046,0.0016},
      {0.0013,0.0015,0.0018,0.0020,0.0026,0.0034,0.0042,0.0013,0.0016,0.0019,0.0022,0.0026,0.0028,0.0033,0.0012,0.0013,0.0014,0.0020,0.0062,0.0947,0.0364,0.0012,0.0012,0.0013,0.0015,0.0026,0.0075,0.2907,0.0056,0.0124,0.0337,0.0305,0.2458,0.1721,0.0183},
      {0.0013,0.0015,0.0019,0.0024,0.0032,0.0031,0.0036,0.0013,0.0016,0.0020,0.0025,0.0024,0.0022,0.0023,0.0012,0.0013,0.0015,0.0018,0.0038,0.0067,0.0083,0.0012,0.0013,0.0014,0.0016,0.0029,0.1181,0.1161,0.0038,0.0052,0.0190,0.0085,0.0043,0.4664,0.1942},
      {0.0013,0.0017,0.0026,0.0035,0.0037,0.0035,0.0032,0.0014,0.0019,0.0032,0.0040,0.0043,0.0042,0.0037,0.0013,0.0013,0.0015,0.0019,0.0036,0.0046,0.0038,0.0013,0.0013,0.0014,0.0015,0.0022,0.0039,0.0058,0.0123,0.0196,0.2753,0.5722,0.0339,0.0065,0.0026},
      {0.0025,0.0044,0.0047,0.0041,0.0028,0.0020,0.0017,0.0036,0.0044,0.0040,0.0031,0.0024,0.0021,0.0021,0.0019,0.0024,0.0042,0.0132,0.0049,0.0024,0.0018,0.0019,0.0021,0.0028,0.0050,0.0099,0.0055,0.0048,0.0027,0.0036,0.0052,0.0545,0.0080,0.0111,0.8080}}; return M[c]; }
  struct Skill{ double q[NC]; double p[NK]; Skill(){reset();} void blend(){ for(int k=0;k<NK;k++){p[k]=0;for(int c=0;c<NC;c++)p[k]+=q[c]*mixOf(c)[k];} }
    static const double*prior(){ static const double I[NC]={.18,.12,.08,.08,.09,.06,.07,.12,.09,.05,.03,.03}; return I; }
    void reset(){ for(int c=0;c<NC;c++)q[c]=prior()[c]; blend(); }
    void learn(const double*ev,double pw){ double z=0; for(int c=0;c<NC;c++){double e=0;for(int k=0;k<NK;k++)e+=mixOf(c)[k]*ev[k]; q[c]*=std::pow(e+1e-9,pw); z+=q[c];} for(int c=0;c<NC;c++)q[c]=0.985*q[c]/z+0.015*prior()[c]; blend(); }
    void nextGame(){ for(int c=0;c<NC;c++)q[c]=0.8*q[c]+0.2*prior()[c]; blend(); } } skill, skill0; double learnPow=0.7;
  struct Part{ u8 t[7]; }; std::vector<Part> parts; std::vector<float> cum; int partN=0; double ess=0;
  // likelihood ratio (posterior/prior) of what they kept last turn, used as evidence about the next rack
  std::vector<std::pair<u32,float>> prev; int prevK=0; float prevTile[32][8]; double meanW=1; bool useCarry=true,useSkill=true,oldModel=false; double carryPow=0.8; Rack inferPlayed; Board inferB; int inferBag=0;
  void newGame(){ prev.clear(); prevK=0; if(!useSkill)skill.reset(); else skill.nextGame(); }
  float prevRho(const u8*c)const{ u32 r=leaveRank(c); auto it=std::lower_bound(prev.begin(),prev.end(),r,[](const std::pair<u32,float>&a,u32 b){return a.first<b;}); if(it!=prev.end()&&it->first==r)return it->second; double x=1; for(int t=0;t<=cfg.A;t++)if(c[t])x*=prevTile[t][std::min<int>(c[t],7)]; return (float)std::min(20.0,std::max(0.02,x)); }
  double carryOf(const Rack&R)const{ // mean over the ways last turn's kept tiles sit inside this rack
    if(!prevK||!useCarry)return 1; u8 l[7]; int n=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<R.c[t];j++)if(n<7)l[n++]=t; if(n!=7)return 1; double s=0; int c=0; for(int m=0;m<128;m++)if(__builtin_popcount(m)==prevK){ u8 q[32]={0}; for(int i=0;i<7;i++)if(m>>i&1)q[l[i]]++; s+=prevRho(q); c++; } return std::pow(s/c,carryPow); }
  std::vector<Move> iv; Gen ig;
  // What a play concedes: average best reply over a fixed set of racks, relative to the board average. Shared by all racks that allow the play.
  bool autoRep=true,repFill=true; int repK=10; double sharp=0.75; int repN=0; double leafBlend=0.02; float lambda=0.4f; std::vector<Rack> repR; std::vector<Gen> repG; std::vector<std::pair<u64,float>> repC; float repBase=0; long repUsed=0;
  void repliesReady(u64 seed){ if(repN<=0)return; repR.clear(); if((int)repG.size()<repN)repG.resize(repN); repC.assign(1<<14,{0,0}); Rack pool=un; for(int t=0;t<=cfg.A;t++)for(int j=0;j<inferPlayed.c[t];j++)pool.add(t); u8 a[100]; int n=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<pool.c[t];j++)a[n++]=t; for(int t=0;t<=cfg.A;t++)for(int j=0;j<p.me.c[t];j++)a[n++]=t; Rng r(seed); 
    for(int i=0;i<repN;i++){ Rack q; for(int j=0;j<7;j++){std::swap(a[j],a[j+r.below(n-j)]);q.add(a[j]);} repR.push_back(q); repG[i].subsets(q,20,0); } repBase=concede(inferB); }
  float concede(const Board&b){ float s=0; for(int i=0;i<repN;i++){repG[i].run(b,0); s+=repG[i].best.eq/256.f;} return s/repN; }
  float concedeOf(const Move&m){ if(m.type)return 0; u64 h=inferB.hash|1; for(int i=0;i<m.len;i++)if(m.t[i]){int c=m.start+i;h+=ZB[m.dir?c*N+m.line:m.line*N+c][m.t[i]];} h|=1; auto&e=repC[(h>>30)&(repC.size()-1)]; if(e.first==h)return e.second; Board b=inferB; b.place(m); e={h,concede(b)-repBase}; repUsed++; return e.second; }
  // Probability of the observed play under each style, compared with every play this rack allowed.
  // For swaps only the number of tiles is known, so all swaps of that size count, and one of them is drawn to get the kept tiles.
  std::vector<float> cn; 
  void playProbs(const Rack&R,int obsEq,double*p,Rng*r,Part*pt){ iv.clear(); ig.subsets(R,inferBag,0); ig.run(inferB,&iv); const bool ex=p_last.type==1; const size_t K=repN>0?std::min<size_t>(repK,iv.size()):0; if(K)std::partial_sort(iv.begin(),iv.begin()+K,iv.end(),[](const Move&x,const Move&y){return x.eq>y.eq;});
    float cm=0; cn.assign(K,0); for(size_t i=0;i<K;i++){cn[i]=concedeOf(iv[i]);cm+=cn[i];} float co=0; if(K){ if(!ex)co=concedeOf(p_last); cm=(cm+co)/(K+!ex); }
    int bestE=-(1<<28),bestS=0; for(auto&m:iv){bestE=std::max(bestE,m.eq);bestS=std::max(bestS,(int)m.score);} 
    auto util=[&](const Move&m,int eq,float con,float*u){ const float gap=(bestE-eq)/256.f; float f[14]; f[0]=-std::min(gap,4.f);f[1]=-std::min(std::max(gap-4,0.f),10.f);f[2]=-std::min(std::max(gap-14,0.f),60.f);f[3]=m.score*.1f; for(int k=4;k<14;k++)f[k]=0; if(m.type==0){ f[4]=-con*.2f; int fm=2,fc=7; if(gap<25||bestS-m.score<15)famOf(inferB,m,fm,fc); f[5]=fm==0;f[6]=fm==1||fm==2;f[7]=fc==0;f[8]=m.np==7;f[11]=m.np<=2;f[12]=m.len>=6&&m.np<7;f[13]=m.np==7&&fm==0; } else if(m.type==1)f[9]=1; else f[10]=1; for(int d=0;d<SD;d++){float x=0;for(int k=0;k<14;k++)x+=(float)SDIR[d][k]*f[k];u[d]=x;} };
    static const int NB=600; static TLS float H[SD][NB],HX[SD][NB]; memset(H,0,sizeof H); static TLS float ET[SS][NB]; static TLS bool init=false; if(!init){init=true;for(int k=0;k<SS;k++)for(int g=0;g<NB;g++)ET[k][g]=std::exp(-(g+.5)*.05*SSC[k]);} if(ex)memset(HX,0,sizeof HX);
    static TLS std::vector<float> U; U.resize(iv.size()*SD); float um[SD]; for(float&x:um)x=-1e9; for(size_t i=0;i<iv.size();i++){ util(iv[i],iv[i].eq,i<K?cn[i]-cm:0,&U[i*SD]); for(int d=0;d<SD;d++)um[d]=std::max(um[d],U[i*SD+d]); } float uo[SD]; if(!ex){ util(p_last,obsEq,K?co-cm:0,uo); for(int d=0;d<SD;d++)um[d]=std::max(um[d],uo[d]); }
    for(size_t i=0;i<iv.size();i++)for(int d=0;d<SD;d++){ int g=(int)((um[d]-U[i*SD+d])*20); if(g<NB){H[d][g]++; if(ex&&iv[i].type==1&&iv[i].np==p_last.np)HX[d][g]++;} }
    for(int d=0;d<SD;d++)for(int k=0;k<SS;k++){ double Z=0,X=0; for(int g=0;g<NB;g++)Z+=H[d][g]*ET[k][g]; if(ex){for(int g=0;g<NB;g++)X+=HX[d][g]*ET[k][g];} else X=std::exp(-(um[d]-uo[d]+.025)*SSC[k]); p[d*SS+k]=std::min(1.0,X/Z); }
    int pick=-1,nb=0,ns=0,xc=0; if(ex){ double tot=0; int bx=-(1<<28); for(size_t i=0;i<iv.size();i++)if(iv[i].type==1&&iv[i].np==p_last.np){ xc++; bx=std::max(bx,iv[i].eq); double w=std::exp((iv[i].eq-bestE)/(256.0*2.5)); tot+=w; if(r&&r->unit()*tot<w)pick=i; } if(!xc){for(int k=0;k<NK;k++)p[k]=0;return;} obsEq=bx; }
    const int os=ex?0:p_last.score; for(auto&m:iv){ if(m.eq>obsEq)nb++; if(m.score>os)ns++; } for(int k=0;k<4;k++){ double f=findOf(k); p[28+k]=f*std::pow(1-f,nb); } { static const double F[3]={0.4,0.15,0.05}; for(int k=0;k<3;k++)p[32+k]=F[k]*std::pow(1-F[k],ns); }
    for(int k=0;k<NK;k++)p[k]=p[k]*(1-leafBlend)+leafBlend*(ex?xc:1)/iv.size();
    if(pt&&ex&&pick>=0){ Rack q=R; takeTiles(q,iv[pick]); int z=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<q.c[t];j++)pt->t[z++]=t; } }
  Move p_last; double lastEv[NK]={0};
  bool inferSetup(){ if(!p.hasLast||p.last.type==2||un.n<=7)return false; p_last=p.last; inferPlayed=Rack(); inferB.clear(); memcpy(inferB.sq[0],p.sq,NS); if(p.last.type==0){ const Move&m=p.last; for(int i=0;i<m.len;i++)if(m.t[i]){int c=m.start+i; inferB.sq[0][m.dir?c*N+m.line:m.line*N+c]=0; inferPlayed.add(m.t[i]&BLANK?0:m.t[i]);} } inferB.rebuild(); inferBag=p.last.type==0?un.n+inferPlayed.n-7:un.n-7; return true; }
  double weightOf(const Rack&R,const Rack&kept,Rng*r,Part*pt,double*pk){ int e=p.last.type==0?p.last.score*UNIT+(inferBag>0&&kept.n<=6?leaveVal(kept.c):0):0; playProbs(R,e,pk,r,pt); if(oldModel&&p.last.type==0){int b=-(1<<28);for(auto&m:iv)b=std::max(b,m.eq);return std::exp(-std::max(0,b-e)/1280.0)+0.004;} double w=0; for(int k=0;k<NK;k++)w+=skill.p[k]*pk[k]; if(sharp!=1)w=std::pow(w,sharp); return w*carryOf(R)*thrownRatio(R); }
  // hypergeometric correction: chance of this rack from the unseen tiles without the ones we threw, relative to all unseen tiles
  bool useThrown=true,adapt=true; double thrownRatio(const Rack&R)const{ if(!p.thrown.n||!useThrown)return 1; double x=1; for(int t=0;t<=cfg.A;t++)if(p.thrown.c[t]){ int U=un.c[t]+inferPlayed.c[t],T=std::min<int>(p.thrown.c[t],U),r=R.c[t]; for(int j=0;j<r;j++)x*=U-j>0?std::max(0.0,(double)(U-T-j)/(U-j)):0; } return x; }
  double logRatio(const Rack&kept){ Rack R=kept; for(int t=0;t<=cfg.A;t++)for(int j=0;j<inferPlayed.c[t];j++)R.add(t); double pk[NK]; Skill now=skill; skill=skillBefore; auto pv=prev; prev=prevOld; int k=prevK; prevK=prevKOld; std::swap(prevTile,prevTileOld); double w=weightOf(R,kept,0,0,pk); std::swap(prevTile,prevTileOld); prev=pv; prevK=k; skill=now; return std::log2(std::max(1e-9,w)/meanW); }
  Skill skillBefore; std::vector<std::pair<u32,float>> prevOld; int prevKOld=0; float prevTileOld[32][8];
  bool keptKnown=false; Rack keptTrue; // test only: perfect knowledge of the tiles kept, the ceiling for any inference
  void infer(double ms,u64 seed,int maxN=100000){ if(keptKnown){ parts.clear();cum.clear();partN=0; if(keptTrue.n&&keptTrue.n<=7&&un.n>=keptTrue.n){ Part q; int n=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<keptTrue.c[t];j++)q.t[n++]=t; parts.push_back(q);cum.push_back(1);partN=n; } return; }
    if(!useInfer||!inferSetup()){ prevK=0; prev.clear(); return; } const bool play=p.last.type==0; int k=7-p.last.np; skillBefore=skill; prevOld=prev; prevKOld=prevK; memcpy(prevTileOld,prevTile,sizeof prevTile);
    Rng r(seed); if(autoRep)repN=ms>=250?8:0; repliesReady(seed^0x77); u8 a[100],a2[8]; int n=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<un.c[t];j++)a[n++]=t; double end=nowMs()+ms,tot=0,tot2=0; double ev[NK]={0}; for(double&x:lastEv)x=0; struct Raw{u32 r;float w,i;}; std::vector<Raw> raw; double pc[32][8]={},qc[32][8]={}; if(k<=0)maxN=std::min(maxN,60);
    int cnt=0; const int need=play?k:7; double wsum=0,tm[32]={0},t0[32]={0},tilt[32]; bool tilted=false; int next=150; u8 rc[32]; // adaptive importance sampling
    for(int it=0;it<maxN&&((it&3)||nowMs()<end);it++){ double iw=1; if(!tilted)for(int i=0;i<need;i++)std::swap(a[i],a[i+r.below(n-i)]); else { memcpy(rc,un.c,32); double tot2_=0; int left=n; for(int t=0;t<=cfg.A;t++)tot2_+=rc[t]*tilt[t]; for(int i=0;i<need;i++){ double x=r.unit()*tot2_; int t=0; for(int z=0;z<=cfg.A;z++)if(rc[z]){t=z; if((x-=rc[z]*tilt[z])<0)break;} iw*=tot2_/(left*tilt[t]); a2[i]=t; rc[t]--;left--; tot2_-=tilt[t]; } }
      const u8*a_=tilted?a2:a; Rack q=inferPlayed,kept; Part pt; for(int i=0;i<need;i++){q.add(a_[i]); if(play){kept.add(a_[i]);pt.t[i]=a_[i];}} double pk[NK]; double w=weightOf(q,kept,&r,&pt,pk), cr=carryOf(q)*thrownRatio(q); for(int z=0;z<NK;z++)ev[z]+=pk[z]*cr*iw; wsum+=iw; w*=iw; for(int i=0;i<need;i++){tm[a_[i]]+=w;t0[a_[i]]+=iw;} if(!play){kept=Rack();for(int i=0;i<k;i++)kept.add(pt.t[i]);}
      tot+=w;tot2+=w*w;cnt++; parts.push_back(pt);cum.push_back(tot); if(k>0&&k<=6){ raw.push_back({leaveRank(kept.c),(float)w,(float)iw}); for(int t=0;t<=cfg.A;t++){int c=std::min<int>(kept.c[t],7);pc[t][c]+=iw;qc[t][c]+=w;} }
      if(adapt&&cnt==next&&need>0&&tot>0){ next*=3; tilted=true; double z=0,z0=0; for(int t=0;t<=cfg.A;t++){z+=tm[t];z0+=t0[t];} for(int t=0;t<=cfg.A;t++)tilt[t]=std::min(4.0,std::max(0.25,std::pow((tm[t]/z+0.004)/(t0[t]/z0+0.004),0.8))); } }
    meanW=tot/std::max(1e-9,wsum); ess=tot2>0?tot*tot/tot2:0; partN=std::max(0,k); if(cnt<30||k<=0||tot<=0){parts.clear();cum.clear();partN=0;}
    for(int i=0;i<NK;i++)lastEv[i]=cnt?ev[i]/wsum:0;
    // learn what kind of player this is
    if(cnt>=20&&useSkill)skill.learn(lastEv,learnPow);
    prev.clear(); prevK=0; if(k>0&&k<=6&&cnt>=100&&tot>0){ prevK=k; std::sort(raw.begin(),raw.end(),[](const Raw&x,const Raw&y){return x.r<y.r;}); for(size_t i=0;i<raw.size();){ size_t j=i; double s=0,z=0; while(j<raw.size()&&raw[j].r==raw[i].r){s+=raw[j].w;z+=raw[j].i;j++;} prev.push_back({raw[i].r,(float)(s/z/meanW)}); i=j; } for(int t=0;t<32;t++)for(int c=0;c<8;c++)prevTile[t][c]=(float)((qc[t][c]/tot*wsum+3)/(pc[t][c]+3)); } }
  Gen gp[2]; std::vector<std::pair<u64,int>> memo; long memoHit=0,memoMiss=0;
  void set(const Pos&q){ p=q; if(p.last.type==1)memset(p.last.t,0,sizeof p.last.t); /* swapped tiles are secret: only their number is known */ b0.clear(); memcpy(b0.sq[0],p.sq,NS); b0.rebuild(); p.unseen(un); bag=std::max(0,un.n-p.oppN); parts.clear();cum.clear();partN=0; if(eg.tt.empty())eg.init(17); if(memo.empty())memo.assign(1<<16,{0,0}); }
  u8 sbag[100]; int sbn=0; Rack sopp;
  bool oracle=false; Rack oracleRack;
  void deal(u64 seed){ Rng r(seed); Rack rem=un; sopp=Rack(); if(oracle){sopp=oracleRack;for(int t=0;t<=cfg.A;t++){rem.c[t]-=sopp.c[t];}rem.n-=sopp.n;} else if(partN){ double x=r.unit()*cum.back(); size_t i=std::lower_bound(cum.begin(),cum.end(),(float)x)-cum.begin(); if(i>=parts.size())i=parts.size()-1; for(int j=0;j<partN&&sopp.n<p.oppN;j++){sopp.add(parts[i].t[j]);rem.sub(parts[i].t[j]);} }
    sbn=0; for(int t=0;t<=cfg.A;t++)for(int j=0;j<rem.c[t];j++)sbag[sbn++]=t; for(int i=sbn-1;i>0;i--)std::swap(sbag[i],sbag[r.below(i+1)]); while(sopp.n<p.oppN&&sbn)sopp.add(sbag[--sbn]); }
  // How each class replies in the lookahead: share of words overlooked, and how much it cares about what it keeps
  double oMiss=-1,oAlpha=1; bool useLevel=true; double levelCut=0;
  static void levelOf(int c,double&miss,double&alpha){ static const double M[NC]={0,.05,0,.25,.3,0,.6,.65,.8,.9,.9,.95},A[NC]={1,1,1,1,.9,0,1,.6,.25,.1,1,.1}; miss=M[c];alpha=A[c]; }
  void setLevel(u64 seed){ double miss=0,alpha=1; if(oMiss>=0){miss=oMiss;alpha=oAlpha;} else if(useLevel){ Rng r(seed^0x1234567); double x=r.unit(); int c=0; while(c<NC-1&&(x-=skill.q[c])>0)c++; levelOf(c,miss,alpha); if(miss<levelCut)miss=0; } gp[1].missT=(u32)(miss*4294967295.0); gp[1].missS=seed*0x2545F4914F6CDD1Dull; gp[1].lvScale=(int)(alpha*16); }
  // points per turn the opponent gives up (net of what the board returns to us), used beyond the lookahead's last step
  double drift=0,oLoss=-1,driftK=1;
  static double lossOf(int c){ static const double L[NC]={0,1,0,3,3,4,5,8,13,18,13,21}; return L[c]; }
  Sample roll(const Move&m,const Board&after,u64 seed){ setLevel(seed);
    Rng r(seed^0x55); u8 bg[100]; int bn=sbn; memcpy(bg,sbag,sbn); Rack k[2]={p.me,sopp}; Board b=after; int sp=p.spread, turn=0; int zeros=p.zeros; Sample o{0,0,0,0}; int lv[2]={0,0};
    auto finish=[&](int s){ o.sp=s; o.u=(s>0?1.f:s==0?.5f:0.f)+s*0.00004f; return o; };
    const Move*cm=&m; 
    for(int ply=0;;ply++){
      // apply *cm for player turn
      int sg=turn?-1:1; if(ply)if(cm->type==0)b.place(*cm); sp+=sg*cm->score; if(ply==1)o.opp=cm->score; if(ply==2)o.own=cm->score; takeTiles(k[turn],*cm); zeros=cm->type==0?0:zeros+1;
      if(!k[turn].n&&!bn)return finish(sp+sg*2*rackPts(k[!turn])); lv[turn]=bn>0&&k[turn].n<=6?leaveVal(k[turn].c):0; int ex=cm->type==1?cm->np:0; while(k[turn].n<7&&bn)k[turn].add(bg[--bn]); for(int i=0;i<ex;i++){bg[bn++]=cm->t[i];std::swap(bg[bn-1],bg[r.below(bn)]);}
      if(zeros>=6)return finish(sp-rackPts(k[0])+rackPts(k[1])); turn^=1; sg=-sg;
      if(!bn){ int v; if(egDepth){ u64 key=b.hash^Endgame::rh(k[turn],0)^Endgame::rh(k[!turn],1)^(zeros?ZS[0]:0)^(egDepth*0x9E3779B97F4A7C15ull); auto&e=memo[key&(memo.size()-1)]; if(e.first==key){v=e.second;memoHit++;} else { v=eg.quick(b,k[turn],k[!turn],zeros>0,egDepth,egWidth,egNodes); e={key,v}; memoMiss++; } } else v=eg.playout(b,k[turn],k[!turn],zeros>0); return finish(sp+sg*v); }
      if(ply>=plies&&bn>=7){ float s=sg*sp+(lv[turn]-lv[!turn])/(float)UNIT; s+=(float)(sg*drift*(bn+7)/9.5); float w=winP(bn+7,s); o.u=turn?1-w:w; o.sp=sg*s; o.u+=o.sp*0.00004f; return o; }
      Gen&G2=gp[turn]; G2.subsets(k[turn],bn,0); G2.run(b,0); cm=&G2.best; } }
};

// ---------- controller: decides which candidates get more simulations, and how deep ----------
// Level 0 looks at every candidate shallowly. Each further level keeps the survivors, searches them deeper and
// uses the previous level's estimate as its prior, so depth refines a verdict instead of restarting it.
struct Controller{ int maxSwap=8,minSwap=4; /* swaps: at most 8, and the best 4 are always searched when within 15 points of the best simple value */
  std::vector<Arm> arms; int n=0; int bag=0; int level=0,maxLevel=0; double z=3.0,zMid=2.4,n0=60; int lateCap=30; bool lateFast=false,oldW=false; double lateZ=3.0,midZ=0; double coreS=0; bool done=false; long totalSims=0; int deepest=0;
  static int levels(int bag,double coreSec){ if(bag<=2)return 5; if(bag<=4)return 4; if(bag<=7)return 3; return coreSec<4?0:coreSec<10?1:coreSec<30?2:3; }
  void init(Sim&s,int maxArms,double coreSec=0){ arms.clear(); n=0;level=0;done=false;totalSims=0; bag=s.bag; std::vector<Move> v; s.g.subsets(s.p.me,s.bag,rackPts(s.un)); s.g.run(s.b0,&v); std::sort(v.begin(),v.end(),[](const Move&a,const Move&b){return a.eq>b.eq;});
    zMid=coreSec<4?2.4:3.0; z=lateFast?2.4:lateZ; if(midZ>0)zMid=midZ; int cap=lateFast&&bag<=7?std::min(maxArms+30,45):maxArms+(bag<=7?30:0), ex=0; int top=v[0].eq; for(auto&m:v){ if((int)arms.size()>=cap)break; if(m.type==1&&++ex>maxSwap)continue; if(m.type==2&&bag>2&&v.size()>1)continue; if(arms.size()>=12&&bag>7&&top-m.eq>30*UNIT)break; arms.push_back({m,{}}); }
    if(minSwap){ int have=0; for(auto&a:arms)have+=a.m.type==1; int seen=0; for(auto&m:v)if(m.type==1){ if(++seen<=have)continue; if(have>=minSwap||top-m.eq>15*UNIT)break; arms.push_back({m,{}}); have++; } }
    if(bag<=2)for(auto&m:v)if(m.type==2){bool h=false; for(auto&a:arms)h|=a.m.type==2; if(!h)arms.push_back({m,{}});} coreS=coreSec; maxLevel=levels(bag,coreSec); n0=bag>7?60:bag>2?12:3; for(auto&a:arms)a.prior=priorOf(s,a.m); if(arms.size()<2)done=true; }
  static float priorOf(Sim&s,const Move&m){ float e=s.p.spread+m.eq/(float)UNIT; return 1-winP(s.un.n,-e)+e*0.00004f; }
  double score(const Arm&a)const{ return (a.su+n0*a.prior)/(n+n0); }
  void add(int cnt,const std::vector<int>&ids,const Sample*r){ for(size_t j=0;j<ids.size();j++){ Arm&a=arms[ids[j]]; if(!a.alive)continue; for(int i=0;i<cnt;i++){ const Sample&x=r[j*cnt+i]; a.u.push_back(x.u); a.su+=x.u; a.ssp+=x.sp; a.sopp+=x.opp; a.sown+=x.own; } } n+=cnt; totalSims+=cnt*(long)ids.size(); }
  int leader(){ int b=0; double bv=-9; for(size_t i=0;i<arms.size();i++)if(arms[i].alive&&score(arms[i])>bv){bv=score(arms[i]);b=i;} return b; }
  int best(){return leader();}
  // frac: share of the time budget already used
  void prune(double frac){ if(n<(bag>7?12:24))return; int b=leader(),left=0; bool close=true; const bool mid=bag>7, deeper=mid&&level<maxLevel;
    for(size_t i=0;i<arms.size();i++){ Arm&a=arms[i]; if(!a.alive||(int)i==b)continue; double s=0,ss=0; const float*x=arms[b].u.data(),*y=a.u.data(); for(int j=0;j<n;j++){double d=x[j]-y[j];s+=d;ss+=d*d;} double m0=s/n, var=(ss-n*m0*m0+(mid?20*0.09:0))/(n+(mid?20:0)), mean=(s+n0*(arms[b].prior-a.prior))/(n+n0), se=std::sqrt(std::max(var,1e-9)/(n+(level&&(!mid||oldW)?0:n0)));
      if(mean>(mid?zMid:z)*se+(deeper?0.010:0.0005))a.alive=false; else {left++; if(mean+2*se>0.0015)close=false;} }
    if(!left){done=true;return;}
    if(level>=maxLevel){ if(close&&n>=400)done=true; return; }
    if(mid?(frac>(level+1.0)/(maxLevel+1)||(close&&n>=2000)):(n>=(level?160:bag>2?400:240)||(lateFast&&bag>2&&n>=(level?40:120)&&frac>0.22*(level+1))||(close&&n>=100)))nextLevel(); }
  // How many deep samples the verdict so far is worth: the variance of one deep comparison divided by the variance of the
  // shallow verdict (its sampling error plus the typical gap between shallow and full-depth truth, about 0.3% of win chance)
  double worth(){ int b=leader(),k=0; double t=0; for(size_t i=0;i<arms.size();i++){ Arm&a=arms[i]; if(!a.alive||(int)i==b||n<2)continue; double s=0,ss=0; const float*x=arms[b].u.data(),*y=a.u.data(); for(int j=0;j<n;j++){double d=x[j]-y[j];s+=d;ss+=d*d;} t+=(ss/n-s/n*s/n)/(n+n0); k++; } double v=k?t/k:1e-4; static const double DV[4]={0.03,0.05,0.09,0.12}; return DV[std::min(level+1,3)]/(v+9e-6); }
  void nextLevel(){ const double w=bag>7?worth():0; level++; std::vector<int> o; for(size_t i=0;i<arms.size();i++)if(arms[i].alive)o.push_back(i); std::sort(o.begin(),o.end(),[&](int a,int b){return score(arms[a])>score(arms[b]);}); static const size_t K[6]={0,14,8,6,5,4}; for(size_t i=K[level];i<o.size();i++)arms[o[i]].alive=false; if(o.size()<2){done=true;return;}
    for(auto&a:arms)if(a.alive){ a.prior=score(a); a.u.clear(); a.su=a.ssp=a.sopp=a.sown=0; } n=0; n0=bag>7?(oldW?500:w):bag>2?160:50; }
  static void levelParams(Sim&s,int level){ static const int P[4]={2,4,10,100},D[6]={1,2,3,5,7,10},W[6]={8,10,12,16,20,30}; static const long L[6]={300,800,2000,5000,12000,30000}; s.plies=s.bag>7?P[std::min(level,3)]:100; if(s.bag>7){s.egDepth=0;return;} const int e=s.bag>2?level-1:level; if(e<0){s.egDepth=0;return;} s.egDepth=D[e];s.egWidth=W[e];s.egNodes=L[e]; }
};
static void runBatch(Sim&s,const std::vector<Move>&ms,int level,u64 seed,int cnt,std::vector<Sample>&out){ // seeds consecutive
  Controller::levelParams(s,level); static TLS std::vector<Board> bs; bs.assign(ms.size(),s.b0); for(size_t j=0;j<ms.size();j++)if(ms[j].type==0)bs[j].place(ms[j]); out.resize(cnt*ms.size()); for(int i=0;i<cnt;i++){ u64 sd=(seed+i)*0x9E3779B97F4A7C15ull^0xABCDEF; s.deal(sd); for(size_t j=0;j<ms.size();j++)out[j*cnt+i]=s.roll(ms[j],bs[j],sd); } }
#ifndef __wasm__
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <memory>
// Threads live as long as the pool, so each keeps its caches warm.
struct Pool{ std::vector<std::thread> t; std::mutex m; std::condition_variable a,b; std::function<void(int)> f; int gen=0,left=0; bool quit=false;
  void size(int n){ while((int)t.size()<n-1){ int id=t.size()+1; t.emplace_back([this,id]{ int seen=0; for(;;){ std::function<void(int)> g; { std::unique_lock<std::mutex> l(m); a.wait(l,[&]{return quit||gen!=seen;}); if(quit)return; seen=gen; g=f; } g(id); { std::lock_guard<std::mutex> l(m); if(--left==0)b.notify_one(); } } }); } }
  void run(std::function<void(int)> g){ if(t.empty()){g(0);return;} { std::lock_guard<std::mutex> l(m); f=g; left=t.size(); gen++; } a.notify_all(); g(0); std::unique_lock<std::mutex> l(m); b.wait(l,[&]{return left==0;}); }
  ~Pool(){ { std::lock_guard<std::mutex> l(m); quit=true; } a.notify_all(); for(auto&x:t)x.join(); } };
// The engine used in matches: any number of threads. Every thread infers the opponent's tiles from its own samples and simulates its own deals.
struct Player{ Sim s; Controller c; std::vector<std::unique_ptr<Sim>> ex; std::vector<Endgame> egs; Endgame eg; Pool pool; int threads=1; bool infer=true; int maxArms=40; int forceLevel=-1; double inferFrac=0.12; long sims=0; int egSolved=0,egTotal=0;
  Sim&sim(int i){ return i?*ex[i-1]:s; }
  void ready(){ while((int)ex.size()<threads-1){ ex.emplace_back(new Sim(s)); } pool.size(threads); if((int)egs.size()<threads-1){egs.resize(threads-1);} }
  void newGame(){ s.newGame(); for(auto&x:ex)x->newGame(); }
  bool opt(const std::string&k,double v){ if(k=="threads")threads=(int)v; else if(k=="level")forceLevel=(int)v; else if(k=="carry")s.useCarry=v; else if(k=="old")s.oldModel=v; else if(k=="rep")s.autoRep=v; else if(k=="ifrac")inferFrac=v; else if(k=="omiss")s.oMiss=v; else if(k=="oalpha")s.oAlpha=v; else if(k=="lvl")s.useLevel=v; else if(k=="oloss")s.oLoss=v; else if(k=="lcut")s.levelCut=v; else if(k=="late")c.lateFast=v; else if(k=="maxswap")c.maxSwap=v; else if(k=="minswap")c.minSwap=v; else if(k=="oldw")c.oldW=v; else if(k=="latez")c.lateZ=v; else if(k=="midz")c.midZ=v; else return false; return true; }
  Move think(const Pos&p,double ms,u64 seed){ ready(); const int T=threads; double t0=nowMs(); s.useInfer=infer; s.set(p); for(int i=1;i<T;i++){sim(i).useInfer=infer;sim(i).set(p);}
    if(s.bag==0){ egTotal++; if(T==1){ if(eg.tt.empty())eg.init(18); Move m; eg.solve(s.b0,p.me,s.un,p.zeros>0,ms,m); egSolved+=eg.solved; return m; }
      std::vector<Move> bm(T); std::vector<int> val(T,-99999); pool.run([&](int i){ Endgame&e=i?egs[i-1]:eg; if(e.tt.empty())e.init(18); Board b=s.b0; b.dirty=~0u;b.epoch=0; val[i]=e.solve(b,p.me,s.un,p.zeros>0,ms,bm[i],30,i,T); });
      bool all=true; int D=99; for(int i=0;i<T;i++){Endgame&e=i?egs[i-1]:eg; if(!e.solved){all=false;D=std::min(D,e.depthDone);}} int bv=-99999; Move m=bm[0]; for(int i=0;i<T;i++){ Endgame&e=i?egs[i-1]:eg; if(e.byDepth.empty())continue; int d=std::min<int>(e.byDepth.size(),D)-1; if(d<0)d=0; auto&x=e.byDepth[(all||e.solved)?e.byDepth.size()-1:d]; if(x.first>bv){bv=x.first;m=x.second;} } egSolved+=all; return m; }
    c.init(s,maxArms,ms/1000*T); if(forceLevel>=0&&s.bag>7)c.maxLevel=forceLevel; if(c.done)return c.arms[0].m;
    pool.run([&](int i){ sim(i).infer(ms*inferFrac,seed+i*7919); }); if(T>1){ for(int q=0;q<Sim::NC;q++){double a=0;for(int i=0;i<T;i++)a+=sim(i).skill.q[q]; for(int i=0;i<T;i++)sim(i).skill.q[q]=a/T;} for(int i=0;i<T;i++)sim(i).skill.blend(); } for(int i=0;i<T;i++)sim(i).setDrift();
    std::vector<std::vector<Sample>> o(T); std::vector<int> num(T); u64 sd=seed*1000003;
    while(!c.done&&nowMs()-t0<ms){ std::vector<int> ids; std::vector<Move> mv; for(size_t i=0;i<c.arms.size();i++)if(c.arms[i].alive){ids.push_back(i);mv.push_back(c.arms[i].m);} int k=std::max(4,std::min(64,(int)(600/ids.size()))); if(s.bag<=7)k=c.level?2:s.bag>2?24:8;
      pool.run([&](int i){ runBatch(sim(i),mv,c.level,sd+i*k,k,o[i]); }); sd+=T*k; for(int i=0;i<T;i++)c.add(k,ids,o[i].data()); c.prune((nowMs()-t0)/ms); }
    sims+=c.totalSims; return c.arms[c.best()].m; } };
#endif
