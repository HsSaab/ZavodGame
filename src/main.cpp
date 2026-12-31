#include "platform.h"
#include "session.h"
#include "test.h"

struct DesktopGame : Regression {
  SDL_Window *win = nullptr;
  SDL_Renderer *renderer = nullptr;
  string version() override { return "0.3"; }
  string engine() override { return "SDL2"; }
  string keyName(int k) override {
    return SDL_GetScancodeName((decltype(SDL_GetScancodeFromName("")))k);
  }
  void textMode(bool active) override {
    if (active) SDL_StartTextInput();
    else SDL_StopTextInput();
  }
  void apply() override {
    SDL_SetWindowFullscreen(win, 0);
    SDL_SetWindowSize(win, 1280 + opt.size * 320, 720 + opt.size * 180);
    if (opt.full)
      SDL_SetWindowFullscreen(win, 4097);
    if (SDL_RenderSetVSync(renderer, opt.sync) && opt.sync) {
      opt.sync = 0;
      tip = "VSync недоступен";
    }
  }
  void yard() override {
    static std::vector<Color> yard = [this]() {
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
  }
  int start(int argc, char **argv) {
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
      initialize(".");
      using Clock = std::chrono::steady_clock;
      auto prev = Clock::now();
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
          if (e.type == 0x303) enterText((char *)bytes + 12);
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
        advanceUs(int64_t(dt * 1000000));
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
    return 0;
  }
};

int main(int argc, char **argv) {
  DesktopGame app;
  return app.start(argc, argv);
}
