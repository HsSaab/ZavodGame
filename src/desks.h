#pragma once
inline void Session::head(string s, string sub) {
  panelBox(30, 26, 1220, 666);
  big(60, 47, s);
  right(1172, 57, sub, gold);
  box(57, 95, 1164, 1, 0x897050);
  if (button(1184, 49, 42, "X"))
    closePane();
}
inline bool Session::switcher(int x, int y, int w, string s, int &n, int min, int max,
              int step) {
  bool hit = false;
  if (button(x, y, 36, "<")) {
    n = n - step < min ? max : n - step;
    hit = true;
  }
  if (button(x + w - 36, y, 36, ">")) {
    n = n + step > max ? min : n + step;
    hit = true;
  }
  center(x + w / 2, y + 5, fit(s, w - 74), cream);
  return hit;
}
inline void Session::manual() {
  head("СПРАВОЧНИК СМЕНЫ", "ЦЕХ N 7    /    " + version());
  string docs[][2] = {
      {"Первая партия",
       "Уже работает печь. Закройте газету и запустите часы. Через 4 минуты "
       "справа накопится около 60 слитков. Откройте рынок. Проверьте стоимость "
       "рейса и отправьте партию."},
      {"Прокат",
       "Изучите Штамповку и Листовой прокат в НИИ. Во входном доке "
       "приостановите заказы. Дайте старой руде пройти, продавая партии. В "
       "проекте снимите две пустые ленты справа от печи и поставьте пресс."},
      {"Строительство",
       "ЛКМ тянет ленту. R поворачивает, Ctrl+Z отменяет штрих. Зелёная "
       "стрелка означает вход. Маршрут идёт к жёлтому выходу. ПКМ на объекте "
       "открывает параметры. Для моста укажите начало и конец."},
      {"Снабжение", "Нажмите на ворота слева. Для нового сырья дождитесь "
                    "пустого дока. Справа можно смешивать товары. Чем полнее "
                    "машина, тем ниже плата за перевозку единицы."},
      {"Проект и пуск",
       "На паузе проект не движется. Подтвердите его и проверьте часы. В "
       "режиме Группа отметьте машины и дайте общую команду. Если поток встал, "
       "проверьте выход и мощность."},
      {"Управление",
       "Пробел - пауза. 1 / 2 / 4 - темп. WASD или средняя кнопка - камера. "
       "Колесо - масштаб. Home - центр. F5 / F9 - быстро сохранить / "
       "загрузить. Esc - назад, меню. Графики и НИИ ставят игру на паузу."}};
  for (int j = 0; j < 6; j++) {
    int x = 62 + (j % 2) * 586, y = 123 + (j / 2) * 177;
    label(x, y, docs[j][0], gold);
    wrap(x, y + 30, 550, docs[j][1]);
  }
}
inline void Session::newspaper() {
  tint(0, 0, X, Y, ink, 145);
  plate(151, 30, 978, 663, paper, 0x6a4930);
  frame(165, 43, 950, 635, 0x886948);
  center(640, 55,
         "ЕЖЕДНЕВНАЯ ГАЗЕТА     /     " + date(issue) + "     /     ВЫПУСК " +
             to_string(issue + 1),
         ink);
  box(189, 84, 903, 3, ink);
  big(640 - width("ПРОМЫШЛЕННЫЙ ВЕСТНИК"), 93, "ПРОМЫШЛЕННЫЙ ВЕСТНИК", ink);
  box(189, 144, 903, 4, ink);
  box(189, 151, 903, 1, ink);
  string headlines[] = {"У цеха новый директор",    "Вагоны пришли вовремя",
                        "Механики открывают смену", "Спрос на листовой прокат",
                        "Свет в заводских окнах",   "В ожидании перемен",
                        "Страна на пороге перемен", "За проходной идёт снег"};
  string stories[] = {
      "Приказом управления назначен новый руководитель. В первой смене "
      "работает одна плавильная печь. На складе приёмки оплачена первая машина "
      "железной руды.",
      "Станция отчиталась о прибытии очередного состава. Начальник участка "
      "просит освобождать проезды и не оставлять поддоны у ворот.",
      "В цехе снова пахнет смазкой и горячим металлом. Бригада наладчиков "
      "закончила обход до заводского гудка.",
      "В мастерских обсуждают тонкий лист. Мастера советуют сверить темп "
      "пресса и печи, прежде чем пускать вторую линию.",
      "Энергетики напоминают о контроле пиковой мощности. У диспетчера можно "
      "узнать, сколько ещё станков выдержит сеть.",
      "У киоска с утра очередь за свежими газетами. В столовой спорят о "
      "будущем завода. Начальники смен просят сохранить график.",
      "Завод встречает конец эпохи на рабочем месте. На проходной меняют "
      "таблички. В свободной игре производство продолжается без обязательного "
      "выбора.",
      "Машины идут к воротам медленнее обычного, но цех работает по плану. "
      "Водители передают привет ночной смене."};
  string side[] = {
      "Вечером зальют каток за дворцом культуры. Коньки можно заточить у "
      "стадиона.",
      "После ремонта открылся шахматный клуб. Встреча сборных состоится в "
      "субботу.",
      "На площади начали собирать праздничную сцену. Духовой оркестр ищет "
      "барабанщика.",
      "В читальном зале выставлены старые фотографии заводского посёлка."};
  string ad[] = {
      "В столовую требуется пекарь на утреннюю смену. Справки в бюро "
      "пропусков.",
      "Обменяю два билета в театр на лыжные ботинки 42 размера. Сергей, гараж "
      "N 8.",
      "Найден пропуск в красной обложке. Обратитесь к дежурному на проходной.",
      "Кружок радиолюбителей принимает сломанные приёмники на запчасти."};
  int k = issue <= 6 ? issue : 1 + issue % 5;
  if (issue > 6 && issue % 3 == 0)
    k = 7;
  int h = wrap(196, 178, 500, headlines[k], 0x843d2b);
  h = wrap(196, h + 12, 482, stories[k], ink, 25);
  box(700, 173, 2, 395, 0x886948);
  label(731, 180, "ГОРОДСКАЯ ХРОНИКА", 0x843d2b);
  wrap(731, 218, 341, side[issue % 4], ink, 24);
  box(730, 362, 340, 2, 0x866c54);
  label(731, 383, "ОБЪЯВЛЕНИЯ", 0x843d2b);
  wrap(731, 422, 343, ad[issue / 2 % 4], ink, 24);
  box(196, 417, 480, 2, 0x886948);
  label(196, 439, "СВОДКА ДИСПЕТЧЕРА", 0x843d2b);
  wrap(196, 473, 472,
       issue == 0
           ? "Поставка " + to_string(balance::truckLimit) + " единиц руды с перевозкой стоит " +
             to_string(Factory::orderPrice(1)) + " р. Отгружайте "
             "готовое железо полными машинами."
           : "Итог минувшего дня: " + money(g.log[issue - 1].net()) +
                 " р. Тариф сети без изменений. Подробности в бухгалтерии.",
       ink);
  box(189, 585, 903, 2, ink);
  if (issue && button(195, 611, 170, "< Предыдущий"))
    issue--;
  if (issue < g.day && button(912, 611, 170, "Следующий >"))
    issue++;
  if (button(456, 606, 364, "Вернуться в цех", true, 45)) {
    g.issue = 0;
    closePane();
  }
}
inline void Session::powerDesk() {
  head("ЭНЕРГОСНАБЖЕНИЕ", money(g.available()) + " р. доступно");
  for (int j = 0; j < 3; j++) {
    int x = 62 + j * 390;
    panelBox(x, 124, 360, 122, 0x3e382f);
    label(x + 20, 146,
          j == 0   ? "Работает сейчас"
          : j == 1 ? "Пиковая заявка"
                   : "Лимит предприятия",
          muted);
    big(x + 20, 182,
        (j == 0   ? num(g.load())
         : j == 1 ? num(g.load(true))
                  : to_string(g.powerCap())) +
            " кВт",
        j == 1 && g.load(true) > g.powerCap() ? red : cream);
  }
  progress(65, 272, 1135, g.load() / g.powerCap(), green, 11);
  label(66, 317, "Электричество за смену", muted);
  right(1200, 317, money(g.today.electric) + " р.", gold);
  label(66, 364, "Обычный тариф / овердрайв", muted);
  right(1200, 364, "1 / 12 р. за кВт-ч");
  label(66, 411, "Следующие " + to_string(balance::gridStep) + " кВт", muted);
  right(1200, 411, money(g.powerCost()) + " р.");
  wrap(66, 467, 1050,
       "Если сеть занята, новый цикл ждёт освобождения мощности. Запущенные "
       "операции завершаются. При долге продайте готовую партию. Форсирование "
       "увеличивает нагрузку и тариф.");
  if (g.has(infra_power)) {
    if (button(66, 574, 455,
               "Подключить " + to_string(balance::gridStep) + " кВт / " + money(g.powerCost()) + " р.", true,
               48)) {
      if (g.powerSteps < 1000 && g.invest(g.powerCost()))
        g.powerSteps++;
      else
        tip = "Недостаточно средств или достигнут предел";
    }
  } else if (button(66, 574, 455, "Изучить внешнее энергоснабжение", false,
                    48)) {
    panel = Science;
    branch = 3;
    tech = infra_power;
  }
}
inline void Session::scienceDesk() {
  head("НАУЧНЫЙ ОТДЕЛ", "Уровень " + to_string(g.tier) + "    /    " +
                            to_string(g.science()) + "%    /    " +
                            money(g.available()) + " р.");
  if (panel != Science)
    return;
  for (int k = 0; k < 4; k++)
    if (button(56 + k * 217, 108, 211, branches[k], branch == k, 35)) {
      branch = k;
      ask = -1;
      for (int t = 0; t < GO; t++)
        if (studies[t].branch == k) {
          tech = t;
          break;
        }
    }
  array<int, GO> xx{}, yy{};
  int ct[6] = {};
  for (auto &s : studies)
    if (s.branch == branch)
      ct[s.tier]++;
  int col[6] = {};
  for (int t = 0; t < GO; t++) {
    auto &s = studies[t];
    if (s.branch != branch)
      continue;
    xx[t] = 101 + (2 * (col[s.tier]++) + 1) * 802 / (ct[s.tier] * 2);
    yy[t] = 187 + (s.tier - 1) * 79;
  }
  for (int j = 1; j <= 5; j++) {
    int y = 187 + (j - 1) * 79;
    box(58, y + 39, 844, 1, 0x524738);
    disk(77, y, 18, ink);
    center(77, y - 10, to_string(j), j <= g.tier ? gold : muted);
  }
  for (int t = 0; t < GO; t++)
    if (xx[t]) {
      auto &s = studies[t];
      for (int d : s.deps) {
        Color c = t == tech || d == tech ? gold : 0x80735e;
        if (!xx[d])
          continue;
        if (yy[t] == yy[d]) {
          line(xx[d], yy[d], xx[d], yy[d] - 32, c, 2);
          line(xx[d], yy[d] - 32, xx[t], yy[t] - 32, c, 2);
          line(xx[t], yy[t] - 32, xx[t], yy[t], c, 2);
        } else
          line(xx[d], yy[d], xx[t], yy[t], c, 2);
      }
    }
  for (int t = 0; t < GO; t++)
    if (xx[t]) {
      int x = xx[t], y = yy[t],
          w = std::min(184, 802 / ct[studies[t].tier] - 5);
      auto &s = studies[t];
      bool hot = over(x - w / 2, y - 27, w, 54);
      if (hot && click == 1) {
        tech = t;
        ask = -1;
        click = 0;
      }
      bool done = g.has(t), possible = g.lock(t).empty();
      Color c = g.job(t) >= 0 ? cyan
                : done        ? green
                : possible    ? gold
                              : 0x95836b;
      plate(x - w / 2, y - 25, w, 51,
            t == tech ? 0x714124
            : hot     ? 0x5b4836
            : done    ? 0x3f4a32
                      : 0x28251f,
            t == tech ? orange : c);
      string a = s.name, b = "";
      if (width(a) > w - 10) {
        size_t f = a.find(' ');
        if (f != string::npos) {
          b = a.substr(f + 1);
          a = a.substr(0, f);
        }
      }
      center(x, y - (b.empty() ? 10 : 20), fit(a, w - 8), c);
      if (!b.empty())
        center(x, y, fit(b, w - 8), c);
      if (done)
        box(x - 10, y + 22, 20, 3, green);
    }
  panelBox(920, 107, 300, 548, 0x25231f);
  int x = 937, y = 127;
  if (tech == GO) {
    label(x, y, "ОБЩИЙ УРОВЕНЬ", gold);
    y = wrap(x, y + 47, 264,
             "Открывает следующий ряд во всех четырёх ветках. Изученные "
             "технологии сохраняются. Отдельные узлы оплачиваются независимо.");
  } else {
    auto &s = studies[tech];
    y = wrap(x, y, 261, s.name, gold) + 9;
    y = wrap(x, y, 261, s.story, muted, 20) + 15;
    y = wrap(x, y, 261, s.effect, cream, 20) + 13;
    if (!s.deps.empty()) {
      label(x, y, s.any ? "Нужно любое" : "Требуется", muted);
      y += 24;
      for (int d : s.deps) {
        if (button(x, y, 260, studies[d].name, g.has(d), 28)) {
          tech = d;
          ask = -1;
          return;
        }
        y += 31;
      }
    }
    if (s.excludes >= 0)
      wrap(x, y + 5, 266, "Исключает: " + studies[s.excludes].name, red, 19);
  }
  if (tech != GO || g.tier < 5) {
    int j = g.job(tech);
    string why = g.lock(tech);
    label(x, 527, money(j >= 0 ? g.jobs[j].price : g.tuition(tech)) + " р.",
          gold);
    right(1200, 527, num(double(g.duration(tech)) / 12 / g.science()) + " мин",
          muted);
    if (j >= 0) {
      auto &job = g.jobs[j];
      if (button(x, 557, 264, job.paused ? "Продолжить" : "Приостановить"))
        job.paused ^= 1;
      if (button(x, 598, 264,
                 ask == tech ? "Подтвердить отмену"
                             : "Отменить +" + money(job.price * balance::researchRefundPercent / 100) + " р.")) {
        if (ask == tech) {
          g.cancel(j);
          ask = -1;
        } else
          ask = tech;
      }
    } else if (!why.empty())
      wrap(x, 571, 262, why, g.has(tech) ? green : muted);
    else if (button(x, 572, 263,
                    ask == tech ? "Подтвердить выбор" : "Начать исследование",
                    true, 46)) {
      if (tech == GO && ask != GO) {
        tip = "После перехода останется " +
              money(g.available() - g.tuition(GO)) +
              " р. На закупку руды нужно " + to_string(Factory::orderPrice(1)) + " р.";
        ask = GO;
      } else if (tech != GO && studies[tech].excludes >= 0 && ask != tech)
        ask = tech;
      else {
        tip = g.study(tech);
        ask = -1;
      }
    }
  }
  if (g.tier < 5 && button(58, 561, 280,
                           "Уровень " + to_string(g.tier + 1) + " / " +
                               money(g.tuition(GO)) + " р.",
                           tech == GO, 41)) {
    tech = GO;
    ask = -1;
  }
  label(58, 620, "На паузе до закрытия НИИ", muted);
  for (int j = 0; j < g.slots(); j++) {
    int Y0 = 558 + j * 49;
    auto &jb = g.jobs[j];
    if (jb.id < 0) {
      label(361, Y0 + 10, "Свободный слот", muted);
      continue;
    }
    if (button(354, Y0, 542,
               g.studyName(jb.id) + "  /  " +
                   (jb.paused ? "Пауза"
                              : to_string((g.duration(jb.id) * 100 - jb.work +
                                           g.science() * 20 - 1) /
                                          (g.science() * 20)) +
                                    " с"))) {
      tech = jb.id;
      if (tech != GO)
        branch = studies[tech].branch;
      ask = -1;
    }
    progress(354, Y0 + 34, 542, double(jb.work) / 100 / g.duration(jb.id),
             cyan);
  }
}
inline void Session::market() {
  head("ГРУЗОВЫЕ ВОРОТА", "Счёт   " + money(g.available()) + " р.");
  for (int side = 0; side < 2; side++) {
    label(62, 117 + side * 252, side ? "ОТГРУЗКА" : "ПРИЁМКА", gold);
    for (int j = 0; j < 5; j++) {
      int id = j + 5 * side;
      auto &b = g.docks[id];
      string s = pad(j + 1) + "   " +
                 (b.built ? (b.on ? (side ? "Товары" : products[b.raw].name)
                                  : "Выключен")
                          : "Закрыто");
      if (button(58, 146 + side * 252 + j * 41, 280, s, dock == id, 37)) {
        dock = id;
        qty = balance::truckLimit;
        product = 0;
        ask = -1;
      }
    }
  }
  auto &d = g.docks[dock];
  int j = dock % 5;
  panelBox(360, 118, 850, 513, 0x272621);
  big(387, 139, string(dock < 5 ? "ПРИЁМКА  " : "ОТГРУЗКА  ") + pad(j + 1));
  int fee = j ? fees[j][1] : 300;
  if (!d.built) {
    if (j >= g.dockLimit()) {
      wrap(390, 227, 754,
           "Требуется исследование инфраструктуры: " +
               studies[j == 1   ? infra_dock2
                       : j == 2 ? infra_dock3
                       : j == 3 ? infra_dock4
                                : infra_dock5]
                   .name,
           gold);
      return;
    }
    wrap(390, 221, 730,
         "Строительство стоит " + to_string(fees[j][0]) +
             " р. Подключение оплачивается отдельно. Содержание отключённых "
             "ворот бесплатно. Открытие места делается в режиме проекта.");
    if (button(390, 319, 400, "В проект / " + to_string(fees[j][0]) + " р.",
               true, 45)) {
      plan.begin(g);
      plan.draft.docks[dock].built = 1;
      plan.draft.docks[dock].autoOrder = 0;
      plan.charge(fees[j][0] * 100);
      closePane();
    }
    return;
  }
  if (button(894, 139, 282,
             d.on ? "Отключить бесплатно"
                  : "Подключить / " + to_string(fee) + " р.",
             d.on, 42)) {
    if (d.on && ask != 10) {
      tip = "Повторное подключение: " + to_string(fee) +
            " р. Для отключения нажмите ещё раз";
      ask = 10;
    } else if (d.on) {
      d.on = 0;
      ask = -1;
    } else if (g.invest(100 * fee)) {
      d.on = 1;
      ask = -1;
    } else
      tip = "Недостаточно средств";
  }
  string status = d.truck  ? "В рейсе: " + to_string(d.truck) + " ед."
                  : !d.on  ? "Отключён"
                  : d.wait ? "Пауза: " + to_string((d.wait + 19) / 20) + " с"
                           : "Готов";
  label(390, 205, status, d.truck ? cyan : muted);
  right(1177, 205,
        "Груз " + to_string(d.stock) + " / " + to_string(balance::dockLimit) + "    Рейсов " + to_string(d.trips),
        cream);
  progress(390, 237, 786, (d.stock + d.qty) / double(balance::dockLimit), green, 7);
  if (dock < 5) {
    label(390, 262, "Сырьё / закупка за единицу", muted);
    for (int k = 1; k <= 7; k++) {
      if (button(389 + (k - 1) % 2 * 395, 294 + (k - 1) / 2 * 39, 386,
                 products[k].name + "   " +
                     (g.has(rawTech[k]) ? to_string(products[k].price) + " р."
                                        : "НИИ"),
                 k == d.raw)) {
        if (!g.has(rawTech[k]))
          tip = studies[rawTech[k]].name;
        else if (d.stock || d.truck)
          tip = "Дождитесь пустого дока";
        else
          d.raw = k;
      }
    }
    if (button(785, 411, 386,
               d.autoOrder ? "Автозаказ: " + to_string(balance::truckLimit) + " ед." : "Автозаказ выключен",
               d.autoOrder))
      d.autoOrder ^= 1;
    switcher(390, 481, 264, to_string(qty) + " ед.", qty, 1, balance::truckLimit);
    if (button(661, 481, 511,
               "Заказать за " +
                   to_string(Factory::orderPrice(d.raw, qty)) + " р.",
               true) &&
        !g.order(dock, qty))
      tip = "Проверьте фуру, остаток, место и счёт";
    wrap(390, 547, 750,
         d.autoOrder
             ? "Заказ уходит, когда свободно " + to_string(balance::truckLimit) + " мест и хватает денег. Для "
               "смены сырья отключите автозаказ и дождитесь выгрузки."
             : "Поставки вручную. Стоимость рейса " + to_string(balance::tripBase) + " р. плюс " + to_string(balance::tripUnit) + " р. за единицу.",
         muted);
  } else {
    vector<int> types{0};
    for (int k = 8; k <= 32; k++)
      if (d.count(k))
        types.push_back(k);
    if (std::find(types.begin(), types.end(), product) == types.end())
      product = 0;
    int id =
        int(std::find(types.begin(), types.end(), product) - types.begin());
    if (switcher(390, 268, 495,
                 product ? products[product].name : "Смешанная партия", id, 0,
                 int(types.size()) - 1))
      product = types[id];
    switcher(900, 268, 274, "До " + to_string(qty) + " ед.", qty, 1, balance::truckLimit);
    int n = g.amount(dock, product, qty);
    auto net = g.saleValue(dock, product, qty);
    label(392, 325,
          "Есть " + to_string(d.count(product)) + "    К продаже " +
              to_string(n) + "    Рейс " + to_string(Factory::freight(n)) +
              " р.",
          muted);
    right(1174, 325, "Итог " + money(net) + " р.", net > 0 ? green : gold);
    if (button(390, 364, 784,
               net < 0 && ask != 1 ? "Убыточная партия / продолжить?"
                                   : "Отправить груз",
               true, 46)) {
      if (net < 0 && ask != 1)
        ask = 1;
      else {
        if (!g.sell(dock, product, qty, true))
          tip = "Нет партии или машина занята";
        ask = -1;
      }
    }
    if (g.has(infra_autosale)) {
      label(390, 432, "Автоматическая продажа");
      if (button(680, 427, 210, d.threshold ? "Выключить" : "Включить / " + to_string(balance::truckLimit),
                 d.threshold))
        d.threshold = d.threshold ? 0 : balance::truckLimit;
      switcher(894, 427, 280,
               d.threshold ? to_string(d.threshold) + " ед." : "Выкл.",
               d.threshold, 0, 120, 1);
    } else
      label(390, 432, "Автопродажа открывается на IV уровне в НИИ", muted);
    int a = 0;
    for (int k : types)
      if (k && a < 6) {
        int x = 390 + (a % 2) * 395, y = 486 + a / 2 * 38;
        if (button(x, y, 385,
                   products[k].name + "  " + to_string(d.count(k)) + " x " +
                       to_string(products[k].price),
                   product == k))
          product = k;
        a++;
      }
    if (!a)
      label(390, 510, "Готовая продукция ещё не поступила", muted);
  }
}
inline void Session::reports() {
  head("БУХГАЛТЕРИЯ", "Касса " + money(g.cash) + " р.");
  string kinds[] = {"Сводка", "Доходы", "Расходы", "Производство"};
  for (int i = 0; i < 4; i++)
    if (button(60 + 219 * i, 108, 211, kinds[i], report == i)) {
      report = i;
      metric = prodFilter = scroll = 0;
    }
  if (button(956, 108, 255,
             period == 0   ? "Период: 7 дней"
             : period == 1 ? "Период: 30 дней"
                           : "Всё время")) {
    period = (period + 1) % 3;
    scroll = 0;
  }
  int len = g.day + 1, range = std::min(len, period == 0   ? 7
                                             : period == 1 ? 30
                                                           : len);
  vector<string> cols =
      report == 0
          ? vector<string>{"Прибыль", "Доходы", "Затраты", "Развитие", "Баланс"}
      : report == 1 ? vector<string>{"Выручка", "Продано"}
      : report == 2
          ? vector<string>{"Сырьё", "Перевозка", "Энергия", "Монтаж", "НИИ"}
          : vector<string>{"Выпуск", "В цех", "Продано"};
  for (int i = 0; i < int(cols.size()); i++)
    if (button(60 + i * 153, 155, 146, cols[i], i == metric))
      metric = i;
  if (report == 1 || report == 3) {
    int n = prodFilter ? prodFilter - 7 : 0;
    if (switcher(795, 155, 414, n ? products[n + 7].name : "Все товары", n, 0,
                 25))
      prodFilter = n ? n + 7 : 0;
  }
  auto row = [&](int i, int j) -> Money {
    auto &r = i == g.day ? g.today : g.log[i];
    Money income = 0, produced = 0, sold = 0, used = 0;
    if (report == 1 || report == 3)
      for (int k = 8; k <= 32; k++)
        if (!prodFilter || prodFilter == k) {
          income += Money(r.sold[k]) * products[k].price * 100;
          produced += r.made[k];
          sold += r.sold[k];
          used += r.used[k];
        }
    Money values[][5] = {
        {r.net(), r.sales, r.costs(), r.capital + r.research, r.close()},
        {income, sold * 100},
        {r.raw, r.shipping, r.electric, r.capital, r.research},
        {produced * 100, used * 100, sold * 100}};
    return values[report][j];
  };
  Money lo = 0, hi = 100;
  for (int i = len - range; i < len; i++) {
    auto v = row(i, metric);
    lo = std::min(lo, v);
    hi = std::max(hi, v);
  }
  plate(60, 204, 1150, 201, 0x22241f);
  for (int j = 0; j < 4; j++) {
    int y = 226 + j * 49;
    right(198, y - 9, money(hi - (hi - lo) * j / 3), muted);
    box(214, y, 970, 1, 0x514c3c);
  }
  int ox = 0, oy = 0;
  for (int i = 0; i < range; i++) {
    int x = 221 + i * 950 / std::max(1, range - 1),
        y = 226 + int(147. * (hi - row(len - range + i, metric)) / (hi - lo));
    if (i)
      line(ox, oy, x, y, gold, 2);
    disk(x, y, 4, orange);
    if (i % std::max(1, (range + 10) / 11) == 0)
      center(x, 379, to_string(len - range + i + 1), muted);
    ox = x;
    oy = y;
  }
  label(64, 417, "День", muted);
  for (int j = 0; j < int(cols.size()); j++)
    right(323 + j * 215, 417, cols[j], j == metric ? gold : muted);
  scroll = std::clamp(scroll, 0, std::max(0, range - 6));
  for (int i = 0; i < 6 && i + scroll < range; i++) {
    int d = len - i - scroll - 1, y = 445 + i * 27;
    if (i % 2 == 0)
      box(60, y - 2, 1150, 26, 0x453b2f);
    label(67, y, to_string(d + 1) + (d == g.day && !g.closed ? " *" : ""));
    for (int j = 0; j < int(cols.size()); j++) {
      auto v = row(d, j);
      right(323 + j * 215, y, money(v),
            v < 0         ? red
            : j == metric ? green
                          : cream);
    }
  }
  label(60, 628,
        report == 3 ? "В штуках. В цех - отправлено в обработку."
                    : "* Текущий день. Развитие включает НИИ и монтаж.",
        muted);
  if (button(908, 622, 140, "Раньше"))
    scroll = std::min(std::max(0, range - 6), scroll + 6);
  if (button(1058, 622, 150, "Позже"))
    scroll = std::max(0, scroll - 6);
}
inline void Session::summary() {
  panelBox(255, 66, 770, 570);
  big(301, 99, "ИТОГИ СМЕНЫ");
  right(973, 115, date(g.day), gold);
  auto &r = g.today;
  int y = 185;
  auto row = [&](string s, Money n, Color c = cream) {
    label(301, y, s, c);
    right(971, y, money(n) + " р.", c);
    y += 43;
  };
  row("Продажи", r.sales);
  row("Сырьё и перевозка", -r.raw - r.shipping);
  row("Электричество", -r.electric);
  row("Прибыль производства", r.net(), r.net() >= 0 ? green : red);
  row("Строительство и наука", -r.capital - r.research);
  row("Изменение счёта", g.cash - r.opening);
  row("Баланс", g.cash, gold);
  if (button(302, 533, 667, "Следующий день", true, 52)) {
    g.tomorrow();
    issue = g.day;
    panel = Paper;
    autosave();
  }
}
inline void Session::maps() {
  head("ДИСПЕТЧЕРСКАЯ", "Средние с начала смены");
  int keys[] = {-1, infra_prodmap, infra_logmap, infra_powermap};
  string list[] = {"Обычный вид", "Загрузка станков", "Транспорт", "Энергия"};
  for (int i = 0; i < 4; i++)
    if (button(60 + i * 290, 125, 279,
               list[i] + (g.has(keys[i]) ? "" : "  /  НИИ"), layer == i, 42)) {
      if (g.has(keys[i])) {
        layer = i;
        closePane();
        return;
      }
      tech = keys[i];
      branch = 3;
      panel = Science;
      return;
    }
  wrap(64, 188, 1096,
       "Зелёный - высокая загрузка. Жёлтый - ожидание. Красный - затор или "
       "дефицит. Карта сети показывает фактическую нагрузку. Для настройки "
       "выберите объект.",
       muted);
  if (!g.has(infra_dispatch)) {
    label(64, 303,
          "Подробная статистика откроется после исследования диспетчеризации "
          "на IV уровне.",
          gold);
    return;
  }
  vector<int> list2 = g.live;
  std::stable_sort(list2.begin(), list2.end(), [this](int a, int b) {
    auto lost = [](auto &v) {
      return v.machine() ? v.elapsed - v.active : v.blocked;
    };
    return lost(g.b[a]) > lost(g.b[b]);
  });
  label(70, 265,
        "Участок                          Загрузка               Блокировка, с "
        "           Мощность, кВт          Передано");
  scroll = std::clamp(scroll, 0, std::max(0, int(list2.size()) - 8));
  for (int j = 0; j < 8 && j + scroll < int(list2.size()); j++) {
    int i = list2[j + scroll], y = 294 + j * 38;
    auto &v = g.b[i];
    if (button(65, y, 245,
               names[v.kind] + "  " + to_string(i % W) + "/" +
                   to_string(i % N / W))) {
      cx = gx(i);
      cy = gy(i);
      sel = i;
      chan = 0;
      panel = Inspect;
      return;
    }
    label(350, y + 6, to_string(v.active * 100 / std::max(1, v.elapsed)) + "%");
    label(555, y + 6, num(v.blocked / 20.));
    label(810, y + 6, num(g.watts(v) / 1e6));
    label(1050, y + 6, to_string(v.moved));
  }
  if (button(69, 610, 142, "Назад"))
    scroll -= 8;
  if (button(226, 610, 142, "Дальше"))
    scroll += 8;
}

inline void Session::recipeDesk() {
  head("ТЕХНОЛОГИЧЕСКИЕ КАРТЫ", to_string(recipeCount) + " рецептов    /    цена за единицу");
  int page = (book - 1) / 10;
  if (button(60, 113, 80, "<")) {
    page = (page + 2) % 3;
    book = page * 10 + 1;
  }
  if (button(425, 113, 80, ">")) {
    page = (page + 1) % 3;
    book = page * 10 + 1;
  }
  center(282, 119, "Страница " + to_string(page + 1) + " / 3");
  for (int k = page * 10 + 1; k <= std::min(recipeCount, page * 10 + 10); k++) {
    int y = 164 + (k - 1) % 10 * 47;
    int a = recipes[k].result;
    if (button(60, y, 445, "", k == book, 42))
      book = k;
    part(86, y + 20, a);
    label(110, y + 11,
          fit(products[a].name + (recipes[k].machine == Multi ? "  /  4 в 1" : ""), 320), cream);
    right(488, y + 11, to_string(products[a].price), gold);
  }
  auto &r = recipes[book];
  Node v;
  v.kind = r.machine;
  panelBox(527, 113, 678, 535, 0x26231e);
  int x = 555;
  part(x + 9, 159, r.result);
  label(x + 32, 148, products[r.result].name, gold);
  right(1175, 148, to_string(products[r.result].price) + " р.");
  label(x, 196,
        names[v.kind] + "   /   " + num(r.duration * 5. / g.speedPct(v, book)) +
            " с   /   Выход " + to_string(r.count) + " шт.",
        cyan);
  label(x, 244, "ВХОДЫ", muted);
  for (int j = 0; j < int(r.inputs.size()); j++) {
    int i = r.inputs[j], u = x + (j % 2) * 306, y = 277 + (j / 2) * 45;
    part(u + 12, y + 16, i);
    if (button(u + 29, y, 265, products[i].name)) {
      if (i > 7) {
        book = i - 7;
        return;
      }
      tip = "Закажите сырьё в левом доке";
    }
  }
  box(x, 380, 612, 1, 0x72604b);
  bool ready = g.recipe(book, v);
  label(x, 399, ready ? "Доступно для производства" : "Нужны технологии",
        ready ? green : gold);
  for (int j = 0; j < int(r.tech.size()); j++) {
    int t = r.tech[j];
    if (button(x + (j % 2) * 310, 438 + j / 2 * 44, 302, studies[t].name,
               g.has(t), 38)) {
      tech = t;
      branch = studies[t].branch;
      panel = Science;
      ask = -1;
      return;
    }
  }
  wrap(x, 580, 612,
       book == 22 ? "Закрепите кремний в канале печи II до подачи песка."
                  : "Нажмите на компонент, чтобы найти его рецепт. Кнопки "
                    "технологий открывают нужный раздел НИИ.",
       muted);
}
