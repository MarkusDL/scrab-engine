#pragma once
#include "engine.hpp"
#include <cstdio>
#include <string>
static bool readFile(const char*f,std::string&s){ FILE*h=fopen(f,"rb"); if(!h)return false; char b[65536]; size_t n; while((n=fread(b,1,65536,h))>0)s.append(b,n); fclose(h); return true; }
static void loadWords(const char*f){ std::string s; if(!readFile(f,s)){puts("no words");exit(1);} std::vector<std::vector<u8>> w; std::vector<u8> c; for(char ch:s+"\n"){ if(ch>='a'&&ch<='z')c.push_back(ch-96); else if(ch=='\n'){ if(c.size()>=2&&c.size()<=15)w.push_back(c); c.clear(); } } G.build(w); std::string g; std::string p(f); size_t i=p.rfind('/'); if(readFile(((i==std::string::npos?std::string():p.substr(0,i+1))+"fam.bin").c_str(),g)&&g.size()==w.size())FM.build(w,(const u8*)g.data(),g.size()); }
static void loadLeaves(const char*f){ std::string s; if(readFile(f,s)&&s.size()==LVN*2){dataEpoch++; LV.resize(LVN); memcpy(LV.data(),s.data(),s.size());} }
static std::string ms(const Move&m){ if(m.type==2)return "pass"; std::string s; if(m.type==1){s="exch "; for(int i=0;i<m.np;i++)s+=m.t[i]?char(64+m.t[i]):'?'; return s;} int r=m.dir?m.start:m.line,c=m.dir?m.line:m.start; s=m.dir?std::string(1,char('A'+c))+std::to_string(r+1):std::to_string(r+1)+char('A'+c); s+=" "; for(int i=0;i<m.len;i++)s+=!m.t[i]?'.':(m.t[i]&BLANK?char(96+(m.t[i]&31)):char(64+m.t[i])); return s; }
