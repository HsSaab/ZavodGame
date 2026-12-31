#pragma once
#include "types.h"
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
    docks[0].stock = balance::start_ore;
    today.opening = cash;
    rebuild();
  }
  bool has(int k) const { return k < 0 || known[k]; }
  int cap() const { return balance::machineCap + has(prod_buf1) + has(prod_buf2); }
  int bufferCap() const {
    return has(log_buffermax) ? balance::bufferMax : has(log_bufferplus) ? balance::bufferPlus : balance::buffer;
  }
  int dockLimit() const {
    return 1 + has(infra_dock2) + has(infra_dock3) + has(infra_dock4) +
           has(infra_dock5);
  }
  int pauseLen() const {
    return (has(infra_supply4) ? balance::supplyDelay4 : has(infra_supply2) ? balance::supplyDelay2 : balance::supplyDelay) * 20;
  }
  int powerCap() const { return balance::start_kw + balance::gridStep * powerSteps; }
  Money powerCost() const {
    return Money(balance::gridBaseCost + balance::gridCostStep * powerSteps) * (has(infra_powercost) ? balance::powerRate : 100);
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
    int n = balance::start_belts;
    for (int i : live)
      n -= b[i].kind == Belt && !b[i].paid;
    return std::max(0, n);
  }
  Money price(int k) const {
    int rate = 100;
    if (k <= Multi)
      rate = has(infra_unify) ? balance::unifyRate : has(infra_mount) ? balance::mountRate : 100;
    if ((k == Belt && has(log_standard)) || (k >= Bridge && has(log_crosscost)))
      rate = balance::routeRate;
    if (k >= Split && k <= Filter && has(log_junction))
      rate = balance::junctionRate;
    return basePrice[k] * rate;
  }
  int slots() const { return 1 + has(infra_decentral); }
  int science() const {
    return has(infra_central)     ? balance::central
           : has(infra_decentral) ? balance::decentral
           : has(infra_science4)  ? balance::science4
           : has(infra_science3)  ? balance::science3
           : has(infra_science2)  ? balance::science2
                                  : 100;
  }
  int duration(int k) const {
    return k == GO ? gates[std::min(tier, 4)][1] * 1200 : studies[k].time;
  }
  Money tuition(int k) const {
    return Money(k == GO ? gates[std::min(tier, 4)][0] : studies[k].price) *
           (has(infra_labcost) ? balance::labRate : 100);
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
    auto v = jobs[j].price * balance::researchRefundPercent / 100;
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
    for (int r = 1; r <= recipeCount; r++)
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
          if (d.raw != q.item || d.stock + d.truck >= balance::dockLimit)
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
    return (100 + n * balance::cycleBonus) * (v.mode == 2 ? balance::boostPct : 100) / 100;
  }
  int beltPct() const {
    return 100 + balance::rollers * has(log_rollers) + balance::drive * has(log_drive) +
           balance::speed * has(log_speed) + balance::main * has(log_main);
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
                             : count == 1      ? balance::dualSingle
                                               : balance::dualBoth);
    if (v.mode == 2)
      p *= has(prod_overdrive) ? balance::efficientBoost : balance::boostPower;
    if (v.base() == Furnace && has(prod_energy))
      p *= balance::furnacePower;
    return int(std::round(p *
                          (has(infra_save3)   ? balance::savePower3
                           : has(infra_save2) ? balance::savePower2
                           : has(infra_save1) ? balance::savePower1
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
  static int freight(int units) {
    return units ? balance::tripBase + balance::tripUnit * units : 0;
  }
  static int orderPrice(int raw, int count = balance::truckLimit) {
    return products[raw].price * count + freight(count);
  }
  int amount(int id, int k, int n) const {
    auto &d = docks[id];
    return std::max(0, std::min({n, balance::truckLimit, d.count(k)}));
  }
  Money saleValue(int id, int k, int n) const {
    auto &d = docks[id];
    Money sum = 0;
    int q = 0;
    for (int j = 0; j < d.stock && q < std::min(n, balance::truckLimit); j++)
      if (!k || d.cargo[j] == k) {
        sum += products[d.cargo[j]].price;
        q++;
      }
    return q ? (sum - freight(q)) * 100 : 0;
  }
  bool sell(int id, int k = 0, int n = balance::truckLimit, bool manual = false) {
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
    d.timer = balance::transferTicks;
    return true;
  }
  bool order(int id, int n) {
    auto &d = docks[id];
    if (!d.on || d.wait || d.truck || n < 1 || n > balance::truckLimit ||
        d.stock + n > balance::dockLimit)
      return false;
    Money total = Money(orderPrice(d.raw, n)) * 100, fee = Money(freight(n)) * 100;
    if (available() < total)
      return false;
    d.truck = n;
    d.timer = balance::transferTicks;
    cash -= total;
    today.raw += total - fee;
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
          d.timer = balance::transferTicks;
          if (i < 5)
            d.stock++;
          if (--d.truck == 0) {
            if (i >= 5) {
              Money fee = Money(freight(d.qty)) * 100;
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
          order(i, balance::truckLimit);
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
                (r <= 2 && has(mat_yield) && ch.bonus[r - 1] == balance::bonusEvery - 1);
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
        ch.bonus[r - 1] = (ch.bonus[r - 1] + 1) % balance::bonusEvery;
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
        energy += Money(watts(v)) * (v.mode == 2 ? balance::boostTariff : 1);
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
    today.electric = (energy + balance::energyDivisor / 2) / balance::energyDivisor;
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

#include "transport.h"
