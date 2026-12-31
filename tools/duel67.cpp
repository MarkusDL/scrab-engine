// Compares version 6 (A) with the current engine (B) move by move. A game is played against a searching opponent; on every turn of ours both
// settings choose a move with only the public information. Where they differ, both moves are played out many times
// from the TRUE position (real opponent rack, random bag order). Output: win chance gained by B over A, per move and per game.
#include "../src/common.hpp"
#include "../src/search.hpp"
#include "../src/ext.hpp"
#include "../src/players.hpp"
#include <chrono>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <memory>
namespace V6{
#include "v6/search_v6x.hpp"
}
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
template<class PL> static void conf(PL&p,double&ms,const char*s){ // "ms=500 infer=1 level=-1 arms=40 key=value ..."
  std::string t(s); for(char&ch:t)if(ch==',')ch=' '; char k[32]; double v; const char*q=t.c_str(); int n; ms=500; while(sscanf(q," %31[a-zA-Z0-9]=%lf%n",k,&v,&n)==2){ q+=n; std::string K=k; if(K=="ms")ms=v; else if(K=="infer")p.infer=v; else if(K=="level")p.forceLevel=v; else if(K=="arms")p.maxArms=v; else if(!p.opt(K,v)){printf("unknown option %s\n",k);exit(1);} } }
int main(int c,char**v){ // words leaves win seed seconds A B [villain ms | macondo ms as m500]
 initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); std::string s; readFile(v[3],s); WT.resize(s.size()/2); memcpy(WT.data(),s.data(),s.size()); Rng r(atoll(v[4])); double end=nowMs()+atof(v[5])*1000; static Player PN,V; static V6::Player PO; double ms[2]; conf(PO,ms[0],v[6]);conf(PN,ms[1],v[7]); V.infer=false; const char*vs=c>8?v[8]:"250"; static Ext X; bool mac=vs[0]=='m'; double vms=atof(vs+mac); static Sham H; bool sh=!mac&&vs[0]>57&&Sham::parse(vs,H); if(mac){X.ms=vms;X.extra="candidates 40";X.start("/home/claude/ext/macondo");}
 auto same=[](const Move&a,const Move&b){return a.type==b.type&&a.np==b.np&&a.len==b.len&&(a.type==1||(a.dir==b.dir&&a.line==b.line&&a.start==b.start))&&!memcmp(a.t,b.t,a.type==1?a.np:a.len);};
 const bool LATE=getenv("LATE"); static Sim T; T.useInfer=false; T.useLevel=false; double S=0,SS=0,PS=0,PSS=0; long n=0,df=0; int games=0; double ph[3]={0},ph2[3]={0};int pn[3]={0}; std::vector<double> gs;
 while(nowMs()<end){ Board b;b.clear();u8 bag[100];int bn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t;for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); int sc[2]={0,0}; Move last; bool has=false; PN.newGame();PO.newGame(); H.voc=r.next(); Move mine; bool hm=false; double g=0; int first=r.below(2);
  for(int turn=first,z=0;bn>0&&nowMs()<end+20000;turn^=1){ Pos p; memcpy(p.sq,b.sq[0],NS);p.me=k[turn];p.oppN=k[!turn].n;p.spread=sc[turn]-sc[!turn];p.zeros=z;p.hasLast=has;if(has)p.last=last; Move m;
   if(turn==1){ if(sh)m=H.play(b,k[1],bn,rackPts(k[0]),r); else if(mac)X.ms=LATE&&bn>20?60:vms,m=X.ask(b.sq[0],k[1],sc[1],sc[0],z,has,last); else m=V.think(p,vms,r.next()); }
   else { Move ch[2]; if(hm&&mine.type==1)for(int i=0;i<mine.np;i++)p.thrown.add(mine.t[i]); V6::Pos o; memcpy(o.sq,p.sq,NS);o.me=p.me;o.oppN=p.oppN;o.spread=p.spread;o.zeros=p.zeros;o.hasLast=p.hasLast;o.last=p.last; const bool skip=LATE&&bn>16; ch[0]=PO.think(o,skip?60:ms[0],r.next()); ch[1]=PN.think(p,skip?60:ms[1],r.next()); m=ch[r.below(2)]; mine=m;hm=true; n++; double d=0,dp=0; if(!skip&&!same(ch[0],ch[1])){ df++; T.set(p); T.oracle=true;T.oracleRack=k[1]; T.plies=100;T.egDepth=bn<=7?2:0;T.egWidth=10;T.egNodes=1200; Board nb[2]={T.b0,T.b0}; for(int i=0;i<2;i++)if(!ch[i].type)nb[i].place(ch[i]); int it=bn<=7?300:1500; for(int j=0;j<it;j++){ u64 sd=r.next(); T.deal(sd); Sample x=T.roll(ch[0],nb[0],sd),y=T.roll(ch[1],nb[1],sd); d+=(y.u-x.u)-(y.sp-x.sp)*0.00004; dp+=y.sp-x.sp; } d/=it;dp/=it; fprintf(stderr,"X bag %d spread %d z %d | %s (%d) | %s (%d) | %.3f %.1f | parts %d/%d ess %.0f/%.0f sims %.0f/%.0f lev %d/%d\n",bn,p.spread,z,::ms(ch[0]).c_str(),ch[0].score,::ms(ch[1]).c_str(),ch[1].score,d,dp,(int)PO.s.parts.size(),(int)PN.s.parts.size(),PO.s.ess,PN.s.ess,(double)PO.c.totalSims,(double)PN.c.totalSims,PO.c.level,PN.c.level); } S+=d;SS+=d*d;PS+=dp;PSS+=dp*dp;g+=d; int f=bn>50?0:bn>14?1:2; ph[f]+=d;pn[f]++;ph2[f]+=d*d; }
   b.place(m);sc[turn]+=m.score;takeTiles(k[turn],m); while(k[turn].n<7&&bn)k[turn].add(bag[--bn]); if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);} z=m.type==0?0:z+1; last=m;has=true; if(z>=6||!k[turn].n)break; }
  gs.push_back(g); games++; }
 double m=0,q=0; for(double x:gs)m+=x; m/=gs.size(); for(double x:gs)q+=(x-m)*(x-m); q=sqrt(q)/gs.size();
 printf("D %ld %ld %d %.6f %.6f %.4f %.4f | B over A per game: win %+.2f ±%.2f %%, points %+.2f ±%.2f | moves %ld differ %ld games %d | by phase (per move) early %+.2f mid %+.2f late %+.2f\n",n,df,games,S,SS,PS,PSS,100*m,196*q,PS/games,1.96*sqrt(PSS)/games,n,df,games,100*ph[0]/std::max(1,pn[0]),100*ph[1]/std::max(1,pn[1]),100*ph[2]/std::max(1,pn[2]));  printf("H"); for(int f=0;f<3;f++)printf(" %d %.6f %.6f",pn[f],ph[f],ph2[f]); puts(""); }
