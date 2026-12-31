#pragma once
inline void Session::initialize(const fs::path &root) {
  userDir = root;
  std::error_code ec;
  fs::create_directories(userDir, ec);
  Options tmp;
  if (std::ifstream(userDir / "settings.dat", std::ios::binary)
          .read((char *)&tmp, sizeof tmp) &&
      unsigned(tmp.size) < 3 && unsigned(tmp.scale) < 3 &&
      unsigned(tmp.sensitivity) < 5)
    opt = tmp;
  apply();
  refresh();
}
inline void Session::settings() {
  std::ofstream(userDir / "settings.dat", std::ios::binary)
      .write((char *)&opt, sizeof opt);
}
inline fs::path Session::path(const string &id) const { return userDir / "saves03" / (id + ".sav"); }
inline bool Session::save(string id) {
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
inline void Session::autosave() {
  if (opt.autoSave && save("auto" + to_string(g.uid) + "-" +
                           to_string(g.day % 5) + (g.closed ? "e" : "b")))
    tip = "";
}
inline bool Session::readSlot(string id, Factory &out) { return readGame(path(id), out); }
inline bool Session::loadGame(string id) {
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

inline void Session::refresh() {
  slots.clear();
  metadata.clear();
  offset = 0;
  std::error_code ec;
  for (auto &e : fs::directory_iterator(userDir / "saves03", ec))
    if (e.path().extension() == ".sav") {
      Factory tmp;
      auto id = e.path().stem().string();
      if (readSlot(id, tmp)) {
        slots.push_back(id);
        metadata[id] = {tmp.company, tmp.day, tmp.tick, tmp.tier, tmp.closed,
                        tmp.cash, e.last_write_time(ec)};
      }
    }
  std::sort(slots.begin(), slots.end(), [this](auto &a, auto &b) {
    return metadata.at(a).modified > metadata.at(b).modified;
  });
}
inline void Session::eraseSlot(const string &id) {
  std::error_code ec;
  if (!fs::remove(path(id), ec))
    tip = "Ошибка удаления сохранения";
}
inline void Session::request(string id, bool del) {
  pending = id;
  deleting = del;
  if (opt.confirm && (del || fs::exists(path(id))))
    screen = Confirm;
  else {
    if (del)
      eraseSlot(id);
    else
      save(id);
    refresh();
  }
}
