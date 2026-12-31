#pragma once
#include "art.h"
#include "storage.h"
#include <map>
#include <set>

// Владение сессией изолировано от оконной системы и движка.
struct Session {
  Factory g;
  Project plan;
  Factory &view() { return plan.open ? plan.draft : g; }
  int mx = -1, my = -1, click = 0, tool = 0, dir = 0, sel = -1, lastCell = -1, anchor = -1,
      category = 0, panel = 0, layer = 0;
  int dock = 0, raw = 1, qty = balance::truckLimit, product = 0, issue = 0, branch = 0, tech = 0,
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
  inline static const string branches[] = {"Производство", "Логистика", "Материалы",
                             "Инфраструктура"};
  inline static const string statuses[] = {"Остановлен",     "Нет рецепта",  "Ждёт компонент",
                             "Выход заполнен", "Нет мощности", "В работе",
                             "Долг за энергию"};
  inline static const string dirs[] = {"Вправо", "Вниз", "Влево", "Вверх"};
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

  int book = 1;
  fs::path userDir = ".";
  int64_t pendingUs = 0;
  string previousTip;
  int64_t tipUs = 0;
  bool windowChanged = true;
  virtual ~Session() = default;
  virtual void apply() { windowChanged = true; }
  virtual void textMode(bool) {}
  virtual void yard() {}
  virtual string keyName(int code) { return to_string(code); }
  virtual string version() { return "0.3.1"; }
  virtual string engine() { return "Godot 4"; }

  vector<string> slots;
  struct Slot {
    string company;
    int day, tick, tier, closed;
    Money cash;
    fs::file_time_type modified;
  };
  std::map<string,Slot> metadata;
  void initialize(const fs::path &root);
  void settings();
  fs::path path(const string &id) const;
  bool save(string id);
  void autosave();
  bool readSlot(string id, Factory &out);
  bool loadGame(string id);
  void refresh();
  void eraseSlot(const string &id);
  void request(string id, bool del = false);
  void title();
  void closeScreen();
  void dialogs();
  void head(string s, string sub = "");
  bool switcher(int x, int y, int w, string s, int &n, int min, int max,
                int step = 1);
  void manual();
  void newspaper();
  void powerDesk();
  void scienceDesk();
  void market();
  void reports();
  void summary();
  void maps();
  void recipeDesk();
  double uiScale();
  int worldX(int x);
  int worldY(int y);
  int hoverCell();
  int hoveredBay();
  void drawFactory();
  void world();
  void toggle();
  void project();
  void endPlan(bool commit);
  void mark();
  void inspect();
  void place(int cur, bool fresh);
  void clockface();
  void openDesk(int p);
  void hud();
  void play();
  void advance();
  void keyDown(int k, bool ctrl);
  bool onTitle() const;
  void overlay();
  void ui();
  void wheel(int delta);
  void screenshot(string name);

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
    lastCell = -1;
    pendingUs = 0;
    scroll = offset = report = metric = period = prodFilter = 0;
    raw = book = 1;
    product = dock = 0;
    qty = balance::truckLimit;
  }

  // Порядок событий общий для окна и автоматических сценариев.
  void enterText(const string &text) {
    if (screen != New) return;
    for (size_t i = 0; i < text.size() &&
         std::count_if(company.begin(), company.end(),
            [](unsigned char ch) { return (ch & 0xc0) != 0x80; }) < 40;) {
      unsigned char ch = text[i++];
      if (ch >= 32 && ch < 127)
        company += char(ch);
      else if ((ch == 208 || ch == 209) && i < text.size() &&
               (text[i] & 0xc0) == 0x80) {
        company += char(ch);
        company += text[i++];
      }
    }
  }
  bool canAdvance() const {
    return screen == Play && !plan.open && !g.closed && speed &&
      (!panel || panel == Inspect || panel == Shop || panel == Power ||
        (panel == Paper && !g.issue));
  }
  int advanceUs(int64_t elapsed) {
    elapsed = std::clamp<int64_t>(elapsed, 0, 200000);
    int count = 0;
    if (canAdvance()) {
      pendingUs += elapsed * speed;
      while (pendingUs >= balance::stepUs && canAdvance()) {
        pendingUs -= balance::stepUs;
        advance();
        ++count;
      }
    }
    if (tip != previousTip) {
      previousTip = tip;
      tipUs = 4000000;
    }
    if (!tip.empty() && (tipUs -= elapsed) <= 0) {
      tip.clear();
      previousTip.clear();
    }
    return count;
  }
};

#include "slots.h"
#include "menu.h"
#include "desks.h"
#include "floor.h"
