// Endgame benchmark: share solved exactly and quality at a time limit, judged by the best value any run found
#include "../src/common.hpp"
#include "../src/search.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); double ms=atof(v[3]); int G_=atoi(v[4]); Rng r(515); static Endgame eg; eg.init(20); eg.g.allSlow=getenv("SLOW"); int n=0,sol=0; double t=0,dep=0; long nodes=0; long long sum=0;
 for(int g=0;g<G_;g++){ Board b;b.clear();u8 bag[100];int bn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t;for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); Gen gg;
  for(int turn=0,z=0;z<3;turn^=1){ if(!bn){ Move m; double t0=nowMs(); std::fill(eg.tt.begin(),eg.tt.end(),TTE{0,0,0,-1,0}); t0=nowMs(); int x=eg.solve(b,k[turn],k[!turn],false,ms,m); t+=nowMs()-t0; n++; sol+=eg.solved; dep+=eg.depthDone; nodes+=eg.nodes; if(eg.solved)sum+=x; if(c>5)printf("%d:%d%s ",g,x,eg.solved?"":"?"); break; }
   gg.subsets(k[turn],bn,rackPts(k[!turn]));gg.run(b,0);Move m=gg.best;b.place(m);takeTiles(k[turn],m);while(k[turn].n<7&&bn)k[turn].add(bag[--bn]);if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);}z=m.type==0?0:z+1;if(!k[turn].n)break;} }
 printf("\nlimit %.0f: endgames %d solved %d (%.0f%%) avg %.0f ms depth %.1f nodes/s %.0f\n",ms,n,sol,100.*sol/n,t/n,dep/n,nodes/t*1000); }
