#include "../src/common.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); Rng r(7); double T[3]={0},P=0,S=0;long K[3]={0}; double chk=0;
 for(int g=0;g<1200;g++){ Board b;b.clear();u8 bag[100];int bn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t;for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]);
  for(int turn=0,z=0;z<2;turn^=1){ static Gen gg; int bl=k[turn].c[0]; double t0=nowMs(); gg.subsets(k[turn],bn,rackPts(k[!turn])); double t1=nowMs(); gg.run(b,0); double t2=nowMs(); Move m=gg.best; b.place(m); double t3=nowMs(); S+=t1-t0;T[bl]+=t2-t1;K[bl]++;P+=t3-t2; chk+=m.eq; takeTiles(k[turn],m);while(k[turn].n<7&&bn)k[turn].add(bag[--bn]);if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);}z=m.type==0?0:z+1;if(!k[turn].n)break;} }
 long n=K[0]+K[1]+K[2]; printf("subsets %.1f place %.1f | run: no blank %.1fus (%.0f%%) one %.1fus (%.0f%%) two %.1fus (%.1f%%) total %.1f chk %.0f\n",S/n*1e3,P/n*1e3,T[0]/K[0]*1e3,100.*K[0]/n,T[1]/K[1]*1e3,100.*K[1]/n,T[2]/K[2]*1e3,100.*K[2]/n,(S+P+T[0]+T[1]+T[2])/n*1e3,chk); }
