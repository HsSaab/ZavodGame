// Одинаковая нагрузка на цикл симуляции из двух версий. Без вывода и диска внутри замера.
#include "game.h"
#include <chrono>
#include <iostream>

int main() {
  using Clock = std::chrono::steady_clock;
  for (int rows : {0, 5, 10}) {
    Factory initial;
    initial.issue = 0;
    for (int y = 0, count = 0; y < H && count < rows; ++y) {
      if (y == 5 || y == 6) continue;
      for (int x = 0; x < W; ++x) initial.b[cell(x, y)].kind = Belt;
      ++count;
    }
    initial.rebuild();
    array<double, 7> times;
    long long check = 0;
    for (int rep = -1; rep < 7; ++rep) {
      Factory f = initial;
      const auto begin = Clock::now();
      for (int i = 0; i < DAY; ++i) f.step();
      const auto end = Clock::now();
      if (!f.closed || f.tick != DAY) return 1;
      check += f.cash + f.docks[5].stock + f.today.electric;
      if (rep >= 0)
        times[rep] = std::chrono::duration<double, std::micro>(end - begin).count() / DAY;
    }
    std::sort(times.begin(), times.end());
    std::cout << "objects=" << initial.live.size() << " checksum=" << check
              << " us/tick=" << times[3] << '\n';
  }
}
