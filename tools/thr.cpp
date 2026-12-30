#include "../src/common.hpp"
#include "../src/search.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); std::string s; readFile(v[3],s); WT.resize(s.size()/2); memcpy(WT.data(),s.data(),s.size()); for(int T:{1,2}){ static Player P[3]; Player&p=P[T]; p.threads=T; Pos q; memset(q.sq,0,NS); const char*w="QUOIN"; for(int i=0;i<5;i++)q.sq[7*15+5+i]=w[i]-64; for(int t:{1,5,9,14,18,19,0})q.me.add(t); for(int k=0;k<3;k++){ double t0=nowMs(); Move m=p.think(q,4000,5+k); printf("threads %d: %s after %.1fs, %ld simulations, level %d of %d, win %.3f\n",T,ms(m).c_str(),(nowMs()-t0)/1000,p.c.totalSims,p.c.level,p.c.maxLevel,p.c.score(p.c.arms[p.c.best()])); } } }
