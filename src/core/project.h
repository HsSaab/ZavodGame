#pragma once
#include "factory.h"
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
    int free = balance::start_belts;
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
      charge(-z.paid * (z.origin ? balance::refundPercent : 100) / 100);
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
      if (len < 2 || (kind == Tunnel && len > (draft.has(log_long) ? balance::longTunnel : balance::shortTunnel)))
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
