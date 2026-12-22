#pragma once
#include "game.h"
#include "font.h"
#include <cmath>
#include <cstdint>
using Color=uint32_t;
constexpr int X=1280,Y=720;
Color pixels[X*Y];
constexpr Color ink=0x291e1a,cream=0xffebbd,gold=0xffbd54,green=0xb9db80,cyan=0x96dddc;
Color mix(Color a,Color b,int f){
 Color c=0;for(int s:{0,8,16})c|=((((a>>s)&255)*(255-f)+((b>>s)&255)*f)/255)<<s;return c;
}
void box(int x,int y,int w,int h,Color c){
 for(int j=std::max(y,0);j<std::min(y+h,Y);j++)
  std::fill(pixels+j*X+std::clamp(x,0,X),pixels+j*X+std::clamp(x+w,0,X),c);
}
void line(int x,int y,int u,int v,Color c,int w=1){
 int n=std::max({1,abs(x-u),abs(y-v)});for(int i=0;i<=n;i++)box(x+(u-x)*i/n,y+(v-y)*i/n,w,w,c);
}
void disk(int x,int y,int r,Color c){for(int j=-r;j<=r;j++){int t=std::sqrt(r*r-j*j);box(x-t,y+j,t*2+1,1,c);}}
int label(int x,int y,string s,Color c=cream,bool draw=true){
 int a=x;for(size_t i=0;i<s.size();i++){unsigned k=(unsigned char)s[i];if(k>=192&&i+1<s.size()){k=(k&31)*64+(s[++i]&63);k=k==1025?192:k==1105?193:k-1040+128;}
 auto p=glyph[k<194?k:63];
 if(draw)for(int j=0;j<360;j++){int u=x+j%18,v=y+j/18;if(p[j+1]&&u>=0&&u<X&&v>=0&&v<Y){auto &q=pixels[v*X+u];q=mix(q,c,p[j+1]);}}
 x+=p[0];}return x-a;
}
void center(int x,int y,string s,Color c=cream){label(x-label(0,0,s,c,false)/2,y,s,c);}
void plate(int x,int y,int w,int h,Color c=0x42362c,Color rim=0x947a58){
 box(x-1,y-1,w+2,h+3,ink);box(x,y,w,h,rim);box(x+1,y+1,w-2,h-2,c);box(x+2,y+2,w-4,1,mix(c,cream,35));
}
void arrow(int x,int y,int d,Color c){for(int j:{-1,1})line(x+dx[d]*4,y+dy[d]*4,x-dx[d]*2+dy[d]*j*4,y-dy[d]*2+dx[d]*j*4,c,2);}
void part(int x,int y,int k){
 Color colors[]={0,0x939594,0xb97844,0xd1d4c6,0xff9451,0xc0caca,0xf5b45d,0x86aca4};
 if(k==Gear||k==Wire){disk(x,y,7,ink);disk(x,y,5,colors[k]);disk(x,y,2,ink);}
 else {box(x-8,y-5,16,11,ink);box(x-7,y-4,14,7,colors[k]);box(x-6,y-4,10,2,mix(colors[k],cream,110));if(k<3)box(x-4,y-7,7,4,colors[k]);}
}
void truck(int x,int y,bool left){
 int d=left?-1:1;
 box(x-24,y+9,48,9,0x514536);for(int z:{-15,15}){disk(x+z,y+10,7,ink);disk(x+z,y+10,3,0x867968);}
 plate(x-23,y-13,46,19,0x7d623f,0x453526);
 int a=x+d*14;plate(a-10,y-21,20,27,left?0x808251:0xba7636,0x49382b);
 box(a-7,y-17,14,9,0x364743);box(a-7,y-16,13,2,0xaab8a4);box(a-6,y,12,3,cream);
 for(int j=-1;j<2;j++)box(x-d*9+j*7,y-10,2,14,0x49382b);
}
void sprite(int x,int y,const Block &v,int tick,bool ghost=false){
 int k=v.kind,d=v.dir;
 if(k==Source||k==Dock){truck(x,y,k==Source);arrow(x+(k==Source?25:-25),y,0,k==Source?green:gold);return;}
 if(!k)return;
 if(k==Belt||k==Split){
 int w=d%2?24:46,h=d%2?35:22;
 box(x-w/2,y-h/2,w,h,ink);box(x-w/2+2,y-h/2+2,w-4,h-4,ghost?0x447880:0x544e42);
 for(int j=-16;j<=16;j+=8)box(x+dx[d]*j-(d%2?9:1),y+dy[d]*j-(d%2?1:7),d%2?18:2,d%2?2:14,0x83775e);
 arrow(x,y,d,ghost?cyan:cream);if(k==Split)arrow(x+8,y+7,(d+1)%4,green);
 if(v.item)part(x,y,v.item);
 }else{
 Color base=ghost?0x4c8387:k==Furnace?0x9a5634:k==Press?0x686e58:k==Lab?0x427973:0x877355;
 box(x-17,y+12,42,6,0x5d503e);plate(x-19,y-17,38,31,base,ink);box(x-17,y-15,34,6,mix(base,cream,95));box(x-17,y+10,34,3,0x49392a);
 if(k==Furnace){plate(x+6,y-27,7,14,0x635043,ink);box(x-12,y-6,24,16,ink);box(x-9,y-3,18,11,v.mode?0xe46724:0x6a4835);if(v.mode)for(int z=-1;z<=1;z++){int a=(tick/2+z+3)%5;box(x+z*5-2,y+a,4,8-a,0xffce52);}}
 if(k==Press){box(x-11,y-8,22,17,ink);box(x-4,y-8,8,7,0xb2ad95);box(x-10,y-5+(v.work/500),20,5,0xd69e42);}
 if(k==Lab){box(x-10,y-7,20,14,ink);line(x-8,y+5,x+6,y-4,cyan,2);}
 if(k==Assembly){for(int z:{-7,7}){disk(x+z,y,7,ink);disk(x+z,y,5,0xc2aa76);disk(x+z,y,2,ink);}}
 for(int t:{-1,1}){int u=x+dx[d]*18*t,r=y+dy[d]*14*t;box(u-5,r-5,11,11,ink);arrow(u,r,d,t<0?green:gold);}
 if(!v.mode||v.mode==2)disk(x+13,y-12,4,v.mode?0xff5d29:0x43332a);
 }
 if(ghost)for(int j=-20;j<21;j+=6){box(x+j,y-16,4,2,cyan);box(x+j,y+14,4,2,cyan);}
}
void workshop(const Game &g){
 int wear=std::clamp(35+int(g.path!=0)*52-g.care*23,0,200);
 Color floor=mix(0xc8b78e,0x413b36,wear),wall=mix(0x9caa85,0x4d423a,wear);
 box(0,0,X,Y,wall);
 for(int x=0;x<X;x+=128){
 plate(x+6,53,116,68,0x574d3b,ink);
 for(int i=0;i<4;i++)for(int j=0;j<2;j++)box(x+10+27*i,57+j*30,25,28,mix(0xfdeac0,0x5a6869,wear+j*16));
 box(x,122,128,6,0x4d4739);box(x+1,48,4,91,0x524a3b);
 }
 for(int y=132;y<Y;y+=35)for(int x=-4;x<X;x+=46){
 int seed=(x+5)*17+y*13;
 box(x,y,46,35,mix(floor,ink,g.planning?100:38));box(x+1,y+1,45,34,mix(floor,ink,seed%21));box(x+1,y+1,44,1,mix(floor,cream,42));
 if(seed%13<wear/27)line(x+9,y+8,x+13,y+16,mix(floor,ink,95),2);
 }
 unsigned r=5721;
 for(int i=0;i<5700;i++){r=r*1664525+1013904223;int x=r%1278;r=r*1664525+1013904223;int y=134+r%575;box(x,y,2,1,mix(pixels[y*X+x],ink,36));}
 for(int x:{90,362,909,1181}){
 line(x,49,x,79,ink,2);box(x-22,78,46,8,0x493a2b);box(x-17,86,36,5,wear<110||x<400?0xffdc83:0x786c56);
 }
 plate(493,81,294,39,wear>115?0x624333:0x974331);
 center(640,91,!g.path?"ЦЕХ N 7    /    СМЕНА А":g.path==1?"КООПЕРАТИВ  «СМЕНА»":g.path==2?"ЧАСТНЫЙ СКЛАД":"ГОРОДСКОЙ ЗАКАЗ");
 if(g.care>0)for(int x:{38,1240}){box(x-10,141,20,16,0x915136);disk(x,135,13,0x607a42);disk(x-6,125,7,0x84934a);}
}
