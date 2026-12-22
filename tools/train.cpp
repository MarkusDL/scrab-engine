// Learns the value of every possible leave (1-6 tiles kept) by self-play value iteration.
#include "../src/common.hpp"
#include <chrono>
#include <thread>
double nowMs(){return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();}
struct Acc{ std::vector<double> s; std::vector<u32> n; };
static double base[101]; static bool haveBase=false; static u32 cntSnap(const Acc&a,u32 r){return a.n[r];}
static void subsAdd(Acc&A,const Rack&k,const Rack&must,double v){ // add v to every sub-multiset of k that contains must
  int lt[8],nl=0; for(int t=0;t<=cfg.A;t++)if(k.c[t]>must.c[t])lt[nl++]=t; u8 c[32]; memcpy(c,must.c,32); int n=must.n;
  for(;;){ if(n<=6){u32 r=leaveRank(c); A.s[r]+=v; A.n[r]++;} int j=0; for(;j<nl;j++){int t=lt[j]; if(c[t]<k.c[t]){c[t]++;n++;break;} n-=c[t]-must.c[t]; c[t]=must.c[t];} if(j==nl)break; } }
static void worker(int id,u64 seed,double until,Acc&A,double*bs,long*bn,long&racks){
  Rng r(seed); static thread_local Gen gg; A.s.assign(LVN,0);A.n.assign(LVN,0);
  while(nowMs()<until){ Board b; b.clear(); u8 bag[100]; int bn2=0; for(int t=0;t<=cfg.A;t++)for(int i=0;i<cfg.count[t];i++)bag[bn2++]=t; for(int i=bn2-1;i>0;i--)std::swap(bag[i],bag[r.below(i+1)]);
    Rack k[2]; for(int p=0;p<2;p++)for(int i=0;i<7;i++)k[p].add(bag[--bn2]);
    for(int turn=0,z=0;z<4;turn^=1){ if(bn2<10)break;
      u8 un[100]; int u=0; for(int i=0;i<bn2;i++)un[u++]=bag[i]; for(int p=0;p<2;p++)for(int t=0;t<=cfg.A;t++)for(int j=0;j<k[p].c[t];j++)un[u++]=t;
      for(int q=0;q<8;q++){ Rack must; auto draw=[&](Rack&x,int m,int from){ for(int i=from;i<from+m;i++){std::swap(un[i],un[i+r.below(u-i)]);x.add(un[i]);} };
        if(q>=2){ int kk=1+r.below(6); if(kk<3)kk=1+r.below(6); u32 bc=~0u; u8 keep[7]; for(int z2=0;z2<4;z2++){ Rack x; draw(x,kk,0); u32 c=A.n[leaveRank(x.c)]; if(c<bc){bc=c;must=x;memcpy(keep,un,kk);} }
          for(int i=0;i<kk;i++){ int j=i; while(un[j]!=keep[i])j++; std::swap(un[i],un[j]); } }
        Rack k2=must; draw(k2,7-must.n,must.n); gg.subsets(k2,bn2,0); gg.run(b,0); racks++; double e=gg.best.eq/256.0; if(q<2){bs[bn2]+=e;bn[bn2]++;} subsAdd(A,k2,must,haveBase?e-base[bn2]:e); }
      gg.subsets(k[turn],bn2,0); gg.run(b,0); Move&m=gg.best; b.place(m); takeTiles(k[turn],m); while(k[turn].n<7&&bn2)k[turn].add(bag[--bn2]); if(m.type==1)for(int i=0;i<m.np;i++){bag[bn2++]=m.t[i];std::swap(bag[bn2-1],bag[r.below(bn2)]);} z=m.type==0?0:z+1; } } }
int main(int c,char**v){ // words out init(or -) seconds...
  initBonus();initChoose();initZob(); loadWords(v[1]); LV.assign(LVN,0); if(strcmp(v[3],"-"))loadLeaves(v[3]);
  for(int g=4;g<c;g++){ double t0=nowMs(),until=t0+atof(v[g])*1000; const int T=2; Acc A[T]; double bs[T][101]={}; long bn[T][101]={},rk[T]={};
    std::vector<std::thread> th; for(int i=0;i<T;i++)th.emplace_back(worker,i,1000*g+i+77,until,std::ref(A[i]),bs[i],bn[i],std::ref(rk[i])); for(auto&t:th)t.join();
    std::vector<double> f(LVN); std::vector<u32>&n=A[0].n; for(u32 i=0;i<LVN;i++){n[i]=A[0].n[i]+A[1].n[i]; f[i]=n[i]?(A[0].s[i]+A[1].s[i])/n[i]:0;} u8 z[32]={0}; double mean=f[leaveRank(z)];
    // hierarchical shrinkage: singles, pair and triple synergies, then full leaves toward that prior
    int M=cfg.A+1; std::vector<double> s1(M),s2(M*M),s3(M*M*M); u8 q[32]={0};
    auto get=[&](double&val,u32&cn){u32 r=leaveRank(q);val=f[r]-mean;cn=n[r];}; double val;u32 cn;
    for(int a=0;a<M;a++){q[a]++;get(val,cn);s1[a]=val;q[a]--;}
    for(int a=0;a<M;a++)for(int b=a;b<M;b++){ if(a==b&&cfg.count[a]<2)continue; q[a]++;q[b]++;get(val,cn);s2[a*M+b]=(val-s1[a]-s1[b])*cn/(cn+60.0);q[a]--;q[b]--; }
    for(int a=0;a<M;a++)for(int b=a;b<M;b++)for(int d=b;d<M;d++){ q[a]++;q[b]++;q[d]++; bool ok=true; for(int t:{a,b,d})ok&=q[t]<=cfg.count[t]; if(ok){get(val,cn); s3[(a*M+b)*M+d]=(val-s1[a]-s1[b]-s1[d]-s2[a*M+b]-s2[a*M+d]-s2[b*M+d])*cn/(cn+80.0);} q[a]--;q[b]--;q[d]--; }
    std::vector<int16_t> L(LVN,0); int tt[6]; double tot=0,low=0; long nl=0;
    auto rec=[&](auto&&self,int k,int from)->void{ if(k){ u32 r=leaveRank(q); double p=0; for(int i=0;i<k;i++){p+=s1[tt[i]]; for(int j=i+1;j<k;j++){p+=s2[tt[i]*M+tt[j]]; for(int h=j+1;h<k;h++)p+=0.8*s3[(tt[i]*M+tt[j])*M+tt[h]];}} double K=k<=3?5:35; double w=n[r]/(n[r]+K); double x=w*(f[r]-mean)+(1-w)*p; x=std::max(-100.0,std::min(120.0,x)); L[r]=(int16_t)lrint(x*256); tot+=n[r];nl++;low+=n[r]<10; }
      if(k<6)for(int t=from;t<M;t++)if(q[t]<cfg.count[t]){q[t]++;tt[k]=t;self(self,k+1,t);q[t]--;} }; rec(rec,0,0);
    LV=L; dataEpoch++; for(int i=0;i<101;i++){long nn=bn[0][i]+bn[1][i]; if(nn>50)base[i]=(bs[0][i]+bs[1][i])/nn;} haveBase=true;
    FILE*o=fopen(v[2],"wb"); fwrite(L.data(),2,LVN,o); fclose(o);
    auto pr=[&](const char*s){u8 q2[32]={0}; for(const char*p=s;*p;p++)q2[*p=='?'?0:*p-64]++; printf(" %s=%.1f(%u)",s,leaveVal(q2)/256.0,n[leaveRank(q2)]);};
    printf("gen %d %ld racks mean %.1f avg-n %.0f low %.2f |",g-3,rk[0]+rk[1],mean,tot/nl,low/nl); for(auto s:{"?","S","Z","Q","QU","E","V","II","AEINST","?S","ERS","UVW","EIRSTZ"})pr(s); puts(""); fflush(stdout); } }
