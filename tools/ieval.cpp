// Scores inference settings on recorded turns. args: words leaves maxN files... ; settings from env
#include "../src/common.hpp"
#include "../src/search.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
static double E(const char*n,double d){const char*s=getenv(n);return s?atof(s):d;}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); static Sim S; int maxN=atoi(v[3]); S.autoRep=false;S.repN=E("REP",0);S.lambda=E("LAM",.5);S.useCarry=E("CARRY",1);S.carryPow=E("CP",.8);S.useSkill=E("SKILL",1); S.oldModel=E("OLD",0); S.leafBlend=E("MIX",0.02);S.skillA=E("SA",10); double sum=0,s2=0,t=0; int n=0; double by[8]={0};int bn[8]={0}; double pk[Sim::NK]={0}; int only=E("MAXG",1e9);
 for(int f=4;f<c;f++){ FILE*h=fopen(v[f],"rb"); int g,pg=-1; u8 sq[NS]; Rack mine,kept; Move m; S.skill.reset(); while(fread(&g,4,1,h)==1){ fread(sq,1,NS,h);fread(&mine,sizeof mine,1,h);fread(&m,sizeof m,1,h);fread(&kept,sizeof kept,1,h); if(g>only)break; if(g!=pg)S.newGame(); pg=g; Pos p; memcpy(p.sq,sq,NS);p.me=mine;p.oppN=7;p.hasLast=true;p.last=m; S.set(p); if(S.un.n<=8)continue; double t0=nowMs(); S.infer(1e9,g*100+S.un.n,maxN); t+=nowMs()-t0; if(m.type==0&&kept.n>0&&kept.n<7){double x=S.logRatio(kept); sum+=x;s2+=x*x;n++;by[kept.n]+=x;bn[kept.n]++;} } for(int i=0;i<Sim::NK;i++)pk[i]+=S.skill.p[i]; fclose(h); }
 printf("n %d bits %.3f +-%.3f  %.0fms |",n,sum/n,1.96*sqrt((s2/n-sum/n*sum/n)/n),t/n); for(int i=1;i<7;i++)printf(" %d:%.2f",i,bn[i]?by[i]/bn[i]:0); printf(" | skill"); for(int i=0;i<Sim::NK;i++)printf(" %.2f",pk[i]/(c-4)); puts(""); }
