#pragma once
#include <array>
#include <algorithm>
#include <string>
#include <ctime>
#include <cstdio>
using std::string;
constexpr int W=24,H=12,N=W*H;
enum Kind{Empty,Belt,Furnace,Press,Assembly,Lab,Split,Remove,Source,Dock};
enum Item{None,Ore,CuOre,Iron,Copper,Gear,Wire,Motor};
constexpr int costs[]={0,35,1800,2300,3700,2600,320,0};
constexpr int prices[]={0,0,0,44,55,125,94,320};
constexpr int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
inline int cell(int x,int y){return x<0||x>=W||y<0||y>=H?-1:y*W+x;}
struct Block{
 int kind=0,dir=0,mode=1,item=0,work=0,turn=0;
 int buf[8]={};
 bool operator==(const Block&)const=default;
};
struct Game{
 std::array<Block,N> b{},plan{};
 int tick=0,day=0,cash=15000,freeBelts=50,science=0,path=0,care=0,karma=0,turnover=0;
 int stock[8]={},power=0;
 bool planning=false,choice=false,fast=false,advanced=false;
 string news="План на смену получен. Поставки идут по графику.";
 Game(bool demo=true){
  for(int y:{2,8}){
   b[y*W]={Source,0,1,y==2?Ore:CuOre};b[y*W+23]={Dock};
   if(demo)for(int x=1;x<23;x++){
    auto &v=b[y*W+x];v.kind=x==5?Furnace:x==13?Press:Belt;
    if(v.kind==Belt){freeBelts--;if(x%3==0)v.item=y==2?(x<5?Ore:x<13?Iron:Gear):(x<5?CuOre:x<13?Copper:Wire);}
   }
  }
 }
 string date()const{
  std::tm t{};t.tm_year=91;t.tm_mon=11;t.tm_mday=23+day;t.tm_hour=12;t.tm_isdst=-1;
  std::mktime(&t);char s[32];std::strftime(s,sizeof s,"%d.%m.%Y",&t);return s;
 }
 int rate(int i)const{return prices[i]*(100+(day?((day*13+i*7)%27-13):0)+(path==1?10:0))/100;}
 int sale()const{int s=0;for(int i=3;i<8;i++)s+=stock[i]*rate(i);return s;}
 void sell(){int s=sale();cash+=s;turnover+=s;for(int &n:stock)n=0;}
 void decide(int p){if(!choice)return;choice=false;path=p;
  if(p==1){care+=2;karma+=20;news="Кооператив сохранил смену. Местные покупатели платят больше.";}
  if(p==2){cash+=7500;karma-=25;care-=2;news="Посредник выдал аванс. Цех работает с повышенной нагрузкой.";}
  if(p==3){cash+=2000;news="Договор с городом подписан. Сеть получила ещё 10 кВт.";}
 }
 int capacity()const{return path==3?36:26;}
 int quote(int &left)const{
  int price=0;left=freeBelts;
  for(int i=0;i<N;i++)if(plan[i].kind!=b[i].kind){
   int k=plan[i].kind;
   if(k==Belt&&left>0)left--;else price+=costs[k];
   if(b[i].kind>=Furnace&&b[i].kind<=Split)price-=costs[b[i].kind]*7/10;
  }return price;
 }
 bool commit(){if(!planning)return false;int l,c=quote(l);if(c>cash)return false;cash-=c;freeBelts=l;b=plan;planning=false;return true;}
 void put(int i,int k,int d){
  if(i<0||i>=N||b[i].kind>=Source)return;
  if(!planning){plan=b;planning=true;}
  if(k==Remove){plan[i]={};return;}
  if(plan[i].kind==Belt&&k==Belt){plan[i].dir=d;return;}
  if(plan[i].kind==Empty)plan[i]={k,d};
 }
 // Fixed 100 ms simulation step. A shipment can move at most once per step.
 void step(){
  if(choice||planning)return;
  if(++tick%600==0){
   day++; if(day==3){choice=true;return;}
   news=day==1?"Поставщики пересматривают цены. На складе принимают партии.":day==2?"Из управления пришла телеграмма. Завтра решится судьба цеха.":"Новые цены на бирже. Проверьте стоимость партии.";
  }
  power=0;
  for(auto &v:b)if(v.kind>=Furnace&&v.kind<=Lab)power+=v.mode==2?10:v.mode*4;
  if(tick%10==0)cash-=power/5;
  int phase=tick%600;
  if(phase==0&&path==2)care=std::max(-4,care-1);
  bool send[N]={};
  for(int i=0;i<N;i++){
   auto &v=b[i];if(!v.mode)continue;
   if(v.kind==Source){send[i]=tick%16==0;continue;}
   if(v.kind==Belt||v.kind==Split){send[i]=v.item&&tick%(fast?2:4)==0;continue;}
   if(v.kind<Furnace||v.kind>Lab)continue;
   if(!v.item){
    int a=0,c=0,out=0;
    if(v.kind==Furnace){a=v.buf[Ore]?Ore:CuOre;out=a==Ore?Iron:Copper;}
    if(v.kind==Press){a=v.buf[Iron]?Iron:Copper;out=a==Iron?Gear:Wire;}
    if(v.kind==Assembly){a=Gear;c=Wire;out=Motor;}
    if(v.kind==Lab)a=v.buf[Iron]?Iron:Copper;
    if(v.buf[a]&&(!c||v.buf[c])){
     v.work+=(v.mode==2?3:2)*std::min(power,capacity())*100/std::max(power,1);
     if(v.work>=4000){v.work=0;v.buf[a]--;if(c)v.buf[c]--;v.item=out;if(!out)science+=3;}
    }
   }send[i]=v.item!=0;
  }
  for(int i=0;i<N;i++)if(send[i]){
   auto &v=b[i];int k=v.item;
   for(int j=0;j<(v.kind==Split?2:1);j++){
    int d=(v.dir+(v.kind==Split?(v.turn+j)%2:0))%4;
    int next=cell(i%W+dx[d],i/W+dy[d]);if(next<0)continue;
    auto &u=b[next];int cost=v.kind==Source?(k==Ore?12:16):0;
    if(cost&&cash<cost)continue;
    if((u.kind==Belt||u.kind==Split)&&!u.item)u.item=k;
    else if(u.kind==Dock&&k>=Iron)stock[k]++;
    else if(u.buf[k]<5&&(d==u.dir||(u.kind==Assembly&&d==(u.dir+1)%4))&&
      ((u.kind==Furnace&&k<=CuOre)||((u.kind==Press||u.kind==Lab)&&(k==Iron||k==Copper))||(u.kind==Assembly&&(k==Gear||k==Wire))))u.buf[k]++;
    else continue;
    cash-=cost;if(v.kind!=Source)v.item=0;if(v.kind==Split)v.turn++;break;
   }
  }
 }
};
