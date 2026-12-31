#pragma once
inline double Session::uiScale() { return 1 - opt.scale * .05; }
inline int Session::worldX(int x) { return int(cx + (x - 640) * uiScale() / zoom); }
inline int Session::worldY(int y) { return int(cy + (y - 360) * uiScale() / zoom); }
inline int Session::hoverCell() {
  int x = worldX(mx) - GX, y = worldY(my) - GY;
  return x < 0 || y < 0 ? -1 : cell(x / TW, y / TH);
}
inline int Session::hoveredBay() {
  int x = worldX(mx), y = worldY(my);
  for (int j = 0; j < 10; j++) {
    int u = j < 5 ? 12 : 1176, v = GY + rows[j % 5] * 36;
    if (x >= u && x < u + 92 && y >= v && y < v + 70)
      return j;
  }
  return -1;
}
inline void Session::drawFactory() {
  auto &f = view();
  workshop(f.tick, plan.open || opt.grid);
  int at = hoverCell();
  for (int j = 0; j < 10; j++)
    bay(j, f.docks[j], j == hoveredBay());
  for (int level : {2, 0, 1})
    for (int i : f.live) {
      auto &v = f.b[i];
      if (i / N != level || v.machine())
        continue;
      lane(i, v, f.tick, plan.open || i == sel || layer == 2);
    }
  for (int i : f.live)
    if (f.b[i].machine())
      machineSprite(gx(i), gy(i), f.b[i], f.tick, plan.open && !f.b[i].origin);
  for (int i : f.live) {
    auto &v = f.b[i];
    int w = v.machine() ? 88 : 44, h = v.machine() ? 72 : 36, x = gx(i),
        y = gy(i);
    if (layer && (v.machine() ? layer != 2 : layer == 2)) {
      int p = layer == 3 ? std::min(100, int(f.watts(v) / 300000))
                         : v.active * 100 / std::max(v.elapsed, 1);
      bool bad = layer != 3 &&
                 (v.machine() ? (v.ch[0].state == 3 || v.ch[0].state == 4)
                              : v.blocked * 5 > v.elapsed);
      Color c = bad          ? 0xe45631
                : layer == 3 ? mix(0x55afb0, 0xfe7132, p * 255 / 100)
                : p > 66     ? 0x90d669
                             : 0xfbb74b;
      tint(x, y, w, h, c, 95);
      frame(x, y, w, h, c, 2);
      if (v.machine()) {
        box(x + 9, y + 26, 70, 21, ink);
        center(x + 44, y + 26,
               layer == 3 ? num(f.watts(v) / 1e6) : to_string(p) + "%", cream);
      }
    }
    if (group.count(i) || sel == i)
      frame(x, y, w, h, gold, 2);
    if (plan.open && !v.origin)
      frame(x, y, w, h, cyan, 2);
  }
  if (plan.open)
    for (int i : g.live)
      if (i < N && !f.b[i].kind) {
        line(gx(i) + 10, gy(i) + 7, gx(i) + 32, gy(i) + 29, red, 2);
        line(gx(i) + 10, gy(i) + 29, gx(i) + 32, gy(i) + 7, red, 2);
      }
  if (anchor >= 0) {
    frame(gx(anchor), gy(anchor), 44, 36, gold, 3);
    if (at >= 0)
      line(gx(anchor) + 22, gy(anchor) + 18, gx(at) + 22, gy(at) + 18, cyan, 2);
  }
  if (at >= 0 && !panel && screen == Play && my < 580) {
    bool machine = tool && tool <= Multi;
    bool ok = f.owner[at] < 0;
    if (machine)
      ok = ok && at % W < 23 && at / W < 11 && f.owner[at + 1] < 0 &&
           f.owner[at + W] < 0 && f.owner[at + W + 1] < 0;
    if (plan.open && tool && tool != Remove && ok) {
      Node v;
      v.kind = tool;
      for (int a = 0; a < dir; a++)
        v.rotate();
      if (machine)
        machineSprite(gx(at), gy(at), v, 0, true);
      else
        lane(at, v, 0, true);
    }
    frame(gx(at), gy(at), machine ? 88 : 44, machine ? 72 : 36,
          !tool                  ? cream
          : ok && tool != Remove ? green
                                 : red,
          2);
  }
}
inline void Session::world() {
  drawFactory();
  static Color raw[X * Y];
  std::copy_n(pixels, X * Y, raw);
  for (int y = 0; y < Y; y++) {
    int r = int(cy + (y - 360) / zoom);
    for (int x = 0; x < X; x++) {
      int u = int(cx + (x - 640) / zoom);
      pixels[y * X + x] =
          unsigned(u) < X && unsigned(r) < Y ? raw[r * X + u] : 0x24201d;
    }
  }
}
inline void Session::toggle() {
  if (speed) {
    oldSpeed = speed;
    speed = 0;
  } else
    speed = oldSpeed;
}
inline void Session::project() {
  if (!plan.open)
    plan.begin(g);
  grouping = false;
  group.clear();
  sel = -1;
  anchor = -1;
  drag = false;
  closePane();
}
inline void Session::endPlan(bool commit) {
  if (commit && !plan.commit(g)) {
    tip = "Недостаточно средств. Измените проект";
    return;
  }
  plan.close();
  tool = 0;
  sel = anchor = -1;
  closePane();
}
inline void Session::mark() {
  if (plan.open)
    plan.remember();
}
inline void Session::inspect() {
  auto &f = view();
  if (sel < 0 || !f.b[sel].kind) {
    closePane();
    return;
  }
  auto &v = f.b[sel];
  int x = worldX(640) > gx(sel) ? 823 : 24;
  panelBox(x, 80, 434, 512);
  int a = x + 20;
  label(a, 98,
        names[v.kind] + "   /   " + to_string(sel % W) + ", " +
            to_string(sel % N / W),
        gold);
  if (button(x + 372, 93, 42, "X")) {
    closePane();
    sel = -1;
    return;
  }
  if (v.machine()) {
    if (v.channels() == 2) {
      for (int j = 0; j < 2; j++)
        if (button(a + j * 118, 136, 111, j ? "Канал Б" : "Канал А", chan == j))
          chan = j;
      if (button(a + 238, 136, 154,
                 v.ch[chan].stopped ? "Пуск канала" : "Стоп канала")) {
        mark();
        v.ch[chan].stopped ^= 1;
      }
    } else {
      chan = 0;
      label(a, 143, "Цикл производства", muted);
    }
    auto &ch = v.ch[chan];
    int r = ch.run ? ch.run : ch.last;
    if (r && f.recipe(r, v)) {
      label(a, 180, fit(products[recipes[r].result].name, 290));
      right(a + 392, 180,
            num(6000. * f.speedPct(v, r) / 100 / recipes[r].duration *
                recipes[r].count / 5) +
                " / мин",
            muted);
    } else
      label(a, 180, "Ожидание первого сырья", muted);
    progress(a, 208, 391, ch.run ? 1. - double(ch.left) / ch.total : 0);
    label(a, 219, v.drain ? "Освобождается" : statuses[ch.state],
          ch.run ? green : gold);
    right(a + 390, 219, num(f.watts(v) / 1e6) + " кВт");
    vector<int> all{0};
    for (int k = 1; k <= recipeCount; k++)
      if (f.recipe(k, v))
        all.push_back(k);
    int n = std::find(all.begin(), all.end(), ch.pin) - all.begin();
    if (n >= int(all.size()))
      n = 0;
    if (switcher(a, 251, 392,
                 n ? "Закреплено: " + products[recipes[all[n]].result].name
                   : "Рецепт: авто",
                 n, 0, int(all.size()) - 1)) {
      mark();
      int old = ch.pin;
      ch.pin = all[n];
      if (ch.pin && !f.match(v, chan)) {
        ch.pin = old;
        tip = "Освободите входы для смены рецепта";
      } else
        ch.last = ch.pin;
    }
    string modes[] = {"Стоп", "Норма", "Форсаж"};
    for (int j = 0; j < 3; j++)
      if (button(a + j * 132, 295, 127, modes[j],
                 j == (v.pendingMode >= 0 ? v.pendingMode : v.mode))) {
        if (j == 2 && v.mode != 2 && ask != 2) {
          auto preview = v;
          preview.mode = 2;
          ask = 2;
          tip = "Пик " + num(f.watts(preview, v.channels()) / 1e6) +
                " кВт, 12 р. за кВт-ч. Нажмите ещё раз";
          continue;
        }
        ask = -1;
        mark();
        f.setMode(v, j);
        if (v.pendingMode >= 0)
          tip = "Режим сменится после текущего цикла";
      }
    const string side[] = {"П1", "П2", "Н2", "Н1", "Л2", "Л1", "В1", "В2"};
    for (int p = 0; p <= v.per(); p++) {
      int t = p == v.per() ? 4 + chan : chan * v.per() + p;
      auto q = v.q[t];
      int xx = a + p % 2 * 199, y = 340 + p / 2 * 40;
      string s = (t >= 4 ? "Выход " : "Вход ") + side[v.ports[t]] + "   " +
                 (q.item ? products[q.item].name : "-") + " " +
                 to_string(q.count);
      if (button(xx, y, 193, s, port == t)) {
        if (!f.has(log_ports))
          tip = "Настройка портов открывается в НИИ";
        else if (!plan.open)
          tip = "Перемещать порты можно в проекте";
        else {
          mark();
          port = t;
          for (int k = 0; k < 8; k++) {
            v.ports[t] = (v.ports[t] + 1) % 8;
            bool busy = false;
            for (int m = 0; m < 4 + v.channels(); m++)
              if (m != t && (m >= 4 || m < v.per() * v.channels()) &&
                  v.ports[m] == v.ports[t])
                busy = true;
            if (!busy)
              break;
          }
        }
      }
    }
    label(a, 460,
          "Выпуск " + to_string(ch.produced) + "    /    " +
              num(ch.produced * 1200. / std::max(1, v.elapsed)) + " в мин",
          muted);
    if (button(a, 492, 191, v.drain ? "Принимать" : "Освободить", v.drain)) {
      mark();
      v.drain ^= 1;
    }
    if (f.has(infra_priorityPower) &&
        button(a + 199, 492, 193, "Приоритет " + to_string(v.priority + 1))) {
      mark();
      v.priority = (v.priority + 1) % 3;
    }
    if (plan.open) {
      if (button(a, 535, 140, "Поворот R")) {
        mark();
        v.rotate();
      }
      label(a + 152, 541, "Порт - по нажатию", muted);
    } else if (v.drain && v.occupied()) {
      if (button(a, 535, 392, "Вернуть сырьё в док"))
        tip = g.clearCargo(sel);
    } else if (button(a, 535, 392, "Перейти в проект")) {
      int id = sel;
      project();
      sel = id;
      panel = Inspect;
    }
  } else {
    label(a, 144, "Направление: " + dirs[v.dir]);
    label(a, 183,
          "Груз: " + products[v.q[0].item].name + "   " +
              to_string(v.q[0].count),
          gold);
    label(a, 218,
          "Передано: " + to_string(v.moved) +
              "    Затор: " + num(v.blocked / 20.) + " с",
          muted);
    if (v.kind == Buffer)
      label(a, 254, "Вместимость " + to_string(f.bufferCap()) + " ед.");
    if (v.kind == Split || v.kind == Merge) {
      vector<string> pol{"По очереди"};
      if (f.has(log_priority)) {
        pol.push_back("Приоритет прямо");
        pol.push_back("Приоритет сбоку");
      }
      if (f.has(log_ratio) && v.kind == Split)
        for (int j = 1; j <= 9; j++)
          pol.push_back(to_string(10 * j) + " / " + to_string(100 - 10 * j));
      int n = v.policy;
      if (switcher(a, 273, 392, pol[n], n, 0, int(pol.size()) - 1)) {
        mark();
        v.policy = n;
        v.turn = 0;
      }
      wrap(a, 327, 380,
           v.kind == Merge
               ? "Входы сзади и слева по ходу движения. Выход по стрелке."
               : "Прямой выход и поворот направо. При заторе свободная сторона "
                 "принимает остаток.",
           muted);
    }
    if (v.kind == Filter || v.kind == Buffer) {
      if (v.kind == Filter)
        label(a, 253, "Выбор прямо, остальное направо");
      switcher(a, 304, 392, products[raw].name, raw, 1, 32);
      if (button(a, 350, 392,
                 v.mask & (1ULL << raw) ? "Убрать из выбора" : "Выбрать",
                 v.mask & (1ULL << raw))) {
        mark();
        if (v.kind == Buffer || !f.has(log_multifilter))
          v.mask &= 1ULL << raw;
        v.mask ^= 1ULL << raw;
      }
      string l = "";
      for (int j = 1; j <= 32; j++)
        if (v.mask & (1ULL << j))
          l += products[j].name + " ";
      wrap(a, 395, 390, fit(l, 390), cyan);
    }
    if (v.span >= 0)
      wrap(a, 280, 390,
           "Связанный участок из " + to_string(f.beltLength(v.span)) +
               " секций. Удаляется целиком после освобождения.");
    if (button(a, 489, 392, v.drain ? "Возобновить приём" : "Остановить приём",
               v.drain)) {
      mark();
      v.drain ^= 1;
    }
    if (!plan.open && v.drain && v.occupied() &&
        button(a, 535, 392, "Вернуть сырьё в док"))
      tip = g.clearCargo(sel);
    if (plan.open && v.span < 0 && button(a, 535, 392, "Повернуть R")) {
      mark();
      v.rotate();
    }
  }
}
inline void Session::place(int cur, bool fresh) {
  if (cur < 0 || !tool || !plan.open)
    return;
  if (fresh) {
    drag = tool == Belt || tool == Remove;
    lastCell = -1;
    if ((tool == Bridge || tool == Tunnel) && anchor < 0) {
      anchor = cur;
      tip = "Укажите вторую точку по прямой";
      return;
    }
    plan.remember();
  }
  if (cur == lastCell)
    return;
  auto &f = view();
  if (!fresh && lastCell >= 0 && tool == Belt) {
    int x = lastCell % W, y = lastCell / W;
    while (x != cur % W || y != cur / W) {
      int d = x != cur % W ? (x < cur % W ? 0 : 2) : (y < cur / W ? 1 : 3);
      int next = nextCell(lastCell, d);
      if (f.owner[next] >= 0) {
        tip = "Маршрут упёрся в объект";
        drag = false;
        return;
      }
      if (f.b[lastCell].kind == Belt)
        f.b[lastCell].dir = d;
      tip = plan.place(next, Belt, d);
      if (!tip.empty()) {
        drag = false;
        return;
      }
      lastCell = next;
      x = next % W;
      y = next / W;
    }
    return;
  }
  tip = plan.place(anchor < 0 ? cur : anchor, tool, dir, cur);
  anchor = -1;
  lastCell = cur;
  if (!tip.empty() && tool == Belt)
    drag = false;
}
inline void Session::clockface() {
  disk(640, 36, 36, ink);
  disk(640, 36, 34, 0xb9a888);
  disk(640, 36, 31, 0x35312b);
  for (int j = 0; j < 12; j++) {
    double a = j * 3.14159 / 6;
    disk(640 + int(sin(a) * 26), 36 - int(cos(a) * 26), j % 3 ? 1 : 2, cream);
  }
  for (int j : {0, 1}) {
    double a = g.tick * 6.283185 / (j ? 600. : 7200.);
    line(640, 36, 640 + int((j ? 23 : 15) * sin(a)),
         36 - int((j ? 23 : 15) * cos(a)), j ? cream : gold, 2);
  }
  disk(640, 36, 3, gold);
}
inline void Session::openDesk(int p) {
  closePane();
  panel = p;
  sel = -1;
  scroll = 0;
  grouping = false;
  group.clear();
  if (p == Paper)
    issue = g.day;
  if (p == Shop) {
    dock = 5;
    qty = balance::truckLimit;
    product = 0;
  }
}
inline void Session::hud() {
  auto &f = view();
  box(0, 0, 1280, 62, coal);
  box(0, 61, 1280, 2, 0xb69256);
  label(19, 7, "ДЕНЬ " + to_string(g.day + 1), gold);
  label(19, 30, date(g.day));
  int rates[] = {0, 1, 2, 4};
  for (int k = 0; k < 4; k++)
    if (button(163 + k * 53, 13, 48, k ? "x" + to_string(rates[k]) : "II",
               speed == rates[k], 36) &&
        !plan.open) {
      if (rates[k])
        speed = rates[k];
      else if (speed)
        toggle();
    }
  center(493, 20,
         plan.open ? "ПРОЕКТ"
         : !speed  ? "ПАУЗА"
                   : fit(g.company, 185),
         gold);
  clockface();
  label(688, 21, pad(g.tick / 600) + ":" + pad(g.tick % 600 / 10), cream);
  if (button(769, 13, 206, money(f.available()) + " р.", false, 36) &&
      !plan.open)
    openDesk(Ledger);
  if (button(984, 13, 175,
             num(g.load()) + " / " + to_string(f.powerCap()) + " кВт", false,
             36) &&
      !plan.open)
    openDesk(Power);
  if (button(1168, 13, 99, "Меню", false, 36)) {
    if (plan.open)
      panel = Drop;
    else
      screen = Pause;
  }
  if (!plan.open) {
    string btn[] = {"НИИ",   "Рынок",   "Финансы", "Газета",
                    "Карты", "Рецепты", "Помощь"};
    int modes[] = {Science, Shop, Ledger, Paper, Maps, Recipes, Manual};
    for (int i = 0; i < 7; i++)
      if (button(12 + i * 99, 77, 94, btn[i], i == 0 && g.jobs[0].id >= 0, 34))
        openDesk(modes[i]);
    for (int j = 0; j < g.slots(); j++)
      if (auto &a = g.jobs[j]; a.id >= 0) {
        int x = 715 + j * 275;
        plate(x, 77, 269, 35, coal);
        center(x + 134, 82,
               fit(g.studyName(a.id) + (a.paused ? " II" : ""), 256));
        progress(x, 108, 269, double(a.work) / 100 / g.duration(a.id), cyan);
      }
  } else {
    plate(13, 78, 1254, 37, coal);
    label(29, 86, "Смета " + money(plan.original - f.cash) + " р.", gold);
    label(345, 86, "Лент бесплатно: " + to_string(f.freeBelts()));
    label(630, 86, "Пик " + num(f.load(true)) + " кВт",
          f.load(true) > f.powerCap() ? red : green);
    right(1246, 86, "R - поворот   /   Ctrl+Z - назад", muted);
  }
  box(0, 589, X, 131, 0x28251f);
  box(0, 589, X, 2, 0xa48a62);
  string tabs[] = {"Логистика", "Станки", "Сборка", "Доки", "Демонтаж"};
  for (int j = 0; j < 5; j++)
    if (button(13 + j * 143, 601, 137, tabs[j], category == j, 36)) {
      if (j == 3) {
        if (!plan.open) {
          openDesk(Shop);
          dock = 0;
        } else
          tip = "Завершите проект перед подключением";
      } else {
        category = j;
        tool = 0;
        anchor = -1;
        if (j == 4) {
          project();
          tool = Remove;
        }
      }
    }
  if (plan.open) {
    if (button(753, 600, 133, "Отменить", false, 38))
      endPlan(false);
    if (button(893, 600, 128, "Шаг назад", false, 38)) {
      plan.revert();
      anchor = -1;
    }
    if (button(1029, 600, 236, "Подтвердить", true, 38))
      endPlan(true);
  } else {
    if (button(748, 601, 128,
               grouping ? "Группа " + to_string(group.size()) : "Группа",
               grouping, 36)) {
      grouping = !grouping;
      group.clear();
    }
    for (int i = 0; i < 2; i++)
      if (button(883 + i * 105, 601, 99, i ? "Пуск" : "Стоп", false, 36)) {
        for (int a : g.live)
          if (g.b[a].machine() && (!grouping || group.count(a))) {
            auto &v = g.b[a];
            g.setMode(v, i);
            if (i)
              for (auto &c : v.ch)
                c.stopped = 0;
          }
        tip = grouping ? "Команда для группы"
              : i      ? "Все станки запущены"
                       : "Остановка после текущего цикла";
      }
    if (button(1096, 601, 169, "Проект", false, 36))
      project();
  }
  vector<int> choices =
      category == 0
          ? vector<int>{Belt, Split, Merge, Filter, Buffer, Bridge, Tunnel}
      : category == 1
          ? vector<int>{Furnace, Press, Lathe, Furnace2, Press2, Lathe2}
      : category == 2 ? vector<int>{Combo, Assembly, Assembly2, Multi}
                      : vector<int>{Remove};
  int w = std::min(211, 1256 / int(choices.size()));
  for (int j = 0; j < int(choices.size()); j++) {
    int k = choices[j], x = 13 + j * w;
    bool avail = f.has(need[k]);
    if (button(x, 649, w - 7, "", tool == k, 60)) {
      if (avail) {
        project();
        tool = k;
        dir = 0;
      } else if (!plan.open) {
        openDesk(Science);
        tech = need[k];
        branch = studies[tech].branch;
      } else
        tip = "Нужно: " + studies[need[k]].name;
    }
    center(x + w / 2 - 4, 655, names[k], avail ? cream : muted);
    center(x + w / 2 - 4, 680,
           !avail        ? "НИИ   /   " + to_string(studies[need[k]].tier)
           : k == Remove ? "Возврат " + to_string(balance::refundPercent) + "%"
           : k == Belt && f.freeBelts()
               ? to_string(f.freeBelts()) + " бесплатно"
               : money(f.price(k)) + " р.",
           avail ? gold : muted);
  }
  if (category == 4)
    label(258, 672,
          "Сначала освободите занятые секции. Удерживайте ЛКМ для демонтажа.",
          muted);
}
inline void Session::play() {
  if (panel) {
    if (panel != Inspect && panel != Paper)
      tint(0, 0, X, Y, 0x211c18, 145);
    if (click == 2 && panel != Summary) {
      click = 0;
      if (panel == Paper)
        g.issue = 0;
      closePane();
      return;
    }
    switch (panel) {
    case Inspect:
      inspect();
      break;
    case Shop:
      market();
      break;
    case Science:
      scienceDesk();
      break;
    case Paper:
      newspaper();
      break;
    case Power:
      powerDesk();
      break;
    case Maps:
      maps();
      break;
    case Recipes:
      recipeDesk();
      break;
    case Manual:
      manual();
      break;
    case Ledger:
      reports();
      break;
    case Summary:
      summary();
      break;
    case Drop:
      panelBox(320, 225, 640, 240);
      center(640, 273, "Отменить проект и все неподтверждённые изменения?");
      if (button(369, 353, 245, "Вернуться"))
        closePane();
      if (button(655, 353, 245, "Отменить проект"))
        endPlan(false);
      break;
    }
    return;
  }
  hud();
  if (panel || screen != Play || my < 116 || my >= 589)
    return;
  int cur = hoverCell(), bayId = hoveredBay();
  if (bayId >= 0 && click && !plan.open) {
    openDesk(Shop);
    dock = bayId;
    return;
  }
  if (click == 2 && tool) {
    anchor = -1;
    tool = 0;
    return;
  }
  if (cur < 0)
    return;
  if (tool && plan.open) {
    if (click == 1 || (held && drag && lastCell != cur))
      place(cur, click == 1);
    return;
  }
  auto &f = view();
  int id = f.b[cur + N].kind ? cur + N : f.owner[cur];
  if (id < 0 && f.b[cur + 2 * N].kind)
    id = cur + 2 * N;
  if (click && id >= 0) {
    if (grouping && f.b[id].machine()) {
      if (group.count(id))
        group.erase(id);
      else
        group.insert(id);
      return;
    }
    sel = id;
    chan = 0;
    port = -1;
    panel = Inspect;
    return;
  }
  if (id >= 0 && opt.hints && tip.empty()) {
    auto &v = f.b[id];
    string s =
        names[v.kind] + "   /   " +
        (v.machine() ? statuses[v.ch[0].state] : products[v.q[0].item].name);
    int x = std::min(mx + 16, 1260 - width(s) - 24), y = std::min(550, my + 18);
    plate(x, y, width(s) + 22, 29, coal);
    label(x + 11, y + 4, s);
  }
}
inline void Session::advance() {
  if (!canAdvance())
    return;
  g.step();
  if (!g.notice.empty()) {
    tip = g.notice;
    g.notice = "";
  }
  if (g.closed) {
    closePane();
    panel = Summary;
    autosave();
  }
}
inline void Session::keyDown(int k, bool ctrl) {
  if (k == 41) {
    if (screen != Play) {
      if (screen != Title)
        closeScreen();
      return;
    }
    if (panel == Summary)
      return;
    if (panel) {
      if (panel == Paper)
        g.issue = 0;
      closePane();
      sel = -1;
      return;
    }
    if (tool || anchor >= 0) {
      tool = 0;
      anchor = -1;
      return;
    }
    if (plan.open) {
      panel = Drop;
      return;
    }
    if (grouping) {
      group.clear();
      grouping = false;
      return;
    }
    screen = Pause;
    return;
  }
  if (screen == Settings && binding >= 0) {
    if (k > 0 && k < 512 && k != 4 && k != 7 && k != 22 && k != 6 && k != 26 &&
        k != 30 && k != 31 && k != 33) {
      for (auto &other : opt.keys)
        if (other == k)
          other = opt.keys[binding];
      opt.keys[binding] = k;
      binding = -1;
    }
    return;
  }
  if (screen == New && k == 42)
    popchar(company);
  if (screen != Play)
    return;
  if (panel) {
    if (k == opt.keys[0] && !plan.open &&
        (panel == Inspect || panel == Shop || panel == Power)) {
      toggle();
      tip = speed ? "Время идёт" : "Пауза";
    }
    if (k == opt.keys[1] && panel == Inspect && plan.open && sel >= 0 &&
        view().b[sel].span < 0) {
      mark();
      view().b[sel].rotate();
    }
    return;
  }
  if (ctrl && k == 29 && plan.open) {
    plan.revert();
    anchor = -1;
    sel = -1;
    return;
  }
  if (k == opt.keys[1])
    dir = (dir + 1) % 4;
  if (k == opt.keys[2])
    resetView();
  if (plan.open)
    return;
  if (k == opt.keys[0])
    toggle();
  if (k == 6)
    openDesk(Recipes);
  if (k == 30 || k == 31 || k == 33)
    speed = k - 29;
  if (k == opt.keys[3]) {
    back = Play;
    request("quick");
  }
  if (k == opt.keys[4])
    loadGame("quick");
}
inline bool Session::onTitle() const {
  return screen == Title || screen == New || screen == Credits ||
      ((screen == Settings || screen == Slots || screen == Confirm) &&
       back == Title);
}
inline void Session::overlay() {
  if (screen == Play)
    play();
  else
    dialogs();
  if (!tip.empty()) {
    int w = std::min(970, width(tip) + 44);
    plate(640 - w / 2, 547, w, 36, ink);
    center(640, 555, fit(tip, w - 12), gold);
  }
}
inline void Session::ui() {
  static Color scene[X * Y], original[X * Y];
  bool resize = screen == Play && opt.scale;
  if (onTitle())
    title();
  else
    world();
  if (resize) {
    std::copy_n(pixels, X * Y, scene);
    std::copy_n(pixels, X * Y, original);
  }
  overlay();
  if (resize) {
    for (int y = 0; y < Y; y++)
      for (int x = 0; x < X; x++) {
        int i = y * X + x;
        if (pixels[i] != original[i])
          scene[int(y * uiScale() + 18 * opt.scale) * X +
                int(x * uiScale() + 32 * opt.scale)] = pixels[i];
      }
    std::copy_n(scene, X * Y, pixels);
  }
}
inline void Session::wheel(int delta) {
  double old = zoom;
  zoom = std::clamp(zoom * pow(1.15, delta), .75, 2.5);
  cx += (mx - 640) * uiScale() * (1 / old - 1 / zoom);
  cy += (my - 360) * uiScale() * (1 / old - 1 / zoom);
}
inline void Session::screenshot(string name) {
  ui();

  std::ofstream f(name + ".ppm", std::ios::binary);
  f << "P6\n1280 720\n255\n";
  for (auto c : pixels)
    for (int n : {16, 8, 0})
      f.put(char(c >> n));
}
