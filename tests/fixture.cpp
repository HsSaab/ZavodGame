// Собирается дважды, с заголовками v0.3.0 и с текущими.
#include "storage.h"
#include <iostream>
#include <cassert>
int main(int argc, char **argv) {
  assert(argc == 3);
  const bool write = string(argv[1]) == "write";
  const fs::path dir(argv[2]);
  std::cout << "DP03 ABI " << sizeof(Data) << ' ' << sizeof(Node) << ' ' << sizeof(Report) << '\n';
  Factory f;
  auto checkpoint = [&](const char *name) {
    auto p = dir / name;
    if (write) assert(storeGame(p, f));
    Factory restored;
    assert(readGame(p, restored));
    assert(restored.tick == f.tick && restored.cash == f.cash && restored.day == f.day);
    assert(restored.closed == f.closed && restored.log.size() == f.log.size());
    assert(restored.jobs[0].work == f.jobs[0].work);
    assert(restored.docks[0].truck == f.docks[0].truck && restored.docks[5].truck == f.docks[5].truck);
    assert(restored.live == f.live && restored.owner == f.owner);
    f = restored;
    std::cout << name << ' ' << f.day << ' ' << f.tick << ' ' << f.cash << ' ' << f.jobs[0].work << '\n';
  };
  f.issue = 0;
  auto until = [&](int t){while(f.tick < t && !f.closed) f.step();};
  until(140);
  checkpoint("incoming.sav");
  until(5350);
  assert(f.sell(5));
  assert(f.study(prod_press).starts_with("Начато"));
  until(5360);
  checkpoint("quick.sav");
  until(5950);
  assert(f.today.sales == 150000 && f.docks[5].truck == 0);
  until(DAY);
  checkpoint("manual1.sav");
  f.tomorrow();
  checkpoint("morning.sav");
  assert(f.has(prod_press));
}
