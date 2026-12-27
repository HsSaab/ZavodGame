#include "art.h"
#include "platform.h"
#include "storage.h"
#include <cassert>
#include <iostream>
#include <set>
Factory g;
Project plan;
Factory &view() { return plan.open ? plan.draft : g; }
int mx = -1, my = -1, click, tool, dir, sel = -1, lastCell = -1, anchor = -1,
    category = 0, panel = 0, layer = 0;
int dock = 0, raw = 1, qty = 60, product = 0, issue = 0, branch = 0, tech = 0,
    ask = -1, chan = 0, port = -1;
int report = 0, metric = 0, period = 0, scroll = 0, prodFilter = 0;
bool held = false, drag = false, grouping = false;
std::set<int> group;
string tip;
enum Pane {
  Shop = 1,
  Science,
  Ledger,
  Paper,
  Power,
  Inspect,
  Maps,
  Summary,
  Drop,
  Manual,
  Recipes
};
const string branches[] = {"Производство", "Логистика", "Материалы",
                           "Инфраструктура"};
const string statuses[] = {"Остановлен",     "Нет рецепта",  "Ждёт компонент",
                           "Выход заполнен", "Нет мощности", "В работе",
                           "Долг за энергию"};
const string dirs[] = {"Вправо", "Вниз", "Влево", "Вверх"};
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
  center(x + w / 2, y + h / 2 - 10, fit(s, w - 6), active ? gold : cream);
  if (hot && click == 1) {
    click = 0;
    return true;
  }
  return false;
}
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
int binding = -1, offset = 0;
string company, pending;
bool deleting = false;
double zoom = 1, cx = 640, cy = 360;
int speed = 1, oldSpeed = 1;
void resetView() {
  cx = 640;
  cy = 360;
  zoom = 1;
}
void closePane() {
  panel = 0;
  port = ask = -1;
  drag = false;
  lastCell = -1;
  tip = "";
}
void resetPlay() {
  screen = Play;
  back = Title;
  plan.close();
  closePane();
  resetView();
  layer = tool = dir = category = branch = tech = chan = 0;
  group.clear();
  grouping = false;
  sel = anchor = -1;
  speed = oldSpeed = 1;
  issue = g.day;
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
string path(string id) { return "saves03/" + id + ".sav"; }
bool save(string id) {
  if (plan.open) {
    tip = "Сначала завершите проект";
    return false;
  }
  g.camX = cx;
  g.camY = cy;
  g.zoom = zoom;
  g.paused = !speed;
  g.prevSpeed = speed ? speed : oldSpeed;
  bool ok = storeGame(path(id), g);
  tip = ok ? "Сохранено" : "Ошибка записи сохранения";
  return ok;
}
void autosave() {
  if (opt.autoSave && save("auto" + to_string(g.uid) + "-" +
                           to_string(g.day % 5) + (g.closed ? "e" : "b")))
    tip = "";
}
bool readSlot(string id, Factory &out) { return readGame(path(id), out); }
bool loadGame(string id) {
  if (!readSlot(id, g)) {
    tip = "Слот недоступен";
    return false;
  }
  resetPlay();
  cx = g.camX;
  cy = g.camY;
  zoom = g.zoom;
  oldSpeed = g.prevSpeed;
  speed = 0;
  if (g.closed)
    panel = Summary;
  else if (g.issue)
    panel = Paper;
  else
    tip = "Игра загружена на паузе. Пробел - пуск";
  return true;
}
std::vector<string> slots;
void refresh() {
  slots.clear();
  offset = 0;
  std::error_code ec;
  for (auto &e : fs::directory_iterator("saves03", ec))
    if (e.path().extension() == ".sav") {
      Factory tmp;
      auto id = e.path().stem().string();
      if (readSlot(id, tmp))
        slots.push_back(id);
    }
  std::sort(slots.begin(), slots.end(), [](auto &a, auto &b) {
    return fs::last_write_time("saves03/" + a + ".sav") >
           fs::last_write_time("saves03/" + b + ".sav");
  });
}
void request(string id, bool del = false) {
  pending = id;
  deleting = del;
  if (opt.confirm && (del || fs::exists("saves03/" + id + ".sav")))
    screen = Confirm;
  else {
    if (del)
      fs::remove("saves03/" + id + ".sav");
    else
      save(id);
    refresh();
  }
}
void title() {
  static std::vector<Color> yard = []() {
    std::vector<Color> a(X * Y);
    char *base = SDL_GetBasePath();
    std::ifstream f((base ? fs::path(reinterpret_cast<const char8_t *>(base))
                          : fs::path{}) /
                        "assets/yard.rgb",
                    std::ios::binary);
    SDL_free(base);
    if (!f)
      f.open("assets/yard.rgb", std::ios::binary);
    if (testing && !f)
      throw std::runtime_error("Missing menu asset");
    for (auto &p : a) {
      unsigned char c[3];
      if (!f.read((char *)c, 3)) {
        if (testing)
          throw std::runtime_error("Truncated asset");
        break;
      }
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
  center(1217, 680, "Alpha 0.3", gold);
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
    center(830, 261, fit(company.empty() ? "Цех N 7" : company + "_", 440),
           cyan);
    if (button(600, 331, 460,
               opt.hints ? "Подсказки включены" : "Без подсказок"))
      opt.hints ^= 1;
    if (button(600, 418, 460, "Начать смену", true, 48)) {
      SDL_StopTextInput();
      settings();
      g = Factory();
      g.uid = std::chrono::system_clock::now().time_since_epoch().count();
      if (company.find_first_not_of(' ') == string::npos)
        company.clear();
      else
        company = company.substr(company.find_first_not_of(' '),
                                 company.find_last_not_of(' ') -
                                     company.find_first_not_of(' ') + 1);
      if (!company.empty())
        std::strcpy(g.company, company.c_str());
      resetPlay();
      issue = 0;
      panel = Paper;
      autosave();
    }
  } else if (screen == Credits) {
    center(830, 220, "DIRTY PROFIT    /    0.3", gold);
    center(830, 280, "HsSaab    /    ZavodGame");
    center(830, 320, "SDL2     +     DejaVu");
  } else if (screen == Pause) {
    center(830, 116, fit(g.company, 680), gold);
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
    if (button(600, 344, 460, "Справочник смены")) {
      screen = Play;
      panel = Manual;
    }
    if (button(600, 515, 460, "Выйти из игры"))
      run = false;
    if (button(600, 458, 460, "Главное меню без сохранения")) {
      refresh();
      screen = back = Title;
    }
  } else if (screen == Slots) {
    center(830, 105, "АРХИВ СМЕН", gold);
    if (back == Pause && button(460, 146, 340, "Новое сохранение")) {
      int i = 1;
      while (fs::exists("saves03/manual" + to_string(i) + ".sav"))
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
      Factory n;
      if (!readSlot(id, n))
        continue;
      int y = 206 + (i - offset) * 83;
      label(451, y,
            fit(fit(string(n.company), 190) + "  /  " + date(n.day) + " " +
                    (n.closed
                         ? "24:00"
                         : pad(n.tick / 600) + ":" + pad(n.tick % 600 / 10)) +
                    "  /  " + money(n.cash) + " р.  /  Ур. " +
                    to_string(n.tier),
                735),
            gold);
      label(451, y + 31,
            id == "quick" ? "Быстрое"
            : id.starts_with("auto")
                ? (n.closed ? "Конец дня" : "Начало дня")
                : "Ручное " + id.substr(std::min<size_t>(6, id.size())));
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
        fs::remove("saves03/" + pending + ".sav");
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
    for (int i = 0; i < 5; i++) {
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
    center(1025, 420, "Нажмите для переназначения", muted);
  }
}
#include "desks.h"
#include "floor.h"
#include "test.h"
int main(int argc, char **argv) {
  testing = argc > 1 && string(argv[1]) == "--test";
  SDL_SetMainReady();
  if (SDL_Init(32)) {
    std::cerr << SDL_GetError();
    return 1;
  }
  win = SDL_CreateWindow("Dirty Profit | 0.3", 0x2fff0000, 0x2fff0000, X, Y,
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
    char *base = SDL_GetBasePath();
    if (base) {
      std::error_code ec;
      fs::current_path(fs::path(reinterpret_cast<const char8_t *>(base)), ec);
      SDL_free(base);
    }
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
      int scale = screen == Play ? opt.scale : 0;
      int pad = scale * 32, top = scale * 18;
      int x, y;
      unsigned m = SDL_GetMouseState(&x, &y);
      mx = (x * X / std::max(w, 1) - pad) * X / (X - 2 * pad);
      my = (y * Y / std::max(h, 1) - top) * Y / (Y - 2 * top);
      held = m & 1;
      if (!held) {
        lastCell = -1;
        drag = false;
      }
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
          for (size_t i = 0; i < s.size() && std::count_if(
                                                 company.begin(), company.end(),
                                                 [](unsigned char v) {
                                                   return (v & 192) != 128;
                                                 }) < 40;) {
            unsigned char c = s[i++];
            if (c >= 32 && c < 127)
              company += char(c);
            else if ((c == 208 || c == 209) && i < s.size())
              company += s.substr(i++ - 1, 2);
          }
        }
        if (screen == Play && !panel) {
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
      if (screen == Play && !panel) {
        double step = dt * 140 * (opt.sensitivity + 1) / zoom;
        cx = std::clamp(cx + step * (keys[7] - keys[4]), 0., 1280.);
        cy = std::clamp(cy + step * (keys[22] - keys[26]), 0., 720.);
      }
      if (screen == Play && !plan.open)
        acc += dt * speed;
      while (acc >= .05) {
        advance();
        acc -= .05;
      }
      static string msg;
      static double life = 0;
      if (tip != msg) {
        msg = tip;
        life = 4;
      }
      if ((life -= dt) <= 0)
        tip = "";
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
