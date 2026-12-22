#pragma once
#include <algorithm>
#include <array>
#include <cstdio>
#include <ctime>
#include <string>
using std::string;
constexpr int W = 24, H = 12, N = W * H;
enum Kind {
  Empty,
  Belt,
  Furnace,
  Press,
  Assembly,
  Lab,
  Split,
  Remove,
  Source,
  Dock
};
enum Item { None, Ore, CuOre, Iron, Copper, Gear, Wire, Motor };
constexpr int costs[] = {0, 100, 1800, 2300, 3700, 2600, 320, 0};
constexpr int prices[] = {0, 0, 0, 22, 27, 42, 39, 110};
constexpr int dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1};
inline int cell(int x, int y) {
  return x < 0 || x >= W || y < 0 || y >= H ? -1 : y * W + x;
}
struct Block {
  int kind = 0, dir = 0, mode = 1, item = 0, work = 0, turn = 0;
  int recipe = 0, produced = 0, elapsed = 0;
  bool paid = false;
  int watts() const {
    return kind >= Furnace && kind <= Lab ? (mode == 2 ? 10 : 4 * mode) : 0;
  }
  int buf[8] = {};
  bool operator==(const Block &) const = default;
};
constexpr int DAY = 7200;
struct State {
  char company[64] = "Цех N 7";
  int expenses = 0, revenue = 0, yesterday = 0, opening = 15000;

  std::array<Block, N> b{};
  int tick = 0, day = 0, cash = 15000, freeBelts = 50, science = 0, path = 0,
      care = 0, karma = 0, turnover = 0;
  int stock[8] = {}, power = 0;
  bool choice = false, fast = false, advanced = false;
};
struct Game : State {
  std::array<Block, N> plan{};
  bool planning = false;
  string news = "План на смену получен. Поставки идут по графику.";
  Game(bool demo = true) {
    for (int y : {2, 8}) {
      b[y * W] = {Source, 0, 1, y == 2 ? Ore : CuOre};
      b[y * W + 23] = {Dock};
      if (demo && y == 2)
        for (int x = 1; x < 23; x++) {
          auto &v = b[y * W + x];
          v.kind = x == 5 ? Furnace : Belt;
          if (v.kind == Belt) {
            freeBelts--;
            if (x % 3 == 0)
              v.item = y == 2 ? (x < 5 ? Ore : Iron)
                              : (x < 5    ? CuOre
                                 : x < 13 ? Copper
                                          : Wire);
          }
        }
    }
  }
  string date() const {
    std::tm t{};
    t.tm_year = 91;
    t.tm_mon = 11;
    t.tm_mday = 20 + day;
    t.tm_hour = 12;
    t.tm_isdst = -1;
    std::mktime(&t);
    char s[32];
    std::strftime(s, sizeof s, "%d.%m.%Y", &t);
    return s;
  }
  int rate(int i) const {
    return prices[i] *
           (100 +
            (day ? ((day * 13 + i * 7) % (day < 6 ? 5 : 21) -
                    (day < 6 ? 2 : 10))
                 : 0) +
            (path == 1 ? 10 : 0)) /
           100;
  }
  int sale() const {
    int s = 0;
    for (int i = 3; i < 8; i++)
      s += stock[i] * rate(i);
    return s;
  }
  void sell() {
    int s = sale();
    cash += s;
    revenue += s;
    turnover += s;
    for (int &n : stock)
      n = 0;
  }
  void decide(int p) {
    if (!choice)
      return;
    choice = false;
    path = p;
    if (p == 1) {
      care += 2;
      karma += 20;
      news = "Кооператив сохранил смену. Местные покупатели платят больше.";
    }
    if (p == 2) {
      cash += 7500;
      karma -= 25;
      care -= 2;
      news = "Посредник выдал аванс. Цех работает с повышенной нагрузкой.";
    }
    if (p == 3) {
      cash += 2000;
      news = "Договор с городом подписан. Сеть получила ещё 10 кВт.";
    }
  }
  // Check the installed layout even while paused or waiting for the next ingot.
  bool hasPressConnection() const {
    for (int ingot : {Iron, Copper}) {
      std::array<int, N> pending;
      std::array<bool, N> visited{};
      int count = 0;
      const int ore = ingot == Iron ? Ore : CuOre;
      for (int i = 0; i < N; ++i) {
        const Block &block = b[i];
        if (block.kind == Furnace && (!block.recipe || block.recipe == ore))
          pending[count++] = i;
      }
      for (int cursor = 0; cursor < count; ++cursor) {
        int i = pending[cursor];
        const Block &from = b[i];
        int outputs = from.kind == Split ? 2 : 1;
        for (int port = 0; port < outputs; ++port) {
          int dir = (from.dir + port) % 4;
          int next = cell(i % W + dx[dir], i / W + dy[dir]);
          if (next < 0)
            continue;
          const Block &to = b[next];
          if (to.kind == Press && to.dir == dir &&
              (!to.recipe || to.recipe == ingot))
            return true;
          if ((to.kind == Belt || to.kind == Split) && !visited[next]) {
            visited[next] = true;
            pending[count++] = next;
          }
        }
      }
    }
    return false;
  }
  int capacity() const { return path == 3 ? 36 : 26; }
  int load() const {
    int n = 0;
    for (auto &v : planning ? plan : b)
      n += v.watts();
    return n;
  }
  int quote(int &left) {
    int price = 0;
    left = freeBelts;
    for (int i = 0; i < N; i++)
      if (plan[i].kind != b[i].kind) {
        auto &v = b[i];
        if (v.kind == Belt && !v.paid)
          left++;
        else
          price -= costs[v.kind] * 7 / 10;
      }
    for (int i = 0; i < N; i++)
      if (plan[i].kind != b[i].kind) {
        auto &v = plan[i];
        if (v.kind == Belt) {
          v.paid = !left;
          if (left) {
            left--;
            continue;
          }
        }
        price += costs[v.kind];
      }
    return price;
  }
  bool commit() {
    if (!planning)
      return false;
    int l, c = quote(l);
    if (c > 0 && c > cash)
      return false;
    cash -= c;
    freeBelts = l;
    b = plan;
    planning = false;
    return true;
  }
  void put(int i, int k, int d) {
    if (i < 0 || i >= N || b[i].kind >= Source)
      return;
    if (!planning) {
      plan = b;
      planning = true;
    }
    if (k == Remove) {
      plan[i] = {};
      return;
    }
    if (plan[i].kind == Belt && k == Belt) {
      plan[i].dir = d;
      return;
    }
    if (plan[i].kind == Empty) {
      plan[i] = b[i].kind == k ? b[i] : Block{k, d};
      plan[i].dir = d;
    }
  }
  // Fixed 100 ms simulation step. A shipment can move at most once per step.
  void step() {
    if (choice || planning)
      return;
    if (++tick % DAY == 0) {
      yesterday = cash - opening;
      opening = cash;
      expenses = revenue = 0;
      day++;
      if (day == 6) {
        choice = true;
        return;
      }
      news =
          day == 1
              ? "Поставщики пересматривают цены. На складе принимают партии."
          : day == 5
              ? "Из управления пришла телеграмма. Завтра решится судьба цеха."
              : "Новые цены на бирже. Проверьте стоимость партии.";
    }
    power = 0;
    for (auto &v : b)
      if (v.kind >= Furnace && v.kind <= Lab)
        power += v.mode == 2 ? 10 : v.mode * 4;
    if (tick % 10 == 0) {
      expenses += power;
      cash -= power;
    }
    int phase = tick % DAY;
    if (phase == 0 && path == 2)
      care = std::max(-4, care - 1);
    bool send[N] = {};
    for (int i = 0; i < N; i++) {
      auto &v = b[i];
      v.elapsed++;
      if (!v.mode)
        continue;
      if (v.kind == Source) {
        send[i] = tick % 16 == 0;
        continue;
      }
      if (v.kind == Belt || v.kind == Split) {
        send[i] = v.item && tick % (fast ? 2 : 4) == 0;
        continue;
      }
      if (v.kind < Furnace || v.kind > Lab)
        continue;
      if (!v.item) {
        int a = 0, c = 0, out = 0;
        if (v.kind == Furnace) {
          a = v.recipe ? v.recipe : v.buf[Ore] ? Ore : CuOre;
          out = a == Ore ? Iron : Copper;
        }
        if (v.kind == Press) {
          a = v.recipe ? v.recipe : v.buf[Iron] ? Iron : Copper;
          out = a == Iron ? Gear : Wire;
        }
        if (v.kind == Assembly) {
          a = Gear;
          c = Wire;
          out = Motor;
        }
        if (v.kind == Lab)
          a = v.recipe ? v.recipe : v.buf[Iron] ? Iron : Copper;
        if (v.buf[a] && (!c || v.buf[c])) {
          v.work += (v.mode == 2 ? 3 : 2) * std::min(power, capacity()) * 100 /
                    std::max(power, 1);
          if (v.work >= 4000) {
            v.produced++;
            v.work = 0;
            v.buf[a]--;
            if (c)
              v.buf[c]--;
            v.item = out;
            if (!out)
              science += 3;
          }
        }
      }
      send[i] = v.item != 0;
    }
    for (int i = 0; i < N; i++)
      if (send[i]) {
        auto &v = b[i];
        int k = v.item;
        for (int j = 0; j < (v.kind == Split ? 2 : 1); j++) {
          int d = (v.dir + (v.kind == Split ? (v.turn + j) % 2 : 0)) % 4;
          int next = cell(i % W + dx[d], i / W + dy[d]);
          if (next < 0)
            continue;
          auto &u = b[next];
          int cost = v.kind == Source ? (k == Ore ? 12 : 16) : 0;
          if (cost && cash < cost)
            continue;
          if ((u.kind == Belt || u.kind == Split) && !u.item)
            u.item = k;
          else if (u.kind == Dock && k >= Iron)
            stock[k]++;
          else if ((!u.recipe || u.recipe == k) && u.buf[k] < 5 &&
                   (d == u.dir ||
                    (u.kind == Assembly && d == (u.dir + 1) % 4)) &&
                   ((u.kind == Furnace && k <= CuOre) ||
                    ((u.kind == Press || u.kind == Lab) &&
                     (k == Iron || k == Copper)) ||
                    (u.kind == Assembly && (k == Gear || k == Wire))))
            u.buf[k]++;
          else
            continue;
          expenses += cost;
          cash -= cost;
          if (v.kind != Source)
            v.item = 0;
          if (v.kind == Split)
            v.turn++;
          break;
        }
      }
  }
};
