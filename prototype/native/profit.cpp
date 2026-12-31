// Прототип стартовой линии. Вся симуляция берётся из версии 0.3.
#include "../../src/game.h"
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/godot.hpp>

namespace godot {
class ProfitLine : public RefCounted {
  GDCLASS(ProfitLine, RefCounted)
  static constexpr int output = 5;
  static constexpr int iron = 8;
  static constexpr int step_us = 50000;
  Factory factory;
  int64_t pending_us = 0;
  Money last_payment = 0;
  int last_tick = -1;

  static String utf8(const std::string &value) {
    return String::utf8(value.c_str());
  }

protected:
  static void _bind_methods() {
    ClassDB::bind_method(D_METHOD("advance_us", "elapsed"), &ProfitLine::advance_us);
    ClassDB::bind_method(D_METHOD("set_speed", "rate"), &ProfitLine::set_speed);
    ClassDB::bind_method(D_METHOD("toggle_pause"), &ProfitLine::toggle_pause);
    ClassDB::bind_method(D_METHOD("toggle_order"), &ProfitLine::toggle_order);
    ClassDB::bind_method(D_METHOD("sell", "limit", "accept_loss"), &ProfitLine::sell);
    ClassDB::bind_method(D_METHOD("quote", "limit"), &ProfitLine::quote);
    ClassDB::bind_method(D_METHOD("snapshot"), &ProfitLine::snapshot);
  }

public:
  bool set_speed(int rate) {
    if (factory.closed || (rate != 1 && rate != 2 && rate != 4))
      return false;
    factory.prevSpeed = rate;
    factory.paused = 0;
    return true;
  }
  void toggle_pause() {
    if (!factory.closed)
      factory.paused ^= 1;
  }
  void toggle_order() {
    if (!factory.closed)
      factory.docks[0].autoOrder ^= 1;
  }
  // Передаём прошедшее время целыми микросекундами. Как в main.cpp,
  // не догоняем более 200 мс после зависшего кадра или сна компьютера.
  int advance_us(int64_t elapsed) {
    auto &f = factory;
    if (elapsed <= 0 || f.paused || f.closed)
      return 0;
    pending_us += std::min<int64_t>(elapsed, 200000) * f.prevSpeed;
    int before = f.tick;
    while (pending_us >= step_us && !f.closed) {
      auto sales = f.today.sales;
      f.step();
      if (f.today.sales > sales) {
        // На том же шаге может пройти закупка или суточное списание.
        // Сохраняем результат расчёта Factory::saleValue в момент отправки.
        last_payment = in_transit;
        last_tick = f.tick;
        in_transit = 0;
      }
      pending_us -= step_us;
    }
    return f.tick - before;
  }

  Dictionary quote(int limit) const {
    Dictionary q;
    auto &d = factory.docks[output];
    int count = factory.amount(output, iron, limit);
    Money net = factory.saleValue(output, iron, count);
    q["count"] = count;
    q["net"] = int64_t(net);
    q["gross"] = int64_t(Money(products[iron].price) * 100 * count);
    q["ready"] = !factory.closed && d.on && !d.wait && !d.truck && count > 0;
    return q;
  }
  bool sell(int limit, bool accept_loss) {
    if (factory.closed || limit < 1 || limit > 60)
      return false;
    auto value = factory.saleValue(output, iron, limit);
    if ((value < 0 && !accept_loss) || !factory.sell(output, iron, limit, true))
      return false;
    in_transit = value;
    return true;
  }

  Dictionary snapshot() const {
    auto &f = factory;
    auto &in = f.docks[0], &out = f.docks[output];
    Dictionary s;
    s["tick"] = f.tick;
    s["day_ticks"] = DAY;
    s["step_us"] = step_us;
    s["date"] = utf8(date(f.day));
    s["company"] = utf8(f.company);
    s["closed"] = bool(f.closed);
    s["speed"] = f.paused || f.closed ? 0 : f.prevSpeed;
    s["cash"] = int64_t(f.cash);
    s["available"] = int64_t(f.available());
    s["electric"] = int64_t(f.today.electric);
    s["sales"] = int64_t(f.today.sales);
    s["raw"] = int64_t(f.today.raw);
    s["shipping"] = int64_t(f.today.shipping);
    s["load_kw"] = f.load();
    s["power_kw"] = f.powerCap();
    s["ore"] = in.stock;
    s["ore_truck"] = in.truck;
    s["auto_order"] = bool(in.autoOrder);
    s["iron_made"] = f.today.made[iron];
    s["iron_dock"] = out.stock;
    s["iron_truck"] = out.truck;
    s["order_size"] = out.qty;
    s["wait"] = out.wait;
    s["sold"] = f.today.sold[iron];
    s["payment"] = int64_t(last_payment);
    s["paid_at"] = last_tick;
    s["expected"] = int64_t(in_transit);
    s["unit"] = products[iron].price;
    s["capacity"] = f.cap();
    PackedInt32Array gates, belts;
    int on_belt[33]{};
    for (int row : rows)
      gates.push_back(row);
    s["gates"] = gates;
    for (int id : f.live) {
      const auto &v = f.b[id];
      if (v.kind == Belt) {
        auto q = v.q[0];
        on_belt[q.item] += q.count;
        for (int value : {id % W, id / W, q.item, v.phase})
          belts.push_back(value);
      } else if (v.kind == Furnace) {
        auto &ch = v.ch[0];
        s["furnace"] = Vector2i(id % W, id / W);
        // Положение и сторона каждого порта задаются моделью станка.
        for (int p : {0, 4}) {
          int i = v.pos(id, p), dir = v.ports[p] / 2;
          s[p ? "outlet" : "inlet"] = Vector4i(i % W, i / W, dx[dir], dy[dir]);
        }
        s["oven_ore"] = v.q[0].count;
        s["oven_in_progress"] = ch.run;
        s["left"] = ch.left;
        s["total"] = ch.total;
        s["state"] = ch.state;
      }
    }
    s["belts"] = belts;
    s["belt_ore"] = on_belt[in.raw];
    s["belt_iron"] = on_belt[iron];
    return s;
  }

private:
  Money in_transit = 0;
};

void initialize_profit(ModuleInitializationLevel level) {
  if (level == MODULE_INITIALIZATION_LEVEL_SCENE)
    ClassDB::register_class<ProfitLine>();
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
