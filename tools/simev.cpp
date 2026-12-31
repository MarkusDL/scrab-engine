// Would knowing how a searching opponent picks its move tell us more about its rack? For recorded turns: the true kept tiles and
// racks drawn from the current estimate each get a small simulation of the choice the opponent faced. fit_simev.py scores it.
// args: words leaves win racks candidates sims seconds seed maxgame files...
#include "../src/common.hpp"
#include "../src/search.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); std::string s; readFile(v[3],s); WT.resize(s.size()/2); memcpy(WT.data(),s.data(),s.size()); int M=atoi(v[4]),K=atoi(v[5]),I=atoi(v[6]); double end=nowMs()+atof(v[7])*1000; Rng r(atoi(v[8])); int only=atoi(v[9]);
 static Sim S,T; S.autoRep=false;S.repN=8;S.repK=10;S.repFill=true;S.learnPow=.7;S.sharp=.75;S.leafBlend=.02;S.useCarry=false; T.useInfer=false;T.useLevel=false;T.plies=2; static Gen gg; auto same=[](const Move&a,const Move&b){return a.type==b.type&&a.len==b.len&&a.dir==b.dir&&a.line==b.line&&a.start==b.start&&!memcmp(a.t,b.t,a.len);};
 for(int f=10;f<c;f++){ FILE*h=fopen(v[f],"rb"); int g,pg=-1,turn=0; u8 sq[NS]; Rack mine,kept; Move m; while(fread(&g,4,1,h)==1&&nowMs()<end){ fread(sq,1,NS,h);fread(&mine,sizeof mine,1,h);fread(&m,sizeof m,1,h);fread(&kept,sizeof kept,1,h); turn++; if(g>only)break; if(g!=pg){S.skill.reset();S.newGame();} pg=g;
   Pos p; memcpy(p.sq,sq,NS);p.me=mine;p.oppN=7;p.hasLast=true;p.last=m; S.set(p); if(S.un.n<=8)continue; S.infer(1e9,g*100+S.un.n,400); if(m.type!=0||kept.n==0||kept.n>=7||S.un.n<=14||r.below(2))continue;
   Pos q; memcpy(q.sq,sq,NS); for(int i=0;i<m.len;i++)if(m.t[i])q.sq[m.dir?(m.start+i)*N+m.line:m.line*N+m.start+i]=0; q.oppN=7; q.spread=0;
   for(int k=0;k<=M;k++){ Rack kp; if(!k)kp=kept; else { double x=r.unit()*S.cum.back(); size_t j=std::lower_bound(S.cum.begin(),S.cum.end(),(float)x)-S.cum.begin(); if(j>=S.parts.size())j=S.parts.size()-1; for(int a=0;a<S.partN;a++)kp.add(S.parts[j].t[a]); }
     double lr=S.logRatio(kp); Rack R=kp; for(int i=0;i<m.len;i++)if(m.t[i])R.add(m.t[i]&BLANK?0:m.t[i]); if(R.n!=7){printf("bad %d\n",R.n);continue;} q.me=R; T.set(q); int bag=T.un.n-7; gg.subsets(R,bag,60); std::vector<Move> a; gg.run(T.b0,&a); std::sort(a.begin(),a.end(),[](const Move&x,const Move&y){return x.eq>y.eq;}); int o=-1; for(size_t i=0;i<a.size();i++)if(same(a[i],m)){o=i;break;} if(o<0){printf("missing\n");continue;} Move ob=a[o]; std::vector<Move> cd(a.begin(),a.begin()+std::min<size_t>(K,a.size())); if(o>=K)cd.push_back(ob); int oi=std::min(o,(int)cd.size()-1); if(o<K)oi=o;
     std::vector<double> sm(cd.size(),0); std::vector<Board> nb; for(auto&x:cd){Board b=T.b0; if(!x.type)b.place(x); nb.push_back(b);} for(int j=0;j<I;j++){ u64 sd=r.next(); T.deal(sd); for(size_t i=0;i<cd.size();i++)sm[i]+=T.roll(cd[i],nb[i],sd).sp; }
     printf("%d %d %d %d %.4f %d %d",f,g,turn,k,lr,o,oi); for(size_t i=0;i<cd.size();i++)printf(" %.2f:%.2f",cd[i].eq/256.0,sm[i]/I); puts(""); } fflush(stdout); } fclose(h); } }
