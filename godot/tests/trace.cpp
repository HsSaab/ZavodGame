#include "game.h"
#include <iostream>
#include <cassert>
int main() {
  std::cout << "auto_order,tick,cash,available,ore,ore_truck,belt_ore,oven_ore,oven_in_progress,left,belt_iron,iron_made,iron_dock,iron_truck,sold,sales,shipping,raw,electric,closed\n";
  for (int automatic: {0,1}) {
    Factory f;
    f.docks[0].autoOrder = automatic;
    const int sale = automatic ? 5350 : 6400;
    for (int tick = 0; tick <= DAY; tick++) {
      if (tick) f.step();
      if (tick == sale) {
        assert(f.sell(5));
        assert(!f.sell(5));
      }
      int belt[33]{};
      for (int i:f.live)
        if (f.b[i].kind == Belt) belt[f.b[i].q[0].item] += f.b[i].q[0].count;
      auto &d = f.docks[0], &s = f.docks[5];
      auto &oven = f.b[cell(10,5)];
      auto &ch = oven.ch[0];
      assert(60 + f.today.raw/1000 == d.stock + d.truck + belt[1] + oven.q[0].count + !!ch.run + f.today.made[8]);
      assert(f.today.made[8] == belt[8] + oven.q[4].count + s.stock + s.qty + f.today.sold[8]);
      if (tick == 0 || tick == 1 || tick == 100 || tick == 101 || tick == 181 || tick == 301 || tick == 5021 || tick == sale - 1 || tick == sale || tick == sale+599 || tick == sale+600 || tick == DAY) {
        std::cout << automatic;
        for (auto v: std::initializer_list<long long>{tick,f.cash,f.available(),d.stock,d.truck,belt[1],oven.q[0].count,ch.run,ch.left,belt[8],f.today.made[8],s.stock,s.truck,f.today.sold[8],f.today.sales,f.today.shipping,f.today.raw,f.today.electric,f.closed}) std::cout << ',' << v;
        std::cout << '\n';
      }
    }
  }
}
