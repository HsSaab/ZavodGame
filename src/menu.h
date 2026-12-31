#pragma once
inline void Session::title() {
  yard();
  box(0, 0, 410, Y, 0x271f1c);
  box(399, 0, 3, Y, 0xb87c44);
  for (int i = 0; i < 6; i++)
    line(32, 47 + i * 6, 365, 47 + i * 6, 0x634737);
  big(53, 99, "DIRTY PROFIT", cream, 3);
  label(55, 169, "ЦЕХ N 7    /    ДЕКАБРЬ 1991", gold);
  box(1155, 660, 125, 60, ink);
  center(1217, 680, "Alpha " + version(), gold);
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
        textMode(true);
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
inline void Session::closeScreen() {
  binding = -1;
  textMode(false);
  if (screen == Settings)
    settings();
  if (screen == Confirm)
    screen = back == Play ? Play : Slots;
  else if (screen == Pause)
    screen = Play;
  else
    screen = back;
}
inline void Session::dialogs() {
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
      textMode(false);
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
        std::memcpy(g.company, company.c_str(), company.size() + 1);
      resetPlay();
      issue = 0;
      panel = Paper;
      autosave();
    }
  } else if (screen == Credits) {
    center(830, 220, "DIRTY PROFIT    /    " + version(), gold);
    center(830, 280, "HsSaab    /    ZavodGame");
    center(830, 320, engine() + "     +     DejaVu");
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
      while (fs::exists(path("manual" + to_string(i))))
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
      const auto &n = metadata.at(id);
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
        eraseSlot(pending);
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
                     : keyName(opt.keys[i]))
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
