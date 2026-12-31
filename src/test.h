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
    prepareWorkshop(g);
    resetPlay();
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
