// Browser bindings. All calls exchange data through one shared buffer (io).
#include "engine.hpp"
#include "search.hpp"
#include <cstdlib>
#define EX(n) extern "C" __attribute__((export_name(#n)))
extern "C" __attribute__((import_module("env"),import_name("now"))) double js_now(); double nowMs(){return js_now();}
static u8 io[1<<20]; static Sim S; static Controller C; static Endgame EGm; static Pos P; static std::vector<int> ids; static std::vector<Sample> out_; static std::vector<Move> mv; static int solvedDepth,solvedFull;
EX(io_ptr) u8*io_ptr(){return io;}
EX(alloc) u8*alloc_(int n){return (u8*)malloc(n);} EX(release) void release_(u8*p){free(p);}
EX(setup) void setup(const u8*w,int wn,const u8*l,int ln,const u8*t,int tn,const u8*f,int fn){ dataEpoch++; S.eg.tt.clear();S.memo.clear();EGm.tt.clear(); initBonus();initChoose();initZob(); std::vector<std::vector<u8>> ws; std::vector<u8> c; for(int i=0;i<=wn;i++){ u8 ch=i<wn?w[i]:'\n'; if(ch>='A'&&ch<='Z')ch+=32; if(ch>='a'&&ch<='z')c.push_back(ch-96); else { if(ch=='\n'&&c.size()>=2&&c.size()<=15)ws.push_back(c); if(ch=='\n')c.clear(); else if(ch!='\r')c.resize(99); } } G=Gaddag(); G.build(ws); if(fn&&fn==(int)ws.size())FM.build(ws,f,fn);
  if(ln){LV.resize(LVN);memcpy(LV.data(),l,std::min<size_t>(ln,LVN*2));} if(tn){WT.resize(tn/2);memcpy(WT.data(),t,tn);} }
static void putMove(u8*o,const Move&m){ o[0]=m.type;o[1]=m.dir;o[2]=m.line;o[3]=m.start;o[4]=m.len;o[5]=m.np;memcpy(o+6,&m.score,2);memcpy(o+8,&m.eq,4);memcpy(o+12,m.t,15); }
static Move getMove(const u8*o){ Move m;memset(&m,0,sizeof m); m.type=o[0];m.dir=o[1];m.line=o[2];m.start=o[3];m.len=o[4];m.np=o[5];memcpy(&m.score,o+6,2);memcpy(&m.eq,o+8,4);memcpy(m.t,o+12,15);return m; }
// io: 0..224 board, 225..251 rack counts, 252 oppN, 253 zeros, 254 hasLast, 256 spread i32, 260 last move(27)
EX(position) int position(double coreSec,int maxArms){ P=Pos(); memcpy(P.sq,io,NS); for(int t=0;t<27;t++){P.me.c[t]=io[225+t];P.me.n+=io[225+t];} P.oppN=io[252];P.zeros=io[253];P.hasLast=io[254]; int sp;memcpy(&sp,io+256,4);P.spread=sp; P.last=getMove(io+260); for(int t=0;t<27;t++){P.thrown.c[t]=io[288+t];P.thrown.n+=io[288+t];} Rack u;P.unseen(u); for(int t=0;t<27;t++)if((int8_t)u.c[t]<0)return -1; S.set(P); S.drift=0; C=Controller(); C.init(S,maxArms,coreSec); return C.arms.size(); }
EX(bag) int bag_(){return S.bag;}
// Evidence is kept per viewpoint (0 the engine reading the person, 1 hints reading the engine). Analysing the same turn twice must not count twice.
struct View{ Sim::Skill sk; std::vector<std::pair<u32,float>> pv; int pk=0; float pt[32][8]; int turn=-9; };
static View before[2],after[2];
static void load(const View&v){ S.skill=v.sk;S.prev=v.pv;S.prevK=v.pk;memcpy(S.prevTile,v.pt,sizeof v.pt); } static void save(View&v,int turn){ v.sk=S.skill;v.pv=S.prev;v.pk=S.prevK;memcpy(v.pt,S.prevTile,sizeof v.pt);v.turn=turn; }
EX(newgame) void newgame(){ for(int i=0;i<2;i++){ load(after[i]); S.newGame(); save(after[i],-9); before[i]=after[i]; } }
EX(infer) double infer_(double ms,int seed,int maxN,int view,int turn){ View&a=after[view],&b=before[view]; if(a.turn!=turn){ b=a; if(turn!=a.turn+2){b.pk=0;b.pv.clear();} } load(b); S.infer(ms,seed,maxN); save(a,turn); S.setDrift(); return S.ess; }
EX(getskill) void getskill(int view){ float*f=(float*)io; for(int i=0;i<Sim::NC;i++)f[i]=after[view].sk.q[i]; }
EX(setskill) void setskill(int view){ const float*f=(const float*)io; for(View*v:{&after[view],&before[view]}){ for(int i=0;i<Sim::NC;i++)v->sk.q[i]=f[i]; v->sk.blend(); } }
// chance the opponent holds at least one / expected number of each tile
EX(beliefs) void beliefs(int n){ float*f=(float*)io; for(int i=0;i<54;i++)f[i]=0; for(int i=0;i<n;i++){S.deal(i*7919+5);for(int t=0;t<27;t++){f[t]+=S.sopp.c[t]>0;f[27+t]+=S.sopp.c[t];}} for(int i=0;i<54;i++)f[i]/=n; }
EX(batch) int batch(int nIds,int level,double seed,int cnt){ const u16*q=(u16*)io; mv.clear(); for(int i=0;i<nIds;i++)mv.push_back(C.arms[q[i]].m); runBatch(S,mv,level,(u64)seed,cnt,out_); memcpy(io,out_.data(),out_.size()*sizeof(Sample)); return out_.size()*sizeof(Sample); }
// io: nIds u16 ids, results follow at 1024
EX(add) void add_(int nIds,int cnt,double frac){ const u16*q=(u16*)io; ids.assign(q,q+nIds); C.add(cnt,ids,(const Sample*)(io+1024)); C.prune(frac); }
EX(state) int state(){ u16*q=(u16*)io; int k=0; for(size_t i=0;i<C.arms.size();i++)if(C.arms[i].alive)q[k++]=i; return k; }
EX(info) int info(int w){ return w==0?C.done:w==1?C.level:w==2?C.n:w==3?C.best():w==4?solvedDepth:w==5?solvedFull:0; }
EX(totalsims) double totalsims(){return C.totalSims;}
// arm record: move(27) pad 28 | f32 win, spread, opp, own | i32 n | alive
EX(arminfo) void arminfo(int i){ Arm&a=C.arms[i]; putMove(io,a.m); float*f=(float*)(io+28); int n=std::max<size_t>(1,a.u.size()); double sp=a.ssp/n; f[0]=a.su/n-sp*0.00004;f[1]=sp;f[2]=a.sopp/n;f[3]=a.sown/n; ((int*)f)[4]=a.u.size(); ((int*)f)[5]=a.alive; }
// root moves are split over `parts` workers. io: header move(27) | i32 value at 28 | ranked list from 32 | per-depth best from 1024
EX(endgame) int endgame(double ms,int part,int parts){ if(EGm.tt.empty())EGm.init(19); Move m; int v=EGm.solve(S.b0,P.me,S.un,P.zeros>0,ms,m,30,part,parts); solvedDepth=EGm.depthDone;solvedFull=EGm.solved; putMove(io,m); int n=std::min<size_t>(EGm.rootv.size(),12); auto put=[](u8*o,const std::pair<int,Move>&x){putMove(o,x.second);memcpy(o+28,&x.first,4);}; for(int i=0;i<n;i++)put(io+32+32*i,EGm.rootv[i]); for(size_t i=0;i<EGm.byDepth.size();i++)put(io+1024+32*i,EGm.byDepth[i]); memcpy(io+28,&v,4); return n; }
// io: board 225, then n pairs (square,tile). returns score/-1/-2; words at io+512 as len,ok,letters
EX(check) int check(int n){ std::vector<std::pair<int,u8>> pl; for(int i=0;i<n;i++)pl.push_back({io[228+2*i],io[229+2*i]}); std::vector<std::vector<u8>> w; std::vector<u8> ok; u8 b[NS];memcpy(b,io,NS); int r=checkPlay(b,pl,&w,&ok); u8*o=io+512; *o++=w.size(); for(size_t i=0;i<w.size();i++){*o++=w[i].size();*o++=ok[i];memcpy(o,w[i].data(),w[i].size());o+=w[i].size();} return r; }
// io+260 holds a move that must be among the candidates; returns its index
static u64 mkey(const Move&m){ u64 h=m.type+1; if(m.type==0){ for(int i=0;i<m.len;i++)if(m.t[i]){int c=m.start+i;h+=ZB[m.dir?c*N+m.line:m.line*N+c][m.t[i]];} } else for(int i=0;i<m.np;i++)h+=ZB[7][m.t[i]]; return h; }
EX(force) int force(){ Move w=getMove(io+260); u64 k=mkey(w); for(size_t i=0;i<C.arms.size();i++)if(mkey(C.arms[i].m)==k)return i; std::vector<Move> v; S.g.subsets(P.me,S.bag,rackPts(S.un)); S.g.run(S.b0,&v); for(auto&m:v)if(mkey(m)==k){C.arms.push_back({m,{}});C.arms.back().prior=Controller::priorOf(S,m);C.done=C.arms.size()<2;return C.arms.size()-1;} return -1; }
