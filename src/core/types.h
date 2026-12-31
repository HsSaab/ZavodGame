#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>
#include <utility>
#include <vector>
using std::array;
using std::string;
using std::to_string;
using std::vector;
using Money = long long; // kopecks
struct Study {
  string id, name, effect, story;
  int branch, tier, price, time;
  bool any;
  int excludes;
  vector<int> deps;
};
struct Product {
  string name;
  int price;
};
struct Recipe {
  int result, machine, duration, count;
  vector<int> inputs, tech;
};
#include "../content.h"
constexpr int W = 24, H = 12, N = W * H, L = 3 * N, DAY = 14400, GO = TechCount;
constexpr int dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1},
              rows[] = {5, 3, 7, 1, 9};
inline int cell(int x, int y) {
  return x < 0 || x >= W || y < 0 || y >= H ? -1 : y * W + x;
}
inline int nextCell(int i, int d) { return cell(i % W + dx[d], i % N / W + dy[d]); }
enum Kind {
  Empty,
  Furnace,
  Press,
  Lathe,
  Combo,
  Assembly,
  Furnace2,
  Press2,
  Lathe2,
  Assembly2,
  Multi,
  Belt,
  Split,
  Merge,
  Filter,
  Buffer,
  Bridge,
  Tunnel,
  Remove
};
const string names[] = {"Выбор",       "Печь",       "Пресс",        "Токарный",
                        "Комбинатор",  "Сборщик",    "Печь II",      "Пресс II",
                        "Токарный II", "Сборщик II", "Сборка 4 в 1", "Лента",
                        "Делитель",    "Слияние",    "Фильтр",       "Буфер",
                        "Эстакада",    "Тоннель",    "Демонтаж"};
constexpr int basePrice[] = {0,     5000,  7000,  8000,  15000, 12000, 12500,
                             17500, 20000, 30000, 36000, 100,   500,   600,
                             800,   1200,  150,   200,   0};
constexpr int need[] = {-1,
                        -1,
                        prod_press,
                        prod_lathe,
                        prod_combiner,
                        prod_assembly,
                        prod_f2,
                        prod_press2,
                        prod_lathe2,
                        prod_dual,
                        prod_multi,
                        -1,
                        log_split,
                        log_merge,
                        log_filter,
                        log_buffer,
                        log_bridge,
                        log_tunnel,
                        -1};
constexpr int rawTech[] = {-1,      -1,        mat_copper,   mat_coal,
                           mat_tin, mat_glass, mat_aluminum, mat_nickel};
constexpr int kw[] = {0, 10, 8, 8, 18, 12, 10, 8, 8, 12, 30};
constexpr int px[] = {1, 1, 1, 0, 0, 0, 0, 1}, py[] = {0, 1, 1, 1, 1, 0, 0, 0};
inline string pad(int n) { return (n < 10 ? "0" : "") + to_string(n); }
inline string date(int d) {
  int y = 1991, m = 11;
  d += 20;
  for (;;) {
    int days[] = {31, 28 + int(y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)),
                  31, 30,
                  31, 30,
                  31, 31,
                  30, 31,
                  30, 31};
    if (d <= days[m])
      break;
    d -= days[m];
    if (++m == 12) {
      m = 0;
      y++;
    }
  }
  return pad(d) + "." + pad(m + 1) + "." + to_string(y);
}
inline string money(Money c) {
  Money n = std::abs(c);
  string s = to_string(n / 100);
  for (int i = int(s.size()) - 3; i > 0; i -= 3)
    s.insert(i, " ");
  return (c < 0 ? "-" : "") + s + (n % 100 ? "," + pad(n % 100) : "");
}
inline string num(double n) {
  char s[48];
  std::snprintf(s, sizeof s, "%.1f", n);
  return s;
}
struct Task {
  int id = -1, work = 0, paused = 0;
  Money price = 0;
};
struct Report {
  Money opening = 0, raw = 0, shipping = 0, electric = 0, capital = 0,
        research = 0, sales = 0;
  int made[33] = {}, sold[33] = {}, used[33] = {};
  Money costs() const { return raw + shipping + electric; }
  Money net() const { return sales - costs(); }
  Money close() const { return opening + net() - capital - research; }
};
struct Channel {
  int stopped = 0, pin = 0, run = 0, last = 0, left = 0, total = 0, nout = 0,
      bonus[2] = {}, state = 0, waiting = 0, produced = 0;
};
struct Stack {
  int item = 0, count = 0;
  void put(int k, int n = 1) {
    item = k;
    count += n;
  }
  void pop() {
    if (--count == 0)
      item = 0;
  }
};
struct Node {
  int kind = 0, dir = 0, mode = 1, pendingMode = -1, priority = 1, policy = 0,
      turn = 0, phase = 0, drain = 0;
  int span = -1, link = -1, origin = 0, from = 0, serial = 0;
  unsigned long long mask = 0;
  Money paid = 0;
  int ports[6] = {5, 4, 6, 7, 0, 1};
  Stack q[6] = {};
  Channel ch[2] = {};
  int active = 0, blocked = 0, elapsed = 0, moved = 0;
  bool machine() const { return kind > 0 && kind <= Multi; }
  int channels() const { return kind >= Furnace2 && kind <= Assembly2 ? 2 : 1; }
  int per() const {
    return kind == Multi                                            ? 4
           : kind == Assembly || kind == Combo || kind == Assembly2 ? 2
                                                                    : 1;
  }
  int base() const {
    return channels() == 2 ? (kind == Assembly2 ? Assembly : kind - 5) : kind;
  }
  int pos(int i, int p) const { return i + py[ports[p]] * W + px[ports[p]]; }
  void rotate() {
    dir = (dir + 1) % 4;
    for (auto &p : ports)
      p = (p + 2) % 8;
  }
  bool occupied() const {
    for (auto a : q)
      if (a.count)
        return true;
    return ch[0].run || ch[1].run;
  }
};
struct Dock {
  int built = 0, on = 0, raw = 1, stock = 0, truck = 0, timer = 0, wait = 0,
      threshold = 0, autoOrder = 1, trips = 0;
  int cargo[120] = {}, order[60] = {}, qty = 0, arm = 0;
  void add(int k) { cargo[stock++] = k; }
  int count(int k) const {
    return k ? int(std::count(cargo, cargo + stock, k)) : stock;
  }
};
struct Data {
  char company[84] = "Цех N 7";
  long long uid = 0;
  int day = 0, tick = 0, closed = 0, tier = 1, powerSteps = 0,
      known[TechCount] = {}, paused = 0, prevSpeed = 1, issue = 1;
  double camX = 640, camY = 360, zoom = 1;
  Money cash = 1600000, energy = 0;
  Task jobs[2];
  Dock docks[10];
  Report today;
};
