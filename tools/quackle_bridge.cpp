// Runs Quackle's "Championship Player" (its simulating player) over a small line protocol.
#include "computerplayercollection.h"
#include "datamanager.h"
#include "alphabetparameters.h"
#include "boardparameters.h"
#include "gameparameters.h"
#include "lexiconparameters.h"
#include "strategyparameters.h"
#include "game.h"
#include "resolvent.h"
#include "playerlist.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <map>
#include <algorithm>
using namespace Quackle; using namespace std;
struct T{ map<int,T> ch; bool end=false; };
static void add(T&t,const string&s,int sepLast){ T*n=&t; for(char c:s)n=&n->ch[c=='^'?1000:c-'A'+QUACKLE_FIRST_LETTER]; n->end=true; }
struct Nd{int c;bool t,last;unsigned p;};
static void pr(const T&t,vector<Nd>&o,size_t me){ if(t.ch.empty())return; o[me].p=o.size(); size_t b=o.size(); size_t i=0; for(auto&x:t.ch){o.push_back({x.first,x.second.end,++i==t.ch.size(),0});} i=0; for(auto&x:t.ch)pr(x.second,o,b+i++); }
static void makeFiles(const string&words,const string&dir){ ifstream in(words); vector<string> w; string s; while(in>>s){for(char&c:s)c=toupper(c); if(s.size()>=2&&s.size()<=15)w.push_back(s);} 
  { T r; for(auto&x:w)add(r,x,0); vector<Nd> o; o.push_back({QUACKLE_BLANK_MARK,false,true,0}); pr(r,o,0); ofstream f(dir+"/intl.dawg",ios::binary); f.put(1); for(int i=0;i<16;i++)f.put(7); int n=w.size(); f.put(n>>16);f.put(n>>8);f.put(n); f.put(26); for(int i=0;i<26;i++)f<<char('A'+i)<<' '; for(auto&x:o){ f.put(x.p>>16);f.put(x.p>>8);f.put(x.p); f.put((unsigned char)((x.c-QUACKLE_FIRST_LETTER)&63)|(x.last?64:0)|128); f.put(0);f.put(0);f.put(x.t?1:0);} }
  { vector<Nd> o; o.push_back({QUACKLE_NULL_MARK,false,true,0}); ofstream f(dir+"/intl.gaddag",ios::binary); f.put(1); for(int i=0;i<16;i++)f.put(7); T r; for(auto&x:w)for(size_t i=1;i<=x.size();i++){string g(x.rend()-i,x.rend()); if(i<x.size())g+="^"+x.substr(i); add(r,g,1);} pr(r,o,0); cerr<<"gaddag nodes "<<o.size()<<endl; for(size_t i=0;i<o.size();i++){unsigned p=o[i].p?o[i].p-i:0; f.put(p>>16);f.put(p>>8);f.put(p); f.put((unsigned char)((o[i].c==1000?QUACKLE_NULL_MARK:o[i].c)|(o[i].t?64:0)|(o[i].last?128:0)));} } }
int main(int c,char**v){ string data=v[1]; if(c>2){ makeFiles(v[2],data+"/lexica"); return 0; }
  DataManager dm; dm.setAppDataDirectory(data); dm.setBackupLexicon("default_english"); dm.setAlphabetParameters(new EnglishAlphabetParameters); dm.setBoardParameters(new BoardParameters); dm.lexiconParameters()->loadDawg(data+"/lexica/intl.dawg"); dm.lexiconParameters()->loadGaddag(data+"/lexica/intl.gaddag"); dm.strategyParameters()->initialize("csw"); cerr<<"gaddag "<<dm.lexiconParameters()->hasGaddag()<<" leaves "<<dm.strategyParameters()->hasSuperleaves()<<endl;
  auto enc=[&](string s){ if(s=="-")s=""; return dm.alphabetParameters()->encode(s); };
  Game*g=0; string line; auto fresh=[&]{ delete g; g=new Game; PlayerList pl; pl.push_back(Player("A",Player::ComputerPlayerType,0)); pl.push_back(Player("B",Player::ComputerPlayerType,1)); g->setPlayers(pl); g->addPosition(); };
  while(getline(cin,line)){ istringstream is(line); string op; is>>op; if(op=="N")fresh(); else if(op=="P"){ string place,tiles,rack; is>>place>>tiles>>rack; Move m=Move::createPlaceMove(place,enc(tiles)); g->currentPosition().setCurrentPlayerRack(Rack(enc(rack))); g->currentPosition().scoreMove(m); g->commitMove(m); } else if(op=="Z")g->commitMove(Move::createPassMove());
    else if(op=="X"){ string t,rack; is>>t>>rack; g->currentPosition().setCurrentPlayerRack(Rack(enc(rack))); g->commitMove(Move::createExchangeMove(enc(t),false)); }
    else if(op=="A"){ string rack,opp; int sec; is>>rack>>sec>>opp; GamePosition&p=g->currentPosition(); p.setCurrentPlayerRack(Rack(enc(rack))); if(opp!="-")p.setOppRack(Rack(enc(opp))); TorontoPlayer pl; ComputerParameters cp=pl.parameters(); cp.secondsPerTurn=sec; pl.setParameters(cp); pl.setThreadCount(1,pl.threadQoS()); cout.setstate(ios::failbit); pl.setPosition(p); Move m=pl.move(); cout.clear(); if(m.action==Move::Place)cout<<"BM P "<<dm.alphabetParameters()->userVisible(LetterString()).size()<<" "<<(m.horizontal?to_string(m.startrow+1)+string(1,char(65+m.startcol)):string(1,char(65+m.startcol))+to_string(m.startrow+1))<<" "<<dm.alphabetParameters()->userVisible(m.tiles())<<" "<<p.spread()<<endl; else if(m.action==Move::Exchange)cout<<"BM X "<<dm.alphabetParameters()->userVisible(m.tiles())<<endl; else cout<<"BM Z"<<endl; } } }
