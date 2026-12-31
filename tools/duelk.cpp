// Compares two settings of the engine move by move. A game is played against a searching opponent; on every turn of ours both
// settings choose a move with only the public information. Where they differ, both moves are played out many times
// from the TRUE position (real opponent rack, random bag order). Output: win chance gained by B over A, per move and per game.
#include "../src/common.hpp"
#include "../src/search.hpp"
#include "../src/ext.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
static void conf(Player&p,double&ms,const char*s){ // "ms=500 infer=1 level=-1 arms=40 key=value ..."
  std::string t(s); for(char&ch:t)if(ch==',')ch=' '; char k[32]; double v; const char*q=t.c_str(); int n; ms=500; while(sscanf(q," %31[a-zA-Z0-9]=%lf%n",k,&v,&n)==2){ q+=n; std::string K=k; if(K=="ms")ms=v; else if(K=="infer")p.infer=v; else if(K=="level")p.forceLevel=v; else if(K=="arms")p.maxArms=v; else if(!p.opt(K,v)){printf("unknown option %s\n",k);exit(1);} } }
int main(int c,char**v){ // words leaves win seed seconds A B [villain ms | macondo ms as m500]
 initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); std::string s; readFile(v[3],s); WT.resize(s.size()/2); memcpy(WT.data(),s.data(),s.size()); Rng r(atoll(v[4])); double end=nowMs()+atof(v[5])*1000; static Player P[2],V; double ms[2]; for(int i=0;i<2;i++)conf(P[i],ms[i],v[6+i]); V.infer=false; const char*vs=c>8?v[8]:"250"; static Ext X; bool mac=vs[0]=='m'; double vms=atof(vs+mac); if(mac){X.ms=vms;X.extra="candidates 40";X.start("/home/claude/ext/macondo");}
 auto same=[](const Move&a,const Move&b){return a.type==b.type&&a.np==b.np&&a.len==b.len&&(a.type==1||(a.dir==b.dir&&a.line==b.line&&a.start==b.start))&&!memcmp(a.t,b.t,a.type==1?a.np:a.len);};
 static Sim T; T.useInfer=false; T.useLevel=false; double S=0,SS=0,PS=0,PSS=0; long n=0,df=0; int games=0; double ph[3]={0};int pn[3]={0}; std::vector<double> gs;
 while(nowMs()<end){ Board b;b.clear();u8 bag[100];int bn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t;for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); int sc[2]={0,0}; Move last; bool has=false; Rack keptO; for(auto&p:P)p.newGame(); double g=0; int first=r.below(2);
  for(int turn=first,z=0;bn>0&&nowMs()<end+20000;turn^=1){ Pos p; memcpy(p.sq,b.sq[0],NS);p.me=k[turn];p.oppN=k[!turn].n;p.spread=sc[turn]-sc[!turn];p.zeros=z;p.hasLast=has;if(has)p.last=last; Move m;
   if(turn==1){ if(mac)m=X.ask(b.sq[0],k[1],sc[1],sc[0],z,has,last); else m=V.think(p,vms,r.next()); }
   else { Move ch[2]; P[1].s.keptKnown=has&&getenv("KEPT");P[1].s.keptTrue=getenv("FULL")?k[1]:keptO; for(int i=0;i<2;i++)ch[i]=P[i].think(p,ms[i],r.next()); m=ch[r.below(2)]; n++; double d=0,dp=0; if(!same(ch[0],ch[1])){ df++; T.set(p); T.oracle=true;T.oracleRack=k[1]; T.plies=100;T.egDepth=0; Board nb[2]={T.b0,T.b0}; for(int i=0;i<2;i++)if(!ch[i].type)nb[i].place(ch[i]); int it=1500; for(int j=0;j<it;j++){ u64 sd=r.next(); T.deal(sd); Sample x=T.roll(ch[0],nb[0],sd),y=T.roll(ch[1],nb[1],sd); d+=(y.u-x.u)-(y.sp-x.sp)*0.00004; dp+=y.sp-x.sp; } d/=it;dp/=it; } S+=d;SS+=d*d;PS+=dp;PSS+=dp*dp;g+=d; int f=bn>50?0:bn>14?1:2; ph[f]+=d;pn[f]++; }
   b.place(m);sc[turn]+=m.score;takeTiles(k[turn],m); if(turn==1)keptO=k[1]; while(k[turn].n<7&&bn)k[turn].add(bag[--bn]); if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);} z=m.type==0?0:z+1; last=m;has=true; if(z>=6||!k[turn].n)break; }
  gs.push_back(g); games++; }
 double m=0,q=0; for(double x:gs)m+=x; m/=gs.size(); for(double x:gs)q+=(x-m)*(x-m); q=sqrt(q)/gs.size();
 printf("D %ld %ld %d %.6f %.6f %.4f %.4f | B over A per game: win %+.2f ±%.2f %%, points %+.2f ±%.2f | moves %ld differ %ld games %d | by phase (per move) early %+.2f mid %+.2f late %+.2f\n",n,df,games,S,SS,PS,PSS,100*m,196*q,PS/games,1.96*sqrt(PSS)/games,n,df,games,100*ph[0]/std::max(1,pn[0]),100*ph[1]/std::max(1,pn[1]),100*ph[2]/std::max(1,pn[2])); }
