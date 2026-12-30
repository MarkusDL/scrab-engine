// For every recorded turn: probability of the play under each decision style, averaged over sampled racks (ev) and for the true rack (pt)
#include "../src/common.hpp"
#include "../src/search.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); static Sim S; int maxN=atoi(v[3]),maxG=atoi(v[4]); S.autoRep=false; S.repN=8;S.lambda=.4; S.useCarry=false; S.leafBlend=0;
 for(int f=5;f<c;f++){ FILE*h=fopen(v[f],"rb"); if(!h)continue; int g; u8 sq[NS]; Rack mine,kept; Move m; while(fread(&g,4,1,h)==1){ fread(sq,1,NS,h);fread(&mine,sizeof mine,1,h);fread(&m,sizeof m,1,h);fread(&kept,sizeof kept,1,h); if(g>maxG)break; Pos p; memcpy(p.sq,sq,NS);p.me=mine;p.oppN=7;p.hasLast=true;p.last=m; S.newGame(); S.set(p); if(S.un.n<=8||m.type==2)continue; S.infer(1e9,g*100+S.un.n,maxN); double pt[Sim::NK]={0}; int ok=0; if(m.type==0&&kept.n>0&&kept.n<7){ Rack R=kept; for(int t=0;t<=26;t++)for(int j=0;j<S.inferPlayed.c[t];j++)R.add(t); S.playProbs(R,m.score*UNIT+leaveVal(kept.c),pt,0,0); ok=1; } printf("%s %d %d %d %d",v[f],g,S.un.n-7,m.type,ok); for(int i=0;i<Sim::NK;i++)printf(" %.4g",S.lastEv[i]); for(int i=0;i<Sim::NK;i++)printf(" %.4g",pt[i]); puts(""); } fclose(h); } }
