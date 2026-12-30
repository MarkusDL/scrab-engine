// Records turns of stand-in players in the same format as idata. args: words leaves seed games out kind...
#include "../src/players.hpp"
double nowMs(){return 0;}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); for(int a=5;a<c;a++){ static Sham S; Sham::parse(v[a],S); Rng r(atoi(v[3])*100+a); FILE*o=fopen((std::string("rec_")+v[a]+"_"+v[3]+".bin").c_str(),"wb"); double loss=0;long n=0; long pts=0,op=0; int G_=atoi(v[4]);
  for(int g=1;g<=G_;g++){ S.voc=r.next(); Board b;b.clear();u8 bag[100];int bn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t;for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); int start=g&1;
   for(int turn=start,z=0;z<6;turn^=1){ static Gen gg; Move m; gg.subsets(k[turn],bn,rackPts(k[!turn]));gg.run(b,0); if(!turn)m=gg.best; else { m=S.play(b,k[1],bn,rackPts(k[0]),r); if(bn>7){loss+=(gg.best.eq-m.eq)/256.;n++;} } (turn?pts:op)+=m.score; Rack mine=k[0]; b.place(m);takeTiles(k[turn],m);Rack kept=k[turn]; if(turn&&bn>0){ fwrite(&g,4,1,o);fwrite(b.sq[0],1,NS,o);fwrite(&mine,sizeof mine,1,o);fwrite(&m,sizeof m,1,o);fwrite(&kept,sizeof kept,1,o); }
    while(k[turn].n<7&&bn)k[turn].add(bag[--bn]); if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);} z=m.type==0?0:z+1; if(!k[turn].n)break; } }
  fclose(o); printf("%-9s average equity given up per turn %.1f, points per game %ld (static opponent %ld)\n",v[a],loss/n,pts/G_,op/G_); fflush(stdout); } }
