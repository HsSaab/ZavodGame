#pragma once
#include "core/tests.h"
struct Regression : Session {
  void clickAt(int x, int y, int which = 1) {
    mx = x;
    my = y;
    click = which;
    ui();
    click = 0;
    mx = my = -1;
  }
  void workshopDemo() {
    g = Factory();
    ready(g);
    resetPlay();
    g.issue = 0;
    g.known[infra_decentral] = 1;
    for (int j = 0; j < 5; j++) {
      auto &d = g.docks[j];
      d.on = d.built = 1;
      d.stock = 60;
      d.raw = array<int, 5>{1, 1, 3, 2, 6}[j];
      auto &o = g.docks[j + 5];
      o.on = o.built = 1;
      o.threshold = 60;
    }
    g.b.assign(L, Node{});
    auto put = [this](int x, int y, int k, int d = 0) {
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
    int free = 50;
    for (int i : g.live)
      if (g.b[i].kind == Belt && --free < 0)
        g.b[i].paid = g.price(Belt);
    check(valid(g), "advanced layout");
  }
  void testGame() {
    acceptance();
    logicTests();
    screenshot("menu");
    clickAt(190, 308);
    check(screen == New, "menu");
    clickAt(820, 438);
    check(panel == Paper && screen == Play, "start game");
    screenshot("paper");
    clickAt(640, 626);
    check(!panel && !g.issue, "dismiss paper");
    screenshot("start");
    keyDown(44, false);
    advance();
    check(!g.tick, "pause");
    keyDown(44, false);
    for (int j = 0; j < 5350; j++)
      advance();
    check(g.docks[5].stock >= 60, "first truck ready");
    screenshot("melting");
    clickAt(146, 89);
    check(panel == Shop && dock == 5, "market button");
    screenshot("shipping");
    clickAt(624, 386);
    check(g.docks[5].truck == 60, "market sale");
    keyDown(41, false);
    clickAt(56, 92);
    check(panel == Science, "research button");
    tech = prod_press;
    screenshot("institute");
    clickAt(1020, 595);
    check(g.job(prod_press) == 0, "research button starts job");
    keyDown(41, false);
    clickAt(53, 668);
    check(plan.open && tool == Belt, "construction");
    clickAt(140, 268);
    check(plan.draft.b[cell(0, 3)].kind == Belt, "first tile");
    held = drag = true;
    mx = 538;
    my = 273;
    ui();
    held = false;
    drag = false;
    mx = my = -1;
    screenshot("project");
    clickAt(1110, 619);
    check(!plan.open && g.b[cell(9, 3)].kind == Belt, "placed belt");
    while (!g.closed)
      advance();
    check(panel == Summary && g.has(prod_press), "day closes in UI");
    screenshot("summary");
    clickAt(630, 549);
    check(g.day == 1 && panel == Paper, "tomorrow newspaper");
    refresh();
    check(slots.size() == 3, "separate begin and end autosaves");
    keyDown(41, false);
    keyDown(62, false);
    keyDown(66, false);
    check(g.day == 1 && !speed, "quick save and load");
    workshopDemo();
    ticks(g, 1600);
    check(g.today.made[20] && g.today.made[23], "steel and gears");
    screenshot("route3");
    openDesk(Recipes);
    book = 13;
    screenshot("recipe");
    openDesk(Science);
    branch = 2;
    tech = mat_advanced;
    screenshot("choice");
    branch = 1;
    tech = log_bridge;
    screenshot("logistics");
    closePane();
    sel = cell(15, 5);
    panel = Inspect;
    screenshot("combiner");
    sel = -1;
    openDesk(Power);
    screenshot("power");
    openDesk(Maps);
    screenshot("dispatch");
    closePane();
    layer = 1;
    screenshot("heat");
    layer = 0;
    zoom = 1.55;
    cx = 706;
    cy = 346;
    screenshot("detail");
    resetView();
    for (int j = 0; j < 30; j++) {
      if (j == 3)
        g.docks[1].on = 0;
      if (j == 6)
        g.docks[1].on = 1;
      if (j == 7)
        g.study(mat_advanced);
      if (j == 10)
        g.study(mat_parts);
      ticks(g, DAY - g.tick);
      check(g.closed && g.today.close() == g.cash, "month reconciliation");
      g.tomorrow();
      g.issue = 0;
      if (j == 8) {
        openDesk(Ledger);
        period = 1;
        screenshot("accounts");
        closePane();
      }
    }
    check(g.day == 30 && g.has(mat_parts), "30 days and specialization");
    check(save("month") && loadGame("month") && g.log.size() == 30,
          "reload month");
    openDesk(Ledger);
    metric = 4;
    period = 1;
    screenshot("month");
    std::cout << "OK: UI, logistics, research, 26 recipes, 30 days, persistence."
              << std::endl;
  }
};
