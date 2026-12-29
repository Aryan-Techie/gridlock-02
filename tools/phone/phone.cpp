// Runs the Android app itself (android/app.cpp and window.inc, not a copy) on Linux and treats it as Android does: starts it with the phone held upright, turns it, takes the screen away and gives it back, opens it like
// a phone that folds, pulls out the headphones, taps, swipes, plugs in a gamepad, and ends it. Prints what went wrong. See phone.sh, which plays these starts one after the other, all with one folder of saved things:
//   old       a new app: it has the picture of the PC's renderer. In OPTIONS he chooses the new one
//   new       the next start has it, and all the same things happen to it
//   refused   a driver does not take one of its shaders, and the app ends while it loads
//   after     the start after that has the old picture and says so. He chooses the new one again, and quits
//   quits     he starts with the new one again, looks at the title and leaves. Nor is that a start that did not get through
//   lost      it starts once more, and in the middle of the street the graphics chip is taken away. That ends the app, but it is not held against the new picture
#include "../../gridlock.cpp"
#include <dlfcn.h>
#include <map>
#include <set>
namespace lab {
#include "../lab/png.inc"
}
#include "system.inc"
extern "C" void ANativeActivity_onCreate(ANativeActivity *, void *, size_t);
// These two go in the place of the driver's own: a chip that has been taken away
static std::atomic<bool> chipLost{false};
extern "C" unsigned eglSwapBuffers(void *d, void *s) {
  static const auto real = (unsigned (*)(void *, void *))dlsym(RTLD_NEXT, "eglSwapBuffers");
  return chipLost ? 0 : real(d, s);
}
extern "C" int eglGetError() {
  static const auto real = (int (*)())dlsym(RTLD_NEXT, "eglGetError");
  return chipLost ? 0x300E : real();  // EGL_CONTEXT_LOST
}

namespace phone {
static ANativeActivity act;
static ANativeActivityCallbacks cb;
static AInputQueue *queue = nullptr;
static int bad = 0;
static bool ok(bool good, const char *f, ...) {
  char b[512];
  va_list v;
  va_start(v, f);
  vsnprintf(b, sizeof b, f, v);
  va_end(v);
  say("%s %s", good ? "ok   " : "WRONG", b);
  bad += !good;
  return good;
}
static void send(AInputEvent *e) {
  {
    std::lock_guard<std::mutex> g(queue->m);
    queue->ev.push_back(e);
  }
  if (ALooper *l = queue->at) l->cv.notify_all();
}
static std::vector<AInputEvent::P> held;
static void finger(int what, int id, float fx, float fy) {  // 0 down, 1 move, 2 up, 3 taken away by the system; shares of the screen
  AInputEvent *e = new AInputEvent;
  e->type = AINPUT_EVENT_TYPE_MOTION, e->source = AINPUT_SOURCE_TOUCHSCREEN;
  size_t i = 0;
  while (i < held.size() && held[i].id != id) i++;
  if (i == held.size()) held.push_back({id, 0, 0});
  if (what < 2) held[i].x = fx * W, held[i].y = fy * H;
  e->p = held;
  const int ix = (int)i << AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
  e->action = what == 1 ? AMOTION_EVENT_ACTION_MOVE : held.size() == 1 ? (what ? AMOTION_EVENT_ACTION_UP : AMOTION_EVENT_ACTION_DOWN) : (what ? AMOTION_EVENT_ACTION_POINTER_UP : AMOTION_EVENT_ACTION_POINTER_DOWN) | ix;
  if (what == 3) e->action = AMOTION_EVENT_ACTION_CANCEL;
  if (what > 1) held.erase(held.begin() + i);
  send(e);
}
static void key(int code, int source = AINPUT_SOURCE_KEYBOARD) {
  for (int a : {AKEY_EVENT_ACTION_DOWN, AKEY_EVENT_ACTION_UP}) {
    AInputEvent *e = new AInputEvent;
    e->type = AINPUT_EVENT_TYPE_KEY, e->source = source, e->action = a, e->key = code;
    send(e);
    gwSleep(.05);
  }
}
static void stick(float lx, float ly) {
  AInputEvent *e = new AInputEvent;
  e->type = AINPUT_EVENT_TYPE_MOTION, e->source = AINPUT_SOURCE_JOYSTICK, e->action = AMOTION_EVENT_ACTION_MOVE;
  e->p.push_back({0, 0, 0});
  e->axis[AMOTION_EVENT_AXIS_X] = lx, e->axis[AMOTION_EVENT_AXIS_Y] = ly;
  send(e);
}
static bool until(const std::function<bool()> &f, double most) {
  for (const double t = gwNow(); gwNow() - t < most; gwSleep(.01), serve())
    if (f()) return true;
  return false;
}
static int shown() { return ::window.pictures; }
static void frames(int n) {
  const int a = shown();
  until([&] { return shown() >= a + n; }, 60);
}
static void tap(float fx, float fy) {
  finger(0, 0, fx, fy);
  frames(2);
  finger(2, 0, fx, fy);
  frames(2);
}
static void poke(float x, float y) {  // the same while nobody counts the pictures. x, y: in units of the canvas
  finger(0, 0, x / ink.W, y / ink.H);
  gwSleep(.05);
  finger(2, 0, 0, 0);
  gwSleep(.05);
}
static bool spot(int id) {  // something on a page of the menu, by its number
  for (const auto &q : front.spots)
    if (q.id == id) return tap((q.x + q.w * .5f) / ink.W, (q.y + q.h * .5f) / ink.H), true;
  return false;
}
static bool heard(const char *s) {
  std::lock_guard<std::mutex> g(saidLock);
  return said.find(s) != std::string::npos;
}
static float took(const std::function<void()> &f) {
  const double a = gwNow();
  f();
  return (float)(gwNow() - a) * 1000;
}
static void window(bool on) {
  if (on)
    cb.onNativeWindowCreated(&act, newWindow());
  else {
    const float ms = took([] { cb.onNativeWindowDestroyed(&act, (ANativeWindow *)(uintptr_t)xw); });
    endWindow();
    ok(ms < 1500, "the screen was let go of in %.0f ms", ms);
  }
}
static void inGame(const std::function<void()> &f, bool wait = true) {  // done on the game's thread, before its next picture
  std::unique_lock<std::mutex> l(errand.m);
  errand.f = f;
  const int mine = ++errand.asked;
  if (errand.who) l.unlock(), ALooper_wake(errand.who), l.lock();
  if (wait) errand.cv.wait_for(l, std::chrono::seconds(60), [&] { return errand.done >= mine; });
}
// What the game does with the driver, written down on its own thread: how often a picture turns to another target, how often one is made, how often somebody waits for the chip, how large the pictures were
static struct Watch {
  GLuint fb = ~0u;
  long turns = 0, made = 0, waits = 0;
  int from = 0;
  std::set<int> widths;
  void begin() {
    inGame([this] {
      static auto bind_ = gw_glBindFramebuffer;
      static auto gen_ = gw_glGenFramebuffers;
      static auto finish_ = gw_glFinish;
      static Watch *it = this;
      if (static bool on = false; !on) {
        on = true;
        gw_glBindFramebuffer = [](GLenum t, GLuint f) {
          if (t != GL_READ_FRAMEBUFFER && f != it->fb) it->fb = f, it->turns++;
          if (!f) it->widths.insert(R.W);
          bind_(t, f);
        };
        gw_glGenFramebuffers = [](GLsizei n, GLuint *f) { it->made += n, gen_(n, f); };
        gw_glFinish = [] { it->waits++, finish_(); };
      }
      turns = made = waits = 0, from = shown(), widths.clear();
    });
  }
} watch;
static void clean(const char *when) {  // no call that the driver has refused
  GLenum e = 0;
  inGame([&] { e = ((GLenum(APIENTRY *)())gwGL("glGetError"))(); });
  ok(!e, "no OpenGL error %s (%x)", when, e);
}
static bool page(Front::Page p) {
  return until([p] { return game.mode == Game::TITLE && front.page == p && !bench.on; }, 30);
}
static bool press(const char *word) {  // a line of the menu
  const auto it = front.items();
  for (size_t i = 0; i < it.size(); i++)
    if (strstr(it[i].first, word)) return spot((int)i);
  return false;
}
static std::string kept(const char *name) {  // a file beside the saved game
  std::string s;
  if (FILE *f = fopen((saves.dir + "/" + name).c_str(), "rb")) {
    char b[500];
    s.assign(b, fread(b, 1, sizeof b, f)), fclose(f);
  }
  return s;
}
// OPTIONS lets him choose, says what it means, and writes it down at once. Leaves the page open
static void choose() {
  ok(press("OPTIONS") && page(Front::OPTIONS), "OPTIONS opens");
  const int line = 200 + front.line(Front::O_PICTURE);
  frames(3);
  ok(choice.offered && !choice.want && kept("picture.trying").empty(), "it has a line for the picture, and that says OLD PICTURE");
  ok(spot(line) && choice.want && !R.phone && kept("picture.txt") == "new\n" && choice.words().find("QUIT") != std::string::npos, "a tap: NEW PICTURE, kept, and \"%s\"", choice.words().c_str());
  frames(2);
  picture("options");
  ok(spot(line) && !choice.want && kept("picture.txt") == "old\n" && choice.words().empty(), "another one: OLD PICTURE, and nothing more to say");
  ok(spot(line) && choice.want, "and once more NEW PICTURE");
  ok(spot(200 + front.line(Front::O_COST)) && gWatch.on, "Cost of a picture is shown from here on");
}
// The speed test without a cable, as somebody would do it who only has his thumbs: from the title to the results on the clipboard, and back.
static void speed() {
  using B = trial::Bench;
  const bool own = R.phone;
  if (own) {
    ok(press("OPTIONS") && page(Front::OPTIONS) && front.line(Front::O_LOOK) == front.opts() && choice.words().empty(), "OPTIONS opens, without the quality of the other picture");
    frames(2);
    ok(kept("picture.trying").empty() && !choice.trying, "and with that the new picture has got through its start");
  }
  ok(spot(200 + front.line(Front::O_TEST)) && page(Front::TEST), "Speed test opens the page of the tests");
  ok(Front::trials().size() == (own ? 2 : 5), "there are %d of them", (int)Front::trials().size());
  frames(3);
  picture("tests");
  if (!own) {  // he looks at the three pictures of the street, and goes back before Times Square
    spot(304);
    for (const char *look : {"own", "simple", "rich"}) {
      const bool there = until([] { return bench.on && bench.doing == B::SHOWS; }, 120);
      gwSleep(3);  // until there are pictures of it
      if (ok(there, "he sees the street, %s", look)) picture((std::string("show_") + look).c_str());
      poke(400, 300);
      until([] { return bench.doing != B::SHOWS; }, 10);
    }
    key(AKEYCODE_BACK);
    ok(page(Front::TEST) && !trial::told.empty(), "BACK ends it, and the page of the tests is there again");
  }
  // a test, with as few pictures as it can have
  front.test = own ? "long,n=4,rounds=1,only=street" : "look=rich,n=4,only=street";
  const bool begun = until([] { return bench.on; }, 10);
  poke(400, 300);
  ok(begun && until([] { return bench.doing == B::PAGE; }, 200), "a test runs to its end, and a thumb on the glass does not stop it");
  gwSleep(.5);
  picture("results");
  poke(300, 300);
  gwSleep(.3);
  ok(bench.doing == B::PAGE, "the page stays when it is touched beside the buttons");
  auto copy = [own](const char *how, const std::function<void()> &touch_) {
    java::board.clear(), bench.heard.clear();
    touch_();
    until([] { return bench.heard.find("Copied") == 0; }, 6);
    bool all = java::board.size() < 21000 && !java::orphan;
    for (const char *line : {"\nplace name=street", own ? "\nwhole place=street" : "\nweight place=street", own ? " picture=new" : " picture=old", own ? "\ncosts place=street " : "\n"}) all &= java::board.find(line) != std::string::npos;
    ok(all, "%s puts %d letters on the clipboard, and they say which picture was measured", how, (int)java::board.size());
  };
  copy("COPY THE RESULTS", [] { poke(bench.copies.x + 50, bench.copies.y + 20); });
  gwSleep(.3);
  picture("copied");
  java::refuses = true, java::board.clear(), bench.heard.clear();
  poke(bench.copies.x + 50, bench.copies.y + 20);
  ok(until([] { return !bench.heard.empty(); }, 5) && java::board.empty() && bench.heard.find("could not") != std::string::npos && !java::thrown, "when Java refuses, he is told so");
  java::refuses = false;
  poke(bench.goes.x + 50, bench.goes.y + 20);
  if (own) {
    gwSleep(.5);
    ok(bench.doing == B::PAGE, "NEXT PAGE leads to what each piece costs");
    picture("pieces");
    poke(bench.goes.x + 50, bench.goes.y + 20);
  }
  ok(page(Front::TEST), "DONE leads back to the page of the tests");
  frames(2);
  copy("the last line of that page", [] { spot(300 + (int)Front::trials().size()); });
  frames(2);
  picture("tests_after");
  key(AKEYCODE_BACK);
  if (FILE *f = fopen(("work/phone/" + which.substr(0, which.size() - 1) + ".message").c_str(), "w")) fputs(java::board.c_str(), f), fclose(f);  // what he pastes, for phone.sh
  const bool up = page(Front::OPTIONS);
  key(AKEYCODE_BACK);
  ok(up && page(Front::HOME), "BACK and BACK: the title");
  frames(2);
}
// The start: held upright, turned while it begins, and touched while the city is being built.
static bool begins() {
  static std::string home = std::string(getcwd(nullptr, 0)) + "/work/phone/data";
  act.callbacks = &cb, act.env = java::env(), act.clazz = (jobject)1, act.internalDataPath = home.c_str(), act.sdkVersion = 34;
  mkdir(act.internalDataPath, 0700);
  const int w = W, h = H;
  std::swap(W, H);  // upright
  ANativeActivity_onCreate(&act, nullptr, 0);
  cb.onResume(&act);
  cb.onInputQueueCreated(&act, queue = new AInputQueue);
  window(true);
  cb.onWindowFocusChanged(&act, 1);
  gwSleep(.4);
  W = w, H = h;
  cb.onNativeWindowResized(&act, (ANativeWindow *)(uintptr_t)xw);
  // whoever touches the screen while the city is being built gets no answer yet, but Android has to get one, or it calls the app dead
  float worst = 0;
  const bool there = until(
      [&] {
        finger(0, 0, .98f, .02f);
        finger(3, 0, 0, 0);
        worst = std::max(worst, took([] { until([] { return queue->idle(); }, 60); }));
        return heard("loaded in");
      },
      900);
  if (!ok(there, "loaded")) return false;
  ok(worst < 250, "a touch while it loads is answered within %.0f ms", worst);
  frames(4);
  ok(bw > bh, "the picture is wide after the phone was turned: %dx%d", bw, bh);
  ok(kept("picture.trying") == (R.phone ? "the title\n" : ""), "%s", R.phone ? "the new picture is on trial until he has got somewhere" : "nothing is on trial");
  ok(picture("title") > 8, "the title is not black");
  ok(until([] { return gSpeaker.peak > .01f; }, 20), "music plays, peak %.2f", gSpeaker.peak.load());
  return true;
}
static void ends() {  // the system closes the app, or takes it from the screen because he has quit
  say("worst sound callback %.2f ms, drawn at %.0f%%, lite %d, every %d", gSpeaker.worst.load(), R.scale * 100, R.lite, ::window.gov.every);
  ok(until([] { return queue->idle(); }, 1), "every touch was answered");
  if (finished) say(bad ? "%d THINGS WRONG" : "all good", bad);
  cb.onPause(&act);
  if (finished) ok(false, "he has quit, and the app is still there: who taps it again at once gets a window without a game");
  window(false);
  cb.onInputQueueDestroyed(&act, queue);
  say(bad ? "%d THINGS WRONG" : "all good", bad);
  java::finishing = true;
  cb.onDestroy(&act);  // does not come back
}
// On foot, on the board, looked round, paused; and the governor finds its rung meanwhile, for here every picture takes long
static void street() {
  auto pad = [&](float dx, float dy) { tap((ink.W - dx) / ink.W, (ink.H - dy) / ink.H); };
  until([] { return !missions.talking(); }, 20);
  ok(hero.mode == PM_FOOT, "a new game begins on foot");
  watch.begin();
  const vec3 at = hero.p;
  finger(0, 0, .14f, .72f);
  finger(1, 0, .14f, .52f);
  frames(30);
  finger(0, 1, .7f, .4f);
  const float yaw = mcam.yaw;
  for (int i = 1; i <= 8; i++) finger(1, 1, .7f + .02f * i, .4f), frames(1);
  picture("walk");
  finger(2, 1, 0, 0);
  finger(2, 0, 0, 0);
  ok(len(hero.p - at) > .5f, "walked %.1f m with the stick", len(hero.p - at));
  ok(fabsf(mcam.yaw - yaw) > .1f, "looked round by %.0f degrees", (mcam.yaw - yaw) * 57.3f);
  pad(player.nearVeh >= 0 ? 436 : 336, 92);
  ok(until([] { return hero.mode == PM_BOARD; }, 20), "onto the board");
  frames(12);
  const vec3 start = hero.p;
  for (int i = 0; i < 3; i++) pad(266, 104), frames(8);
  ok(hero.mode == PM_BOARD && len(hero.p - start) > .5f, "rolled %.1f m on the board", len(hero.p - start));
  picture("board");
  pad(372, 184);
  ok(until([] { return hero.mode == PM_FOOT; }, 20), "stepped off");
  frames(12);
  if (R.phone) {
    until([] { return watch.widths.size() > 2; }, 30);
    inGame([] {
      const long n = shown() - watch.from;
      ok(watch.turns <= 2 * n + 2 && watch.turns >= 2 * n - 2, "%ld pictures, and each of them has two passes (%ld turns to another target)", n, watch.turns);
      ok(!watch.made && !watch.waits && watch.widths.size() > 2, "%d rungs: nothing was made for them, and nobody has waited for the chip (%ld, %ld)", (int)watch.widths.size(), watch.made, watch.waits);
    });
  }
  clean("in the street");
  key(AKEYCODE_BACK);
  ok(until([] { return game.mode == Game::PAUSE; }, 10), "BACK pauses");
  frames(3);
  picture("pause");
  key(AKEYCODE_BACK);
  ok(until([] { return game.mode == Game::PLAY; }, 10), "BACK goes on");
}
// Another app in front, twice: once only for a moment, once with the screen taken away. Then the headphones, a new window in the same process, and a phone that is unfolded
static void trouble() {
  cb.onWindowFocusChanged(&act, 0);
  frames(3);
  ok(game.mode == Game::PAUSE, "something in front of the game pauses it");
  cb.onWindowFocusChanged(&act, 1);
  inGame([] { gWatch.on = false; });  // that line changes all the time
  frames(16);                         // the menu has come to rest
  const std::vector<uint8_t> was = points();
  const float ms = took([] { cb.onPause(&act); });
  ok(ms < 100, "onPause came back after %.0f ms", ms);
  window(false);
  gwSleep(.3);
  const int n0 = shown();
  const long s0 = gSpeaker.samples;
  gwSleep(1);
  ok(shown() == n0, "no pictures behind another app (%d)", shown() - n0);
  ok(gSpeaker.samples == s0, "no sound behind another app");
  window(true);
  cb.onResume(&act);
  cb.onWindowFocusChanged(&act, 1);
  frames(6);
  ok(shown() > n0 + 2 && picture("back") > 8, "pictures again");
  const std::vector<uint8_t> is = points();
  size_t off = 0;
  for (size_t i = 0; i < is.size() && i < was.size(); i++) off += abs(is[i] - was[i]) > (R.phone ? 0 : 3);  // the exposure of the PC's picture is never quite still
  if (!ok(is.size() == was.size() && off <= (R.phone ? 0 : is.size() / 500), "and it is the picture from before (%.3f %% of it differ)", 100. * off / is.size())) save("before", was);
  inGame([] { gWatch.on = true; });
  ok(gSpeaker.samples > s0, "sound again");
  ok(game.mode == Game::PAUSE, "still paused");
  ok(press("RESUME") && until([] { return game.mode == Game::PLAY; }, 10), "a tap on RESUME goes on");
  clean("after the screen was taken away");
  // headphones out
  const long o0 = gSpeaker.opened;
  AAudioStream *s = gSpeaker.s;
  s->on = false;
  s->b.error(s, s->b.eu, AAUDIO_ERROR_DISCONNECTED);
  ok(until([&] { return gSpeaker.opened > o0; }, 5), "sound is opened again after the headphones have gone");
  // the system tears the window down and puts up a new one in the same process, as after a change of the language
  {
    const int seen = shown();
    const vec3 stood = hero.p;
    cb.onPause(&act);
    window(false);
    cb.onInputQueueDestroyed(&act, queue);
    cb.onDestroy(&act);
    static ANativeActivity second = act;
    static ANativeActivityCallbacks fresh{};
    second.callbacks = &fresh;
    ANativeActivity_onCreate(&second, nullptr, 0);
    cb = fresh, act.callbacks = &cb;
    cb.onResume(&act);
    cb.onInputQueueCreated(&act, queue = new AInputQueue);
    window(true);
    cb.onWindowFocusChanged(&act, 1);
    frames(4);
    ok(shown() > seen + 2 && game.mode == Game::PAUSE && len(hero.p - stood) < 3, "a new window, the same game");
    ok(press("RESUME") && until([] { return game.mode == Game::PLAY; }, 10), "and it goes on");
  }
  // the queue of touches is replaced
  cb.onInputQueueDestroyed(&act, queue);
  cb.onInputQueueCreated(&act, queue = new AInputQueue);
  // unfolded: a screen that is nearly square, and back
  const int w = W, h = H;
  for (bool open : {true, false}) {
    watch.begin();
    W = open ? 1000 : w, H = open ? 880 : h;
    cb.onNativeWindowResized(&act, (ANativeWindow *)(uintptr_t)xw);
    ok(until([] { return ::window.pw == W && ::window.ph == H; }, 10), "the screen is %d x %d now", W, H);
    frames(4);
    ok(bw == W && bh == H && picture(open ? "unfolded" : "folded") > 8, "and it is full");
    if (R.phone) inGame([] { ok(watch.made == 1 && pocket.tw >= W && pocket.th >= H, "the main pass has got one target of that size, %d x %d", pocket.tw, pocket.th); });
  }
  clean("after another size");
}
static void padInHand() {
  const vec3 b = hero.p;
  stick(0, -1);
  frames(20);
  ok(len(hero.p - b) > .4f && !gTouch, "walked %.1f m with a gamepad, buttons on the screen are gone", len(hero.p - b));
  picture("pad");
  stick(0, 0);
  frames(2);
  key(AKEYCODE_BUTTON_START, AINPUT_SOURCE_GAMEPAD);
  ok(until([] { return game.mode == Game::PAUSE; }, 10), "START pauses");
  frames(3);
  key(AKEYCODE_BUTTON_B, AINPUT_SOURCE_GAMEPAD);
  ok(until([] { return game.mode == Game::PLAY; }, 10), "B goes on");
  frames(2);  // a finger that lands in the same picture leaves B pressed, see docs/reports/phone_studies/port_faults.md, 2
  finger(0, 0, .6f, .4f);
  finger(2, 0, .6f, .4f);
  frames(3);
  ok(gTouch, "a finger brings the buttons back");
}
// Whatever else fills the screen: the map, a replay, a telescope, the end of him, and every vehicle with him at the controls
static void everything() {
  key(AKEYCODE_BACK);
  ok(until([] { return game.mode == Game::PAUSE; }, 10), "BACK pauses once more"), frames(2);
  ok(press("MAP") && until([] { return front.page == Front::CHART; }, 10), "MAP opens it");
  frames(3);
  ok(picture("map") > 8, "and it is not black");
  key(AKEYCODE_BACK), frames(2), key(AKEYCODE_BACK);
  ok(until([] { return game.mode == Game::PLAY; }, 10), "BACK and BACK: the street");
  inGame([] {  // he runs for four seconds, so that there is something on the tape
    game.in.down[K_UP] = true;
    for (int k = 0; k < 480; k++) game.tick(true);
    game.in.down[K_UP] = false, game.startReplay();
  });
  ok(until([] { return game.mode == Game::REPLAY; }, 10), "a replay runs");
  frames(4);
  ok(picture("replay") > 8, "and is not black");
  key(AKEYCODE_BACK);
  ok(until([] { return game.mode == Game::PLAY; }, 10), "BACK ends it");
  inGame([] { hero.has[WP_SNIPER] = true, hero.ammo[WP_SNIPER] = 40, hero.clip[WP_SNIPER] = 5, player.choose(WP_SNIPER); });
  frames(2);
  finger(0, 0, (ink.W - 262) / ink.W, (ink.H - 292) / ink.H), frames(1), finger(2, 0, 0, 0);  // the cross: it stays on
  ok(until([] { return player.scope > .8f; }, 20) && picture("telescope") > 4, "he looks through the telescope");
  finger(0, 0, (ink.W - 262) / ink.W, (ink.H - 292) / ink.H), frames(1), finger(2, 0, 0, 0);
  clean("with map, replay and telescope");
  float darkest = 255;
  std::string wrong;
  static int car;
  for (int kind = 0; kind < VK_N; kind++) {
    inGame([kind] {
      trial::quiet();
      const VehSpec &v = VEH[kind];
      vec3 p = v.boat() ? vec3{-860, WATER_Y, 330} : v.heli() ? vec3{-502, CURB + .02f, 948} : vec3{796, 0, 640};
      ::W.stream(p, {0, 0, 0}, true);
      if (!v.craft()) p.y = ::W.ground(p.x, p.z, 5).y;
      player.toFoot(v.boat() ? vec3{-470, ::W.ground(-470, 80, 5).y, 80} : p + vec3{0, 0, 6}, -PI / 2);
      for (int k = 0; k < 3; k++) game.tick(true);
      car = cars.spawn(kind, p, -PI / 2, VM_PARKED);
      player.enter(car), player.wire = 0;
      if (v.heli()) craftOf(cars.v[car]).turn = 1;
      gEnv.hour = 15, mcam.init = false, mcam.yaw = -PI / 2;
    });
    frames(3);
    if (hero.veh != car || cars.v[car].kind != kind) wrong += fmt(" %s", VEH[kind].name);
    darkest = std::min(darkest, picture(fmt("ride_%02d", kind).c_str()));
  }
  ok(wrong.empty() && darkest > 20, "at the controls of everything that moves%s%s; the darkest picture has %.0f", wrong.empty() ? "" : ", but not of", wrong.c_str(), darkest);
  inGame([] { trial::quiet(), player.toFoot({796, ::W.ground(796, 640, 5).y, 640}, -PI / 2), hero.hurt(9); });
  ok(until([] { return hero.dead && hero.deadT > .6f; }, 60) && picture("end") > 4, "the end of him");
  inGame([] { trial::quiet(); });
  frames(2);
  clean("with every vehicle, and at the end");
}
static void test(const char *words) {  // the speed test, to the last page and away from it
  front.test = words;
  ok(until([] { return bench.on; }, 10) && until([] { return bench.doing == trial::Bench::PAGE; }, 100), "a speed test, %s", words);
  gwSleep(.5);
  poke(bench.copies.x + 50, bench.copies.y + 20), until([] { return bench.heard.find("Copied") == 0; }, 6);
  poke(bench.goes.x + 50, bench.goes.y + 20), until([] { return !bench.on; }, 10);
}
static void live() {
  if (!begins()) return;
  if (!R.phone) choose();
  speed();
  // the first time a new game; the next time first the saved one, and then, for the speed test ends at the title, a new one
  if (ok(press("PLAY") || press("CONTINUE"), "the title offers to %s", saves.held.begun() ? "go on" : "play") && saves.held.begun()) {
    ok(until([] { return game.mode == Game::PLAY; }, 60) && len(hero.p - vec3{-9, 1, 9}) > 3, "the saved game goes on where he lives");
    frames(4);
    picture("saved");
    test("n=4,only=title"), page(Front::HOME), frames(3);
    ok(press("NEW GAME"), "NEW GAME asks once more"), frames(2), press("START OVER");
  }
  if (!ok(until([] { return game.mode == Game::PLAY; }, 60), "a tap starts the game")) picture("stuck");
  frames(20);
  picture("street");
  street(), trouble(), padInHand(), everything();
  ends();
}
// A driver that does not take one of the new picture's shaders. The app ends with a word in the log; what it says to him comes with the next start
static void refused() {
  inGame([] {
    static auto real = gw_glGetShaderiv;
    gw_glGetShaderiv = [](GLuint s, GLenum what, GLint *o) {
      real(s, what, o);
      if (what == GL_COMPILE_STATUS && choice.at == "shader phone cut far") *o = 0;
    };
  }, false);
  begins();
  say("%d THINGS WRONG", ++bad);  // it should never have come so far
}
// The start after that one
static void after() {
  if (!begins()) return;
  ok(!R.phone && choice.back && !choice.want && kept("picture.txt").find("old\nfell The shader 'phone cut far' does not compile") == 0, "the old picture is back, and it is known why: %s", choice.fell.c_str());
  frames(4);
  picture("fell");
  test("n=4,only=title");
  ok(java::board.find(" picture=old fell=\"The shader 'phone cut far' does not compile") != std::string::npos, "the copied results say it too");
  page(Front::HOME), press("OPTIONS"), page(Front::OPTIONS), frames(3);
  ok(choice.words().find("did not get through") != std::string::npos, "OPTIONS says \"%s\"", choice.words().c_str());
  picture("options");
  ok(spot(200 + front.line(Front::O_PICTURE)) && choice.want && kept("picture.txt") == "new\n", "he may try the new one again");
  key(AKEYCODE_BACK), page(Front::HOME), frames(2);
  ok(press("QUIT") && until([] { return finished.load(); }, 20), "QUIT ends the app");
  ends();
}
// He looks at the title and leaves again. That says nothing against the new picture: the start after this one has to have it as well
static void quits() {
  if (!begins()) return;
  ok(R.phone, "the new picture is there again");
  ok(press("QUIT") && until([] { return finished.load(); }, 20) && kept("picture.trying").empty(), "QUIT ends the app at once, and nothing is left of the trial");
  ends();
}
// And from the last one the graphics chip is taken away
static void lost() {
  if (!begins()) return;
  ok(R.phone && !choice.back, "the new picture is still the one he has chosen");
  press("CONTINUE"), until([] { return game.mode == Game::PLAY; }, 20), frames(10);
  chipLost = true;
  gwSleep(20);
  say("%d THINGS WRONG", ++bad);  // it should not have lived so long
  _exit(2);
}

// Phones that do not exist: milliseconds the graphics chip needs for a full picture and for what does not depend on its size, the processor, and how much hotter and
// slower it gets. The pictures wait in line for the screen as they do on a real one.
static void govern() {
  struct { const char *name; float full, fixed, cpu, hz, hot; } P[] = {{"flagship, 120 Hz", 9, 2, 6, 120, 1},  {"good, 60 Hz", 17, 3, 9, 60, 1},  {"middling, 60 Hz", 30, 4, 12, 60, 1}, {"weak, 60 Hz", 70, 8, 17, 60, 1},
                                                                       {"slow processor", 14, 3, 21, 60, 1}, {"90 Hz", 16, 3, 9, 90, 1},     {"good one that gets hot", 17, 3, 9, 60, 1.9f}, {"hopeless", 200, 12, 40, 60, 1}};
  for (auto &p : P) {
    Governor g;
    g.every = g.least = p.hz > 100 ? 2 : 1;
    const float beat = 1000 / p.hz;
    Rng r{7};
    double t = 0, chip = 0, line[2] = {}, last = 0;
    int n = 0, late = 0, changes = 0, all = 0, lateAll = 0;
    printf("%-24s", p.name);
    for (double mark : {5., 20., 60., 300., 900.}) {
      while (t < mark * 1000) {
        const float heat = 1 + (p.hot - 1) * smooth(60, 240, (float)t * .001f), busy = 1 + .16f * sinf((float)t / 9000) + .06f * r.r(-1, 1);
        const float cpu = p.cpu * heat * busy * (g.lite ? .85f : 1), gpu = (p.full * g.scale * g.scale + p.fixed) * (g.lite ? .78f : 1) * heat * busy;
        t = std::max(t, line[n & 1]) + cpu;  // two pictures may be on their way
        chip = std::max(chip, t) + gpu;
        double show = std::max(ceil(chip / beat) * beat, last + beat * g.every);
        const float ms = (float)(show - last);
        line[n & 1] = show, last = show, n++;
        const auto a = std::make_tuple(g.scale, g.lite, g.every);
        const bool miss = ms > beat * g.every * 1.35f;
        g.step(ms, cpu, beat);
        const bool c = a != std::make_tuple(g.scale, g.lite, g.every);
        if (t > 60000) all++, lateAll += miss, changes += c;
      }
      printf("  %3.0fs: %3.0f%%%s/%.0f", mark, g.scale * 100, g.lite ? "L" : " ", p.hz / g.every);
    }
    (void)late;
    printf("   after a minute: %d changes, %.1f%% late\n", changes, 100.f * lateAll / all);
  }
}
}  // namespace phone

int main(int n, char **a) {
  if (n > 1 && !strcmp(a[1], "govern")) return phone::govern(), 0;
  phone::t0 = gwNow();
  phone::out = fdopen(dup(1), "w");
  if (const char *z = getenv("PHONE_SIZE")) sscanf(z, "%dx%d", &phone::W, &phone::H);
  XInitThreads();
  phone::x = XOpenDisplay(nullptr);
  if (!phone::x) gwFail("no X server: Xvfb :9 -screen 0 1700x1000x24 &  and DISPLAY=:9");
  ALooper_prepare(0);  // the system's thread has a queue
  const std::string word = n > 1 ? a[1] : "old";
  phone::which = word + "_";
  static const std::pair<const char *, void (*)()> STARTS[] = {{"refused", phone::refused}, {"after", phone::after}, {"quits", phone::quits}, {"lost", phone::lost}};
  for (auto &s : STARTS)
    if (word == s.first) return s.second(), 1;
  phone::live();  // old, new
  return 1;
}
