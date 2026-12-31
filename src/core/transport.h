#pragma once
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
          if (d.on && d.stock + d.qty < balance::dockLimit && src / W >= rows[j - 5] &&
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
