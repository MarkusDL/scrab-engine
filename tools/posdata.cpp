// Training data for the positional term: how much better or worse is a play than its score plus leave says?
// For random positions, simulate the top plays and record (simulated margin - static equity) with the features of the squares used.
#include "../src/common.hpp"
#include "../src/search.hpp"
#include <chrono>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); loadWords(v[1]);loadLeaves(v[2]); std::string s; readFile(v[3],s); WT.resize(s.size()/2); memcpy(WT.data(),s.data(),s.size()); Rng r(atoi(v[4])); double end=nowMs()+atof(v[5])*1000; FILE*o=fopen(v[6],"w"); static Sim S; S.useInfer=false; int id=0;
 while(nowMs()<end){ Board b;b.clear();u8 bag[100];int bn=0;for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag[bn++]=t;for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);Rack k[2];for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn]); int stop=1+r.below(14);
  for(int turn=0,q=0;bn>14;turn^=1,q++){ static Gen gg; if(q==stop){ Pos p; memcpy(p.sq,b.sq[0],NS);p.me=k[turn];p.oppN=7;p.spread=0; S.set(p); std::vector<Move> all,mv; S.g.subsets(p.me,bn,0);S.g.run(S.b0,&all); std::sort(all.begin(),all.end(),[](const Move&a,const Move&b){return a.eq>b.eq;}); for(auto&m:all)if(!m.type&&mv.size()<12)mv.push_back(m); if(mv.size()<4)break; std::vector<Sample> x; S.plies=4; S.egDepth=0; int it=160; std::vector<Board> bs(mv.size(),S.b0); for(size_t j=0;j<mv.size();j++)bs[j].place(mv[j]); std::vector<double> sum(mv.size(),0); for(int i=0;i<it;i++){u64 sd=r.next(); S.deal(sd); for(size_t j=0;j<mv.size();j++)sum[j]+=S.roll(mv[j],bs[j],sd).sp;} id++;
      for(size_t j=0;j<mv.size();j++){ int f[PosF::NF]; PosF::get(S.b0,mv[j],f); fprintf(o,"%d %d %.3f",id,bn,sum[j]/it-mv[j].eq/256.); for(int z=0;z<PosF::NF;z++)fprintf(o," %d",f[z]); fprintf(o,"\n"); } break; }
   gg.subsets(k[turn],bn,0);gg.run(b,0);Move m=gg.best;b.place(m);takeTiles(k[turn],m);while(k[turn].n<7&&bn)k[turn].add(bag[--bn]);if(m.type==1)for(int i=0;i<m.np;i++){bag[bn++]=m.t[i];std::swap(bag[bn-1],bag[r.below(bn)]);}} }
 fclose(o); printf("%d positions\n",id); }
