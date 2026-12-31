// Запуск через bake_art.py. layers.h создаётся во временной папке.
#include "layers.h"
#include <fstream>
#include <stdexcept>

namespace {
std::ofstream out;

// Два фона отделяют контактную тень от непрозрачных деталей 0.3.
void sprite(string name, int x, int y, int w, int h, auto draw) {
  std::fill_n(pixels, X * Y, 0);
  draw();
  vector<Color> black;
  for (int j = y; j < y + h; ++j)
    std::copy_n(&pixels[j * X + x], w, std::back_inserter(black));
  std::fill_n(pixels, X * Y, 0xffffff);
  draw();
  out << name << ' ' << w << ' ' << h << '\n';
  for (int i = 0; i < w * h; ++i) {
    Color white = pixels[(y + i / w) * X + x + i % w];
    Color a = 255 - ((white & 255) - (black[i] & 255));
    if (a != 0 && a != 255 && (a != 110 || black[i] != mix(0, ink, 110)))
      throw std::runtime_error("Неизвестный полупрозрачный слой " + name);
    Color rgb = a == 110 ? ink : black[i];
    for (int shift : {16, 8, 0})
      out.put(static_cast<char>((rgb >> shift) & 255));
    out.put(static_cast<char>(a));
  }
}
}

int main() {
  out.exceptions(std::ios::failbit | std::ios::badbit);
  out.open("sprites.rgba", std::ios::binary);
  sprite("workshop", 0, 0, X, Y, [] { workshop(0, false); });

  const int x = GX, y = GY;
  Node belt;
  belt.kind = Belt;
  sprite("belt", x, y + 6, 46, 27, [&] { lane(0, belt, 0); });
  sprite("ore", x - 9, y - 9, 18, 18, [&] { part(x, y, 1); });
  sprite("iron", x - 9, y - 9, 18, 18, [&] { part(x, y, 8); });

  Node furnace;
  furnace.kind = Furnace;
  sprite("furnace", x, y - 14, 96, 92, [&] { machineSprite(x, y, furnace, 0); });
  furnace.ch[0].run = 1;
  for (int frame = 0; frame < 15; ++frame)
    sprite("fire_" + pad(frame), x, y - 14, 96, 92,
           [&] { machineSprite(x, y, furnace, 2 * frame); });
  for (bool input : {true, false})
    sprite(input ? "inlet" : "outlet", x - 6, y - 6, 13, 13, [&] {
      box(x - 6, y - 6, 13, 13, ink);
      arrow(x, y, 0, input ? green : gold);
    });

  const int top = GY + rows[0] * TH + 1;
  Dock dock;
  sprite("dock_closed", 12 - 3, top - 1, 98, 72, [&] { bay(0, dock, false); });
  dock.on = dock.built = 1;
  sprite("dock_in", 12 - 3, top - 1, 98, 72, [&] { bay(0, dock, false); });
  sprite("dock_out", 1176 - 3, top - 1, 98, 72, [&] { bay(5, dock, false); });
  dock.truck = 1;
  sprite("truck", 12 + 18, top + 12, 56, 42, [&] { bay(0, dock, false); });
  out.close();
}
