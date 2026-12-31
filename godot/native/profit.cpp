#include "../../src/session.h"
#include "../../src/core/scenario.h"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>

namespace godot {
namespace {
string bytes(const String &value) { return value.utf8().get_data(); }

struct Runtime : Session {
  std::map<int, string> keyLabels;
  string keyName(int code) override {
    auto it = keyLabels.find(code);
    return it == keyLabels.end() ? to_string(code) : it->second;
  }

  // Контроллеры раскладки выполняют действие только в проходе ввода.
  // Во время показа нет ни клика, ни повторного протягивания маршрута.
  void panels(DrawBatch &buffer) {
    DrawScope scope(buffer);
    bool menu = onTitle();
    if (menu) title();
    if (click && menu != onTitle()) click = 0;
    overlay();
  }

  void pointer(int x, int y, int button, bool down) {
    mx = x; my = y; held = down;
    if (!held) { lastCell = -1; drag = false; }
    click = button;
    if (click) tip.clear();
    if (click || (held && drag)) {
      DrawBatch input;
      input.record = false;
      panels(input);
      click = 0;
    }
  }
};
}

class ProfitSession : public RefCounted {
  GDCLASS(ProfitSession, RefCounted)
  Runtime game;
  DrawBatch commands;

protected:
  static void _bind_methods() {
    ClassDB::bind_method(D_METHOD("open", "directory", "labels", "tests"), &ProfitSession::open);
    ClassDB::bind_method(D_METHOD("command", "kind", "args", "text"), &ProfitSession::command);
    ClassDB::bind_method(D_METHOD("advance_us", "elapsed"), &ProfitSession::advance_us);
    ClassDB::bind_method(D_METHOD("status"), &ProfitSession::status);
    ClassDB::bind_method(D_METHOD("interface_batch"), &ProfitSession::interface_batch);
    ClassDB::bind_method(D_METHOD("workshop_pixels"), &ProfitSession::workshop_pixels);
    ClassDB::bind_method(D_METHOD("checkpoint"), &ProfitSession::checkpoint);
    ClassDB::bind_method(D_METHOD("scenario", "name"), &ProfitSession::scenario);
  }

public:
  void open(String directory, Dictionary labels, bool tests) {
    game.testing = tests;
    Array keys = labels.keys();
    for (int i = 0; i < keys.size(); ++i)
      game.keyLabels[int(keys[i])] = bytes(labels[keys[i]]);
    auto path = bytes(directory);
    game.initialize(fs::path(reinterpret_cast<const char8_t *>(path.c_str())));
  }

  void command(String kind, Vector4 args, String text) {
    if (kind == "pointer")
      game.pointer(int(args.x), int(args.y), int(args.z), args.w != 0);
    else if (kind == "key") game.keyDown(int(args.x), args.y != 0);
    else if (kind == "text") game.enterText(bytes(text));
    else if (kind == "camera" && game.screen == Session::Play && !game.panel) {
      game.cx = std::clamp<double>(args.x, 0, X);
      game.cy = std::clamp<double>(args.y, 0, Y);
      game.zoom = std::clamp<double>(args.z, .75, 2.5);
    }
  }

  int advance_us(int64_t elapsed) { return game.advanceUs(elapsed); }

  Dictionary status() {
    Dictionary d;
    auto &f = game.g;
    d["title"] = game.onTitle();
    d["screen"] = int(game.screen);
    d["panel"] = game.panel;
    d["project"] = game.plan.open;
    d["camera"] = Vector3(game.cx, game.cy, game.zoom);
    d["scale"] = game.screen == Session::Play ? game.uiScale() : 1.;
    d["sensitivity"] = game.opt.sensitivity;
    d["window"] = Vector3i(game.opt.size, game.opt.full, game.opt.sync);
    d["running"] = game.run;
    d["speed"] = game.speed;
    d["tick"] = f.tick;
    d["day"] = f.day;
    d["cash"] = int64_t(f.cash);
    d["available"] = int64_t(f.available());
    d["sold"] = f.today.sold[8];
    d["stock"] = f.docks[5].stock;
    d["truck"] = f.docks[5].truck;
    d["job"] = f.jobs[0].id;
    d["press"] = f.has(prod_press);
    d["closed"] = bool(f.closed);
    d["company"] = String::utf8(f.company);
    d["tip"] = String::utf8(game.tip.c_str());
    d["slots"] = int(game.slots.size());
    d["history"] = int(f.log.size());
    d["placed"] = int(game.view().live.size());
    return d;
  }

  PackedInt32Array interface_batch() {
    commands.data.clear();
    bool dragging = game.drag;
    game.drag = false;
    game.panels(commands);
    game.drag = dragging;
    PackedInt32Array out;
    out.resize(commands.data.size());
    if (!commands.data.empty())
      std::memcpy(out.ptrw(), commands.data.data(), commands.data.size()*sizeof(int32_t));
    return out;
  }

  PackedByteArray workshop_pixels() {
    game.drawFactory();
    PackedByteArray out;
    out.resize(X * Y * 4);
    auto *dst = out.ptrw();
    for (uint32_t color : pixels) {
      *dst++ = color >> 16;
      *dst++ = color >> 8;
      *dst++ = color;
      *dst++ = 255;
    }
    return out;
  }

  // Контрольные поля сопоставляются с CSV, созданным кодом v0.3.0.
  Dictionary checkpoint() {
    const auto &f = game.g;
    auto &in = f.docks[0], &out = f.docks[5];
    const auto &oven = f.b[cell(10,5)];
    int cargo[33]{};
    for (int i : f.live)
      if (f.b[i].kind == Belt) {
        auto q = f.b[i].q[0];
        cargo[q.item] += q.count;
      }
    Dictionary d = status();
    d["auto_order"] = in.autoOrder;
    d["ore"] = in.stock;
    d["ore_truck"] = in.truck;
    d["belt_ore"] = cargo[1];
    d["oven_ore"] = oven.q[0].count;
    d["oven_in_progress"] = oven.ch[0].run;
    d["left"] = oven.ch[0].left;
    d["belt_iron"] = cargo[8];
    d["iron_made"] = f.today.made[8];
    d["iron_dock"] = out.stock;
    d["iron_truck"] = out.truck;
    d["sales"] = int64_t(f.today.sales);
    d["raw"] = int64_t(f.today.raw);
    d["shipping"] = int64_t(f.today.shipping);
    d["electric"] = int64_t(f.today.electric);
    return d;
  }

  // Только для изолированных прогонов, без доступа к каталогу игрока.
  bool scenario(String name) {
    if (!game.testing) return false;
    auto &g = game.g;
    if (name == "manual" || name == "auto") {
      g = Factory();
      g.issue = 0;
      g.docks[0].autoOrder = name == "auto";
      game.resetPlay();
    } else if (name == "advanced") {
      prepareWorkshop(g);
      game.resetPlay();
      for (int i = 0; i < 1600; ++i) g.step();
      return g.today.made[20] && g.today.made[23];
    } else if (name == "press") game.tech = prod_press;
    else if (name == "recipe") { game.openDesk(Session::Recipes); game.book = 13; }
    else if (name == "choice") {
      game.openDesk(Session::Science);
      game.branch = 2; game.tech = mat_advanced;
    } else if (name == "logistics") { game.branch = 1; game.tech = log_bridge; }
    else if (name == "combiner") {
      game.closePane(); game.sel = cell(15,5); game.panel = Session::Inspect;
    } else if (name == "power") game.openDesk(Session::Power);
    else if (name == "dispatch") game.openDesk(Session::Maps);
    else if (name == "heat") { game.closePane(); game.layer = 1; }
    else if (name == "detail") { game.layer = 0; game.zoom = 1.55; game.cx = 706; game.cy = 346; }
    else if (name == "accounts" || name == "month") {
      game.resetView();
      game.closePane();
      while (g.day < (name == "accounts" ? 9 : 30)) {
        if (g.day == 3) g.docks[1].on = 0;
        if (g.day == 6) g.docks[1].on = 1;
        if (g.day == 7) g.study(mat_advanced);
        if (g.day == 10) g.study(mat_parts);
        while (!g.closed) g.step();
        if (g.today.close() != g.cash) return false;
        g.tomorrow(); g.issue = 0;
      }
      if (name == "month" && (!g.has(mat_parts) || !game.save("month") ||
          !game.loadGame("month") || g.log.size() != 30)) return false;
      game.openDesk(Session::Ledger);
      game.period = 1;
      game.metric = name == "month" ? 4 : 0;
    } else return false;
    return true;
  }
};

void initialize_profit(ModuleInitializationLevel level) {
  if (level == MODULE_INITIALIZATION_LEVEL_SCENE)
    ClassDB::register_class<ProfitSession>();
}
void terminate_profit(ModuleInitializationLevel) {}
} // namespace godot

extern "C" GDExtensionBool GDE_EXPORT profit_init(
    GDExtensionInterfaceGetProcAddress get_proc,
    GDExtensionClassLibraryPtr library, GDExtensionInitialization *init) {
  godot::GDExtensionBinding::InitObject entry(get_proc, library, init);
  entry.register_initializer(godot::initialize_profit);
  entry.register_terminator(godot::terminate_profit);
  entry.set_minimum_library_initialization_level(godot::MODULE_INITIALIZATION_LEVEL_SCENE);
  return entry.init();
}
