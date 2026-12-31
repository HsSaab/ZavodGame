#pragma once
#include "../game.h"
inline void ready(Factory &f) {
  f.tier = 5;
  f.powerSteps = 3;
  f.cash = f.today.opening = 20000000;
  for (int k = 0; k < GO; k++)
    if (studies[k].excludes < 0 && k != mat_parts && k != mat_electronics)
      f.known[k] = 1;
}
inline void prepareWorkshop(Factory &g) {
  g = Factory();
  ready(g);
  g.issue = 0;
  g.known[infra_decentral] = 1;
  for (int j = 0; j < 5; j++) {
    auto &d = g.docks[j];
    d.on = d.built = 1;
    d.stock = balance::start_ore;
    d.raw = array<int, 5>{1, 1, 3, 2, 6}[j];
    auto &o = g.docks[j + 5];
    o.on = o.built = 1;
    o.threshold = balance::truckLimit;
  }
  g.b.assign(L, Node{});
  auto put = [&g](int x, int y, int k, int d = 0) {
    auto &v = g.b[cell(x, y)];
    v.kind = k;
    v.dir = d;
  };
  auto row = [&](int a, int z, int y) {
    for (int i = a; i <= z; i++)
      put(i, y, Belt);
  };
  for (auto [y, x, m, k] :
       {array<int, 4>{1, 3, 12, Lathe}, {3, 6, 16, Press}, {9, 5, 14, Press}}) {
    row(0, x - 1, y);
    put(x, y, Furnace);
    row(x + 2, m - 1, y);
    put(m, y, k);
    row(m + 2, 23, y);
  }
  row(0, 3, 5);
  put(4, 5, Furnace);
  row(6, 14, 5);
  put(15, 5, Combo);
  row(17, 19, 5);
  put(20, 5, Lathe);
  row(22, 23, 5);
  row(0, 13, 7);
  put(14, 7, Belt, 3);
  put(14, 6, Belt);
  put(10, 7, Buffer);
  put(9, 1, Buffer);
  put(19, 3, Buffer);
  g.rebuild();
  int free = balance::start_belts;
  for (int i : g.live)
    if (g.b[i].kind == Belt && --free < 0)
      g.b[i].paid = g.price(Belt);
}
