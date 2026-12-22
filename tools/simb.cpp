#include "../src/common.hpp"
#include "../src/search.hpp"
#include <chrono>
#include <ctime>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); std::string s; readFile(v[3],s); WT.resize(s.size()/2); memcpy(WT.data(),s.data(),s.size()); int NP=atoi(v[4]),it=atoi(v[5]); static Sim S; Rng r(3); double cpu=0,chk=0; long sims=0;
 for(int g=0;g<NP;g++){ Board b;b.clear();u8 bag[100];int bn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t;for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); int stop=2+g%13;
  for(int turn=0,q=0;;turn^=1,q++){ static Gen gg; if(q==stop&&bn>7){ Pos p; memcpy(p.sq,b.sq[0],NS);p.me=k[turn];p.oppN=7;p.spread=0; S.set(p); Controller C; C.init(S,15); std::vector<Move> mv; for(auto&a:C.arms)mv.push_back(a.m); std::vector<Sample> o; clock_t t0=clock(); runBatch(S,mv,0,777,it,o); cpu+=(clock()-t0)/(double)CLOCKS_PER_SEC; sims+=o.size(); for(auto&x:o)chk+=x.u; break; } if(!bn)break;
   gg.subsets(k[turn],bn,rackPts(k[!turn]));gg.run(b,0);Move m=gg.best;b.place(m);takeTiles(k[turn],m);while(k[turn].n<7&&bn)k[turn].add(bag[--bn]);if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);}} }
 printf("%.0f sims/s (%.1f us each) chk %.3f\n",sims/cpu,cpu/sims*1e6,chk/sims); }
