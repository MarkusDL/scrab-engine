// Matches between two configurations. Each deal is played twice with seats and tile order swapped.
#include "../src/common.hpp"
#include "../src/search.hpp"
#include "../src/ext.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
struct Conf{ int kind=0; double ms=300; int plies=-1; bool infer=true; int arms=40; }; // kind 0 static, 1 full, 2 highest score
static Conf parse(const char*s){ Conf c; char k[16]; int inf=1; sscanf(s,"%15[a-z],%lf,%d,%d,%d",k,&c.ms,&c.plies,&inf,&c.arms); c.infer=inf; c.kind=!strcmp(k,"static")?0:!strcmp(k,"greedy")?2:!strcmp(k,"macondo")?3:1; return c; }
int main(int c,char**v){ // words leaves win seed seconds A B
 initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); std::string s; readFile(v[3],s); WT.resize(s.size()/2); memcpy(WT.data(),s.data(),s.size()); u64 seed=atoll(v[4]); double end=nowMs()+atof(v[5])*1000; Conf cf[2]={parse(v[6]),parse(v[7])}; static Player P[2]; for(int i=0;i<2;i++){P[i].forceLevel=cf[i].plies;P[i].infer=cf[i].infer;P[i].maxArms=cf[i].arms;} bool verbose=c>8; static Ext X; for(int i=0;i<2;i++)if(cf[i].kind==3){X.ms=cf[i].ms;X.extra="candidates "+std::to_string(cf[i].arms);X.start("/home/claude/ext/macondo");}
 double w=0,sd=0,sq=0,pts[2]={0,0},ow=0; int games=0; double tms[2]={0,0}; long mv[2]={0,0}; double rackW[2]={0,0}; Gen gg;
 for(u64 deal=seed;nowMs()<end;deal++)for(int sw=0;sw<2;sw++){ Rng r(deal); Board b;b.clear();u8 bag[100];int bn=0; for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t; for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]); Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); int sc[2]={0,0}; Move last; bool has=false;
  // seat 0 is played by configuration sw
  for(int turn=0,z=0;;turn^=1){ int who=turn^sw; Move m; double t0=nowMs(); if(cf[who].kind==1){ Pos p; memcpy(p.sq,b.sq[0],NS);p.me=k[turn];p.oppN=k[!turn].n;p.spread=sc[turn]-sc[!turn];p.zeros=z;p.hasLast=has;if(has)p.last=last; m=P[who].think(p,cf[who].ms,r.next()); }
     else if(cf[who].kind==3)m=X.ask(b.sq[0],k[turn],sc[turn],sc[!turn],z,has,last);
     else if(cf[who].kind==0){ gg.subsets(k[turn],bn,rackPts(k[!turn]));gg.run(b,0);m=gg.best; } else { std::vector<Move> a; gg.subsets(k[turn],bn,0);gg.run(b,&a); m=a.back(); int bs=-1; for(auto&x:a)if(x.type==0&&x.score>bs){bs=x.score;m=x;} if(bs<0&&bn>=7)for(auto&x:a)if(x.type==1&&x.np==7)m=x; }
     tms[who]+=nowMs()-t0;mv[who]++; if(verbose){ std::string rk; for(int t=0;t<=26;t++)for(int j=0;j<k[turn].c[t];j++)rk+=t?char(64+t):'?'; printf("%d %-8s %-18s %3d  (%d-%d) bag %d arms\n",who,rk.c_str(),ms(m).c_str(),m.score,sc[0],sc[1],bn); }
     b.place(m);sc[turn]+=m.score;takeTiles(k[turn],m); while(k[turn].n<7&&bn)k[turn].add(bag[--bn]); if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);} z=m.type==0?0:z+1; last=m;has=true; if(!k[turn].n){sc[turn]+=2*rackPts(k[!turn]);break;} if(z>=6||(z>=2&&!bn)){sc[0]-=rackPts(k[0]);sc[1]-=rackPts(k[1]);break;} }
  int d=sc[sw]-sc[!sw]; w+=d>0?1:d==0?.5:0; sd+=d;sq+=d*(double)d; pts[0]+=sc[sw];pts[1]+=sc[!sw]; games++; if(verbose)printf("== %d-%d\n",sc[sw],sc[!sw]); }
 double p=w/games; printf("bad %ld; %s vs %s: games %d win %.1f%% +-%.1f spread %.1f +-%.1f  avg %.0f-%.0f  ms/move %.0f/%.0f sims/move %ld/%ld eg solved %d/%d\n",X.bad,v[6],v[7],games,100*p,196*sqrt(p*(1-p)/games),sd/games,1.96*sqrt(sq/games)/sqrt(games),pts[0]/games,pts[1]/games,tms[0]/mv[0],tms[1]/mv[1],P[0].sims/std::max(1l,mv[0]),P[1].sims/std::max(1l,mv[1]),P[0].egSolved+P[1].egSolved,P[0].egTotal+P[1].egTotal); }
