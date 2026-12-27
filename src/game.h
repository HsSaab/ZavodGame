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
#include "content.h"
constexpr int W = 24, H = 12, N = W * H, L = 3 * N, DAY = 14400, GO = TechCount;
constexpr int dx[] = {1, 0, -1, 0}, dy[] = {0, 1, 0, -1},
              rows[] = {5, 3, 7, 1, 9};
int cell(int x, int y) {
  return x < 0 || x >= W || y < 0 || y >= H ? -1 : y * W + x;
}
int nextCell(int i, int d) { return cell(i % W + dx[d], i % N / W + dy[d]); }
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
string pad(int n) { return (n < 10 ? "0" : "") + to_string(n); }
string date(int d) {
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
string money(Money c) {
  Money n = std::abs(c);
  string s = to_string(n / 100);
  for (int i = int(s.size()) - 3; i > 0; i -= 3)
    s.insert(i, " ");
  return (c < 0 ? "-" : "") + s + (n % 100 ? "," + pad(n % 100) : "");
}
string num(double n) {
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
struct Factory : Data {
  vector<Node> b = vector<Node>(L);
  array<int, N> owner;
  vector<int> live;
  vector<Report> log;
  string notice;
  void rebuild() {
    live.clear();
    owner.fill(-1);
    for (int i = 0; i < L; i++)
      if (auto &v = b[i]; v.kind) {
        live.push_back(i);
        if (i < N) {
          owner[i] = i;
          if (v.machine() && i + W + 1 < N)
            owner[i + 1] = owner[i + W] = owner[i + W + 1] = i;
        }
      }
  }
  Factory() {
    for (int i = 0; i < W; i++)
      if (i != 10 && i != 11)
        b[cell(i, 5)].kind = Belt;
    b[cell(10, 5)].kind = Furnace;
    docks[0].built = docks[0].on = docks[5].built = docks[5].on = 1;
    docks[0].stock = 60;
    today.opening = cash;
    rebuild();
  }
  bool has(int k) const { return k < 0 || known[k]; }
  int cap() const { return 10 + has(prod_buf1) + has(prod_buf2); }
  int bufferCap() const {
    return has(log_buffermax) ? 60 : has(log_bufferplus) ? 50 : 40;
  }
  int dockLimit() const {
    return 1 + has(infra_dock2) + has(infra_dock3) + has(infra_dock4) +
           has(infra_dock5);
  }
  int pauseLen() const {
    return (has(infra_supply4) ? 5 : has(infra_supply2) ? 10 : 15) * 20;
  }
  int powerCap() const { return 50 + 25 * powerSteps; }
  Money powerCost() const {
    return Money(5000 + 2500 * powerSteps) * (has(infra_powercost) ? 90 : 100);
  }
  Money available() const { return cash - (closed ? 0 : today.electric); }
  bool invest(Money cost) {
    if (cost > 0 && available() < cost)
      return false;
    cash -= cost;
    today.capital += cost;
    return true;
  }
  int freeBelts() const {
    int n = 50;
    for (int i : live)
      n -= b[i].kind == Belt && !b[i].paid;
    return std::max(0, n);
  }
  Money price(int k) const {
    int rate = 100;
    if (k <= Multi)
      rate = has(infra_unify) ? 85 : has(infra_mount) ? 95 : 100;
    if ((k == Belt && has(log_standard)) || (k >= Bridge && has(log_crosscost)))
      rate = 85;
    if (k >= Split && k <= Filter && has(log_junction))
      rate = 90;
    return basePrice[k] * rate;
  }
  int slots() const { return 1 + has(infra_decentral); }
  int science() const {
    return has(infra_central)     ? 200
           : has(infra_decentral) ? 125
           : has(infra_science4)  ? 150
           : has(infra_science3)  ? 125
           : has(infra_science2)  ? 110
                                  : 100;
  }
  int duration(int k) const {
    return k == GO ? gates[std::min(tier, 4)][1] * 1200 : studies[k].time;
  }
  Money tuition(int k) const {
    return Money(k == GO ? gates[std::min(tier, 4)][0] : studies[k].price) *
           (has(infra_labcost) ? 90 : 100);
  }
  string studyName(int k) const {
    return k == GO ? "Уровень " + to_string(tier + 1) : studies[k].name;
  }
  int job(int k) const {
    for (int j = 0; j < slots(); j++)
      if (jobs[j].id == k)
        return j;
    return -1;
  }
  string lock(int k) const {
    if (k == GO)
      return tier >= 5 ? "Открыто" : "";
    auto &s = studies[k];
    if (has(k))
      return "Изучено";
    if (s.excludes >= 0 && (has(s.excludes) || job(s.excludes) >= 0))
      return "Исключено выбором";
    if (tier < s.tier)
      return "Нужен уровень " + to_string(s.tier);
    for (int d : s.deps)
      if (!has(d) && !s.any)
        return studies[d].name;
    if (s.any && std::none_of(s.deps.begin(), s.deps.end(),
                              [&](int t) { return has(t); }))
      return "Сталь или бронза";
    return "";
  }
  string study(int k) {
    if (!lock(k).empty())
      return lock(k);
    if (job(k) >= 0)
      return "Уже запущено";
    int j = job(-1);
    if (j < 0)
      return "Все слоты заняты";
    Money p = tuition(k);
    if (p > available())
      return "Не хватает " + money(p - available()) + " р.";
    jobs[j] = {k, 0, 0, p};
    cash -= p;
    today.research += p;
    return "Начато: " + studyName(k);
  }
  void cancel(int j) {
    auto v = jobs[j].price / 2;
    cash += v;
    today.research -= v;
    jobs[j] = {};
  }
  bool recipe(int r, const Node &v) const {
    auto &a = recipes[r];
    if (a.machine != v.base() && a.machine != v.kind)
      return false;
    return std::all_of(a.tech.begin(), a.tech.end(),
                       [&](int t) { return has(t); });
  }
  // Check the whole multiset of inputs, including a proposed new item.
  int match(const Node &v, int c, int port = -1, int item = 0) const {
    int m = v.per(), pin = v.ch[c].pin;
    for (int r = 1; r <= 26; r++)
      if ((!pin || pin == r) && recipe(r, v)) {
        auto &a = recipes[r];
        unsigned busy = 0;
        bool ok = true;
        for (int j = 0; j < m; j++) {
          int t = c * m + j, k = t == port ? item : v.q[t].item;
          if (!k)
            continue;
          bool found = false;
          for (int u = 0; u < m; u++)
            if (!(busy & (1u << u)) && a.inputs[u] == k) {
              busy |= 1u << u;
              found = true;
              break;
            }
          if (!found) {
            ok = false;
            break;
          }
        }
        if (ok)
          return r;
      }
    return 0;
  }
  void setMode(Node &v, int next) {
    if (next)
      v.drain = 0;
    if (running(v) && v.mode != next)
      v.pendingMode = next;
    else {
      v.mode = next;
      v.pendingMode = -1;
    }
  }
  // A dismantling operation can return an isolated item only to an existing
  // dock with room. Simulate all returns before making the first change.
  string clearCargo(int id) {
    auto &v = b[id];
    if (!v.drain || running(v))
      return "Сначала дождитесь остановки";
    auto copy = *this;
    for (auto q : v.q)
      while (q.count > 0) {
        bool ok = false;
        if (q.item > 7)
          break;
        for (int i = 0; i < 5; i++) {
          auto &d = copy.docks[i];
          if (!d.built)
            continue;
          if (d.raw != q.item || d.stock + d.truck >= 120)
            continue;
          d.stock++;
          ok = true;
          break;
        }
        if (!ok)
          return "Нет подходящих свободных ворот";
        q.pop();
      }
    std::copy_n(copy.docks, 10, docks);
    for (auto &q : v.q)
      if (q.item <= 7)
        q = {};
    if (!v.q[0].count)
      v.phase = 0;
    return v.occupied() ? "Для изделий нужен свободный выход"
                        : "Сырьё возвращено в док";
  }
  int speedPct(const Node &v, int r) const {
    int k = v.base(), n = has(prod_auto);
    if (k == Furnace)
      n += has(prod_f1) + has(prod_metal5);
    if (k == Combo)
      n += has(prod_combSpeed) + has(prod_metal5) +
           int((r == 13 || r == 14 || r == 20) && has(mat_alloyspeed));
    if (k == Press || k == Lathe)
      n += has(mat_standard) + has(prod_precision) +
           has(k == Press ? prod_pressSpeed : prod_latheSpeed);
    if (k == Assembly || k == Multi)
      n += has(prod_asmSpeed);
    return (100 + n * 10) * (v.mode == 2 ? 3 : 2) / 2;
  }
  int beltPct() const {
    return 100 + 10 * has(log_rollers) + 10 * has(log_drive) +
           15 * has(log_speed) + 15 * has(log_main);
  }
  int running(const Node &v) const {
    return int(v.ch[0].run > 0) + int(v.ch[1].run > 0);
  }
  // All grid calculations in mW.
  int watts(const Node &v, int count = -1) const {
    if (!v.machine())
      return 0;
    if (count < 0)
      count = running(v);
    if (!count)
      return 0;
    double p = kw[v.kind] * (v.channels() == 1 ? 1.0
                             : count == 1      ? 1.75
                                               : 2.20);
    if (v.mode == 2)
      p *= has(prod_overdrive) ? 2.3 : 2.5;
    if (v.base() == Furnace && has(prod_energy))
      p *= .9;
    return int(std::round(p *
                          (has(infra_save3)   ? .85
                           : has(infra_save2) ? .90
                           : has(infra_save1) ? .95
                                              : 1.) *
                          1000000));
  }
  double load(bool peak = false) const {
    long long n = 0;
    for (int i : live) {
      auto &v = b[i];
      n += watts(v, peak ? (v.mode ? v.channels() : 0) : -1);
    }
    return n / 1e6;
  }
  int beltLength(int s) const {
    int n = 0;
    for (int i : live)
      n += b[i].span == s;
    return n;
  }
  int amount(int id, int k, int n) const {
    auto &d = docks[id];
    return std::max(0, std::min({n, 60, d.count(k)}));
  }
  Money saleValue(int id, int k, int n) const {
    auto &d = docks[id];
    Money sum = 0;
    int q = 0;
    for (int j = 0; j < d.stock && q < std::min(n, 60); j++)
      if (!k || d.cargo[j] == k) {
        sum += products[d.cargo[j]].price;
        q++;
      }
    return q ? (sum - 100 - q * 2) * 100 : 0;
  }
  bool sell(int id, int k = 0, int n = 60, bool manual = false) {
    auto &d = docks[id];
    n = amount(id, k, n);
    Money net = saleValue(id, k, n);
    if (!n || !d.on || d.wait || d.truck || (!manual && net <= 0) ||
        (net < 0 && -net > available()))
      return false;
    int m = 0;
    for (int i = 0; i < d.stock; i++)
      if (d.qty < n && (!k || d.cargo[i] == k))
        d.order[d.qty++] = d.cargo[i];
      else
        d.cargo[m++] = d.cargo[i];
    d.stock = m;
    d.truck = n;
    d.timer = 10;
    return true;
  }
  bool order(int id, int n) {
    auto &d = docks[id];
    Money raw = products[d.raw].price * n * 100, fee = (100 + 2 * n) * 100;
    if (!d.on || d.wait || d.truck || d.stock + n > 120 || n < 1 || n > 60 ||
        available() < raw + fee)
      return false;
    d.truck = n;
    d.timer = 10;
    cash -= raw + fee;
    today.raw += raw;
    today.shipping += fee;
    return true;
  }
  void trips() {
    for (int i = 0; i < 10; i++) {
      auto &d = docks[i];
      if (!d.built)
        continue;
      if (d.truck) {
        if (--d.timer == 0) {
          d.timer = 10;
          if (i < 5)
            d.stock++;
          if (--d.truck == 0) {
            if (i >= 5) {
              Money fee = (100 + 2 * d.qty) * 100;
              cash -= fee;
              today.shipping += fee;
              for (int j = 0; j < d.qty; j++) {
                int k = d.order[j];
                today.sold[k]++;
                Money p = products[k].price * 100;
                today.sales += p;
                cash += p;
              }
              d.qty = 0;
            }
            d.trips++;
            d.wait = pauseLen();
          }
        }
      } else {
        if (d.wait)
          --d.wait;
        if (i < 5 && d.autoOrder)
          order(i, 60);
        if (i >= 5 && d.threshold && d.stock >= d.threshold)
          sell(i);
      }
    }
  }
  void startCycles() {
    struct Req {
      int i, c, r, priority, wait;
    };
    vector<Req> req;
    long long power = 0;
    for (int i : live) {
      auto &v = b[i];
      if (!v.machine())
        continue;
      power += watts(v);
      for (int c = 0; c < v.channels(); c++) {
        auto &ch = v.ch[c];
        if (ch.run)
          continue;
        if (v.drain && !ch.run && !v.q[4 + c].count) {
          // Unblock a dismantled machine without teleporting intermediates to
          // market.
          for (int p = c * v.per(); p < (c + 1) * v.per(); p++)
            if (v.q[p].item > 7) {
              v.q[4 + c].put(v.q[p].item);
              v.q[p].pop();
              break;
            }
        }
        if (v.pendingMode >= 0 && !running(v)) {
          v.mode = v.pendingMode;
          v.pendingMode = -1;
        }
        if (ch.stopped || !v.mode || v.drain || v.pendingMode >= 0) {
          ch.state = 0;
          continue;
        }
        int r = match(v, c);
        if (!r) {
          ch.state = 1;
          continue;
        }
        ch.last = r;
        bool full = true;
        for (int j = 0; j < v.per(); j++)
          if (!v.q[c * v.per() + j].count)
            full = false;
        if (!full) {
          ch.state = 2;
          continue;
        }
        int n = recipes[r].count +
                (r <= 2 && has(mat_yield) && ch.bonus[r - 1] == 9);
        auto &q = v.q[4 + c];
        if ((q.item && q.item != recipes[r].result) || q.count + n > cap()) {
          ch.state = 3;
          continue;
        }
        ch.nout = n;
        req.push_back({i, c, r, v.priority, ch.waiting});
      }
    }
    std::stable_sort(req.begin(), req.end(), [](auto a, auto b) {
      return a.priority != b.priority ? a.priority > b.priority
                                      : a.wait > b.wait;
    });
    for (auto [i, c, r, priority, wait] : req) {
      auto &v = b[i];
      auto &ch = v.ch[c];
      int delta = watts(v, running(v) + 1) - watts(v);
      if (power + delta > powerCap() * 1000000LL || available() < 0) {
        ch.state = available() < 0 ? 6 : 4;
        ch.waiting++;
        continue;
      }
      power += delta;
      ch.waiting = 0;
      ch.run = r;
      ch.state = 5;
      for (int j = 0; j < v.per(); j++) {
        auto &q = v.q[c * v.per() + j];
        today.used[q.item]++;
        q.pop();
      }
      if (r <= 2 && has(mat_yield))
        ch.bonus[r - 1] = (ch.bonus[r - 1] + 1) % 10;
      ch.total = ch.left =
          (recipes[r].duration * 100 + speedPct(v, r) - 1) / speedPct(v, r);
    }
  }
  void work() {
    for (int i : live) {
      auto &v = b[i];
      v.elapsed++;
      if (!v.machine())
        continue;
      if (running(v)) {
        v.active++;
        energy += Money(watts(v)) * (v.mode == 2 ? 12 : 1);
      }
      for (auto &ch : v.ch)
        if (ch.run && --ch.left == 0) {
          int k = recipes[ch.run].result;
          v.q[4 + (&ch - v.ch)].put(k, ch.nout);
          ch.produced += ch.nout;
          today.made[k] += ch.nout;
          ch.run = 0;
          ch.state = 2;
        }
    }
    today.electric = (energy + 3000000) / 6000000;
  }
  void transport();
  void step() {
    if (closed)
      return;
    int s = science();
    for (auto &job : jobs)
      if (job.id >= 0 && !job.paused &&
          ((job.work += s) >= duration(job.id) * 100)) {
        notice = "Готово: " + studyName(job.id);
        if (job.id == GO)
          tier++;
        else
          known[job.id] = 1;
        job = {};
      }
    work();
    trips();
    transport();
    startCycles();
    if (++tick == DAY) {
      cash -= today.electric;
      log.push_back(today);
      closed = 1;
    }
  }
  void tomorrow() {
    if (!closed)
      return;
    day++;
    tick = closed = 0;
    energy = 0;
    today = {};
    today.opening = cash;
    issue = 1;
    for (int i : live) {
      auto &v = b[i];
      v.active = v.elapsed = v.blocked = v.moved = 0;
      for (auto &c : v.ch)
        c.produced = 0;
    }
  }
};
// Plan outgoing moves against one snapshot. Resolve downstream first, including
// closed rings.
inline void Factory::transport() {
  struct Move {
    int to = -1, slot = 0, from = 0, item = 0, dir = 0;
  };
  array<Move, L> moves{};
  array<int, L> claimed{}, state{};
  int rate = beltPct();
  for (int i : live) {
    auto &v = b[i];
    if (!v.machine() && v.q[0].count)
      v.phase = std::min(v.phase + rate, 999 + rate);
  }
  auto accept = [&](int src, int dest, int dir, int k, int from) -> Move {
    if (dest < 0) {
      if (src < N && src % W == W - 1 && dir == 0 && k > 7) {
        for (int j = 5; j < 10; j++) {
          auto &d = docks[j];
          if (d.on && d.stock + d.qty < 120 && src / W >= rows[j - 5] &&
              src / W <= rows[j - 5] + 1)
            return {L + j, 0, from, k, dir};
        }
      }
      return {};
    }
    int id = dest < N ? owner[dest] : dest;
    if (id < 0 || !b[id].kind)
      return {};
    auto &v = b[id];
    if (v.machine()) {
      if (v.drain || !v.mode || v.pendingMode == 0)
        return {};
      for (int p = 0; p < v.channels() * v.per(); p++)
        if (!v.ch[p / v.per()].stopped && v.pos(id, p) == dest &&
            v.ports[p] / 2 == (dir + 2) % 4) {
          auto &q = v.q[p];
          if ((!q.item || q.item == k) && q.count < cap() &&
              match(v, p / v.per(), p, k))
            return {id, p, from, k, dir};
        }
      return {};
    }
    if (v.drain || claimed[id])
      return {};
    if (v.span >= 0 && id != v.span && b[src].link != id)
      return {};
    if (v.kind == Buffer && ((v.q[0].item && v.q[0].item != k) ||
                             (v.mask && !(v.mask & (1ULL << k)))))
      return {};
    if (dir == (v.dir + 2) % 4)
      return {};
    if (v.kind == Merge && dir != v.dir && dir != (v.dir + 1) % 4)
      return {};
    return {id, 0, from, k, dir};
  };
  auto push = [&](Move m) {
    if (m.to >= L)
      docks[m.to - L].add(m.item);
    else {
      auto &v = b[m.to];
      v.q[m.slot].put(m.item);
      v.from = m.dir;
      if (v.kind == Merge)
        v.turn = m.dir == v.dir ? 1 : 0;
    }
  };
  // A single output conveyor can accept at most one unit per transfer.
  auto attempt = [&](auto &&self, int i) -> bool {
    if (state[i])
      return state[i] == 1 || state[i] == 2;
    auto &v = b[i];
    if (!v.q[0].count || v.phase < 1000)
      return false;
    state[i] = 1;
    int a = 0;
    if (v.kind == Split)
      a = v.policy == 1   ? 0
          : v.policy == 2 ? 1
          : v.policy >= 3 ? (v.turn + v.policy - 2 >= 10 ? 0 : 1)
                          : v.turn % 2;
    if (v.kind == Filter)
      a = !(v.mask & (1ULL << v.q[0].item));
    for (int j = 0; j < (v.kind == Split ? 2 : 1); j++) {
      int d = (v.dir + (a ^ j)) % 4;
      int target = v.link >= 0 ? v.link : nextCell(i, d);
      auto m = accept(i, target, d, v.q[0].item, 0);
      if (m.to < 0)
        continue;
      if (m.to >= L || b[m.to].machine()) {
        push(m);
        moves[i] = m;
        state[i] = 2;
        return true;
      }
      int t = m.to;
      auto &to = b[t];
      if (to.q[0].count >= (to.kind == Buffer ? bufferCap() : 1) &&
          !self(self, t))
        continue;
      if (claimed[t])
        continue;
      claimed[t] = 1;
      moves[i] = m;
      state[i] = 2;
      return true;
    }
    state[i] = 3;
    return false;
  };
  // Preferred merge sources run first; a blocked source never consumes a turn.
  for (int i : live)
    if (b[i].kind == Merge) {
      auto &v = b[i];
      int d = (v.dir + (v.policy ? v.policy - 1 : v.turn)) % 4;
      int s = nextCell(i, (d + 2) % 4);
      if (s >= 0 && b[s].kind >= Belt)
        attempt(attempt, s);
    }
  for (int i : live)
    if (!b[i].machine())
      attempt(attempt, i);
  for (int i : live)
    if (!b[i].machine()) {
      auto &v = b[i];
      if (state[i] == 2) {
        v.q[0].pop();
        v.phase -= 1000;
        v.moved++;
        if (v.kind == Split)
          v.turn = v.policy >= 3 ? (v.turn + v.policy - 2) % 10
                                 : int(moves[i].dir == v.dir);
      } else if (state[i] == 3) {
        v.blocked++;
        v.phase = 1000;
      }
      if (v.q[0].count)
        v.active++;
    }
  for (int i : live)
    if (state[i] == 2 && moves[i].to < L && !b[moves[i].to].machine())
      push(moves[i]);
  for (int i : live) {
    auto &v = b[i];
    if (!v.machine())
      continue;
    for (int p = 4; p < 4 + v.channels(); p++)
      if (v.q[p].item) {
        int d = v.ports[p] / 2, src = v.pos(i, p);
        auto m = accept(src, nextCell(src, d), d, v.q[p].item, 0);
        if (m.to >= 0 &&
            (m.to >= L || b[m.to].machine() ||
             b[m.to].q[0].count < (b[m.to].kind == Buffer ? bufferCap() : 1))) {
          push(m);
          v.q[p].pop();
          v.moved++;
        } else
          v.blocked++;
      }
  }
  for (int j = 0; j < 5; j++) {
    auto &d = docks[j];
    if (!d.built || !d.stock)
      continue;
    for (int p = 0; p < 2 && d.stock; p++) {
      int dest = cell(0, rows[j] + p);
      auto m = accept(dest, dest, 0, d.raw, 0);
      if (m.to >= 0 && m.to < L &&
          (b[m.to].machine() ||
           b[m.to].q[0].count < (b[m.to].kind == Buffer ? bufferCap() : 1))) {
        push(m);
        d.stock--;
      }
    }
  }
}
struct Project {
  Factory draft;
  vector<Factory> undo;
  Money original = 0;
  bool open = false;
  int serial = 0;
  void begin(const Factory &f) {
    draft = f;
    original = f.cash;
    serial = 0;
    undo.clear();
    open = true;
    for (int i : draft.live)
      draft.b[i].origin = 1;
  }
  void remember() {
    if (undo.size() >= 48)
      undo.erase(undo.begin());
    undo.push_back(draft);
  }
  void revert() {
    if (!undo.empty()) {
      draft = std::move(undo.back());
      undo.pop_back();
    }
  }
  void close() {
    open = false;
    undo.clear();
  }
  bool commit(Factory &f) {
    if (!open || draft.available() < std::min<Money>(0, f.available()) ||
        draft.cash != f.cash - (draft.today.capital - f.today.capital))
      return false;
    f = draft;
    close();
    return true;
  }
  void charge(Money cost) {
    draft.cash -= cost;
    draft.today.capital += cost;
  }
  void reprice() {
    int free = 50;
    vector<int> placed;
    for (int i : draft.live)
      if (draft.b[i].kind == Belt) {
        auto &v = draft.b[i];
        if (v.origin) {
          if (!v.paid)
            free--;
        } else
          placed.push_back(i);
      }
    std::sort(placed.begin(), placed.end(), [&](int a, int b) {
      return draft.b[a].serial < draft.b[b].serial;
    });
    for (int i : placed) {
      auto &v = draft.b[i];
      Money actual = free-- > 0 ? 0 : draft.price(Belt);
      charge(actual - v.paid);
      v.paid = actual;
    }
  }
  int selected(int i) const {
    if (i < 0)
      return -1;
    for (int p : {N, 0, 2 * N})
      if (draft.b[i + p].kind)
        return i + p;
    return draft.owner[i];
  }
  string erase(int i) {
    int id = selected(i);
    if (id < 0)
      return "Клетка свободна";
    auto &v = draft.b[id];
    vector<int> list;
    if (v.span < 0)
      list.push_back(id);
    else
      for (int t : draft.live)
        if (draft.b[t].span == v.span)
          list.push_back(t);
    for (int j : list)
      if (draft.b[j].occupied()) {
        for (auto q : draft.b[j].q)
          if (q.count)
            return products[q.item].name + " x " + to_string(q.count) +
                   ". Сначала освободите участок";
        return "Дождитесь завершения цикла";
      }
    for (int j : list) {
      auto &z = draft.b[j];
      charge(-z.paid * (z.origin ? 7 : 10) / 10);
      z = Node{};
    }
    draft.rebuild();
    reprice();
    return "";
  }
  string place(int i, int kind, int dir, int end = -1) {
    if (i < 0 || i >= N)
      return "За пределами поля";
    if (kind == Remove)
      return erase(i);
    if (kind < 1 || kind > Tunnel || !draft.has(need[kind]))
      return "Нужна технология";
    if (draft.owner[i] >= 0)
      return "Клетка занята";
    if (kind == Bridge || kind == Tunnel) {
      if (end < 0 || end >= N || end == i ||
          (i % W != end % W && i / W != end / W))
        return "Выберите конец по прямой";
      dir = i / W == end / W ? (i < end ? 0 : 2) : (i < end ? 1 : 3);
      int len = std::abs(i % W - end % W) + std::abs(i / W - end / W);
      if (len < 2 || (kind == Tunnel && len > (draft.has(log_long) ? 9 : 6)))
        return "Недопустимая длина";
      vector<int> path{i};
      for (int a = nextCell(i, dir); a != end; a = nextCell(a, dir)) {
        int level = kind == Bridge ? N : 2 * N;
        if (draft.b[a + level].kind ||
            (draft.owner[a] >= 0 &&
             ((kind == Bridge && draft.b[draft.owner[a]].machine()) ||
              draft.b[draft.owner[a]].span >= 0 ||
              draft.b[a + 3 * N - level].kind)))
          return "Пересечение заблокировано";
        path.push_back(a + level);
      }
      path.push_back(end);
      for (int k : {i, end})
        if (selected(k) >= 0)
          return "Переход занят";
      for (int j = 0; j <= len; j++) {
        auto &v = draft.b[path[j]];
        v = Node{};
        v.kind = kind;
        v.dir = dir;
        v.span = i;
        v.link = j == len ? -1 : path[j + 1];
        v.paid = draft.price(kind);
        charge(v.paid);
      }
    } else {
      if (i % W == W - 1 && kind <= Multi)
        return "Справа нет места";
      if (kind <= Multi && i / W == H - 1)
        return "Снизу нет места";
      for (int p : {0, 1, W, W + 1}) {
        if (p && kind > Multi)
          break;
        int a = i + p;
        if (draft.owner[a] >= 0 ||
            (draft.b[a + N].kind && (kind <= Multi || draft.b[a + 2 * N].kind)))
          return "Не помещается";
      }
      auto &v = draft.b[i];
      v = Node{};
      v.serial = ++serial;
      v.kind = kind;
      if (kind == Assembly2)
        std::swap(v.ports[1], v.ports[2]);
      while (dir-- > 0)
        v.rotate();
      v.paid = kind == Belt && draft.freeBelts() > 0 ? 0 : draft.price(kind);
      charge(v.paid);
      if (kind == Filter)
        v.mask = 1ULL << 8;
    }
    draft.rebuild();
    reprice();
    return "";
  }
};
