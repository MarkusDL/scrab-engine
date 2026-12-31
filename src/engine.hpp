// Word-game engine core: GADDAG move generator, leaves, simulation, inference, endgame.
#pragma once
#ifdef __wasm__
#define TLS
#else
#define TLS thread_local
#endif
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
static const int N=15, NS=225, BLANK=0x40, UNIT=256; // equities are in 1/256 points
extern double nowMs();

static float bagAdj[16]={0}; static bool bagAdjOn=false; // value of leaving exactly k tiles in the bag, in points
static u32 dataEpoch=1; // bumped when the dictionary or the leave values change
struct Rng{ u64 s; Rng(u64 x=1){ x^=x>>31; x*=0x7fb5d329728ea185ull; x^=x>>27; x*=0x81dadef4bc2dd44dull; x^=x>>33; s=x+0x1234567; } 
  u64 next(){ s+=0x9E3779B97F4A7C15ull; u64 z=s; z=(z^(z>>30))*0xBF58476D1CE4E5B9ull; z=(z^(z>>27))*0x94D049BB133111EBull; return z^(z>>31);} 
  u32 below(u32 n){ return (u32)(((next()>>32)*(u64)n)>>32);} double unit(){return (next()>>11)*(1.0/9007199254740992.0);} };

// ---------- configuration (alphabet size A, tile 0 is the blank) ----------
struct Config{ int A=26; int count[32]={2,9,2,2,4,12,2,3,2,9,1,1,4,2,6,8,2,1,6,4,6,4,2,2,1,2,1};
  int pts[32]={0,1,3,3,2,1,4,2,4,1,8,5,1,3,1,1,3,10,1,1,1,1,4,4,8,4,10}; int bingo=50; int total=100; } cfg;
static u8 LS[NS],WS[NS];
static void initBonus(){
  static const char*b="T..d...T...d..T.D...t...t...D...D...d.d...D..d..D...d...D..d....D.....D.....t...t...t...t...d...d.d...d..T..d...D...d..T..d...d.d...d...t...t...t...t.....D.....D....d..D...d...D..d..D...d.d...D...D...t...t...D.T..d...T...d..T";
  for(int i=0;i<NS;i++){LS[i]=WS[i]=1; if(b[i]=='T')WS[i]=3; if(b[i]=='D')WS[i]=2; if(b[i]=='t')LS[i]=3; if(b[i]=='d')LS[i]=2;}
}
// ---------- GADDAG ----------
static void bgBuild(const std::vector<std::vector<u8>>&);
struct St{ u32 mask, acc, base; };            // child letters, letters that complete a word, first arc
struct Gaddag{
  std::vector<St> st; std::vector<u32> arc; u32 root=0;
  std::vector<u32> pk; // packed: [mask, acc, children...], hot nodes first; ids are offsets
  inline u32 child(u32 s,int l)const{ const u32*x=&pk[0]+s; u32 b=1u<<l; if(!(x[0]&b))return 0; return x[2+__builtin_popcount(x[0]&(b-1))]; }
  inline u32 acc(u32 s)const{return pk[s+1];} inline u32 any(u32 s)const{return pk[s]|pk[s+1];}
  void pack(){ size_t n=st.size(); std::vector<float> w(n,0.f); w[root]=1; for(size_t s=n;s-->1;){ if(w[s]==0)continue; u32 m=st[s].mask; for(int i=0;m;m&=m-1,i++){ int l=__builtin_ctz(m); w[arc[st[s].base+i]]+=w[s]*(l?7.f*cfg.count[l]/cfg.total:0.7f); } }
    std::vector<u32> o; for(u32 i=1;i<n;i++)o.push_back(i); std::sort(o.begin(),o.end(),[&](u32 a,u32 b){return w[a]>w[b]||(w[a]==w[b]&&a<b);}); std::vector<u32> id(n,0); u32 p=4; for(u32 s:o){id[s]=p;p+=2+__builtin_popcount(st[s].mask);} std::vector<u32>(p,0).swap(pk);
    for(u32 s:o){ u32 q=id[s]; pk[q]=st[s].mask; pk[q+1]=st[s].acc; int c=__builtin_popcount(st[s].mask); for(int i=0;i<c;i++)pk[q+2+i]=id[arc[st[s].base+i]]; } root=id[root]; std::vector<St>().swap(st); std::vector<u32>().swap(arc); }
  // words: newline separated, letters already mapped to bytes 1..A
  void build(const std::vector<std::vector<u8>>&words){
    struct Ref{u32 off;};
    std::vector<u8> pool; std::vector<u32> off; size_t tot=0; for(auto&w:words) tot+=w.size()*(w.size()+2);
    pool.reserve(tot+8); 
    // bucket by first letter to keep memory modest; strings 0xFF terminated (sorted with separator=0 first)
    st.clear(); arc.clear(); st.push_back({0,0,0}); // state 0 = null
    tab.assign(1<<20,0); tcount=0; bgBuild(words);
    Node rootn; 
    std::vector<std::pair<u64,u32>> v;
    for(int f=1;f<=cfg.A;f++){
      pool.clear(); v.clear();
      for(auto&w:words){ int n=w.size(); for(int i=1;i<=n;i++) if(w[i-1]==f){
          u32 o=pool.size(); for(int k=i-1;k>=0;k--)pool.push_back(w[k]+1); if(i<n){pool.push_back(1); for(int k=i;k<n;k++)pool.push_back(w[k]+1);} pool.push_back(0);
          u64 key=0; for(int k=0;k<8;k++){ key<<=8; if(o+k<pool.size()&&(k==0||(key>>8&0xff)!=0||k<1)) key|=pool[o+k]; if(!(key&0xff)){ key<<=8*(7-k); break;} }
          v.push_back({key,o}); } }
      const u8*P=pool.data();
      std::sort(v.begin(),v.end(),[P](const std::pair<u64,u32>&a,const std::pair<u64,u32>&b){ if(a.first!=b.first)return a.first<b.first; return strcmp((const char*)P+a.second,(const char*)P+b.second)<0;});
      // recursive construct
      if(v.empty())continue;
      bool acc=false; u32 c=rec(v,P,0,v.size(),1,acc);
      if(acc)rootn.acc|=1u<<f; if(c){rootn.mask|=1u<<f; rootn.ch[rootn.n++]=c;}
    }
    root=intern(rootn); std::vector<u32>().swap(tab); pack();
  }
 private:
  struct Node{ u32 mask=0,acc=0; int n=0; u32 ch[32]; };
  std::vector<u32> tab; u32 tcount=0;
  static u64 mix(u64 h,u64 v){ h^=v; h*=0xff51afd7ed558ccdull; h^=h>>32; return h; }
  u32 intern(const Node&x){
    u64 h=mix(mix(77,x.mask),x.acc); for(int i=0;i<x.n;i++)h=mix(h,x.ch[i]);
    if(tcount*2>tab.size()){ std::vector<u32> old; old.swap(tab); tab.assign(old.size()*2,0); for(u32 s:old)if(s){ const St&y=st[s]; u64 q=mix(mix(77,y.mask),y.acc); int c=__builtin_popcount(y.mask); for(int i=0;i<c;i++)q=mix(q,arc[y.base+i]); u32 p=q&(tab.size()-1); while(tab[p])p=(p+1)&(tab.size()-1); tab[p]=s; } }
    u32 p=h&(tab.size()-1);
    while(tab[p]){ const St&y=st[tab[p]]; if(y.mask==x.mask&&y.acc==x.acc&&!memcmp(&arc[0]+y.base,x.ch,4*x.n))return tab[p]; p=(p+1)&(tab.size()-1);} 
    St y{x.mask,x.acc,(u32)arc.size()}; for(int i=0;i<x.n;i++)arc.push_back(x.ch[i]); st.push_back(y); tcount++; return tab[p]=st.size()-1;
  }
  u32 rec(std::vector<std::pair<u64,u32>>&v,const u8*P,size_t lo,size_t hi,int d,bool&acc){
    // strings lo..hi share first d chars; returns state after d chars (0 if none)
    acc=false; while(lo<hi&&P[v[lo].second+d]==0){acc=true;lo++;} if(lo>=hi)return 0;
    Node x; while(lo<hi){ u8 c=P[v[lo].second+d]; size_t e=lo+1; while(e<hi&&P[v[e].second+d]==c)e++; bool a; u32 s=rec(v,P,lo,e,d+1,a); int l=c-1; if(a)x.acc|=1u<<l; if(s){x.mask|=1u<<l; x.ch[x.n++]=s;} lo=e; }
    return intern(x);
  }
} G;
// Which 7-tile racks make a 7-letter word (bit 0) or an 8-letter word with one board letter (bit = letter)
struct Bingos{ u64 z[32]; std::vector<u32> tag,mask; u32 m=0;
  void build(const std::vector<std::vector<u8>>&w){ Rng r(1234); for(auto&x:z)x=r.next()|1; m=(1u<<19)-1; tag.assign(m+1,0);mask.assign(m+1,0); for(auto&x:w){ if(x.size()!=7&&x.size()!=8)continue; u64 h=0; for(u8 c:x)h+=z[c]; if(x.size()==7)put(h,1); else { u32 seen=0; for(u8 c:x)if(!(seen>>c&1)){seen|=1u<<c;put(h-z[c],1u<<c);} } } }
  void put(u64 h,u32 b){ u32 t=(u32)(h>>32)|1,p=h&m; while(tag[p]&&tag[p]!=t)p=(p+1)&m; tag[p]=t; mask[p]|=b; }
  u32 get(u64 h)const{ u32 t=(u32)(h>>32)|1,p=h&m; while(tag[p]){ if(tag[p]==t)return mask[p]; p=(p+1)&m; } return 0; }
} BG;
// Anagram index: multiset of letters -> the words they make. A small bit filter answers most misses from cache.
struct Anag{ std::vector<u64> bits; std::vector<u32> tag,ref; std::vector<u8> pool; u32 m=0;
  static inline u64 mix(u64 h){ return h*0x9E3779B97F4A7C15ull; }
  void build(const std::vector<std::vector<u8>>&w){ m=(1u<<19)-1; bits.assign(1u<<16,0); tag.assign(m+1,0);ref.assign(m+1,0); pool.clear(); pool.push_back(0); std::vector<std::pair<u64,u32>> v; v.reserve(w.size()); for(u32 i=0;i<w.size();i++){u64 h=0;for(u8 c:w[i])h+=BG.z[c]; v.push_back({mix(h),i});} std::sort(v.begin(),v.end());
    for(size_t i=0;i<v.size();){ size_t j=i; u32 o=pool.size(); while(j<v.size()&&v[j].first==v[i].first){for(u8 c:w[v[j].second])pool.push_back(c);j++;} u64 x=v[i].first; bits[(x>>42)>>6]|=1ull<<((x>>42)&63); u32 t=(u32)x|1,p=(x>>45)&m; while(tag[p])p=(p+1)&m; tag[p]=t; ref[p]=o|(u32)std::min<size_t>(j-i,511)<<23; i=j; } }
  inline bool may(u64 x)const{ return bits[(x>>42)>>6]>>((x>>42)&63)&1; }
  inline u32 get(u64 x)const{ u32 t=(u32)x|1,p=(x>>45)&m; while(tag[p]){ if(tag[p]==t)return ref[p]; p=(p+1)&m; } return 0; }
} AN;
static void bgBuild(const std::vector<std::vector<u8>>&w){BG.build(w);AN.build(w);}
// How familiar a word is to people: 0 (never seen in ordinary text) to 7 (everyday)
struct Fam{ std::vector<u32> tab; u32 m=0; static u64 h(const u8*w,int n){ u64 x=1469598103934665603ull; for(int i=0;i<n;i++)x=(x^(w[i]&31))*1099511628211ull; x^=x>>29; return x*0x9E3779B97F4A7C15ull; }
  void build(const std::vector<std::vector<u8>>&w,const u8*f,size_t n){ m=(1u<<20)-1; tab.assign(m+1,0); for(size_t i=0;i<w.size()&&i<n;i++){ u64 x=h(w[i].data(),w[i].size()); u32 p=(x>>40)&m; while(tab[p])p=(p+1)&m; tab[p]=((u32)x&~7u)|(f[i]&7)|0x80000000u; } }
  int get(const u8*w,int n)const{ if(tab.empty())return 3; u64 x=h(w,n); u32 p=(x>>40)&m,t=((u32)x&~7u)|0x80000000u; while(tab[p]){ if((tab[p]&~7u)==t)return tab[p]&7; p=(p+1)&m; } return 0; } } FM;
static bool isWord(const u8*w,int n){ u32 s=G.root; for(int i=n-1;i>0;i--){ s=G.child(s,w[i]); if(!s)return false;} return G.acc(s)>>w[0]&1; }

// ---------- leaves ----------
static u32 CH[48][8]; static std::vector<int16_t> LV; static u32 LVN=0;
static void initChoose(){ for(int n=0;n<48;n++)for(int k=0;k<8;k++)CH[n][k]=k==0?1:(n==0?0:CH[n-1][k-1]+CH[n-1][k]); LVN=CH[cfg.A+2+5][6]; }
struct Rack{ u8 c[32]; int n; Rack(){memset(this,0,sizeof*this);} void add(int t){c[t]++;n++;} void sub(int t){c[t]--;n--;} };
static inline u32 leaveRank(const u8*c){ // multiset of <=6 tiles, padded with symbol 0; tile t -> symbol t+1
  u32 r=0; int k=0, tot=0; for(int t=0;t<=cfg.A;t++)tot+=c[t]; k=6-tot; for(int t=0;t<=cfg.A;t++)for(int j=0;j<c[t];j++){ r+=CH[t+1+k][k+1]; k++; } return r; }
static inline int leaveVal(const u8*c){ return LV.empty()?0:LV[leaveRank(c)]; }

// ---------- board ----------
struct Move; struct Board;
static u64 ZB[NS][128], ZR[2][32][16], ZS[4]; static u8 NB[NS][4];
static void initZob(){ Rng r(99); for(auto&a:ZB)for(auto&x:a)x=r.next(); for(auto&a:ZR)for(auto&b:a)for(auto&x:b)x=r.next(); for(auto&x:ZS)x=r.next(); }
struct Move{ int eq; int16_t score; u8 type,dir,line,start,len,np; u8 idx; u8 t[15]; }; // type 0 play,1 exchange,2 pass. for exchange t[] = tiles thrown (np)
struct LineRef{ u32 off,cnt; };
struct Board{
  mutable u32 dirty; mutable u32 epoch; mutable LineRef lr[30]; // cached slot geometry of each row and column
  u8 sq[2][NS]; int16_t xs[2][NS]; u32 cs[2][NS]; u64 hash; int tiles;
  void clear(){ memset(sq,0,sizeof sq); for(int d=0;d<2;d++)for(int i=0;i<NS;i++){xs[d][i]=-1;cs[d][i]=~0u;} hash=0; tiles=0; dirty=~0u; epoch=0; }
  static inline int val(u8 t){ return t&BLANK?0:cfg.pts[t]; }
  void calc(int d,int line,int col){
    const u8*q=sq[1-d]+col*N; dirty|=1u<<(d*N+line); if(q[line])return; int i=line*N+col; bool up=line>0&&q[line-1], dn=line<N-1&&q[line+1];
    if(!up&&!dn){xs[d][i]=-1;cs[d][i]=~0u;return;}
    int s=0; int a=line; while(a>0&&q[a-1]){a--;s+=val(q[a]);} int b=line; while(b<N-1&&q[b+1]){b++;s+=val(q[b]);}
    xs[d][i]=s; u32 m=0;
    if(!dn){ u32 st=G.root; for(int k=line-1;k>=a&&st;k--)st=G.child(st,q[k]&31); if(st)st=G.child(st,0); if(st)m=G.acc(st); }
    else if(!up){ u32 st=G.root; for(int k=b;k>line&&st;k--)st=G.child(st,q[k]&31); if(st)m=G.acc(st); }
    else for(int l=1;l<=cfg.A;l++){ u32 st=G.child(G.root,l); for(int k=line-1;k>=a&&st;k--)st=G.child(st,q[k]&31); if(st)st=G.child(st,0); for(int k=line+1;k<b&&st;k++)st=G.child(st,q[k]&31); if(st&&(G.acc(st)>>(q[b]&31)&1))m|=1u<<l; }
    cs[d][i]=m&~1u;
  }
  void place(const Move&m){
    if(m.type)return; int d=m.dir,L=m.line,e=m.start+m.len-1;
    for(int k=0;k<m.len;k++)if(m.t[k]){ int c=m.start+k; sq[d][L*N+c]=m.t[k]; sq[1-d][c*N+L]=m.t[k]; dirty|=1u<<(d*N+L)|1u<<((1-d)*N+c); hash^=ZB[d?c*N+L:L*N+c][m.t[k]]; tiles++; }
    if(m.start>0)calc(1-d,m.start-1,L); if(e<N-1)calc(1-d,e+1,L);
    for(int k=0;k<m.len;k++)if(m.t[k]){ int c=m.start+k; const u8*q=sq[1-d]+c*N; int a=L; while(a>0&&q[a-1])a--; if(a>0)calc(d,a-1,c); a=L; while(a<N-1&&q[a+1])a++; if(a<N-1)calc(d,a+1,c); }
  }
  void rebuild(){ dirty=~0u; epoch=0; hash=0;tiles=0; for(int i=0;i<NS;i++){ sq[1][(i%N)*N+i/N]=sq[0][i]; if(sq[0][i]){hash^=ZB[i][sq[0][i]];tiles++;} }
    for(int d=0;d<2;d++)for(int l=0;l<N;l++)for(int c=0;c<N;c++){xs[d][l*N+c]=-1;cs[d][l*N+c]=~0u;calc(d,l,c);} }
};

// familiarity of the main word and of the least familiar cross word (7 if none)
static void famOf(const Board&b,const Move&m,int&main,int&cross){ u8 w[15]; const u8*q=b.sq[m.dir]+m.line*N; for(int i=0;i<m.len;i++)w[i]=(m.t[i]?m.t[i]:q[m.start+i])&31; main=FM.get(w,m.len); cross=7; for(int i=0;i<m.len;i++)if(m.t[i]){ const u8*x=b.sq[1-m.dir]+(m.start+i)*N; int a=m.line,e=m.line; while(a>0&&x[a-1])a--; while(e<N-1&&x[e+1])e++; if(a==e)continue; int n=0; for(int k=a;k<=e;k++)w[n++]=(k==m.line?m.t[i]:x[k])&31; cross=std::min(cross,FM.get(w,n)); } }
// ---------- positional features of the squares a play fills (independent of the letters) ----------
struct PosF{ static const int NF=24;
  // Lanes: from each newly filled square, how far away along the crossing line is the nearest open premium, with nothing in between?
  static void slot(const u8*q,const u8*qx,const int16_t*xs,int L,int s,int e,int*f){ // q: this line, qx: transposed board (crossing lines)
    for(int i=0;i<NF;i++)f[i]=0; int np=0; for(int c=s;c<=e;c++){ if(q[c])continue; np++; int i=L*N+c; if(WS[i]==3)f[0]++; else if(WS[i]==2)f[1]++; else if(LS[i]==3)f[2]++; else if(LS[i]==2)f[3]++;
      const u8*x=qx+c*N; if(xs[c]>=0){f[4]++;continue;} int up=0,dn=0; // free squares each way on the crossing line
      while(L-up-1>=0&&!x[L-up-1])up++; if(L-up-1>=0)up=std::max(0,up-1); while(L+dn+1<N&&!x[L+dn+1])dn++; if(L+dn+1<N)dn=std::max(0,dn-1);
      if(up+dn>=6)f[5]++; if(up>=1&&dn>=1)f[6]++; 
      for(int k=1;k<=std::max(up,dn);k++){ for(int z=0;z<2;z++){ int rr=z?L+k:L-k; if(z?k>dn:k>up)continue; int j=rr*N+c; if(WS[j]==3){ if(k<=2)f[7]++; else if(k<=4)f[8]++; else if(k<=6)f[9]++; } if(WS[j]==2){ if(k<=2)f[10]++; else if(k<=5)f[11]++; } if(LS[j]==3){ if(k==1)f[12]++; else if(k<=3)f[13]++; } if(LS[j]==2&&k==1)f[14]++; } } 
      if(up>=7||dn>=7)f[15]++; }
    // squares just before and after the word on its own line
    for(int z=0;z<2;z++){ int c=z?e+1:s-1; if(c<0||c>=N)continue; int i=L*N+c; f[16]++; if(WS[i]==3)f[17]++; if(WS[i]==2)f[18]++; int k=c; int d=0; while(k>=0&&k<N&&!q[k]&&d<7){ if(WS[L*N+k]==3){f[19]+=d>0;break;} k+=z?1:-1; d++; } }
    f[20]=np; f[21]=np==7; f[22]=e-s+1>=6&&np<7; f[23]=np<=2; }
  static void get(const Board&b,const Move&m,int*f){ slot(b.sq[m.dir]+m.line*N,b.sq[1-m.dir],b.xs[m.dir]+m.line*N,m.line,m.start,m.start+m.len-1,f); }
};
// ---------- move generator ----------
// A slot: a start square, a number of tiles to place and the squares they fill. Independent of the rack.
struct GSlot{ int16_t co[8]; u64 th; int16_t base,fixed; u16 cols; u8 s,e,n,wm,thr,tl; };
struct LineCache{ struct E{u64 key;LineRef r;}; std::vector<E> tab; std::vector<GSlot> pool; u32 used=0,epoch=1; static const u32 TB=1u<<14,PL=300000;
  void reset(){ tab.assign(TB,E{0,{0,0}}); used=0; epoch++; }
  void ready(){ if(tab.empty()){pool.resize(PL);reset();} else if(used+30*110>PL)reset(); }
  static u64 hash(const Board&b,int d,int l){ u64 h=0x9E37+d*7+0*l; const u8*q=b.sq[d]+l*N; const u32*c=b.cs[d]+l*N; const int16_t*x=b.xs[d]+l*N; u64 a[14]={0}; memcpy(a,q,15); memcpy(a+2,c,60); memcpy(a+10,x,30); a[1]|=(u64)(l+1)<<56; for(int i=0;i<14;i++){u64 k=a[i]*0x87c37b91114253d5ull; k=k<<31|k>>33; k*=0x4cf5ad432745937full; h^=k; h=(h<<27|h>>37)*5+0x52dce729;} h^=h>>33; h*=0xff51afd7ed558ccdull; h^=h>>33; h*=0xc4ceb9fe1a85ec53ull; return h|1; }
  void fetch(const Board&b,int id){ int d=id/N,l=id%N; u64 k=hash(b,d,l); E*e=&tab[(k>>20)&(TB-1)]; if(e->key!=k){ e->key=k; e->r.off=used; build(b,d,l); e->r.cnt=used-e->r.off; } b.lr[id]=e->r; }
  void build(const Board&b,int d,int l){ const u8*q=b.sq[d]+l*N; const u32*cs=b.cs[d]+l*N; const int16_t*xs=b.xs[d]+l*N;
    for(int s=0;s<N;s++){ if(s&&q[s-1])continue; int n=0,wm=1,fixed=0,cross=0,thr=0,tl=0,cols=0; u64 th=0; bool touch=false; int cl[7],cwx[7]; int c=s; while(c<N&&q[c]){fixed+=Board::val(q[c]);tl=q[c]&31;th+=BG.z[tl];thr++;c++;} touch=thr>0;
      while(c<N&&n<7){ if(!(cs[c]&~1u))break; int i=l*N+c; cl[n]=LS[i];cwx[n]=0; if(xs[c]>=0){cwx[n]=WS[i];cross+=xs[c]*WS[i];touch=true;} cols|=1<<c; wm*=WS[i]; n++; c++; while(c<N&&q[c]){fixed+=Board::val(q[c]);tl=q[c]&31;th+=BG.z[tl];thr++;c++;touch=true;}
        if(!touch||c-s<2)continue; GSlot&t=pool[used++]; memset(t.co,0,sizeof t.co); for(int j=0;j<n;j++){ int v=cl[j]*(wm+cwx[j]),y=j; while(y>0&&t.co[y-1]<v){t.co[y]=t.co[y-1];y--;} t.co[y]=v; } t.th=th;t.fixed=fixed;t.base=fixed*wm+cross+(n==7?cfg.bingo:0);t.cols=cols;t.s=s;t.e=c-1;t.n=n;t.wm=wm;t.thr=std::min(thr,2);t.tl=tl; } } }
};
static TLS LineCache LC;
struct Sub{ u64 h; int lv; u8 n,bl,idx; int16_t v[8]; };
static inline int dot8(const int16_t*a,const int16_t*b){ int v=0; for(int j=0;j<8;j++)v+=a[j]*b[j]; return v; }
struct Slot{ int ub; u64 th; int fixed,cross; u8 d,L,s,e,n,wm; int16_t co[8]; };
struct Gen{
  Sub sb[8][72]; int sbn[8]; std::vector<Slot> slots; int16_t ordT[8];
  const Board*B; Rack R; int place[32]; int nsub; int LVt[128]; u8 subN[128]; int maxL[8],maxLA[8],maxLB[8]; int rackN,capN,ubn[8]; u32 bgm; bool useB;
  bool bestOnly; Move best; std::vector<Move>*out; int exch;
  // subset table: idx = mixed radix over PLAYED counts; LVt[idx]= value of what is left
  // mode: bagAfter info. bag = tiles in bag before move; oppPts = opponent rack points when bag==0
  int memoBag=-1,memoOpp=0; u32 memoEpoch=0;
  void subsets(const Rack&r,int bag,int oppPts){
    exch=bag>=7; const int bk=!bagAdjOn||bag>22?bag>0:bag; if(memoBag==bk&&memoEpoch==dataEpoch&&(bk||memoOpp==oppPts)&&memoScale==lvScale&&!memcmp(r.c,R.c,32)&&r.n==R.n)return; memoScale=lvScale; memoBag=bk;memoOpp=oppPts;memoEpoch=dataEpoch;
    R=r; rackN=r.n; int p=1; for(int t=0;t<=cfg.A;t++){ place[t]=p; p*=r.c[t]+1; } nsub=p; for(int i=0;i<8;i++)sbn[i]=0; for(int i=0;i<8;i++)maxLA[i]=maxLB[i]=-(1<<28);
    u8 left[32]; memcpy(left,r.c,32); int used[32]={0}; int n=0; int lt[8],nl=0; for(int t=0;t<=cfg.A;t++)if(r.c[t])lt[nl++]=t;
    int rp=0; for(int t=0;t<=cfg.A;t++)rp+=r.c[t]*cfg.pts[t];
    for(int i=0;i<nsub;i++){
      int v; if(bag>0){ if(rackN-n<=6&&!LV.empty()){ u32 rk=0; int k=6-(rackN-n); for(int j=0;j<nl;j++)for(int z=left[lt[j]];z--;){rk+=CH[lt[j]+1+k][k+1];k++;} v=LV[rk]; if(lvScale!=16)v=v*lvScale>>4; } else v=0; if(bagAdjOn&&bag<=22){ int a=bag-n; if(a<0)a=0; if(a<16)v+=(int)(bagAdj[a]*UNIT); } } else v= n==rackN? 2*oppPts*UNIT : (n==0?-2*rp*UNIT-20*UNIT:-2*rp*UNIT-10*UNIT);
      LVt[i]=v; subN[i]=n; if(n&&sbn[n]<72){ Sub&q=sb[n][sbn[n]++]; q.n=n;q.bl=used[0];q.idx=i;q.lv=v;q.h=0; memset(q.v,0,sizeof q.v); int k=0; for(int j=0;j<nl;j++){int t=lt[j]; if(!t)continue; for(int z=used[t];z--;){ int p=cfg.pts[t],y=k++; while(y>0&&q.v[y-1]<p){q.v[y]=q.v[y-1];y--;} q.v[y]=p; q.h+=BG.z[t]; } }  } {int*mm=used[0]?maxLB:maxLA; if(v>mm[n])mm[n]=v;}
      for(int j=0;j<nl;j++){ int t=lt[j]; if(used[t]<r.c[t]){used[t]++;left[t]--;n++;rp-=cfg.pts[t];break;} left[t]+=used[t]; n-=used[t]; rp+=used[t]*cfg.pts[t]; used[t]=0; }
    }
    for(int n=1;n<8;n++)std::sort(sb[n],sb[n]+sbn[n],[](const Sub&x,const Sub&y){return x.lv>y.lv;}); for(auto&x:lt1)for(int&y:x)y=UNSET; for(int n=1;n<8;n++){mxl_[n]=sbn[n]?sb[n][0].lv:-(1<<28); leaveThrough(0,n);} bgm=0; if(rackN==7){ if(r.c[0]>1)bgm=~0u; else { u64 h=0; for(int t=1;t<=cfg.A;t++)h+=BG.z[t]*r.c[t]; if(!r.c[0])bgm=BG.get(h); else for(int t=1;t<=cfg.A;t++)bgm|=BG.get(h+BG.z[t]); } }
  }
  int d,L,a,la; const u8*q; const u32*cs; const int16_t*xs; u8 strip[15]; int E; u32 lcs[N]; u32 rm; 
  inline void rec(int s,int e,int main,int wm,int cross,int np,int idx){
    if(e==s)return; if(np==1&&d==1){ // same play already produced horizontally
      if(xs[single]>=0)return; }
    int sc=main*wm+cross+(np==7?cfg.bingo:0); int eq=sc*UNIT+LVt[idx];
    if(bestOnly){ if(eq<=best.eq)return; fill(best,s,e,sc,eq,np,idx); while(capN>0&&ubn[capN]<=eq)capN--; }
    else { out->emplace_back(); fill(out->back(),s,e,sc,eq,np,idx); }
  }
  int single;
  inline void fill(Move&m,int s,int e,int sc,int eq,int np,int idx){ m.eq=eq;m.score=sc;m.type=0;m.dir=d;m.line=L;m.start=s;m.len=e-s+1;m.np=np;m.idx=idx; for(int i=s;i<=e;i++)m.t[i-s]=q[i]?0:strip[i]; }
  template<bool LEFT> inline void after(int c,int start,u32 ns,bool acc,int main,int wm,int cross,int np,int idx){
    if(LEFT){ bool le=c==0||!q[c-1];
      if(acc&&le)rec(c,E,main,wm,cross,np,idx);
      if(!ns)return; if(c>0&&(q[c-1]||c-1>la))go<true>(c-1,0,ns,main,wm,cross,np,idx);
      if(le&&E<N-1){ u32 s2=G.child(ns,0); if(s2)go<false>(E+1,c,s2,main,wm,cross,np,idx); }
    }else{ if(acc&&(c==N-1||!q[c+1]))rec(start,c,main,wm,cross,np,idx); if(ns&&c<N-1)go<false>(c+1,start,ns,main,wm,cross,np,idx); }
  }
  template<bool LEFT> void go(int c,int start,u32 s,int main,int wm,int cross,int np,int idx){
    const u32*x=&G.pk[0]+s; const u32 xm=x[0],xa=x[1];
    if(q[c]){ int l=q[c]&31; bool acc=xa>>l&1; u32 ns=xm>>l&1?x[2+__builtin_popcount(xm&((1u<<l)-1))]:0; if(ns||acc)after<LEFT>(c,start,ns,acc,main+Board::val(q[c]),wm,cross,np,idx); return; }
    if(np>=capN)return;
    u32 m=(xm|xa)&lcs[c]&~1u; if(!m)return; int i=L*N+c, ws=WS[i],ls=LS[i],xsum=xs[c]; if(np==0)single=c;
    for(u32 k=m&rm;k;k&=k-1){ int l=__builtin_ctz(k); u32 ns=xm>>l&1?x[2+__builtin_popcount(xm&((1u<<l)-1))]:0;
      if(!--R.c[l])rm&=~(1u<<l); strip[c]=l; int v=cfg.pts[l]*ls; after<LEFT>(c,start,ns,xa>>l&1,main+v,wm*ws,xsum>=0?cross+(xsum+v)*ws:cross,np+1,idx+place[l]); if(!R.c[l]++)rm|=1u<<l; }
    if(R.c[0]){ R.c[0]--; for(u32 k=m;k;k&=k-1){ int l=__builtin_ctz(k); u32 ns=xm>>l&1?x[2+__builtin_popcount(xm&((1u<<l)-1))]:0; strip[c]=l|BLANK; after<LEFT>(c,start,ns,xa>>l&1,main,wm*ws,xsum>=0?cross+xsum*ws:cross,np+1,idx+place[0]); } R.c[0]++; }
  }
  struct Anch{ int ub; u8 d,L,a; int8_t la; u8 E; int16_t m0; u32 am,s; int un[8]; bool B; };
  int bound(){ // upper bound of equity through anchor a in current line
    int ts[8],nt=0; for(int i=0;i<ntc;i++)ts[i]=tsort[i]; nt=ntc; int bestb=-(1<<28); u32 rmask=rm; const bool bl=useB; for(int i=0;i<8;i++)ubn[i]=-(1<<28); int thr=0,tl=0;
    if(!((am&rmask)||(bl&&(am&~1u))))return bestb;
    int cl[8],cwx[8],mv[8],n=0; const int top=ts[0]; auto mval=[&](u32 k){ if((k&fullr)==fullr)return top; k&=rmask; int v=0; for(;k;k&=k-1){int p=cfg.pts[__builtin_ctz(k)]; if(p>v)v=p;} return v; }; // per placed square: letter mult, crossing word mult (0 if none)
    int wm=WS[L*N+a], fixed=0, cross=0; auto add=[&](int c){ int i=L*N+c; cl[n]=LS[i]; cwx[n]=xs[c]>=0?WS[i]:0; mv[n]=c==a?mval(am):(xs[c]>=0?mval(cs[c]):top); n++; if(xs[c]>=0)cross+=xs[c]*WS[i]; };
    add(a); int cL=a-1;
    for(;;){ while(cL>=0&&q[cL]){fixed+=Board::val(q[cL]);tl=q[cL]&31;thr++;cL--;}
      // extend right from here
      int sn=n,sw=wm,sf=fixed,sx=cross,st=thr,stl=tl,cR=a+1;
      for(;;){ while(cR<N&&q[cR]){fixed+=Board::val(q[cR]);tl=q[cR]&31;thr++;cR++;}
        if(n<7||thr>1||(thr==1?bgm>>tl&1:bgm&1)){ int co[8],cu[8],nu=0,s2=0; for(int i=0;i<n;i++){ int v=cl[i]*(wm+cwx[i]); int j=i; while(j>0&&co[j-1]<v){co[j]=co[j-1];j--;} co[j]=v; if(mv[i]<top)s2+=v*mv[i]; else { j=nu++; while(j>0&&cu[j-1]<v){cu[j]=cu[j-1];j--;} cu[j]=v; } }
        int s=0; for(int i=0;i<n-(bl?1:0);i++)s+=co[i]*ts[i]; for(int i=0;i<nu;i++)s2+=cu[i]*ts[i]; if(s2<s)s=s2; s+=fixed*wm+cross+(n==7?cfg.bingo:0); int e=s*UNIT+maxL[n]; if(e>ubn[n]){ubn[n]=e; if(e>bestb)bestb=e;} }
        if(n>=nt||cR>=N||!((cs[cR]&rmask)||(bl&&(cs[cR]&~1u))))break; wm*=WS[L*N+cR]; add(cR); cR++; }
      n=sn;wm=sw;fixed=sf;cross=sx;thr=st;tl=stl;
      if(n>=nt||cL<0||cL<=la||!((cs[cL]&rmask)||(bl&&(cs[cL]&~1u))))break; wm*=WS[L*N+cL]; add(cL); cL--; }
    return bestb;
  }
  bool noFast=false,allSlow=false; u32 missT=0; u64 missS=0; int lvScale=16,memoScale=16;
  static inline u32 wh(u64 s,u32 off){ u64 x=(s^off)*0x9E3779B97F4A7C15ull; x^=x>>29; x*=0xBF58476D1CE4E5B9ull; return (u32)(x>>32); } int tsort[8],ntc; u32 am,fullr;
  void setLine(const Board&b,int dd,int l){ d=dd;L=l;q=b.sq[dd]+l*N;cs=b.cs[dd]+l*N;xs=b.xs[dd]+l*N; }
  // Best play by anagram lookup: list every (line,start,tile count) slot with an upper bound, then resolve best-first
  void addLine(const Board&b,int dd,int l,const int*mxl,const int*mxw){ setLine(b,dd,l); u32 rmask=rm; bool bl=R.c[0]; const int top=ordT[0]; bool any=false; for(int c=0;c<N;c++)if(q[c]||xs[c]>=0){any=true;break;} if(!any&&b.tiles)return;
    int nextA[N+1]; nextA[N]=99; { int e=99; for(int c=N-1;c>=0;c--){ if(q[c]||xs[c]>=0||(!b.tiles&&l==7&&c==7))e=0; else if(e<99)e++; nextA[c]=e; } }
    u8 cmv[N]; for(int c=0;c<N;c++){ cmv[c]=top; if(q[c])continue; u32 k=cs[c]; if(!((k&rmask)||(bl&&(k&~1u)))){cmv[c]=255;continue;} if((k&fullr)!=fullr){int v=0; for(k&=rmask;k;k&=k-1){int p=cfg.pts[__builtin_ctz(k)]; if(p>v)v=p;} cmv[c]=v;} }
    for(int s=0;s<N;s++){ if(s&&q[s-1])continue; if(nextA[s]>rackN)continue; int n=0,wm=1,fixed=0,cross=0,thr=0,tl=0; u64 th=0; bool touch=false; int cl[7],cwx[7]; u8 mv[7]; int c=s;
      while(c<N&&q[c]){fixed+=Board::val(q[c]);tl=q[c]&31;th+=BG.z[tl];thr++;c++;} touch=thr>0;
      while(c<N&&n<rackN){ if(cmv[c]==255)break; int i=l*N+c; cl[n]=LS[i];cwx[n]=0; if(xs[c]>=0){cwx[n]=WS[i];cross+=xs[c]*WS[i];touch=true;} if(!b.tiles&&c==7)touch=true; mv[n]=cmv[c]; wm*=WS[i]; n++; c++;
        while(c<N&&q[c]){fixed+=Board::val(q[c]);tl=q[c]&31;th+=BG.z[tl];thr++;c++;touch=true;}
        if(!touch||c-s<2)continue; if(n==7&&!(thr>1||(thr==1?bgm>>tl&1:bgm&1)))continue; int lv=thr?mxl[n]:mxw[n]; if(lv<=-(1<<27))continue;
        int16_t sco[8]={0},cu[8]={0}; int nu=0,s1,s2=0; for(int j=0;j<n;j++){ int v=cl[j]*(wm+cwx[j]); int y=j; while(y>0&&sco[y-1]<v){sco[y]=sco[y-1];y--;} sco[y]=v; if(mv[j]<top)s2+=v*mv[j]; else {y=nu++; while(y>0&&cu[y-1]<v){cu[y]=cu[y-1];y--;} cu[y]=v;} }
        s1=dot8(sco,ordT); s2+=dot8(cu,ordT); if(s2<s1)s1=s2; int ub=(fixed*wm+cross+s1+(n==7?cfg.bingo:0))*UNIT+lv; if(ub<=best.eq)continue;
        slots.emplace_back(); Slot&t=slots.back(); t.ub=ub;t.th=th;t.fixed=fixed;t.cross=cross;t.d=dd;t.L=l;t.s=s;t.e=c-1;t.n=n;t.wm=wm; memcpy(t.co,sco,sizeof t.co); } } }
  int mxl_[8],lt1[27+5][8]; static const int UNSET=1<<30;
  // best leave among n-tile plays that make a word with one board letter tl (0: with none)
  int leaveThrough(int tl,int n){ int best_=-(1<<28); const u64 z=tl?BG.z[tl]:0; for(int i=0;i<sbn[n];i++){ const Sub&u=sb[n][i]; bool w=false; if(!u.bl)w=AN.may(Anag::mix(u.h+z)); else if(u.bl==1){for(int l=1;l<=cfg.A&&!w;l++)w=AN.may(Anag::mix(u.h+z+BG.z[l]));} else w=true; if(w){best_=u.lv;break;} } return lt1[tl][n]=best_; }
  void runFast(const Board&b){ slots.clear(); if(slots.capacity()<1500)slots.reserve(1500); const int*mxl=mxl_,*mxw=lt1[0];
    if(!b.tiles){ addLine(b,0,7,mxl,mxw); std::sort(slots.begin(),slots.end(),[](const Slot&x,const Slot&y){return x.ub>y.ub;}); for(const Slot&t:slots){ if(t.ub<=best.eq)break; GSlot g; memcpy(g.co,t.co,sizeof g.co); g.th=t.th;g.fixed=t.fixed;g.base=t.fixed*t.wm+t.cross+(t.n==7?cfg.bingo:0);g.s=t.s;g.e=t.e;g.n=t.n;g.wm=t.wm;g.thr=0; tryslot(b,g,t.d,t.L,t.ub); } return; }
    LC.ready(); if(b.epoch!=LC.epoch){b.dirty=~0u;b.epoch=LC.epoch;} for(u32 m=b.dirty&0x3fffffff;m;m&=m-1)LC.fetch(b,__builtin_ctz(m)); b.dirty=0;
    struct H{int ub;u32 id;}; static TLS H hp[4000]; int hn=0; const u32 allow=R.c[0]?~1u:rm; const bool full=allow==~1u;
    for(int id=0;id<30;id++){ const LineRef r=b.lr[id]; if(!r.cnt)continue; const u32*c2=b.cs[id/N]+(id%N)*N; u32 ok=0; for(int c=0;c<N;c++)if(c2[c]&allow)ok|=1u<<c; const GSlot*g=&LC.pool[r.off]; const u32 no=~ok;
      for(u32 k=0;k<r.cnt;k++){ const GSlot&t=g[k]; if((t.cols&no)||t.n>rackN)continue; int lv; if(t.thr==1){ lv=lt1[t.tl][t.n]; if(lv==UNSET)lv=leaveThrough(t.tl,t.n); } else lv=t.thr?mxl[t.n]:mxw[t.n]; int ub=(t.base+dot8(t.co,ordT))*UNIT+lv; if(ub<=best.eq)continue;  hp[hn++]={ub,(r.off+k)|(u32)id<<24}; if(hn==4000)hn--; } }
    for(int pass=0;pass<3&&hn>8;pass++){ int m=0; for(int i=1;i<hn;i++)if(hp[i].ub>hp[m].ub)m=i; H h=hp[m]; hp[m]=hp[--hn]; const int before=best.eq; tryslot(b,LC.pool[h.id&0xffffff],(h.id>>24)/N,(h.id>>24)%N,h.ub); if(best.eq>before){int k=0; for(int i=0;i<hn;i++)if(hp[i].ub>best.eq)hp[k++]=hp[i]; hn=k;} }
    auto less=[](const H&x,const H&y){return x.ub<y.ub;}; std::make_heap(hp,hp+hn,less);
    while(hn&&hp[0].ub>best.eq){ H h=hp[0]; std::pop_heap(hp,hp+hn,less); hn--; const GSlot&t=LC.pool[h.id&0xffffff]; tryslot(b,t,(h.id>>24)/N,(h.id>>24)%N,h.ub); } }
  void tryslot(const Board&b,const GSlot&t,int d_,int L_,int ub){ const int base=t.base*UNIT, room=base+dot8(t.co,ordT)*UNIT; for(int i=0;i<sbn[t.n];i++){ const Sub&u=sb[t.n][i]; if(room+u.lv<=best.eq)break; int v=dot8(t.co,u.v); if(base+v*UNIT+u.lv<=best.eq)continue;
      if(!u.bl){ u64 x=Anag::mix(u.h+t.th); if(AN.may(x))words(b,t,d_,L_,u,x,0,0); } else if(u.bl==1){ for(int l=1;l<=cfg.A;l++){ u64 x=Anag::mix(u.h+t.th+BG.z[l]); if(AN.may(x))words(b,t,d_,L_,u,x,l,0); } }
      else for(int l=1;l<=cfg.A;l++)for(int l2=l;l2<=cfg.A;l2++){ u64 x=Anag::mix(u.h+t.th+BG.z[l]+BG.z[l2]); if(AN.may(x))words(b,t,d_,L_,u,x,l,l2); } } }
  void words(const Board&b,const GSlot&t,int d_,int L_,const Sub&u,u64 x,int bl,int bl2){ u32 r=AN.get(x); if(!r)return; int len=t.e-t.s+1; const u8*w=&AN.pool[r&0x7fffff]; const u8*qq=b.sq[d_]+L_*N; const u32*c2=b.cs[d_]+L_*N; const int16_t*x2=b.xs[d_]+L_*N;
    for(int k=r>>23;k--;w+=len){ bool ok=true; for(int i=0;i<len;i++){ u8 z=qq[t.s+i]; if(z?(z&31)!=w[i]:!(c2[t.s+i]>>w[i]&1)){ok=false;break;} } if(!ok)continue;
      int mn=t.fixed,cr=0; int cf[15]; for(int i=0;i<len;i++){ int c=t.s+i; cf[i]=1<<20; if(qq[c])continue; int sqi=L_*N+c, p=cfg.pts[w[i]]*LS[sqi]; mn+=p; if(x2[c]>=0)cr+=(x2[c]+p)*WS[sqi]; cf[i]=p*(t.wm+(x2[c]>=0?WS[sqi]:0)); }
      int bp=-1,bp2=-1,off=0; for(int z=0;z<2;z++){ int l=z?bl2:bl; if(!l)break; int bc=1<<20,at=-1; for(int i=0;i<len;i++)if(w[i]==l&&i!=bp&&cf[i]<bc){bc=cf[i];at=i;} if(at<0){off=1<<20;break;} off+=bc; (z?bp2:bp)=at; }
      if(off>=1<<20)continue; int sc=mn*t.wm+cr-off+(t.n==7?cfg.bingo:0), eq=sc*UNIT+u.lv; if(eq<=best.eq)continue; if(missT&&wh(missS,(u32)(w-&AN.pool[0]))<missT)continue; best.eq=eq;best.score=sc;best.type=0;best.dir=d_;best.line=L_;best.start=t.s;best.len=len;best.np=t.n;best.idx=u.idx; for(int i=0;i<len;i++)best.t[i]=qq[t.s+i]?0:(i==bp||i==bp2?w[i]|BLANK:w[i]); } }
  // Every legal play, by anagram lookup (racks with at most one blank)
  void allFast(const Board&b,std::vector<Move>&o){ LC.ready(); if(b.epoch!=LC.epoch){b.dirty=~0u;b.epoch=LC.epoch;} for(u32 m=b.dirty&0x3fffffff;m;m&=m-1)LC.fetch(b,__builtin_ctz(m)); b.dirty=0; const u32 allow=R.c[0]?~1u:rm;
    // which letter sets make words together with the letters already on the board: remembered per distinct through-letters
    for(int id=0;id<30;id++){ const LineRef r=b.lr[id]; if(!r.cnt)continue; const int d_=id/N,L_=id%N; const u32*c2=b.cs[d_]+L_*N; const int16_t*x2=b.xs[d_]+L_*N; const u8*qq=b.sq[d_]+L_*N; u32 no=0; for(int c=0;c<N;c++)if(!(c2[c]&allow))no|=1u<<c; const GSlot*g=&LC.pool[r.off];
      for(u32 k=0;k<r.cnt;k++){ const GSlot&t=g[k]; if((t.cols&no)||t.n>rackN)continue; if(t.n==1&&d_==1&&x2[__builtin_ctz(t.cols)]>=0)continue; if(t.thr<2&&(t.thr?lt1[t.tl][t.n]==UNSET?leaveThrough(t.tl,t.n):lt1[t.tl][t.n]:lt1[0][t.n])==-(1<<28))continue;
        for(int i=0;i<sbn[t.n];i++){ const Sub&u=sb[t.n][i]; const u64 h=u.h+t.th; if(!u.bl){ u64 x=Anag::mix(h); if(AN.may(x))emit(o,t,d_,L_,u,x,0,qq,c2,x2); } else for(int l=1;l<=cfg.A;l++){ u64 x=Anag::mix(h+BG.z[l]); if(AN.may(x))emit(o,t,d_,L_,u,x,l,qq,c2,x2); } } } } }
  void emit(std::vector<Move>&o,const GSlot&t,int d_,int L_,const Sub&u,u64 x,int bl,const u8*qq,const u32*c2,const int16_t*x2){ u32 r=AN.get(x); if(!r)return; const int len=t.e-t.s+1; const u8*w=&AN.pool[r&0x7fffff];
    for(int k=r>>23;k--;w+=len){ bool ok=true; for(int i=0;i<len;i++){ u8 z=qq[t.s+i]; if(z?(z&31)!=w[i]:!(c2[t.s+i]>>w[i]&1)){ok=false;break;} } if(!ok)continue; int mn=t.fixed,cr=0,cf[15]; for(int i=0;i<len;i++){ int c=t.s+i; if(qq[c])continue; int sqi=L_*N+c,p=cfg.pts[w[i]]*LS[sqi]; mn+=p; if(x2[c]>=0)cr+=(x2[c]+p)*WS[sqi]; cf[i]=p*(t.wm+(x2[c]>=0?WS[sqi]:0)); }
      const int full=mn*t.wm+cr+(t.n==7?cfg.bingo:0); for(int bp=0;bp<len;bp++){ if(bl){ if(w[bp]!=bl||qq[t.s+bp])continue; } else if(bp)break; o.emplace_back(); Move&m=o.back(); m.score=full-(bl?cf[bp]:0); m.eq=m.score*UNIT+u.lv; m.type=0;m.dir=d_;m.line=L_;m.start=t.s;m.len=len;m.np=t.n;m.idx=u.idx; for(int i=0;i<len;i++)m.t[i]=qq[t.s+i]?0:(bl&&i==bp?w[i]|BLANK:w[i]); } } }
  // After subsets(): run. bestOnly -> best (including exchange/pass), otherwise fills *o
  void run(const Board&b,std::vector<Move>*o){
    B=&b; out=o; bestOnly=!o; rm=0; for(int t=1;t<=cfg.A;t++)if(R.c[t])rm|=1u<<t;
    best.type=2; best.np=0; best.score=0; best.idx=0; best.len=0; best.dir=0; best.line=0; best.start=0; best.eq=LVt[0]- (exch?30*UNIT:0);
    if(bestOnly){ if(exch)for(int i=1;i<nsub;i++)if(LVt[i]>best.eq){best.eq=LVt[i];best.type=1;best.idx=i;best.np=subN[i];} }
    fullr=rm; int nt=0; for(int t=1;t<=cfg.A;t++)for(int j=0;j<R.c[t];j++){int v=cfg.pts[t],k=nt++; while(k>0&&tsort[k-1]<v){tsort[k]=tsort[k-1];k--;} tsort[k]=v;} for(int j=0;j<R.c[0];j++)tsort[nt++]=0; ntc=rackN; int natN=rackN-R.c[0];
    if(!rackN)return; if(bestOnly&&!noFast){ memset(ordT,0,sizeof ordT); for(int i=0;i<nt;i++)ordT[i]=tsort[i]; runFast(b); if(best.type==1)thrown(best); return; }
    if(!bestOnly&&b.tiles&&!R.c[0]&&!noFast&&!allSlow)allFast(b,*o); else {
    Anch an[600]; int na=0;
    if(!b.tiles){ an[na]={0,0,7,7,-1,7,0,~1u,G.root}; an[na].B=true; for(int&x:an[na].un)x=1<<30; na++; }
    else for(int dd=0;dd<2;dd++)for(int l=0;l<N;l++){ setLine(b,dd,l); int prev=-1; for(int c=0;c<N;c++){ if(q[c])continue; if(xs[c]>=0||(c&&q[c-1])||(c<N-1&&q[c+1])){ if(cs[c]&~1u){ a=c;la=prev; am=cs[c]&(R.c[0]?~1u:rm); u32 s0=G.root; int m0=0; E=c; 
        if(c<N-1&&q[c+1]){ while(E<N-1&&q[E+1])E++; for(int k=E;k>c&&s0;k--){m0+=Board::val(q[k]);s0=G.child(s0,q[k]&31);} am&=s0?G.any(s0):0; }
        if(c&&q[c-1])for(u32 k=am;k;k&=k-1){ int l=__builtin_ctz(k); u32 z=G.child(s0,l); int e=c-1; while(z&&e>0&&q[e]&&q[e-1]){z=G.child(z,q[e]&31);e--;} if(!z||!((G.any(z))>>(q[e]&31)&1))am&=~(1u<<l); }
        if(am){ if(!bestOnly){ an[na]={0,(u8)dd,(u8)l,(u8)c,(int8_t)prev,(u8)E,(int16_t)m0,am,s0}; for(int&x:an[na].un)x=1<<30; an[na++].B=true; }
          else for(int md=0;md<=(R.c[0]?1:0);md++){ useB=md; ntc=md?rackN:natN; if(!ntc)continue; memcpy(maxL,md?maxLB:maxLA,sizeof maxL); u32 am0=am; if(!md)am&=rm; int u=am?bound():best.eq; if(u>best.eq){ an[na]={u,(u8)dd,(u8)l,(u8)c,(int8_t)prev,(u8)E,(int16_t)m0,am,s0}; memcpy(an[na].un,ubn,sizeof ubn); an[na++].B=md; } am=am0; } } } prev=c; } } }
    if(bestOnly)std::sort(an,an+na,[](const Anch&x,const Anch&y){return x.ub>y.ub;});
    for(int i=0;i<na;i++){ if(bestOnly&&i&&an[i].ub<=best.eq)break; setLine(b,an[i].d,an[i].L); a=an[i].a; la=an[i].la; E=an[i].E; memcpy(lcs,cs,sizeof lcs); lcs[a]=an[i].am; memcpy(ubn,an[i].un,sizeof ubn); capN=rackN; if(bestOnly)while(capN>0&&ubn[capN]<=best.eq)capN--; int sb=R.c[0]; if(!an[i].B)R.c[0]=0; go<true>(a,0,an[i].s,an[i].m0,1,0,0,0); R.c[0]=sb; }
    }
    if(!bestOnly){ if(exch)for(int i=1;i<nsub;i++){ Move m; memset(&m,0,sizeof m); m.type=1;m.idx=i;m.np=subN[i];m.eq=LVt[i]; o->push_back(m);} Move m; memset(&m,0,sizeof m); m.type=2;m.eq=best.eq; o->push_back(m);
      for(auto&m2:*o)if(m2.type==1)thrown(m2); }
    else if(best.type==1)thrown(best);
  }
  void thrown(Move&m){ int x=m.idx,k=0; for(int t=0;t<=cfg.A;t++){ int c=x/place[t]%(R.c[t]+1); while(c--)m.t[k++]=t; } }
};
static inline int rackPts(const Rack&r){int s=0; for(int t=1;t<=cfg.A;t++)s+=r.c[t]*cfg.pts[t]; return s;}
static inline void takeTiles(Rack&r,const Move&m){ if(m.type==0){for(int i=0;i<m.len;i++)if(m.t[i])r.sub(m.t[i]&BLANK?0:m.t[i]);} else if(m.type==1)for(int i=0;i<m.np;i++)r.sub(m.t[i]); }

// ---------- independent rules checker (used for human plays, and to test the generator) ----------
// tiles placed: list of (square, tile). returns score, or <0: -1 bad placement, -2 invalid word; words collected as text
static int checkPlay(const u8*sq,const std::vector<std::pair<int,u8>>&pl,std::vector<std::vector<u8>>*words,std::vector<u8>*okv){
  if(pl.empty())return -1; u8 b[NS]; memcpy(b,sq,NS); bool nw[NS]={0}; bool any=false; for(int i=0;i<NS;i++)any|=sq[i]!=0;
  for(auto&p:pl){ if(b[p.first])return -1; b[p.first]=p.second; nw[p.first]=true; }
  bool sr=true,sc=true; for(auto&p:pl){ sr&=p.first/N==pl[0].first/N; sc&=p.first%N==pl[0].first%N; } if(!sr&&!sc)return -1;
  if(!any){ if(!b[112]||pl.size()<2)return -1; } else { bool t=false; for(auto&p:pl){int r=p.first/N,c=p.first%N; t|=(r&&sq[p.first-N])||(r<14&&sq[p.first+N])||(c&&sq[p.first-1])||(c<14&&sq[p.first+1]);} if(!t)return -1; }
  int step=pl.size()==1?0:(sr?1:N); if(step){ int lo=999,hi=-1; for(auto&p:pl){lo=std::min(lo,p.first);hi=std::max(hi,p.first);} for(int i=lo;i<=hi;i+=step)if(!b[i])return -1; }
  int total=0; bool bad=false,anyw=false; 
  auto word=[&](int i,int s){ int k=i; auto prev=[&](int x){return s==1?(x%N?x-1:-1):(x>=N?x-N:-1);}; auto next=[&](int x){return s==1?(x%N<14?x+1:-1):(x<NS-N?x+N:-1);}; while(prev(k)>=0&&b[prev(k)])k=prev(k); std::vector<u8> w; int sum=0,mul=1; while(k>=0&&b[k]){ int v=b[k]&BLANK?0:cfg.pts[b[k]]; if(nw[k]){v*=LS[k];mul*=WS[k];} sum+=v; w.push_back(b[k]&31); k=next(k);} if(w.size()<2)return; anyw=true; total+=sum*mul; bool ok=isWord(w.data(),w.size()); if(!ok)bad=true; if(words)words->push_back(w); if(okv)okv->push_back(ok); };
  if(step){ word(pl[0].first,step); for(auto&p:pl)word(p.first,step==1?N:1); } else { word(pl[0].first,1); word(pl[0].first,N); }
  if(!anyw)return -1; if(bad)return -2; return total+(pl.size()==7?cfg.bingo:0);
}
