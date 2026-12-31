#include "storage.h"
#include <cassert>
#include <iostream>

int main() {
  Factory f;
  static_assert(sizeof(Data)==8696 && sizeof(Node)==256 && sizeof(Report)==456);
  auto slot = fs::path("test/replace.sav");
  assert(storeGame(slot,f));
  f.docks[0].stock=120;
  f.docks[0].truck=1;
  f.docks[0].timer=10;
  assert(!valid(f));
  assert(!storeGame(slot, f));
  assert(readGame(slot, f) && f.docks[0].stock == 60);
  f.docks[5].truck=1;
  assert(!valid(f));
  f=Factory();
  f.b[cell(1,5)].link=cell(10,5);
  assert(!valid(f));
  f=Factory();
  Project project;
  f.known[log_bridge]=1;
  project.begin(f);
  assert(project.place(cell(1,2),Bridge,0,cell(4,2)).empty());
  assert(project.commit(f) && valid(f));
  f.b[N+cell(2,2)].link=cell(1,2);
  assert(!valid(f));
  f=Factory();
  f.b[cell(10,5)].ch[0].state=100;
  assert(!valid(f));
  f=Factory();
  auto occupied = fs::path("test/occupied");
  fs::create_directories(occupied);
  assert(!storeGame(occupied,f));
  assert(!fs::exists("test/occupied.tmp") && fs::is_directory(occupied));
  assert(readGame(slot, f) && f.cash == 1600000);
  std::cout << "DP03 invalid stock, dispatch, topology, channel, rename failure OK\n";
}
