#include "platform.h"
#include "game.h"
#include "art.h"
#include <chrono>
#include <fstream>
#include <iostream>
using std::to_string;
Game g;
int mx,my,click,tool,dir,sel=-1,speed=1,panel=0,lastCell=-1;
bool held=false;
string tip;
const string names[]={"Выбор","Лента","Печь","Пресс","Сборщик","Наука","Делитель","Снести","Поставка","Отгрузка"};
const string items[]={"Нет","Руда Fe","Руда Cu","Железо","Медь","Шестерни","Провод","Двигатели"};
bool over(int x,int y,int w,int h){return mx>=x&&my>=y&&mx<x+w&&my<y+h;}
bool button(int x,int y,int w,string s,bool active=false,int h=32){
 bool hot=over(x,y,w,h);
 plate(x,y,w,h,active?0x9b5828:hot?0x65523b:0x42362c,active||hot?gold:0x95805f);
 center(x+w/2,y+h/2-10,s,active?gold:cream);
 if(hot&&click==1){click=0;return true;}return false;
}
void save(bool read,const char* file="shift.sav"){
 if(read){std::ifstream f(file,std::ios::binary);Game q;
 if(f.read((char*)q.b.data(),sizeof q.b)&&f.read((char*)q.stock,sizeof q.stock)&&
 (f>>q.tick>>q.day>>q.cash>>q.freeBelts>>q.science>>q.path>>q.care>>q.karma>>q.turnover>>q.fast>>q.advanced)){
 for(auto &v:q.b)if(v.kind<0||v.kind>Dock||v.dir<0||v.dir>3||v.item<0||v.item>Motor){tip="Повреждён файл";return;}
 g=q;g.news="Смена восстановлена.";sel=-1;tool=0;tip="Загружено";}else tip="Нет сохранения";return;}
 if(g.planning){tip="Заверши проект";return;}
 std::ofstream f(file,std::ios::binary);f.write((char*)g.b.data(),sizeof g.b);f.write((char*)g.stock,sizeof g.stock);
 f<<g.tick<<' '<<g.day<<' '<<g.cash<<' '<<g.freeBelts<<' '<<g.science<<' '<<g.path<<' '<<g.care<<' '<<g.karma<<' '<<g.turnover<<' '<<g.fast<<' '<<g.advanced;
 f.close();tip=f?"Сохранено":"Ошибка записи";
}
void eventScreen(){
 for(auto &p:pixels)p=mix(p,ink,150);
 plate(258,126,764,465,0xe3ce9f,0x684d34);
 center(640,150,"ЗАВОДСКОЙ ВЕСТНИК     /     26 ДЕКАБРЯ 1991",ink);
 box(295,184,690,2,ink);center(640,205,"Союз прекратил существование. Плановые поставки отменены.",ink);
 center(640,234,"Кто возьмёт на себя следующую смену?",ink);
 string options[]={"Собрать кооператив","Принять аванс посредника","Заключить договор с городом"};
 string info[]={"Светлый цех, ремонт, +10% к цене партии, +20 репутации.",
 "Сразу 7 500 р., -25 репутации. Без ремонта цех ветшает.",
 "Сразу 2 000 р. и ещё 10 кВт мощности. Репутация прежняя."};
 for(int i=0;i<3;i++){
  if(button(330,278+i*96,620,options[i],false,40)){g.decide(i+1);sel=-1;panel=0;tip="";speed=1;}
  center(640,328+i*96,info[i],ink);
 }
}
void ui(){
 workshop(g);
 int cur=over(88,167,1104,420)?cell((mx-88)/46,(my-167)/35):-1;
 auto &bs=g.planning?g.plan:g.b;
 for(int i=0;i<N;i++){
  int x=111+i%W*46,y=184+i/W*35;
  if(i==cur||i==sel)box(x-22,y-16,44,33,0xddb665);
  if(g.planning&&bs[i].kind==0&&g.b[i].kind){line(x-9,y-9,x+9,y+9,0xac3925,3);line(x-9,y+9,x+9,y-9,0xac3925,3);}
  sprite(x,y,bs[i],g.tick,g.planning&&!(bs[i]==g.b[i]));
 }
 if(g.choice){eventScreen();return;}
 if(cur>=0&&!panel&&sel<0&&tool>0&&tool!=Remove&&!bs[cur].kind)sprite(111+cur%W*46,184+cur/W*35,{tool,dir},g.tick,true);
 plate(0,0,X,46);
 label(19,13,g.date());int n=0;for(int s:{0,1,2,4}){if(button(145+n++*53,7,48,s?"x"+to_string(s):"II",speed==s))speed=s;}
 label(377,13,"Сеть "+to_string(g.power)+"/"+to_string(g.capacity())+" кВт",g.power>g.capacity()?0xff9473:cream);
 disk(640,44,45,ink);disk(640,44,42,0xc49863);disk(640,44,38,0xf6e1ab);
 for(int i=0;i<12;i++){double a=i*3.141593/6;disk(640+int(33*sin(a)),44-int(33*cos(a)),2,ink);}
 double t=(g.tick%600)/600.0*24;
 for(int j:{0,1}){double a=t*6.283185/(j?1:12);int len=j?29:19;line(640,44,640+len*sin(a),44-len*cos(a),ink,2);}
 disk(640,44,4,0x973e27);
 label(722,13,"Баланс  "+to_string(g.cash)+" р.",gold);
 if(button(936,7,110,"Склад",panel==1))panel=panel==1?0:1;
 if(button(1054,7,110,"НИИ "+to_string(g.science),panel==2))panel=panel==2?0:2;
 if(button(1172,7,99,"Меню"))panel=panel==3?0:3;
 plate(0,588,X,132,0x302a23);
 label(20,597,g.news,0xe2c697);label(1000,597,"Репутация   "+to_string(g.karma),green);
 for(int k=0;k<=7;k++){
  int x=16+k*112;
  if(button(x,630,105,names[k],tool==k,34)){tool=k;sel=-1;panel=0;tip="";}
  if(k>0&&k<7)center(x+52,672,k==1&&g.freeBelts?"Даром "+to_string(g.freeBelts):k==4&&!g.advanced?"Закрыто":to_string(costs[k])+" р.",gold);
 }
 if(g.planning){
  int l,c=g.quote(l);label(930,629,"Проект  "+to_string(c)+" р.   /   Ленты "+to_string(l),cyan);
  if(button(930,659,146,"Построить",true)){if(!g.commit())tip="Мало денег";else{tool=0;sel=-1;tip="";}}
  if(button(1085,659,166,"Отмена")){g.planning=false;sel=-1;tool=0;}
 }else{
  if(button(930,633,320,"Продать партию   "+to_string(g.sale())+" р.",true))g.sell();
  label(930,674,"ПКМ  настройки     R  поворот");
 }
 if(tool) {plate(14,138,210,29);label(23,142,names[tool]);arrow(190,152,dir,gold);}
 if(!tip.empty()){plate(965,132,290,32);center(1110,138,tip,gold);}
 if(panel){
  plate(361,172,558,390);string title[]={"","Склад отгрузки","Исследования","Управление сменой"};
  center(640,190,title[panel],gold);if(button(865,180,40,"X")){panel=0;return;}
  if(panel==1){
   for(int i=3;i<8;i++){int y=228+(i-3)*45;part(410,y+9,i);label(438,y,items[i]);label(645,y,to_string(g.stock[i])+" шт.");label(761,y,to_string(g.rate(i))+" р.");}
   if(button(418,479,444,"Продать всю партию за "+to_string(g.sale())+" р."))g.sell();
  }else if(panel==2){
   center(640,232,"Лаборатория принимает слитки и даёт 3 очка за цикл.");
   center(640,268,"Очки науки   "+to_string(g.science),cyan);
   if(button(400,317,480,g.fast?"Скоростная лента изучена":"Лента x2   /   12 очков")&&!g.fast&&g.science>=12){g.fast=true;g.science-=12;}
   if(button(400,381,480,g.advanced?"Сборка изучена":"Сборка двигателей   /   18 очков")&&!g.advanced&&g.science>=18){g.advanced=true;g.science-=18;}
   center(640,455,"Сборщик принимает шестерни и провод.");
  }else{
   if(button(414,235,452,"Сохранить смену")){save(false);panel=0;}
   if(button(414,281,452,"Загрузить смену")){save(true);panel=0;}
   if(button(414,327,452,"Ремонт и освещение   /   1 200 р.")&&g.cash>=1200&&g.care<4){g.cash-=1200;g.care+=1;panel=0;}
   if(button(414,373,452,"Новая игра с пустым цехом")){g=Game(false);tool=0;sel=-1;panel=0;speed=1;}
   center(640,448,"Пробел   пауза    /    R   поворот    /    Esc   выбор");
   center(640,488,"До развилки три смены по 60 секунд.");
  }
  return;
 }
 if(sel>=0){
  auto &v=bs[sel];int x=sel%W>=12?20:927;
  plate(x,178,330,231);label(x+18,192,names[v.kind],gold);
  if(button(x+277,185,40,"X")){sel=-1;return;}
  string desc[]={"","Передача по стрелке","Руда в слитки","Слитки в детали","Шестерня + провод","Слитки в очки науки","Прямо и направо","","Закупка по требованию","Партии на складе"};
  label(x+18,232,desc[v.kind]);label(x+18,261,"На выходе   "+items[v.item]);
  if(v.kind==Source&&button(x+13,301,302,"Сменить вид руды"))v.item=v.item==Ore?CuOre:Ore;
  if(v.kind>=Furnace&&v.kind<=Lab&&button(x+13,301,302,v.mode==0?"Стоп":v.mode==1?"Норма  /  4 кВт":"Разгон  /  10 кВт"))v.mode=(v.mode+1)%3;
  if(v.kind<Source&&button(x+13,351,302,"Повернуть"))v.dir=(v.dir+1)%4;
  if(over(x,178,330,231))return;
 }
 if(cur>=0){
  if(click==2||(click==1&&!tool)){sel=bs[cur].kind?cur:-1;tool=0;return;}
  if(click==1&&tool==Assembly&&!g.advanced){tip="Нужна технология сборки";return;}
  if(tool&&(click==1||(held&&lastCell>=0&&(tool==Belt||tool==Remove)))){
   if(tool==Belt&&lastCell>=0){
    int i=lastCell;
    while(i!=cur){int d=i%W!=cur%W?(i%W<cur%W?0:2):(i<cur?1:3);g.put(i,Belt,d);i+=dx[d]+W*dy[d];dir=d;}
   }
   g.put(cur,tool,dir);lastCell=cur;
  }
 }
}
void screenshot(string name){
 ui();std::ofstream f(name+".ppm",std::ios::binary);f<<"P6\n1280 720\n255\n";for(auto c:pixels)for(int n:{16,8,0})f.put(char(c>>n));
}
int main(int argc,char**argv){
 bool test=argc>1&&string(argv[1])=="--test";
 SDL_SetMainReady();if(SDL_Init(32)){std::cerr<<SDL_GetError();return 1;}
 auto w=SDL_CreateWindow("Factory Grid | 1991",0x2fff0000,0x2fff0000,X,Y,test?8:4);
 auto r=w?SDL_CreateRenderer(w,-1,0):nullptr;
 auto tex=r?SDL_CreateTexture(r,0x16362004,1,X,Y):nullptr;
 if(!tex){std::cerr<<SDL_GetError();return 2;}
 auto present=[&](){ui();if(SDL_UpdateTexture(tex,nullptr,pixels,X*4)||SDL_RenderClear(r)||SDL_RenderCopy(r,tex,nullptr,nullptr))throw 1;SDL_RenderPresent(r);};
 if(test){
  for(int i=0;i<360;i++)g.step();
  if(!g.stock[Gear]||!g.stock[Wire])return 3;
  present();screenshot("start");g.sell();if(g.turnover<=0)return 4;
  for(int i=360;i<1800;i++)g.step();
  if(!g.choice)return 5;
  screenshot("choice");Game base=g;
  for(int i=1;i<=3;i++){g=base;g.decide(i);if(g.choice||g.path!=i)return 6;present();screenshot("route"+to_string(i));}
  g=Game(false);g.put(1,Belt,0);if(!g.commit()||g.freeBelts!=49)return 7;
  g.cash=12345; save(false,"test.tmp");g.cash=12;save(true,"test.tmp");std::remove("test.tmp");if(g.cash!=12345)return 8;
  std::cout<<"SDL render, sales, production, crisis, routes, construction OK\n";
 }else{
  using Clock=std::chrono::steady_clock;auto prev=Clock::now();double acc=0;bool run=true;unsigned old=0;bool key[512]={};
  while(run){
   SDL_Event e;int pressed=0;
   while(SDL_PollEvent(&e)){
    if(e.type==0x100)run=false;
    if(e.type==0x401){auto buttonId=reinterpret_cast<unsigned char*>(&e)[16];pressed=buttonId==1?1:buttonId==3?2:0;}
   }
   unsigned m=SDL_GetMouseState(&mx,&my);click=pressed?pressed:(m&~old&1)?1:(m&~old&4)?2:0;held=m&1;old=m;if(!held)lastCell=-1;
   auto keys=SDL_GetKeyboardState(nullptr);for(int k:{21,41,44}){if(keys[k]&&!key[k]&&!g.choice){
    if(k==21)dir=(dir+1)%4;
    if(k==41){panel=0;sel=-1;tool=0;tip="";}
    if(k==44)speed=speed?0:1;
   }key[k]=keys[k];}
   auto now=Clock::now();if(!panel&&!g.choice&&!g.planning)acc+=std::min(.2,std::chrono::duration<double>(now-prev).count())*speed;prev=now;
   while(acc>=.1){g.step();acc-=.1;}present();SDL_Delay(12);
  }
 }
 SDL_DestroyTexture(tex);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);SDL_Quit();
}
