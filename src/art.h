#pragma once
#include "font.h"
#include "game.h"
#include <cmath>
#include <cstdint>
using Color = uint32_t;
constexpr int X = 1280, Y = 720;
// Рабочая поверхность процедурных спрайтов. Используется в потоке отрисовки.
inline Color pixels[X * Y];
// Интерфейс Godot получает один пакет прямоугольников и глифов за кадр.
// Без приёмника тот же набор примитивов рисуется программно для сверки SDL.
struct DrawBatch {
  vector<int32_t> data;
  bool record = true;
  int scale = 1, textWidth = 0;
  void add(int x, int y, int w, int h, Color c, int alpha, int glyphId = -1) {
    if (record)
      data.insert(data.end(), {x, y, w, h, int(c), alpha, glyphId});
  }
};
inline thread_local DrawBatch *batch = nullptr;
struct DrawScope {
  DrawBatch *prior = batch;
  explicit DrawScope(DrawBatch &next) { batch = &next; }
  ~DrawScope() { batch = prior; }
};
constexpr Color ink = 0x291e1a, cream = 0xffebbd, gold = 0xffbd54,
                green = 0xb9db80, cyan = 0x96dddc;
Color mix(Color a, Color b, int f) {
  Color c = 0;
  for (int s : {0, 8, 16})
    c |= ((((a >> s) & 255) * (255 - f) + ((b >> s) & 255) * f) / 255) << s;
  return c;
}
void box(int x, int y, int w, int h, Color c) {
  if (w <= 0 || h <= 0)
    return;
  if (batch)
    return batch->add(x,y,w,h,c,255);
  for (int j = std::max(y, 0); j < std::min(y + h, Y); j++)
    std::fill(pixels + j * X + std::clamp(x, 0, X),
              pixels + j * X + std::clamp(x + w, 0, X), c);
}
void line(int x, int y, int u, int v, Color c, int w = 1) {
  if (x == u || y == v)
    return box(std::min(x,u), std::min(y,v), abs(x-u)+w, abs(y-v)+w, c);
  int n = std::max({1, abs(x - u), abs(y - v)});
  for (int i = 0; i <= n; i++)
    box(x + (u - x) * i / n, y + (v - y) * i / n, w, w, c);
}
void disk(int x, int y, int r, Color c) {
  for (int j = -r; j <= r; j++) {
    int t = std::sqrt(r * r - j * j);
    box(x - t, y + j, t * 2 + 1, 1, c);
  }
}
int label(int x, int y, string s, Color c = cream, bool draw = true) {
  int a = x;
  for (size_t i = 0; i < s.size(); i++) {
    unsigned k = (unsigned char)s[i];
    if (k >= 224 && i + 2 < s.size()) {
      unsigned c2 = s[i + 1] & 63, c3 = s[i + 2] & 63;
      i += 2;
      k = ((k & 15) * 4096 + c2 * 64 + c3) == 8594 ? '>' : '-';
    } else if (k >= 192 && i + 1 < s.size()) {
      k = (k & 31) * 64 + (s[++i] & 63);
      k = k == 215 ? 'x' : k == 1025 ? 192 : k == 1105 ? 193 : k - 1040 + 128;
    }
    auto p = glyph[k < 194 ? k : 63];
    if (draw && batch) {
      int scale = batch->scale;
      // big() в 0.3 масштабирует область шириной width(s), включая последний глиф.
      int visible = batch->textWidth ? std::min(18, batch->textWidth - (x - a)) : 18;
      if (k != 32 && visible > 0)
        batch->add(a + (x-a)*scale, y, visible*scale, 20*scale, c, 255, k < 194 ? k : 63);
    } else if (draw)
      for (int j = 0; j < 360; j++) {
        int u = x + j % 18, v = y + j / 18;
        if (p[j + 1] && u >= 0 && u < X && v >= 0 && v < Y) {
          auto &q = pixels[v * X + u];
          q = mix(q, c, p[j + 1]);
        }
      }
    x += p[0];
  }
  return x - a;
}
void center(int x, int y, string s, Color c = cream) {
  label(x - label(0, 0, s, c, false) / 2, y, s, c);
}
void plate(int x, int y, int w, int h, Color c = 0x42362c,
           Color rim = 0x947a58) {
  box(x - 1, y - 1, w + 2, h + 3, ink);
  box(x, y, w, h, rim);
  box(x + 1, y + 1, w - 2, h - 2, c);
  box(x + 2, y + 2, w - 4, 1, mix(c, cream, 35));
}
void arrow(int x, int y, int d, Color c) {
  for (int j : {-1, 1})
    line(x + dx[d] * 4, y + dy[d] * 4, x - dx[d] * 2 + dy[d] * j * 4,
         y - dy[d] * 2 + dx[d] * j * 4, c, 2);
}
constexpr Color paper = 0xe6d4af, muted = 0xb9a78d, orange = 0xf49b44,
                red = 0xff876a, coal = 0x26231f;
void tint(int x, int y, int w, int h, Color c, int a) {
  if (batch)
    return batch->add(x,y,w,h,c,a);
  for (int j = std::max(0, y); j < std::min(Y, y + h); j++)
    for (int i = std::max(0, x); i < std::min(X, x + w); i++)
      pixels[j * X + i] = mix(pixels[j * X + i], c, a);
}
int width(const string &s) { return label(0, 0, s, 0, false); }
void popchar(string &s) {
  while (!s.empty()) {
    unsigned char c = s.back();
    s.pop_back();
    if (c >= 192 || c < 128)
      break;
  }
}
string fit(string s, int w) {
  if (width(s) <= w)
    return s;
  while (!s.empty() && width(s) + width("..") > w)
    popchar(s);
  return s + "..";
}
void right(int x, int y, string s, Color c = cream) {
  label(x - width(s), y, s, c);
}
void frame(int x, int y, int w, int h, Color c, int t = 1) {
  box(x, y, w, t, c);
  box(x, y + h - t, w, t, c);
  box(x, y, t, h, c);
  box(x + w - t, y, t, h, c);
}
void progress(int x, int y, int w, double a, Color c = orange, int ht = 5) {
  box(x, y, w, ht, 0x191714);
  box(x, y, int(w * std::clamp(a, 0., 1.)), ht, c);
}
int wrap(int x, int y, int w, string s, Color c = cream, int gap = 22) {
  string row;
  while (!s.empty()) {
    auto i = s.find(' ');
    string word = s.substr(0, i);
    s = i == string::npos ? "" : s.substr(i + 1);
    if (!row.empty() && width(row + " " + word) > w) {
      label(x, y, row, c);
      y += gap;
      row = "";
    }
    row += (row.empty() ? "" : " ") + word;
  }
  if (!row.empty()) {
    label(x, y, fit(row, w), c);
    y += gap;
  }
  return y;
}
void big(int x, int y, string s, Color c = cream, int scale = 2) {
  int w = width(s);
  if (x < 0 || x + w * scale >= X || y < 0 || y + 20 * scale >= Y)
    return;
  if (batch) {
    batch->scale = scale;
    batch->textWidth = w;
    label(x, y, s, c);
    batch->scale = 1;
    batch->textWidth = 0;
    return;
  }
  label(x, y, s, c);
  for (int j = 19; j >= 0; j--)
    for (int i = w - 1; i >= 0; i--)
      box(x + i * scale, y + j * scale, scale, scale,
          pixels[(y + j) * X + x + i]);
}
void screw(int x, int y) {
  disk(x, y, 3, ink);
  disk(x, y - 1, 2, 0xa18b69);
  line(x - 1, y, x + 1, y - 2, ink);
}
void panelBox(int x, int y, int w, int h, Color c = 0x312c26) {
  box(x + 5, y + 6, w, h, 0x201c19);
  plate(x, y, w, h, c, 0xb2946c);
  frame(x + 4, y + 4, w - 8, h - 8, 0x61513f);
  for (int i : {x + 10, x + w - 11})
    for (int j : {y + 10, y + h - 11})
      screw(i, j);
}
void hazard(int x, int y, int w) {
  box(x, y, w, 6, 0x2b2823);
  for (int a = 4; a < w - 6; a += 12)
    line(x + a, y + 4, x + a + 4, y, 0xe4ac4e, 2);
}
void part(int x, int y, int k) {
  Color c[] = {0,        0x99827b, 0xd58455, 0x403f42, 0xa6a7a5, 0xe6d7b4,
               0xb5704e, 0x829790, 0xc1b8a7, 0xd77942, 0xc5c5b7, 0x86c8bc,
               0xc6d4ce, 0x828884, 0xadb5ac, 0xe69865, 0xe49044, 0xc4bba0,
               0xbabfae, 0x9acaad, 0x7d939a, 0xc09149, 0x91a3a6, 0x9aaab0,
               0xb48755, 0x669383, 0xb37855, 0x8892a4, 0x688984, 0x60757b,
               0x57976d, 0x8e829b, 0xb1a093};
  if (!k)
    return;
  if (k == 16 || k == 17 || k == 23 || k == 24 || k == 32) {
    disk(x, y, 8, ink);
    disk(x, y, 6, c[k]);
    disk(x, y, 3, ink);
    box(x - 3, y - 5, 5, 1, cream);
    return;
  }
  if (k < 8) {
    disk(x, y, 8, ink);
    disk(x - 2, y - 2, 5, c[k]);
    disk(x + 3, y + 1, 4, mix(c[k], ink, 60));
    box(x - 4, y - 5, 4, 2, mix(c[k], cream, 110));
    return;
  }
  box(x - 9, y - 6, 18, 13, ink);
  box(x - 7, y - 4, 14, 9, c[k]);
  box(x - 6, y - 4, 11, 2, mix(c[k], cream, 130));
  box(x - 6, y + 2, 13, 3, mix(c[k], ink, 90));
  if (k >= 25) {
    box(x - 2, y - 5, 3, 10, 0x55452d);
    box(x - 6, y, 12, 2, cream);
  }
}
constexpr int GX = 112, GY = 150, TW = 44, TH = 36;
int gx(int i) { return GX + i % W * TW; }
int gy(int i) { return GY + i % N / W * TH; }
void workshop(int tick, bool grid) {
  static vector<Color> cache;
  if (cache.empty()) {
    box(0, 0, X, Y, 0x645346);
    for (int y = 0; y < Y; y += 10)
      for (int x = -(y % 20 ? 12 : 0); x < X; x += 24)
        box(x, y, 23, 9, mix(0x865342, ink, ((x + 120) * 3 + y) % 78));
    for (int x = 0; x < X; x += 160) {
      plate(x + 8, 40, 142, 72, 0x413b32, 0x201b18);
      for (int a = 0; a < 6; a++)
        for (int b = 0; b < 3; b++) {
          int u = x + 12 + a * 22, r = 46 + b * 20;
          box(u, r, 20, 18,
              mix(0xb6bbb4, 0xffdc90, b * 76 + (x / 16 + a * 5) % 37));
          box(u + 1, r + 1, 18, 1, cream);
          line(u + 3, r + 13, u + 12, r + 3, 0xe3cdab);
        }
      box(x, 0, 9, 152, 0x3c3934);
      box(x + 1, 0, 2, 148, 0x898273);
      box(x + 12, 111, 135, 4, 0x403530);
    }
    for (int y : {118, 130}) {
      box(0, y, X, 10, ink);
      box(0, y + 1, X, 6, 0x786952);
      box(0, y + 2, X, 2, 0xb29973);
      for (int x = 10; x < X; x += 76)
        plate(x, y - 2, 6, 12, 0x585348, ink);
    }
    for (int x = 1; x < X; x += 90) {
      box(x, 145, 86, 444, 0x423e37);
      for (int j = 0; j < 20; j++)
        box(x + j * 4, 145, 2, 444, 0x504b3f);
    }
    box(GX - 9, GY - 6, 1074, 450, 0x292620);
    for (int i = 0; i < N; i++) {
      int x = gx(i), y = gy(i);
      unsigned r = i * 314159265u + 91233;
      Color c = mix(0xb69b77, 0x4f4b42, 61 + (r >> 25) % 34);
      box(x, y, TW, TH, c);
      box(x, y, TW, 1, mix(c, ink, 55));
      box(x, y, 1, TH, mix(c, ink, 60));
      box(x + 1, y + 1, TW - 2, 1, mix(c, cream, 40));
      if (i % 13 == 3) {
        line(x + 13, y + 1, x + 20, y + 8, 0x726251);
        line(x + 20, y + 8, x + 17, y + 15, 0x726251);
        line(x + 17, y + 15, x + 29, y + 26, 0x766856);
      }
      for (int j = 0; j < 86; j++) {
        r = r * 1664525u + 1013904223u;
        box(x + int(r % 42), y + (r >> 16) % 36, 2, 1,
            mix(c, (r & 4) ? cream : ink, r % 37));
      }
    }
    for (int i = 0; i < 5; i++) {
      int x = GX + 96 + i * 205;
      for (int j = 0; j < 130; j++)
        tint(x - j / 2, GY + j, 82, 1, 0xffcd74, (130 - j) / 3);
    }
    for (int y : {GY, GY + TH * 12 - 3})
      for (int x = GX + 8; x < X - GX - 12; x += 32)
        box(x, y, 23, 3, 0xdbb461);
    for (int x : {GX - 8, X - GX + 2})
      for (int y = GY; y < 580; y += 14)
        line(x, y + 5, x + 4, y, 0xd8a350, 3);
    box(0, 588, X, 132, 0x514b41);
    for (int x = 0; x < X; x += 40) {
      plate(x, 590, 39, 48, 0x62584a, ink);
      for (int j = 0; j < 5; j++)
        box(x + 4 + j * 7, 596, 4, 32, 0x2f2c27);
    }
    for (int x = 150; x < 1200; x += 245) {
      line(x, 40, x, 86, ink, 3);
      plate(x - 7, 83, 16, 13, 0x635540);
      for (int j = 0; j < 9; j++)
        box(x - j * 3, 92 + j, 6 * j + 3, 1, 0x3a3129);
      box(x - 21, 101, 44, 4, 0xffda86);
    }
    cache.assign(pixels, pixels + X * Y);
  }
  std::copy(cache.begin(), cache.end(), pixels);
  int shade = int(32 + 31 * cos(6.283185 * tick / DAY));
  tint(0, 61, X, 530, 0x182338, shade);
  if (grid)
    for (int i = 0; i < N; i++)
      frame(gx(i), gy(i), TW, TH, 0x665542);
}
void machineSprite(int x, int y, const Node &v, int tick, bool ghost = false) {
  bool on = v.ch[0].run || v.ch[1].run;
  int k = v.base();
  Color c = ghost          ? 0x4f898d
            : k == Furnace ? 0x954a2f
            : k == Press   ? 0x657454
            : k == Lathe   ? 0x536e6c
            : k == Combo   ? 0x84604b
                           : 0x9b713b;
  tint(x + 8, y + 9, 86, 68, ink, 110);
  plate(x + 3, y + 7, 82, 61, 0x51473c, ink);
  plate(x + 6, y + 3, 76, 57, c, ink);
  box(x + 8, y + 5, 72, 9, mix(c, cream, 72));
  for (int a : {x + 10, x + 72}) {
    box(a, y + 14, 6, 42, mix(c, ink, 115));
    box(a, y + 14, 2, 42, mix(c, cream, 105));
    screw(a + 2, y + 20);
    screw(a + 2, y + 50);
  }
  if (k == Furnace || k == Combo) {
    for (int i = 0; i < (k == Combo ? 2 : 1); i++) {
      int u = x + 57 - i * 33;
      plate(u, y - 12, 13, 27, 0x574b42, ink);
      box(u + 2, y - 11, 3, 24, 0x93806a);
      plate(u - 2, y - 13, 17, 5, 0x453e33, ink);
      plate(u - 1, y, 15, 4, 0x41372d);
    }
    for (int a = 0; a < 4; a++)
      box(x + 20, y + 6 + a * 3, 24, 2, ink);
    plate(x + 20, y + 19, 48, 36, 0x483a30, ink);
    box(x + 24, y + 22, 40, 29, 0x231e1a);
    if (on) {
      box(x + 25, y + 24, 38, 25, 0xa53517);
      for (int a = 0; a < 9; a++) {
        int h = 7 + (a * 13 + tick / 2) % 15;
        box(x + 26 + a * 4, y + 48 - h, 4, h, 0xee7127);
        box(x + 26 + a * 4, y + 49 - h / 2, 4, h / 2, 0xffdb65);
      }
      tint(x + 13, y + 12, 62, 47, 0xff701d, 26);
    }
    for (int a = 0; a < 4; a++)
      box(x + 26, y + 25 + a * 6, 36, 2, 0x60351f);
  } else if (k == Press) {
    box(x + 21, y + 13, 46, 41, ink);
    plate(x + 34, y + 13, 20, 18, 0xaba591);
    int yy = y + 23 + (on ? int(6 + 6 * sin(tick * .12)) : 0);
    plate(x + 24, yy, 40, 10, 0xae7a31);
    hazard(x + 25, yy + 2, 38);
    plate(x + 21, y + 47, 46, 8, 0x878477, ink);
  } else if (k == Lathe) {
    plate(x + 15, y + 22, 58, 27, 0x263531, ink);
    for (int a = 0; a < 4; a++)
      box(x + 17, y + 27 + a * 5, 54, 2, 0x9b9883);
    plate(x + 19, y + 18, 15, 26, c);
    plate(x + 44 + (on ? tick / 2 % 13 : 0), y + 25, 12, 21, 0xc3924f);
    disk(x + 32, y + 48, 7, ink);
    disk(x + 32, y + 48, 4, cream);
  } else {
    for (int j : {30, 57}) {
      disk(x + j, y + 32, 15, ink);
      disk(x + j, y + 32, 12, 0x83775e);
      for (int a = 0; a < 4; a++) {
        double t = a * 1.57 + (on ? tick * .09 : 0);
        line(x + j, y + 32, x + j + int(10 * cos(t)), y + 32 + int(10 * sin(t)),
             0xccc1a1, 3);
      }
      disk(x + j, y + 32, 4, ink);
    }
  }
  hazard(x + 18, y + 59, 52);
  disk(x + 76, y + 8, 4, ink);
  disk(x + 76, y + 8, 3, v.mode ? (on ? green : gold) : red);
  if (v.channels() == 2) {
    box(x + 19, y + 3, 17, 11, ink);
    for (int j : {23, 29})
      box(x + j, y + 5, 3, 7, cyan);
  }
  for (int p = 0; p < 4 + v.channels(); p++) {
    if (p < 4 && p >= v.per() * v.channels())
      continue;
    int z = v.ports[p], d = z / 2, u = x + px[z] * 44 + 22 + dx[d] * 19,
        r = y + py[z] * 36 + 18 + dy[d] * 15;
    box(u - 6, r - 6, 13, 13, ink);
    arrow(u, r, p < 4 ? (d + 2) % 4 : d, p < 4 ? green : gold);
  }
  for (int j = 0; j < v.channels(); j++) {
    auto &ch = v.ch[j];
    if (ch.run)
      progress(x + 20, y + 58 + j * 5, 47, 1. - double(ch.left) / ch.total,
               green, 4);
  }
}
void lane(int i, const Node &v, int /*tick*/, bool ghost = false) {
  int x = gx(i) + 22, y = gy(i) + 18, d = v.dir;
  Color c = ghost              ? 0x387e82
            : v.kind == Tunnel ? 0x514b44
            : v.kind == Bridge ? 0x486367
                               : 0x393834;
  if (i >= 2 * N) {
    for (int j = -16; j <= 16; j += 8)
      box(x + dx[d] * j - 2, y + dy[d] * j - 2, 5, 5, 0xabdbcf);
    if (!ghost)
      return;
  }
  int w = d % 2 ? 26 : 44, h = d % 2 ? 36 : 24;
  box(x - w / 2 + 2, y - h / 2 + 3, w, h, 0x514437);
  box(x - w / 2, y - h / 2, w, h, ink);
  box(x - w / 2 + 1, y - h / 2 + 1, w - 2, h - 2, c);
  for (int j = -16; j <= 16; j += 8) {
    int u = x + dx[d] * j, r = y + dy[d] * j;
    box(u - (d % 2 ? 9 : 2), r - (d % 2 ? 2 : 9), d % 2 ? 18 : 3,
        d % 2 ? 3 : 18, 0x706959);
    box(u - (d % 2 ? 9 : 2), r - (d % 2 ? 2 : 9), d % 2 ? 18 : 1,
        d % 2 ? 1 : 18, 0x978977);
  }
  for (int a : {-1, 1})
    box(x - w / 2 + (d % 2 ? 12 + a * 10 : 0),
        y - h / 2 + (d % 2 ? 0 : 11 + a * 10), d % 2 ? 2 : 44, d % 2 ? 36 : 2,
        ghost ? cyan : 0xaa8655);
  if (v.kind != Belt) {
    plate(x - 16, y - 14, 32, 28,
          v.kind == Buffer   ? 0x967144
          : v.kind >= Bridge ? 0x3c6662
                             : 0x6d6a48,
          ink);
    if (v.kind == Buffer) {
      center(x, y - 11, to_string(v.q[0].count));
      hazard(x - 12, y + 7, 24);
      return;
    }
    if (v.kind == Merge)
      arrow(x + dy[d] * 9, y - dx[d] * 9, (d + 1) % 4, green);
    if (v.kind == Split || v.kind == Filter)
      arrow(x - dy[d] * 9, y + dx[d] * 9, (d + 1) % 4,
            v.kind == Filter ? cyan : gold);
  }
  arrow(x, y, d, cream);
  if (v.q[0].item) {
    int t = v.phase * 36 / 1000 - 18;
    part(x + t * dx[t < 0 ? v.from : d], y + t * dy[t < 0 ? v.from : d],
         v.q[0].item);
  }
}
void bay(int j, const Dock &v, bool hover) {
  int x = j < 5 ? 12 : 1176, y = GY + rows[j % 5] * 36 + 1;
  plate(x, y, 92, 69, 0x50493d, 0x221f1c);
  frame(x + 4, y + 3, 84, 63, hover ? gold : 0x7d725b, 2);
  box(x + 9, y + 8, 74, 49, ink);
  if (v.on) {
    int a = x + 46;
    for (int u = -30; u <= 30; u += 10)
      box(a + u, y + 13, 3, 41, 0x514a40);
    for (int u : {x + 11, x + 76}) {
      box(u, y + 9, 5, 47, 0xe3aa49);
      for (int h = 8; h < 50; h += 9)
        line(u, y + h + 5, u + 4, y + h, ink, 2);
    }
    if (v.truck) {
      plate(x + 19, y + 13, 54, 39, 0x5c6356, 0x9d8b6a);
      box(x + 21, y + 18, 50, 31, 0x302b25);
      for (int p = 0; p < 6; p++) {
        int u = x + 24 + p % 3 * 15, r = y + 23 + (p / 3) * 13;
        plate(u, r, 14, 11, 0xa37e50, ink);
        box(u + 6, r, 2, 11, cream);
      }
    } else
      for (int p = 0; p < std::min(6, (v.stock + 9) / 10); p++)
        part(x + 27 + p % 3 * 19, y + 29 + p / 3 * 15,
             j >= 5 ? v.cargo[std::min(p, v.stock - 1)] : v.raw);
    progress(x + 9, y + 58, 74, v.stock / double(balance::dockLimit), j < 5 ? green : gold);
  } else {
    for (int r = 10; r < 55; r += 6)
      box(x + 11, y + r, 70, 4, v.built ? 0x776a57 : 0x5c5548);
    center(x + 46, y + 22, v.built ? "ВЫКЛ" : "+ ", v.built ? gold : muted);
  }
  box(x + 24, y + 1, 44, 19, ink);
  center(x + 46, y, pad(j % 5 + 1), v.on ? cream : muted);
  disk(x + 76, y + 8, 4, v.on ? green : 0x653f33);
  if (v.on) {
    for (int y0 : {18, 54}) {
      int u = j < 5 ? x + 88 : x + 3;
      box(u - 5, y + y0 - 6, 12, 12, ink);
      arrow(u, y + y0, 0, j < 5 ? green : gold);
    }
  }
}
