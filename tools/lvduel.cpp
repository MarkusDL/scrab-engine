// Two leave tables against each other in fast greedy-by-value games, each deal played twice with the seats swapped.
#include "../src/common.hpp"
#include <chrono>
#include <cmath>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]); loadLeaves(v[2]); std::vector<int16_t> A=LV; loadLeaves(v[3]); std::vector<int16_t> B; int cur=1; Rng r(atoi(v[4])); double end=nowMs()+atof(v[5])*1000; double s=0,s2=0,w=0;long n=0; static Gen gg;
 while(nowMs()<end){ u8 deal[100];int dn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)deal[dn++]=t;for(int i=99;i>0;i--)std::swap(deal[i],deal[r.below(i+1)]); u64 sd=r.next(); double d=0; for(int f=0;f<2;f++){ Rng q(sd); Board b;b.clear();u8 bag[100];memcpy(bag,deal,100);int bn=100; Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); int sc[2]={0,0}; for(int turn=0,z=0;z<6;turn^=1){ int want=turn^f; if(want!=cur){ LV.swap(cur?B:A); LV.swap(want?B:A); cur=want; } 
    gg.subsets(k[turn],bn,rackPts(k[!turn]));gg.run(b,0);Move m=gg.best;b.place(m);sc[turn]+=m.score;takeTiles(k[turn],m);while(k[turn].n<7&&bn)k[turn].add(bag[--bn]);if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[q.below(bn)]);}z=m.type==0?0:z+1;if(!k[turn].n){sc[turn]+=2*rackPts(k[!turn]);break;} }
   double x=sc[1^f]-sc[f]; d+=x; w+=x>0?1:x<0?0:.5; } s+=d/2;s2+=d*d/4;n++; }
 printf("second table: %+.3f points a game +-%.3f, wins %.2f%% (%ld pairs)\n",s/n,1.96*sqrt((s2/n-s*s/n/n)/n),50*w/n,n); }
