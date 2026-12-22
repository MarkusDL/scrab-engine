#include "../src/common.hpp"
#include <chrono>
#include <set>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
int main(int c,char**v){ initBonus();initChoose();initZob(); double t=nowMs(); loadWords(v[1]); if(c>2)loadLeaves(v[2]); printf("build %.0fms words32 %zu %zu leaves %u\n",nowMs()-t,G.pk.size(),G.pk.size(),LVN);
 std::string s; readFile(v[1],s); // every word accepted
 // brute-force: rebuild a set of words for checking
 Rng r(5); long bad=0,miss=0,checked=0; double tb=0,ta=0; long nb=0,moves=0; 
 for(int g=0;g<300;g++){ Board b; b.clear(); std::vector<u8> bag; for(int t=0;t<=26;t++)for(int i=0;i<cfg.count[t];i++)bag.push_back(t); for(int i=99;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);
  Rack k[2]; for(int p=0;p<2;p++)for(int i=0;i<7;i++){k[p].add(bag.back());bag.pop_back();}
  for(int turn=0,z=0;z<2;turn^=1){ Gen gg; gg.subsets(k[turn],bag.size(),rackPts(k[!turn])); double t0=nowMs(); gg.run(b,0); double t1=nowMs(); Move bm=gg.best; std::vector<Move> all; gg.run(b,&all); double t2=nowMs(); {Gen*g3=new Gen(gg);g3->noFast=true;g3->run(b,0);if(g3->best.eq!=bm.eq){bad++;printf("fast/slow differ\n");}delete g3;} { /*allcmp*/ Gen*g3=new Gen(gg);g3->noFast=true;std::vector<Move> a2;g3->run(b,&a2);auto key=[](const std::vector<Move>&v){std::vector<std::vector<int>> z;for(auto&m:v){std::vector<int> q{m.type,m.score,m.eq,m.np};if(!m.type)for(int i=0;i<m.len;i++)if(m.t[i]){int L=m.line,C=m.start+i;q.push_back((m.dir?C*N+L:L*N+C)*256+m.t[i]);}std::sort(q.begin()+4,q.end());z.push_back(q);}std::sort(z.begin(),z.end());return z;};if(key(a2)!=key(all)){bad++;if(bad<6)printf("move lists differ %zu %zu blanks %d\n",a2.size(),all.size(),k[turn].c[0]);}delete g3;} tb+=t1-t0;ta+=t2-t1;nb++;moves+=all.size();
   int mx=-(1<<28); for(auto&m:all)mx=std::max(mx,m.eq); if(mx!=bm.eq){bad++; if(bad<5)printf("best mismatch %d %d %s\n",mx,bm.eq,ms(bm).c_str());}
   if(g<25){ std::set<std::vector<int>> seen; for(auto&m:all)if(!m.type){ std::vector<std::pair<int,u8>> pl; std::vector<int> key; for(int i=0;i<m.len;i++)if(m.t[i]){int L=m.line,C=m.start+i; int sq=m.dir?C*N+L:L*N+C; pl.push_back({sq,m.t[i]}); key.push_back(sq*256+m.t[i]);} std::sort(key.begin(),key.end()); if(!seen.insert(key).second){bad++; if(bad<9)printf("dup %s\n",ms(m).c_str());} int sc=checkPlay(b.sq[0],pl,0,0); checked++; if(sc!=m.score){bad++; if(bad<9)printf("score %d vs %d %s\n",sc,m.score,ms(m).c_str());} }
     // brute force all 1..3 tile plays: independent of the generator
     for(int d=0;d<2;d++)for(int L=0;L<15;L++)for(int S=0;S<15;S++){ int sqs[3],n=0; for(int C=S;C<15&&n<3;C++){int q=d?C*N+L:L*N+C; if(!b.sq[0][q]){sqs[n++]=q; if(n==1&&C!=S)break;} else if(C==S)break;
        if(n&&!b.sq[0][q]){ // all letter assignments
          std::vector<std::pair<int,u8>> pl; Rack rr=k[turn]; auto rec=[&](auto&&self,int i)->void{ if(i==n){ if(n==1&&d)return; int sc=checkPlay(b.sq[0],pl,0,0); if(sc>=0){ std::vector<int> key; for(auto&p:pl)key.push_back(p.first*256+p.second); std::sort(key.begin(),key.end()); if(!b.tiles&&d)return; if(!seen.count(key)){miss++; if(miss<5)printf("missed %d tiles score %d\n",n,sc);} } return;} for(int t=0;t<=26;t++)if(rr.c[t]){ rr.sub(t); if(t){pl.push_back({sqs[i],(u8)t}); self(self,i+1); pl.pop_back();} else if(n<3)for(int l=1;l<=26;l++){pl.push_back({sqs[i],(u8)(l|BLANK)}); self(self,i+1); pl.pop_back();} rr.add(t);} }; rec(rec,0); } } }
   }
   b.place(bm); if(g<100){Board c2=b; c2.rebuild(); for(int d=0;d<2;d++)for(int i=0;i<NS;i++)if(!b.sq[0][d?(i%N)*N+i/N:i]&&(c2.cs[d][i]!=b.cs[d][i]||c2.xs[d][i]!=b.xs[d][i]))bad++; if(c2.hash!=b.hash)bad++;}
   takeTiles(k[turn],bm); while(k[turn].n<7&&bag.size()){k[turn].add(bag.back());bag.pop_back();} if(bm.type==1)for(int i=0;i<bm.np;i++)bag.insert(bag.begin()+r.below(bag.size()+1),bm.t[i]); z=bm.type==0?0:z+1; if(!k[turn].n)break; } }
 printf("bad %ld missed %ld checked %ld | best-only %.1fus all %.1fus avg moves %ld\n",bad,miss,checked,tb/nb*1000,ta/nb*1000,moves/nb);
}
