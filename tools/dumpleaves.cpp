#include "../src/common.hpp"
double nowMs(){return 0;}
int main(int c,char**v){ initChoose(); loadLeaves(v[1]); u8 q[32]={0}; char s[8]; auto rec=[&](auto&&f,int k,int from)->void{ if(k){s[k]=0;printf("%s,%.4f\n",s,leaveVal(q)/256.0);} if(k<6)for(int t=from;t<=26;t++)if(q[t]<cfg.count[t]){q[t]++;s[k]=t?64+t:'?';f(f,k+1,t);q[t]--;} }; rec(rec,0,0); }
