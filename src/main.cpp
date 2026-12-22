#include "art.h"
#include "game.h"
#include "platform.h"
#include <chrono>
#include <fstream>
#include <iostream>
using std::to_string;
Game g;
int mx, my, click, tool, dir, sel = -1, speed = 1, panel = 0, lastCell = -1;
bool held = false;
string tip;
const string names[] = {"Выбор", "Лента",    "Печь",   "Пресс",    "Сборщик",
                        "Наука", "Делитель", "Снести", "Поставка", "Отгрузка"};
const string items[] = {"Нет",  "Руда Fe",  "Руда Cu", "Железо",
                        "Медь", "Шестерни", "Провод",  "Двигатели"};
bool over(int x, int y, int w, int h) {
  return mx >= x && my >= y && mx < x + w && my < y + h;
}
bool button(int x, int y, int w, string s, bool active = false, int h = 32) {
  bool hot = over(x, y, w, h);
  plate(x, y, w, h,
        active ? 0x9b5828
        : hot  ? 0x65523b
               : 0x42362c,
        active || hot ? gold : 0x95805f);
  center(x + w / 2, y + h / 2 - 10, s, active ? gold : cream);
  if (hot && click == 1) {
    click = 0;
    return true;
  }
  return false;
}
void eventScreen() {
  for (auto &p : pixels)
    p = mix(p, ink, 150);
  plate(258, 126, 764, 465, 0xe3ce9f, 0x684d34);
  center(640, 150, "ЗАВОДСКОЙ ВЕСТНИК     /     26 ДЕКАБРЯ 1991", ink);
  box(295, 184, 690, 2, ink);
  center(640, 205, "Союз прекратил существование. Плановые поставки отменены.",
         ink);
  center(640, 234, "Кто возьмёт на себя следующую смену?", ink);
  string options[] = {"Собрать кооператив", "Принять аванс посредника",
                      "Заключить договор с городом"};
  string info[] = {"Светлый цех, ремонт, +10% к цене партии, +20 репутации.",
                   "Сразу 7 500 р., -25 репутации. Без ремонта цех ветшает.",
                   "Сразу 2 000 р. и ещё 10 кВт мощности. Репутация прежняя."};
  for (int i = 0; i < 3; i++) {
    if (button(330, 278 + i * 96, 620, options[i], false, 40)) {
      g.decide(i + 1);
      sel = -1;
      tip = "";
      panel = 4;
    }
    center(640, 328 + i * 96, info[i], ink);
  }
}
#include <cassert>
#include <cstring>
#include <filesystem>
#include <vector>
namespace fs = std::filesystem;
SDL_Window *win;
SDL_Renderer *renderer;
bool run = true, testing = false;
enum Screen { Play, Title, New, Slots, Settings, Credits, Pause, Confirm };
Screen screen = Title, back = Title;
struct Options {
  int size = 0, full = 0, sync = 0, scale = 0, hints = 1, grid = 0,
      sensitivity = 2, autoSave = 1, confirm = 1, volume[3] = {8, 6, 7},
      keys[5] = {44, 21, 74, 62, 66};
} opt;
int binding = -1, offset = 0, issue = 0, category = 0;
string company, pending;
bool deleting = false;
double zoom = 1, cx = 640, cy = 360;
std::vector<std::array<Block, N>> history;
void resetView() {
  cx = 640;
  cy = 360;
  zoom = 1;
}
void resetPlay() {
  screen = Play;
  speed = 1;
  sel = lastCell = -1;
  tool = panel = dir = 0;
  history.clear();
  resetView();
  tip.clear();
}
void apply() {
  SDL_SetWindowFullscreen(win, 0);
  SDL_SetWindowSize(win, 1280 + opt.size * 320, 720 + opt.size * 180);
  if (opt.full)
    SDL_SetWindowFullscreen(win, 4097);
  if (SDL_RenderSetVSync(renderer, opt.sync) && opt.sync) {
    opt.sync = 0;
    tip = "VSync недоступен";
  }
}
void settings() {
  std::ofstream("settings.dat", std::ios::binary)
      .write((char *)&opt, sizeof opt);
}
bool save(string id) {
  if (g.planning)
    return false;
  std::error_code ec;
  fs::create_directories("saves", ec);
  string file = "saves/" + id + ".sav";
  std::ofstream f(file + ".tmp", std::ios::binary);
  f.write("DP02", 4).write((char *)static_cast<State *>(&g), sizeof(State));
  f.close();
  if (f)
    fs::rename(file + ".tmp", file, ec);
  bool ok = f && !ec;
  tip = ok ? "Сохранено" : "Ошибка записи";
  return ok;
}
bool readSlot(string id, Game &target) {
  std::ifstream f("saves/" + id + ".sav", std::ios::binary);
  Game n;
  char sig[4];
  if (!f.read(sig, 4) || memcmp(sig, "DP02", 4) ||
      !f.read((char *)static_cast<State *>(&n), sizeof(State)))
    return false;
  if (!memchr(n.company, 0, sizeof n.company) || n.tick < 0 ||
      n.day != n.tick / DAY)
    return false;
  for (auto &v : n.b)
    if (unsigned(v.kind) > Dock || unsigned(v.item) > Motor ||
        unsigned(v.dir) > 3 || unsigned(v.recipe) > Copper ||
        unsigned(v.mode) > 2)
      return false;
  target = n;
  return true;
}
bool loadGame(string id) {
  if (!readSlot(id, g)) {
    tip = "Нет сохранения";
    return false;
  }
  resetPlay();
  issue = g.day;
  return true;
}
std::vector<string> slots;
void refresh() {
  slots.clear();
  offset = 0;
  std::error_code ec;
  for (auto &e : fs::directory_iterator("saves", ec))
    if (e.path().extension() == ".sav") {
      Game tmp;
      auto id = e.path().stem().string();
      if (readSlot(id, tmp))
        slots.push_back(id);
    }
  std::sort(slots.begin(), slots.end(), [](auto &a, auto &b) {
    return fs::last_write_time("saves/" + a + ".sav") >
           fs::last_write_time("saves/" + b + ".sav");
  });
}
void request(string id, bool del = false) {
  pending = id;
  deleting = del;
  if (opt.confirm && (del || fs::exists("saves/" + id + ".sav")))
    screen = Confirm;
  else {
    if (del)
      fs::remove("saves/" + id + ".sav");
    else
      save(id);
    refresh();
  }
}
void title() {
  static std::vector<Color> yard = []() {
    std::vector<Color> a(X * Y);
    char *base = SDL_GetBasePath();
    std::ifstream f(string(base ? base : "") + "assets/yard.rgb",
                    std::ios::binary);
    SDL_free(base);
    if (!f)
      f.open("assets/yard.rgb", std::ios::binary);
    for (auto &p : a) {
      unsigned char c[3];
      if (!f.read((char *)c, 3))
        break;
      p = c[0] * 65536 + c[1] * 256 + c[2];
    }
    return a;
  }();
  std::copy(yard.begin(), yard.end(), pixels);
  box(0, 0, 410, Y, 0x271f1c);
  box(399, 0, 3, Y, 0xb87c44);
  for (int i = 0; i < 6; i++)
    line(32, 47 + i * 6, 365, 47 + i * 6, 0x634737);
  label(53, 99, "DIRTY PROFIT", cream);
  for (int j = 19; j >= 0; j--)
    for (int i = 114; i >= 0; i--)
      box(53 + i * 3, 99 + j * 3, 3, 3, pixels[(99 + j) * X + 53 + i]);
  label(55, 169, "ЦЕХ N 7    /    ДЕКАБРЬ 1991", gold);
  box(1155, 660, 125, 60, ink);
  center(1217, 680, "Alpha 0.2", gold);
  if (screen != Title)
    return;
  string menu[] = {"Продолжить", "Новая игра", "Загрузить игру",
                   "Настройки",  "Авторы",     "Выход"};
  for (int i = 0; i < 6; i++) {
    int y = 232 + i * 59;
    if (!i && slots.empty()) {
      center(200, y + 11, menu[i], 0x927c68);
      continue;
    }
    if (button(48, y, 304, menu[i], i == 1, 45)) {
      back = Title;
      if (!i)
        loadGame(slots.front());
      if (i == 1) {
        company = "";
        screen = New;
        SDL_StartTextInput();
      }
      if (i == 2) {
        refresh();
        screen = Slots;
      }
      if (i == 3)
        screen = Settings;
      if (i == 4)
        screen = Credits;
      if (i == 5)
        run = false;
    }
  }
}
void closeScreen() {
  binding = -1;
  SDL_StopTextInput();
  if (screen == Settings)
    settings();
  if (screen == Confirm)
    screen = back == Play ? Play : Slots;
  else if (screen == Pause)
    screen = Play;
  else
    screen = back;
}
void dialogs() {
  if (screen == Title)
    return;
  plate(415, 76, 848, 570, 0x302721);
  if (button(1200, 92, 42, "X")) {
    closeScreen();
    return;
  }
  if (screen == New) {
    center(830, 146, "НОВОЕ ПРЕДПРИЯТИЕ", gold);
    center(830, 211, "Название завода");
    plate(600, 244, 460, 54, ink);
    center(830, 261, company.empty() ? "Цех N 7" : company + "_", cyan);
    if (button(600, 331, 460,
               opt.hints ? "Записки директора включены" : "Без подсказок"))
      opt.hints ^= 1;
    if (button(600, 418, 460, "Начать смену", true, 48)) {
      SDL_StopTextInput();
      settings();
      g = Game();
      if (!company.empty())
        std::strcpy(g.company, company.c_str());
      resetPlay();
      issue = 0;
      panel = 4;
    }
  } else if (screen == Credits) {
    center(830, 220, "DIRTY PROFIT    /    0.2", gold);
    center(830, 280, "HsSaab    /    ZavodGame");
    center(830, 320, "SDL2     +     DejaVu");
  } else if (screen == Pause) {
    center(830, 116, g.company, gold);
    if (button(600, 173, 460, "Вернуться в цех"))
      screen = Play;
    if (button(600, 230, 460, "Сохранить или загрузить")) {
      refresh();
      screen = Slots;
      back = Pause;
    }
    if (button(600, 287, 460, "Настройки")) {
      screen = Settings;
      back = Pause;
    }
    if (button(600, 344, 460, "Ремонт   /   1 200 р.") && g.cash >= 1200 &&
        g.care < 4) {
      g.cash -= 1200;
      g.care++;
      screen = Play;
    }
    if (button(600, 458, 460, "Главное меню без сохранения")) {
      refresh();
      screen = back = Title;
    }
  } else if (screen == Slots) {
    center(830, 105, "АРХИВ СМЕН", gold);
    if (back == Pause && button(460, 146, 340, "Новое сохранение")) {
      int i = 1;
      while (fs::exists("saves/manual" + to_string(i) + ".sav"))
        i++;
      request("manual" + to_string(i));
    }
    if (offset && button(954, 146, 96, "Назад"))
      offset -= 5;
    if (offset + 5 < int(slots.size()) && button(1060, 146, 122, "Дальше"))
      offset += 5;
    if (slots.empty())
      center(830, 340, "Нет сохранений");
    for (int i = offset; i < std::min(offset + 5, int(slots.size())); i++) {
      string id = slots[i];
      Game n;
      if (!readSlot(id, n))
        continue;
      int y = 206 + (i - offset) * 83;
      label(451, y,
            string(n.company) + "   /   " + n.date() + "   /   " +
                to_string(n.cash) + " р.   /   " +
                (n.path     ? "Адаптация"
                 : n.choice ? "Кризис"
                            : "Подъём"),
            gold);
      label(451, y + 31,
            id == "quick" ? "Быстрое"
            : id.starts_with("auto")
                ? "Авто " + id.substr(4)
                : "Ручное " + id.substr(6 < id.size() ? 6 : 0));
      if (button(709, y + 26, 140, "Загрузить")) {
        loadGame(id);
        return;
      }
      if (back == Pause && id.starts_with("manual") &&
          button(859, y + 26, 180, "Перезаписать")) {
        request(id);
        return;
      }
      if (button(1050, y + 26, 140, "Удалить")) {
        request(id, true);
        return;
      }
    }
  } else if (screen == Confirm) {
    center(830, 240,
           deleting ? "Удалить сохранение?" : "Перезаписать сохранение?", gold);
    if (button(610, 340, 205, "Да")) {
      if (deleting)
        fs::remove("saves/" + pending + ".sav");
      else
        save(pending);
      refresh();
      closeScreen();
    }
    if (button(845, 340, 205, "Нет"))
      closeScreen();
  } else if (screen == Settings) {
    center(830, 105, "НАСТРОЙКИ", gold);
    int y = 150;
    auto option = [&](string name, int &val, int count, string value = "") {
      bool hit =
          button(451, y, 360,
                 name + "   " + (value.empty() ? (val ? "Да" : "Нет") : value));
      y += 46;
      if (hit)
        val = (val + 1) % count;
      return hit;
    };
    bool changed = option("Окно", opt.size, 3,
                          to_string(1280 + 320 * opt.size) + " x " +
                              to_string(720 + 180 * opt.size));
    changed |= option("Полный экран", opt.full, 2);
    changed |= option("VSync", opt.sync, 2);
    if (changed)
      apply();
    option("Интерфейс", opt.scale, 3, to_string(100 - opt.scale * 5) + "%");
    option("Подсказки", opt.hints, 2);
    option("Сетка", opt.grid, 2);
    option("Камера", opt.sensitivity, 5, to_string(opt.sensitivity + 1));
    option("Автосохранение", opt.autoSave, 2);
    option("Подтверждения", opt.confirm, 2);
    string actions[] = {"Пауза",     "Поворот",   "Центр",  "Сохранить",
                        "Загрузить", "Громкость", "Музыка", "Станки"};
    for (int i = 0; i < 8; i++) {
      string value =
          i < 5
              ? (binding == i
                     ? "..."
                     : SDL_GetScancodeName(
                           (decltype(SDL_GetScancodeFromName("")))opt.keys[i]))
              : to_string(opt.volume[i - 5] * 10) + "%";
      if (button(845, 150 + i * 46, 360, actions[i] + "   " + value)) {
        if (i < 5)
          binding = i;
        else
          opt.volume[i - 5] = (opt.volume[i - 5] + 1) % 11;
      }
    }
    center(1025, 542, "Звук в разработке");
  }
}
void panels() {
  if (panel <= 2) {
    plate(361, 172, 558, 390);
    string title[] = {"", "Склад отгрузки", "Исследования",
                      "Управление сменой"};
    center(640, 190, title[panel], gold);
    if (button(865, 180, 40, "X")) {
      panel = 0;
      return;
    }
    if (panel == 1) {
      for (int i = 3; i < 8; i++) {
        int y = 228 + (i - 3) * 45;
        part(410, y + 9, i);
        label(438, y, items[i]);
        label(645, y, to_string(g.stock[i]) + " шт.");
        label(761, y, to_string(g.rate(i)) + " р.");
      }
      if (button(418, 479, 444,
                 "Продать всю партию за " + to_string(g.sale()) + " р."))
        g.sell();
    } else if (panel == 2) {
      center(640, 232, "Лаборатория принимает слитки и даёт 3 очка за цикл.");
      center(640, 268, "Очки науки   " + to_string(g.science), cyan);
      if (button(400, 317, 480,
                 g.fast ? "Скоростная лента изучена"
                        : "Лента x2   /   12 очков") &&
          !g.fast && g.science >= 12) {
        g.fast = true;
        g.science -= 12;
      }
      if (button(400, 381, 480,
                 g.advanced ? "Сборка изучена"
                            : "Сборка двигателей   /   18 очков") &&
          !g.advanced && g.science >= 18) {
        g.advanced = true;
        g.science -= 18;
      }
      center(640, 455, "Сборщик принимает шестерни и провод.");
    }
    return;
  }
  plate(262, 141, 756, 421, 0xe6d4a9, 0x7d5237);
  if (button(953, 158, 43, "X")) {
    panel = 0;
    return;
  }
  if (panel == 4) {
    Game page;
    page.day = issue;
    page.path = issue >= 6 ? g.path : 0;
    center(640, 163, "П Р О М Ы Ш Л Е Н Н Ы Й    В Е С Т Н И К", ink);
    box(286, 198, 708, 3, ink);
    center(640, 215,
           page.date() + "     /     ВЫПУСК N " + to_string(issue + 1), ink);
    string headlines[] = {"План принят. Цех возобновляет плавку",
                          "Биржа уточняет закупочные цены",
                          "Грузовики снова идут по графику",
                          "Собрание директоров перенесено",
                          "Из столицы ждут телеграмму",
                          "Завтра решится судьба предприятия",
                          "Союз прекратил существование"};
    center(640, 269,
           issue < 7 ? headlines[issue] : "Рынок ищет новых поставщиков",
           0x892e19);
    center(640, 311,
           "Железо   " + to_string(page.rate(Iron)) + " р.      Медь   " +
               to_string(page.rate(Copper)) + " р.      Двигатель   " +
               to_string(page.rate(Motor)) + " р.",
           ink);
    box(300, 358, 680, 1, ink);
    string notes[] = {"В литейную требуются мастера второй смены.",
                      "Хоккей. Заводская команда победила со счётом 3:1.",
                      "Продам гараж у проходной. Спросить вахтёра.",
                      "В клубе сегодня танцы. Начало в семь.",
                      "Говорят, у старой котельной откроют буфет."};
    center(640, 385, notes[issue % 5], ink);
    if (issue == g.day && issue)
      center(640, 437, "Итог дня   " + to_string(g.yesterday) + " р.", ink);
    if (issue && button(309, 486, 140, "Ранее"))
      issue--;
    if (issue < g.day && button(831, 486, 140, "Позже"))
      issue++;
    if (button(509, 486, 262, "Вернуться в цех"))
      panel = 0;
  } else if (panel == 3) {
    center(640, 175, "ФИНАНСЫ    /    " + g.date(), ink);
    string rows[] = {"Продажи сегодня", "Руда и электричество",
                     "Изменение баланса", "Итог вчерашнего дня",
                     "Партия на складе"};
    int amounts[] = {g.revenue, g.expenses, g.cash - g.opening, g.yesterday,
                     g.sale()};
    for (int i = 0; i < 5; i++) {
      label(335, 240 + 51 * i, rows[i], ink);
      label(815, 240 + 51 * i, to_string(amounts[i]) + " р.", ink);
    }
  } else {
    center(640, 175, "ЖУРНАЛ   /   ЗАПИСКИ ДИРЕКТОРА", ink);
    string notes[] = {"Смотри на печь. Зелёная стрелка принимает руду.",
                      "На рынке продай слитки, чтобы оплатить новую поставку.",
                      "Протяни ленту мышью. Повороты появятся сами.",
                      "Для шестерён поставь пресс после печи.",
                      "Лаборатория принимает слитки. Загляни в НИИ.",
                      "При перегрузке сети станки замедляются."};
    for (int i = 0; i < 6; i++)
      label(307, 232 + i * 44, notes[i], ink);
  }
}
double uiScale() { return 1 - opt.scale * .05; }
int worldX(int x) { return int(cx + (x - 640) * uiScale() / zoom); }
int worldY(int y) { return int(cy + (y - 360) * uiScale() / zoom); }
int hoverCell() {
  int x = worldX(mx) - 88, y = worldY(my) - 167;
  return x < 0 || y < 0 ? -1 : cell(x / 46, y / 35);
}
void world() {
  workshop(g);
  int cur = hoverCell();
  auto &bs = g.planning ? g.plan : g.b;
  for (int i = 0; i < N; i++) {
    int x = 111 + i % W * 46, y = 184 + i / W * 35;
    if (g.planning || opt.grid) {
      box(x - 23, y - 17, 46, 1, 0x806848);
      box(x - 23, y - 17, 1, 35, 0x806848);
    }
    if (i == sel || i == cur)
      box(x - 22, y - 16, 44, 33,
          tool ? ((tool == Remove ? bs[i].kind != 0 : !bs[i].kind) &&
                          bs[i].kind < Source
                      ? 0x89b461
                      : 0xc25841)
               : 0xddb665);
    if (g.planning && !bs[i].kind && g.b[i].kind) {
      line(x - 9, y - 9, x + 9, y + 9, 0xac3925, 3);
      line(x - 9, y + 9, x + 9, y - 9, 0xac3925, 3);
    }
    sprite(x, y, bs[i], g.tick, g.planning && !(bs[i] == g.b[i]));
    if (bs[i].kind == Assembly) {
      int d = (bs[i].dir + 1) % 4;
      arrow(x - dx[d] * 16, y - dy[d] * 14, d, green);
    }
    if (i == cur && tool && tool != Remove && !bs[i].kind)
      sprite(x, y, {tool, dir}, g.tick, true);
  }
  static Color raw[X * Y];
  std::copy_n(pixels, X * Y, raw);
  int shade = int(54 + 54 * cos(6.283185 * (g.tick % DAY) / DAY));
  for (int y = 0; y < Y; y++) {
    int v = int(cy + (y - 360) / zoom);
    for (int x = 0; x < X; x++) {
      int u = int(cx + (x - 640) / zoom);
      pixels[y * X + x] = unsigned(u) < X && unsigned(v) < Y
                              ? mix(raw[v * X + u], 0x11223b, shade)
                              : 0x251e19;
    }
  }
}
void remember() {
  if (g.planning) {
    if (history.size() >= 128)
      history.erase(history.begin());
    history.push_back(g.plan);
  }
}
void inspect(Block &v) {
  int x = 970;
  plate(x, 68, 304, 465);
  label(x + 18, 86, names[v.kind], gold);
  if (button(1218, 77, 40, "X")) {
    sel = -1;
    return;
  }
  label(x + 18, 130, "Выход   " + items[v.item]);
  if (v.kind == Source && button(x + 13, 180, 275, "Сменить вид руды")) {
    remember();
    v.item = v.item == Ore ? CuOre : Ore;
  }
  if (v.kind >= Furnace && v.kind <= Lab) {
    int a = v.kind == Furnace ? Ore : v.kind == Assembly ? Gear : Iron;
    int input = v.recipe ? v.recipe : v.buf[a] ? a : v.buf[a + 1] ? a + 1 : 0;
    int output = v.kind == Assembly        ? Motor
                 : v.kind == Lab || !input ? 0
                                           : input + 2;
    label(x + 18, 108,
          v.kind == Lab ? "Наука +3"
          : output      ? "Продукт   " + items[output]
                        : "Автоподбор",
          cyan);
    bool ready = v.kind == Assembly ? v.buf[a] && v.buf[a + 1] : v.buf[input];
    label(x + 18, 166,
          items[a] + " " + to_string(v.buf[a]) + "/5   " + items[a + 1] + " " +
              to_string(v.buf[a + 1]) + "/5");
    label(x + 18, 202,
          !v.mode                   ? "Остановлен"
          : v.item                  ? "Затор на выходе"
          : !ready                  ? "Нет компонентов"
          : g.load() > g.capacity() ? "Перегрузка"
                                    : "Работает",
          green);
    label(x + 18, 238,
          to_string(int(600LL * v.produced / std::max(1, v.elapsed))) + " / " +
              to_string(!v.mode       ? 0
                        : v.mode == 2 ? 42
                                      : 30) +
              " циклов/мин");
    label(x + 18, 270, "Питание   " + to_string(v.watts()) + " кВт");
    box(x + 18, 308, 265, 6, ink);
    box(x + 18, 308, v.work * 265 / 4000, 6, gold);
    if (v.kind != Assembly &&
        button(x + 13, 330, 275,
               "Рецепт   " + (v.recipe ? items[v.recipe] : "Авто"))) {
      remember();
      v.recipe = !v.recipe ? a : v.recipe == a ? a + 1 : 0;
    }
    if (button(x + 13, 380, 275,
               v.mode == 0   ? "Стоп"
               : v.mode == 1 ? "Норма"
                             : "Овердрайв")) {
      remember();
      v.mode = (v.mode + 1) % 3;
    }
  }
  if (v.kind < Source && button(x + 13, 442, 275, "Повернуть")) {
    remember();
    v.dir = (v.dir + 1) % 4;
  }
}
void place(int cur) {
  auto &bs = g.plan;
  if (click == 1) {
    lastCell = -1;
    if (bs[cur].kind && tool != Remove) {
      tip = "Клетка занята";
      return;
    }
    remember();
  } else if (!held || lastCell < 0 || (tool != Belt && tool != Remove))
    return;
  if (lastCell >= 0 && cur != lastCell) {
    int i = lastCell;
    while (i != cur) {
      int d = i % W != cur % W ? (i % W < cur % W ? 0 : 2) : (i < cur ? 1 : 3);
      int next = i + dx[d] + W * dy[d];
      if (tool == Belt && bs[next].kind) {
        lastCell = -1;
        tip = "Клетка занята";
        return;
      }
      g.put(i, tool, d);
      i = next;
      dir = d;
    }
  }
  g.put(cur, tool, dir);
  lastCell = cur;
}
bool disconnected() {
  for (int i = 0; i < N; i++) {
    auto &v = g.plan[i];
    if (!v.kind || v.kind >= Source || v.kind == Lab)
      continue;
    for (int j = 0; j < 1 + (v.kind == Split); j++) {
      int d = (v.dir + j) % 4, k = cell(i % W + dx[d], i / W + dy[d]);
      if (k < 0)
        return true;
      auto &u = g.plan[k];
      if (!u.kind || u.kind == Source ||
          (u.kind >= Furnace && u.kind <= Lab && d != u.dir &&
           !(u.kind == Assembly && d == (u.dir + 1) % 4)))
        return true;
    }
  }
  return false;
}
void play() {
  if (g.choice) {
    eventScreen();
    return;
  }
  plate(0, 0, X, 46);
  label(19, 13, g.date());
  int n = 0;
  for (int s : {0, 1, 2, 4})
    if (button(145 + n++ * 53, 7, 48, s ? "x" + to_string(s) : "II",
               g.planning ? !s : speed == s) &&
        !g.planning)
      speed = s;
  label(377, 13,
        "Сеть " + to_string(g.load()) + "/" + to_string(g.capacity()) + " кВт",
        g.load() > g.capacity() ? 0xff9473 : cream);
  disk(640, 44, 45, ink);
  disk(640, 44, 42, 0xc49863);
  disk(640, 44, 38, 0xf6e1ab);
  for (int i = 0; i < 12; i++) {
    double a = i * 3.141593 / 6;
    disk(640 + int(33 * sin(a)), 44 - int(33 * cos(a)), 2, ink);
  }
  double t = (g.tick % DAY) / double(DAY) * 24;
  for (int j : {0, 1}) {
    double a = t * 6.283185 / (j ? 1 : 12);
    int len = j ? 29 : 19;
    line(640, 44, 640 + len * sin(a), 44 - len * cos(a), ink, 2);
  }
  char clock[12];
  std::snprintf(clock, sizeof clock, "%02d:%02d", int(t), int(t * 60) % 60);
  label(696, 13, clock);
  label(780, 13, to_string(g.cash) + " р.", gold);
  label(913, 13, "Репутация " + to_string(g.karma));
  if (button(1150, 7, 115, "Меню") && !g.planning) {
    screen = Pause;
    panel = 0;
    return;
  }
  if (panel) {
    panels();
    return;
  }
  string nav[] = {"Рынок", "НИИ", "Финансы", "Газета", "Журнал"};
  for (int i = 0; i < 5; i++)
    if (button(3, 71 + i * 55, 84, nav[i], false, 47) && !g.planning) {
      panel = i + 1;
      issue = g.day;
      sel = -1;
      return;
    }
  auto &bs = g.planning ? g.plan : g.b;
  if (sel >= 0) {
    inspect(bs[sel]);
    if (over(970, 68, 304, 465))
      return;
  }
  if (g.planning) {
    int left, cost = g.quote(left);
    plate(95, 547, 860, 52);
    label(109, 562,
          "Проект " + to_string(cost) + " р.   Ленты " + to_string(left), gold);
    label(418, 562,
          cost > g.cash    ? "Нет средств"
          : disconnected() ? "Обрыв линии"
                           : "Связи ОК",
          cyan);
    bool ok = button(621, 556, 166, "Построить", true),
         cancel = button(799, 556, 142, "Отмена");
    if (cancel || (ok && g.commit())) {
      g.planning = false;
      history.clear();
      tool = 0;
      sel = -1;
      tip = "";
      return;
    }
    if (tool) {
      label(980, 558, names[tool], ink);
      arrow(1106, 569, dir, ink);
    }
  } else if (opt.hints && sel < 0 && !(g.turnover && g.hasPressConnection())) {
    plate(108, 549, 785, 43, 0xe3ce9f);
    label(125, 560,
          g.turnover
              ? "Инженер: поставьте пресс после печи. Слитки станут шестернями."
          : g.sale()
              ? "Директор: партия на складе. Откройте рынок и продайте её."
              : "Директор: печь уже в работе. Следите за грузовиком справа.",
          ink);
  }
  string cats[] = {"Логистика", "Переработка", "Сборка", "Наука", "Демонтаж"};
  plate(149, 607, 982, 113, 0x302721);
  for (int i = 0; i < 5; i++)
    if (button(158 + 193 * i, 614, 190, cats[i], category == i))
      category = i;
  int list[][2] = {
      {Belt, Split}, {Furnace, Press}, {Assembly, 0}, {Lab, 0}, {Remove, 0}};
  for (int j = 0; j < 2; j++) {
    int k = list[category][j];
    if (!k)
      continue;
    int x = 160 + 318 * j;
    string title = k == Assembly && !g.advanced
                       ? "Сборщик / нужен НИИ"
                       : names[k] + (k == Remove ? ""
                                     : k == Belt && g.freeBelts
                                         ? " / бесплатно"
                                         : " / " + to_string(costs[k]) + " р.");
    if (button(x, 654, 308, title, tool == k, 55) &&
        !(k == Assembly && !g.advanced)) {
      if (!g.planning) {
        g.plan = g.b;
        g.planning = true;
      }
      tool = k;
      sel = -1;
      tip = "";
    }
    if (k != Remove)
      sprite(x + 31, 684, {k, 0}, g.tick);
  }
  label(822, 660, "Расходы   " + to_string(g.expenses) + " р.");
  label(822, 686, "Склад   " + to_string(g.sale()) + " р.", green);
  if (my < 47 || my >= 547 || over(0, 66, 90, 280))
    return;
  int cur = hoverCell();
  if (cur < 0)
    return;
  if (click == 2 || (click == 1 && !tool)) {
    sel = bs[cur].kind ? cur : -1;
    tool = 0;
    return;
  }
  if (tool)
    place(cur);
}
void ui() {
  static Color scene[X * Y], original[X * Y];
  bool resize = screen == Play && opt.scale && !g.choice;
  if (screen == Title || screen == New || screen == Credits ||
      ((screen == Settings || screen == Slots || screen == Confirm) &&
       back == Title))
    title();
  else
    world();
  if (resize) {
    std::copy_n(pixels, X * Y, scene);
    std::copy_n(pixels, X * Y, original);
  }
  if (screen == Play)
    play();
  else
    dialogs();
  if (!tip.empty()) {
    plate(972, 610, 300, 42);
    center(1122, 620, tip, gold);
  }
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
void advance() {
  if (screen != Play || g.planning || g.choice || !speed)
    return;
  int d = g.day;
  g.step();
  if (d != g.day) {
    issue = g.day;
    panel = 4;
    sel = -1;
    if (opt.autoSave)
      save("auto" + to_string(d % 5));
  }
}
void keyDown(int k, bool ctrl) {
  if (k == 41) {
    if (screen != Play) {
      if (screen != Title)
        closeScreen();
      return;
    }
    panel = tool = 0;
    sel = lastCell = -1;
    tip = "";
    return;
  }
  if (screen == Settings && binding >= 0) {
    if (k > 0 && k < 512 && k != 4 && k != 7 && k != 22 && k != 26) {
      for (auto &other : opt.keys)
        if (other == k)
          other = opt.keys[binding];
      opt.keys[binding] = k;
      binding = -1;
    }
    return;
  }
  if (screen == New && k == 42 && !company.empty()) {
    do {
      unsigned char c = company.back();
      company.pop_back();
      if (c >= 192 || c < 128)
        break;
    } while (!company.empty());
  }
  if (screen != Play || g.choice)
    return;
  if (ctrl && k == 29 && g.planning && !history.empty()) {
    g.plan = history.back();
    history.pop_back();
    lastCell = sel = -1;
    return;
  }
  if (k == opt.keys[1]) {
    if (sel >= 0) {
      auto &v = (g.planning ? g.plan : g.b)[sel];
      if (v.kind < Source) {
        remember();
        v.dir = (v.dir + 1) % 4;
      }
    } else
      dir = (dir + 1) % 4;
  }
  if (k == opt.keys[2])
    resetView();
  if (g.planning)
    return;
  if (k == opt.keys[0]) {
    static int old = 1;
    if (speed) {
      old = speed;
      speed = 0;
    } else
      speed = old;
  }
  if (k == opt.keys[3]) {
    back = Play;
    request("quick");
  }
  if (k == opt.keys[4])
    loadGame("quick");
}
void wheel(int delta) {
  double old = zoom;
  zoom = std::clamp(zoom * pow(1.15, delta), .75, 2.5);
  cx += (mx - 640) * uiScale() * (1 / old - 1 / zoom);
  cy += (my - 360) * uiScale() * (1 / old - 1 / zoom);
}
void screenshot(string name) {
  ui();

  std::ofstream f(name + ".ppm", std::ios::binary);
  f << "P6\n1280 720\n255\n";
  for (auto c : pixels)
    for (int n : {16, 8, 0})
      f.put(char(c >> n));
}
void testPressConnection() {
  Game layout(false);
  const int furnace = cell(7, 5);
  layout.b[furnace] = {Furnace, 2};
  layout.b[cell(6, 5)] = {Split, 2};
  layout.b[cell(5, 5)] = {Belt, 0}; // A loop on the straight branch.
  layout.b[cell(6, 4)] = {Belt, 0};
  layout.b[cell(7, 4)] = {Press, 1};
  assert(!layout.hasPressConnection());
  layout.b[cell(7, 4)].dir = 0;
  assert(layout.hasPressConnection());
  layout.b[furnace].recipe = CuOre;
  layout.b[cell(7, 4)].recipe = Iron;
  assert(!layout.hasPressConnection());
  layout.b[cell(7, 4)].recipe = Copper;
  assert(layout.hasPressConnection());
  layout.b[cell(6, 4)] = {};
  assert(!layout.hasPressConnection());
  layout.b[cell(6, 5)] = {Press, 2};
  assert(layout.hasPressConnection());
}
void testGame() {
  screenshot("menu");
  auto tap = [](int x, int y) {
    mx = x;
    my = y;
    click = 1;
    ui();
    click = 0;
  };
  tap(150, 310);
  assert(screen == New);
  company = "Завод Восток";
  tap(680, 440);
  assert(screen == Play && panel == 4 && string(g.company) == company);
  tap(600, 502);
  assert(!panel && g.freeBelts == 29);
  mx = my = 0;
  for (int i = 0; i < 3600; i++)
    advance();
  assert(g.stock[Iron] > 0 && g.cash + g.sale() > 15000);
  screenshot("start");
  sel = 53;
  screenshot("machine");
  sel = -1;
  panel = 4;
  screenshot("paper");
  panel = 0;
  g.sell();
  assert(g.turnover > 0);
  testPressConnection();
  {
    Game before = g;
    int position = cell(11, 2);
    g.put(position, Remove, 0);
    g.put(position, Press, 0);
    assert(!g.hasPressConnection() && g.commit() && g.hasPressConnection());
    for (int i = 0; i < 180; ++i)
      advance();
    assert(g.b[position].produced > 0);
    screenshot("press-connected");
    g = before;
  }
  speed = 4;
  tool = Belt;
  g.planning = true;
  g.plan = g.b;
  dir = 0;

  click = 1;
  place(193);
  click = 0;
  held = true;
  place(197);
  place(245);
  assert(g.plan[197].dir == 1);
  screenshot("project");
  int now = g.tick;
  advance();
  assert(g.tick == now);
  keyDown(29, true);
  assert(g.plan == g.b);
  assert(g.commit() && speed == 4);
  screen = Pause;
  advance();
  assert(g.tick == now);
  resetPlay();
  for (int i = now; i < 6 * DAY; i++) {
    advance();
    if (g.tick % 500 == 0)
      g.sell();
  }
  assert(g.choice && g.date() == "26.12.1991");
  screenshot("choice");
  Game base = g;
  for (int i = 1; i <= 3; i++) {
    g = base;
    g.decide(i);
    panel = 0;
    assert(g.path == i && !g.choice);
    screenshot("route" + to_string(i));
  }
  refresh();
  assert(slots.size() == 5);
  assert(loadGame("auto0") && g.choice && g.day == 6);
  g.decide(3);
  assert(save("manual1"));
  assert(save("quick"));
  g.cash = 0;
  assert(loadGame("quick") && g.cash == base.cash + 2000 && g.b == base.b);
  g = Game(false);
  for (int i = 0; i < 52; i++)
    g.put(i, Belt, 0);
  assert(g.commit() && g.cash == 14900 && g.freeBelts == 0);
  g.put(51, Remove, 0);
  g.put(1, Remove, 0);
  assert(g.commit() && g.cash == 14970 && g.freeBelts == 1);
  int balance = g.cash;
  g.put(2, Remove, 0);
  g.put(2, Belt, 1);
  assert(g.commit() && g.cash == balance && g.freeBelts == 1);
  g.cash = 0;
  g.put(75, Furnace, 0);
  assert(!g.commit() && !g.b[75].kind);
  g = Game(false);
  g.b[1] = {Belt, 0, 1, Ore};
  g.b[2] = {Furnace};
  g.b[2].recipe = CuOre;
  for (int i = 0; i < 20; i++)
    g.step();
  assert(g.b[1].item == Ore && !g.b[2].buf[Ore]);
  g.b[2].recipe = Ore;
  for (int i = 0; i < 30; i++)
    g.step();
  assert(!g.b[1].item && g.b[2].item == Iron && !g.b[2].buf[Ore]);
  g.b[3] = {Assembly};
  g.b[3].buf[Gear] = g.b[3].buf[Wire] = 1;
  for (int i = 0; i < 20; i++)
    g.step();
  assert(g.b[3].item == Motor && !g.b[3].buf[Gear] && !g.b[3].buf[Wire]);
  mx = 341;
  my = 252;
  int c = hoverCell();
  wheel(3);
  assert(hoverCell() == c);
  std::cout << "Dirty Profit 0.2 OK\n";
}
int main(int argc, char **argv) {
  testing = argc > 1 && string(argv[1]) == "--test";
  SDL_SetMainReady();
  if (SDL_Init(32)) {
    std::cerr << SDL_GetError();
    return 1;
  }
  win = SDL_CreateWindow("Dirty Profit | 0.2", 0x2fff0000, 0x2fff0000, X, Y,
                         testing ? 8 : 4);
  renderer = win ? SDL_CreateRenderer(win, -1, 0) : nullptr;
  auto tex =
      renderer ? SDL_CreateTexture(renderer, 0x16362004, 1, X, Y) : nullptr;
  if (!tex) {
    std::cerr << SDL_GetError();
    return 2;
  }
  if (testing) {
    ui();
    if (SDL_UpdateTexture(tex, nullptr, pixels, X * 4) ||
        SDL_RenderClear(renderer) ||
        SDL_RenderCopy(renderer, tex, nullptr, nullptr))
      return 4;
    SDL_RenderPresent(renderer);
    auto dir =
        "test-data-" +
        to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    if (!fs::create_directory(dir))
      return 3;
    fs::current_path(dir);
    testGame();
    fs::current_path("..");
    for (auto &e : fs::directory_iterator(dir))
      if (e.path().extension() == ".ppm")
        fs::rename(e.path(), e.path().filename());
    fs::remove_all(dir);
  } else {
    Options tmp;
    if (std::ifstream("settings.dat", std::ios::binary)
            .read((char *)&tmp, sizeof tmp) &&
        unsigned(tmp.size) < 3 && unsigned(tmp.scale) < 3)
      opt = tmp;
    apply();
    refresh();
    using Clock = std::chrono::steady_clock;
    auto prev = Clock::now();
    double acc = 0;
    while (run) {
      int w, h;
      SDL_GetWindowSize(win, &w, &h);
      int scale = screen == Play && !g.choice ? opt.scale : 0;
      int pad = scale * 32, top = scale * 18;
      int x, y;
      unsigned m = SDL_GetMouseState(&x, &y);
      mx = (x * X / std::max(w, 1) - pad) * X / (X - 2 * pad);
      my = (y * Y / std::max(h, 1) - top) * Y / (Y - 2 * top);
      held = m & 1;
      if (!held)
        lastCell = -1;
      click = 0;
      SDL_Event e;
      while (SDL_PollEvent(&e)) {
        auto bytes = reinterpret_cast<unsigned char *>(&e);
        auto field = [&](int pos) {
          int v;
          memcpy(&v, bytes + pos, 4);
          return v;
        };
        if (e.type == 0x100)
          run = false;
        if (e.type == 0x401) {
          mx = (field(20) * X / std::max(w, 1) - pad) * X / (X - 2 * pad);
          my = (field(24) * Y / std::max(h, 1) - top) * Y / (Y - 2 * top);
          click = bytes[16] == 1 ? 1 : bytes[16] == 3 ? 2 : 0;
          tip = "";
        }
        if (e.type == 0x300 && !bytes[13])
          keyDown(field(16), field(24) & 192);
        if (e.type == 0x303 && screen == New) {
          string s((char *)bytes + 12);
          for (size_t i = 0; i < s.size() && company.size() < 48;) {
            unsigned char c = s[i++];
            if (c >= 32 && c < 127)
              company += char(c);
            else if ((c == 208 || c == 209) && i < s.size())
              company += s.substr(i++ - 1, 2);
          }
        }
        if (screen == Play && !panel && !g.choice) {
          if (e.type == 0x403)
            wheel(field(20));
          if (e.type == 0x400 && (m & 2)) {
            cx -= field(28) / zoom;
            cy -= field(32) / zoom;
          }
        }
      }
      auto now = Clock::now();
      double dt =
          std::min(.2, std::chrono::duration<double>(now - prev).count());
      prev = now;
      auto keys = SDL_GetKeyboardState(nullptr);
      if (screen == Play && !panel && !g.choice) {
        double step = dt * 140 * (opt.sensitivity + 1) / zoom;
        cx = std::clamp(cx + step * (keys[7] - keys[4]), 0., 1280.);
        cy = std::clamp(cy + step * (keys[22] - keys[26]), 0., 720.);
      }
      if (screen == Play && !g.choice && !g.planning)
        acc += dt * speed;
      while (acc >= .1) {
        advance();
        acc -= .1;
      }
      ui();
      SDL_UpdateTexture(tex, nullptr, pixels, X * 4);
      SDL_RenderClear(renderer);
      SDL_RenderCopy(renderer, tex, nullptr, nullptr);
      SDL_RenderPresent(renderer);
      SDL_Delay(12);
    }
  }
  SDL_DestroyTexture(tex);
  SDL_DestroyRenderer(renderer);
  SDL_DestroyWindow(win);
  SDL_Quit();
}
