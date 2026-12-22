// Records opponent turns (board before, our rack, play, tiles really kept) for offline inference tuning.
#include "../src/common.hpp"
#include "../src/search.hpp"
#include "../src/ext.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); Rng r(atoi(v[3])); double end=nowMs()+atof(v[4])*1000; FILE*o=fopen(v[5],"wb"); static Ext X; X.ms=atof(v[6]); X.extra="candidates 40"; X.start("/home/claude/ext/macondo"); int g=0,rec=0;
 while(nowMs()<end){ g++; Board b;b.clear();u8 bag[100];int bn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t;for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); int sc[2]={0,0}; Move last; bool has=false; int start=g&1;
  for(int turn=start,z=0;z<4&&bn>=1;turn^=1){ Move m; static Gen gg; if(turn==0){gg.subsets(k[0],bn,0);gg.run(b,0);m=gg.best;} else m=X.ask(b.sq[0],k[1],sc[1],sc[0],z,has,last);
   Rack mine=k[0]; b.place(m);sc[turn]+=m.score;takeTiles(k[turn],m); Rack kept=k[turn]; if(turn==1&&bn>0){ fwrite(&g,4,1,o);fwrite(b.sq[0],1,NS,o);fwrite(&mine,sizeof mine,1,o);fwrite(&m,sizeof m,1,o);fwrite(&kept,sizeof kept,1,o); rec++; }
   while(k[turn].n<7&&bn)k[turn].add(bag[--bn]); if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);} z=m.type==0?0:z+1; last=m;has=true; } }
 fclose(o); printf("%d games %d records\n",g,rec); }
