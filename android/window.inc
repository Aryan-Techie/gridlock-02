// The game's window on a phone. Included at the end of gridlock.cpp in place of the Cocoa one: starts the game, draws picture after picture, and gives fingers and
// gamepads to it. No mouse is caught, and instead of a timer in the graphics chip a watch over whole pictures decides how finely it draws.
static double now() { return gwNow(); }
#include "governor.inc"

struct Window {
  Held held;
  Governor gov;
  Pacer pace;
  bool quit = false, ready = false, fresh = true;
  int pw = 1, ph = 1, pictures = 0;
  double last = 0, since = 0;  // since: when it had loaded

  void away() {
    held.none(game.in);
    touch.none();
    gamepad.none();
    front.press = false;
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
    if (ready) {  // nobody knows whether the system lets it live: written now, and going on afterwards
      saves.quit();
      saves.off = false;
    }
  }
  void event(const GwEvent &e) {
    if (e.type == GwEvent::PLACE) fresh = true;
    if (e.type == GwEvent::CLOSE) quit = true;
    if (e.type == GwEvent::AWAY || e.type == GwEvent::CLOSE) ready ? choice.through() : choice.aside();
    if (bench.on) {  // it has a game of its own, which nobody pauses or saves
      bench.broken |= e.type == GwEvent::PLACE || e.type == GwEvent::AWAY;
      if (e.type == GwEvent::KEY && e.down) bench.type(e.code);
      return;
    }
    if (e.type == GwEvent::AWAY) away();
    if (e.type == GwEvent::KEY && ready) {
      if (e.code == 53 && e.down && game.mode == Game::TITLE && front.page == Front::HOME) {  // "back" on the title leaves
        quit = true;
        return;
      }
      if (e.code != 53) gPad = gTouch = touch.on = false;  // a keyboard is there after all
      held.set(e.code, e.down, game.in);
    }
  }
  void place() {
    if (!fresh) return;
    fresh = false;
    gwSize(pw, ph);
  }
  void picture() {
    const double t0 = now();
    const float ms = last > 0 ? (float)(t0 - last) * 1000 : 16.7f;
    last = t0;
    place();
    pace.screen(gwHz());
    const float dt = pace.step(t0);  // in whole beats of the screen: the bare time between two pictures trembles, and everything that moves would tremble with it
    gamepad.frame(game.in, dt, game.mode);
    if (gPad) touch.on = false;
    gWatch.start();
    const View v = game.advance(dt);
    game.mix();
    game.draw(v, dt, 0, pw, ph, R.scale);
    gWatch.stop();
    game.bill(0, pw, ph);
    if (const int e = gov.every; game.mode == Game::PLAY || game.mode == Game::REPLAY) {
      gov.step(ms, (float)(now() - t0) * 1000, 1000.f / (float)std::max(30., gwHz()));
      R.scale = gov.scale, R.lite = gov.lite;
      if (e != gov.every) gwSwapEvery(gov.every);
    }
    if (choice.trying && (game.mode != Game::TITLE || front.page != Front::HOME || now() - since > 30)) choice.through();  // he has got somewhere, or had the time to
    if (static bool want = choice.want; want != choice.want) want = choice.want, fprintf(stderr, "chosen for the next start: the %s picture\n", want ? "new" : "old");  // tools/phone/emulator.sh waits for that
    static const bool log = true;
    if (static double t = 0, n = 0, cpu = 0; log) {
      n++;
      cpu += now() - t0;
      if (t0 - t > 5) {
        if (t > 0) fprintf(stderr, "%.0f pictures a second, processor %.1f ms, drawn at %.0f%%%s, every %d\n", n / (t0 - t), cpu / n * 1000, R.scale * 100, R.lite ? " lite" : "", gov.every);
        t = t0, n = cpu = 0;
      }
    }
    gwSwap();
    pictures++;
  }
  void loading(float k) {
    static double t0 = now(), said = -1;
    static const bool all = getenv("GRIDLOCK_BENCH");
    if (const double t = now(); all || t - said > .9 || said < 0) said = t, fprintf(stderr, "loading %.0f%% after %.1f s\n", k * 100, t - t0);
    gwPump();
    if (quit) _exit(0);
    choice.note(fmt("loading, %.0f %%", k * 100));
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    gwSwap();
  }
  void run();
};
static Window window;
void Window::run() {
  gTouch = touch.on = true;
  gwFinger = [](int what, int id, float x, float y) {
    if (!window.ready) return;
    x *= ink.W, y *= ink.H;
    const int m = game.mode;
    if (bench.on) {
      if (what == 2) bench.hit(x, y);
      return;
    }
    if (what == 0)
      touch.down(id, x, y, m);
    else if (what == 1)
      touch.move(id, x, y, m);
    else
      touch.up(id, m, what == 3);
  };
  if (!gwOpen(0, 0, "Gridlock '02", [](const GwEvent &e) { window.event(e); })) gwFail("This device has no OpenGL ES 3.1.");
  R.tier = 0;
  R.budget = 0;  // how finely it is drawn is up to governor.inc alone
  const double t0 = now();
  saves.open(Saves::folder());
  trial::Order o;
  if (const char *w = getenv("GRIDLOCK_BENCH")) o.read(w);
  gPhone = choice.start(saves.dir, o.picture);
  fprintf(stderr, "the %s picture%s%s\n", gPhone ? "new" : "old", choice.back ? ", for the new one did not get through its start: " : "", choice.back ? choice.fell.c_str() : "");
  game.init([this](float k) { loading(k); });
  game.warm(0, pw, ph, 1, [this](float k) { loading(.95f + .05f * k); });
  if (R.phone) {
    choice.note("the first picture");
    if (const std::string e = game.proof(0, pw, ph); !e.empty()) giveUp("The new picture does not work here: " + e);
  }
  bench.loaded = now() - t0;
  fprintf(stderr, "loaded in %.1f s, %d programs for the graphics chip took %.1f s of them\n", bench.loaded, gProgs.n, gProgs.took);
  game.in = Input();
  R.scale = gov.scale;
  gov.every = gov.least = gwHz() > 100 ? 2 : 1;
  gwSwapEvery(gov.every);
  ready = true, since = now();
  choice.note("the title");  // the new picture has got through once he has come to a page of the menu or into the game, for then he can choose again: see picture()
  snd.start();
  while (!quit && !front.quit) {
    gwPump();
    if (quit) break;
    ears.away = !gwActive();
    if (!gwSeen()) continue;
    if (!gwActive() && game.mode == Game::PLAY) away();
    if (bench.due()) {
      choice.through();
      bench.run(pw, ph, [this] {
        gwPump();
        place();
        return !quit;
      });
      gwSwapEvery(gov.every);
      last = 0;
      continue;
    }
    picture();
  }
  choice.through();  // whoever leaves by himself has nothing against the picture
  saves.quit();
  snd.stop();
  gwClose();
  W.shut();
}
void gridlockMain() { window.run(); }
