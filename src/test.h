#pragma once
#include <stdexcept>
void check(bool pass, const char *what) {
  if (!pass) {
    std::cerr << "FAILED: " << what << std::endl;
    throw std::runtime_error(what);
  }
}
void ticks(Factory &f, int n) {
  while (n-- > 0)
    f.step();
}
void clickAt(int x, int y, int which = 1) {
  mx = x;
  my = y;
  click = which;
  ui();
  click = 0;
  mx = my = -1;
}
void ready(Factory &f) {
  f.tier = 5;
  f.powerSteps = 3;
  f.cash = f.today.opening = 20000000;
  for (int k = 0; k < GO; k++)
    if (studies[k].excludes < 0 && k != mat_parts && k != mat_electronics)
      f.known[k] = 1;
}
void logicTests() {
  check(GO == 86 && DAY == 20 * 720 && date(12) == "01.01.1992",
        "catalog and calendar");
  Factory f;
  check(f.live.size() == 23 && f.freeBelts() == 28 && f.available() == 1600000,
        "starting assets");
  f.study(prod_press);
  check(f.cash == 1250000 && f.job(prod_press) == 0, "upfront cost");
  f.docks[0].autoOrder = 0;
  f.jobs[0].paused = 1;
  ticks(f, 10);
  check(!f.jobs[0].work, "paused research");
  f.cancel(0);
  check(f.cash == 1425000 && f.today.research == 175000, "half refund");
  f = Factory();
  f.study(GO);
  ticks(f, 4799);
  check(f.tier == 1, "gate cost wait");
  f.step();
  check(f.tier == 2 && !f.has(prod_press), "tier transition");
  f = Factory();
  ready(f);
  f.study(infra_decentral);
  check(!f.lock(infra_central).empty(), "exclusive while in progress");
  ticks(f, 14400);
  check(f.closed && f.slots() == 2 && f.science() == 125, "two research slots");
  f.tomorrow();
  f.study(mat_advanced);
  f.study(mat_silicon);
  check(f.job(mat_silicon) < 0, "material exclusion");
  f.known[prod_f1] = 0;
  f.study(prod_f1);
  check(f.job(prod_f1) == 1, "parallel launch");
  ticks(f, 2400);
  check(f.has(prod_f1) && f.job(mat_advanced) == 0, "independent jobs");
  f = Factory();
  f.docks[0].autoOrder = 0;
  ticks(f, 6400);
  check(f.docks[5].stock == 60 && f.today.made[8] == 60 &&
            f.docks[0].stock == 0,
        "60 ore to 60 ingots");
  check(f.sell(5) && !f.sell(5), "no double sale");
  ticks(f, 599);
  check(!f.today.sales, "revenue on completion");
  check(storeGame("test/inflight.sav", f), "save during shipping");
  Factory snap;
  check(readGame("test/inflight.sav", snap), "load during shipping");
  f.step();
  snap.step();
  check(snap.cash == f.cash && f.cash == 1728000 && f.today.sales == 150000 &&
            f.today.shipping == 22000,
        "exactly one payout");
  check(storeGame("test/inflight.sav", f), "atomic replacement");
  std::ofstream("test/inflight.sav", std::ios::binary).write("DP03", 4);
  check(!readGame("test/inflight.sav", snap) && f.cash == snap.cash,
        "corrupt file rejected");
  ticks(f, DAY);
  check(f.closed && f.today.close() == f.cash && f.log.size() == 1,
        "single end-day settlement");
  check(storeGame("test/closed.sav", f) && readGame("test/closed.sav", snap),
        "reload day boundary");
  snap.step();
  snap.tomorrow();
  snap.tomorrow();
  check(snap.cash == f.cash && snap.day == 1 && snap.today.opening == f.cash,
        "no repeated billing");
  f = Factory();
  Project p;
  p.begin(f);
  p.remember();
  check(p.place(cell(0, 0), Belt, 1).empty() && f.b[0].kind == Empty,
        "project isolation");
  p.revert();
  check(p.draft.b[0].kind == Empty, "undo");
  for (int i = 0; i < 29; i++)
    check(p.place(i, Belt, 0).empty(), "belt placement");
  check(p.draft.freeBelts() == 0 && p.draft.cash == 1590000, "paid belt 51");
  check(!p.place(0, Press, 0).empty() &&
            !p.place(cell(23, 11), Furnace, 0).empty(),
        "locked and boundary");
  check(p.commit(f) && f.today.capital == 10000, "commit estimate");
  p.begin(f);
  p.place(28, Remove, 0);
  check(p.commit(f) && f.today.capital == 3000, "resale at 70 percent");
  f.step();
  p.begin(f);
  check(!p.erase(cell(0, 5)).empty(), "cannot delete cargo");
  p.close();
  f = Factory();
  ready(f);
  p.begin(f);
  check(p.place(cell(3, 4), Bridge, 0, cell(3, 7)).empty(),
        "bridge over ground");
  check(!p.place(cell(2, 5), Tunnel, 0, cell(7, 5)).empty(),
        "occupied endpoints");
  check(p.place(cell(5, 4), Tunnel, 0, cell(5, 8)).empty() && p.commit(f),
        "tunnel over crossing");
  f.b[cell(3, 4)].q[0].put(8);
  f.b[cell(5, 4)].q[0].put(9);
  ticks(f, 50);
  check(f.b[cell(3, 7)].q[0].item == 8 && f.b[cell(5, 8)].q[0].item == 9,
        "independent layers");
  f = Factory();
  auto &oven = f.b[cell(10, 5)];
  oven.kind = Furnace2;
  oven.q[0].put(1);
  f.startCycles();
  check(f.watts(oven) == 17500000, "single lane 175 percent");
  oven.q[1].put(1);
  f.startCycles();
  check(f.watts(oven) == 22000000, "both lanes 220 percent");
  f.setMode(oven, 0);
  ticks(f, 80);
  check(!oven.mode && f.today.made[8] == 2, "gentle group stop");
  f = Factory();
  for (int x = 0; x < 12; x += 2) {
    auto &v = f.b[cell(x, 0)];
    v.kind = Furnace;
    v.q[0].put(1);
  }
  f.b[10].priority = 2;
  f.rebuild();
  f.startCycles();
  check(f.load() == 50 && f.b[10].ch[0].run && f.b[8].ch[0].state == 4,
        "network priority");
  f = Factory();
  auto &belt = f.b[cell(0, 5)];
  belt.q[0].put(1);
  belt.drain = 1;
  f.clearCargo(cell(0, 5));
  check(!belt.occupied() && f.docks[0].stock == 61, "return without loss");
  f = Factory();
  ready(f);
  for (int r = 1; r <= 26; r++) {
    Factory trial = f;
    auto &a = recipes[r];
    auto &v = trial.b[cell(10, 5)];
    if (r == 22 || r == 23)
      trial.known[mat_silicon] = 1;
    else
      trial.known[mat_advanced] = 1;
    trial.known[mat_parts] = r == 25;
    trial.known[mat_electronics] = r == 23;
    v.kind = a.machine;
    v.ch[0].pin = r;
    check(int(a.inputs.size()) == v.per(), "recipe cardinality");
    for (int j = 0; j < v.per(); j++)
      v.q[j].put(a.inputs[j]);
    check(trial.match(v, 0) == r, "recipe matcher");
    trial.startCycles();
    check(v.ch[0].run == r, "all recipe starts");
    int n = v.ch[0].total;
    while (n-- > 0)
      trial.work();
    check(v.q[4].item == a.result && v.q[4].count == a.count,
          "all recipe outputs");
  }
  f = Factory();
  int ring[] = {0, 1, W + 1, W};
  for (int j = 0; j < 4; j++) {
    auto &v = f.b[ring[j]];
    v.kind = Belt;
    v.dir = j;
    v.q[0].put(8 + j);
  }
  f.rebuild();
  ticks(f, 10);
  for (int j = 0; j < 4; j++)
    check(f.b[ring[j]].q[0].item == 8 + (j + 3) % 4, "closed loop");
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
  auto put = [](int x, int y, int k, int d = 0) {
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
void acceptance() {
  Factory f;
  f.docks[0].autoOrder = 0;
  f.cash = 81900;
  check(!f.order(0, 60), "delivery needs payment");
  f.cash = 82000;
  check(f.order(0, 60) && f.cash == 0, "exact order cost");
  ticks(f, 230);
  check(f.docks[0].truck == 37, "inbound trip progress");
  check(storeGame("test/incoming.sav", f), "inbound save");
  Factory reload;
  check(readGame("test/incoming.sav", reload), "inbound reload");
  ticks(f, 600);
  ticks(reload, 600);
  check(f.cash == 0 && reload.cash == f.cash &&
            reload.docks[0].stock == f.docks[0].stock &&
            reload.docks[0].trips == 1,
        "inbound continuation");
  f = Factory();
  f.b.assign(L, Node{});
  f.docks[0].on = 0;
  f.docks[0].stock = 0;
  auto fill = [&](int i, int k, int dir = 0) {
    auto &v = f.b[i];
    v.kind = k;
    v.dir = dir;
  };
  int j = cell(10, 4);
  fill(j, Split);
  f.b[j].policy = 9;
  fill(j + 1, Belt);
  fill(j + W, Belt);
  f.rebuild();
  int n = 0;
  for (int k = 0; k < 100; k++) {
    f.b[j].q[0].put(8);
    f.b[j].phase = 1000;
    f.transport();
    n += f.b[j + 1].q[0].count;
    f.b[j + 1].q[0] = {};
    f.b[j + W].q[0] = {};
  }
  check(n == 70, "70/30 distribution");
  f.b[j].kind = Filter;
  f.b[j].mask = 1ULL << 9;
  f.b[j].q[0].put(9);
  f.b[j].phase = 1000;
  f.b[j + 1].q[0].put(8);
  f.transport();
  check(f.b[j].q[0].item == 9 && !f.b[j + W].occupied(),
        "filter does not spill");
  f.b.assign(L, Node{});
  fill(j, Merge);
  fill(j - 1, Belt);
  fill(j - W, Belt, 1);
  f.rebuild();
  n = 0;
  for (int k = 0; k < 100; k++) {
    for (int s : {j - 1, j - W}) {
      auto &v = f.b[s];
      v.q[0] = {s == j - 1 ? 8 : 9, 1};
      v.phase = 1000;
    }
    f.transport();
    check(f.b[j].q[0].count == 1, "merge unit");
    n += f.b[j].q[0].item == 8;
    f.b[j].q[0] = {};
  }
  check(n == 50, "alternating merge");
  f.b.assign(L, Node{});
  fill(j, Buffer);
  fill(j - 1, Belt);
  f.rebuild();
  f.b[j].q[0] = {8, 39};
  f.b[j - 1].q[0] = {9, 1};
  ticks(f, 20);
  check(f.b[j].q[0].count == 39, "single type buffer");
  f.b[j - 1].q[0] = {8, 1};
  ticks(f, 20);
  f.b[j - 1].q[0] = {8, 1};
  ticks(f, 20);
  check(f.b[j].q[0].count == 40, "bounded buffer");
  f = Factory();
  f.known[prod_lathe] = f.known[mat_wire] = 1;
  auto &v = f.b[cell(10, 5)];
  v.kind = Lathe;
  v.q[0] = {9, 1};
  v.q[4] = {16, 9};
  f.startCycles();
  check(v.ch[0].state == 3 && v.q[0].count == 1, "wire output reservation");
  v.q[4].pop();
  f.startCycles();
  check(v.ch[0].run == 9, "wire begins after space");
  f = Factory();
  f.known[mat_yield] = 1;
  auto &u = f.b[cell(10, 5)];
  u.q[0] = {1, 10};
  for (int a = 0; a < 9; a++) {
    f.startCycles();
    for (int k = 0; k < 80; k++)
      f.work();
    u.q[4].pop();
  }
  check(storeGame("test/yield.sav", f) && readGame("test/yield.sav", reload),
        "bonus save");
  reload.startCycles();
  for (int k = 0; k < 80; k++)
    reload.work();
  check(reload.today.made[8] == 11, "eleventh ingot");
  f = Factory();
  f.known[infra_labcost] = 1;
  f.tier = 3;
  f.known[mat_glass] = 1;
  f.study(mat_techglass);
  check(f.today.research == 900000, "tuition discount");
  f.cancel(0);
  check(f.today.research == 450000, "refund of actual payment");
  f.known[mat_steel] = 1;
  check(f.lock(mat_alloyspeed).empty(), "OR prerequisite");
  f = Factory();
  auto &d = f.docks[5];
  f.cash = 0;
  for (int k = 0; k < 60; k++)
    d.add(14);
  d.threshold = 60;
  check(f.sell(5), "manual before automatic");
  ticks(f, 600);
  check(f.cash == 224000 && f.today.sales == 246000 &&
            f.today.shipping == 22000,
        "one sheet payout");
  f = Factory();
  auto &oven = f.b[cell(10, 5)];
  for (int k = 0; k < 180; k++) {
    oven.q[0].put(1);
    f.startCycles();
    for (int i = 0; i < 80; i++)
      f.work();
    oven.q[4].pop();
  }
  check(f.today.electric == 24000, "24 hours at 10 kW");
  f = Factory();
  Project project;
  project.begin(f);
  for (int k = 0; k < 30; k++)
    project.place(k, Belt, 0);
  project.erase(cell(1, 5));
  check(project.draft.cash == 1590000, "credit reassignment before commit");
  project.close();
  f = Factory();
  f.known[log_tunnel] = 1;
  project.begin(f);
  check(!project.place(0, Tunnel, 0, 7).empty(), "six interior tunnel locked");
  project.draft.known[log_long] = 1;
  check(project.place(0, Tunnel, 0, 7).empty(), "long tunnel open");
  project.close();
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
