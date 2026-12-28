// lab bench [words]: the speed test of the game (shared/bench.inc), played in the lab. How long things take here says nothing about it. But it has to get to every place, show the same there
// every time, leave out what it says it leaves out, and put everything back as it was.
extern std::string gwClip;  // android/platform.cpp
namespace lab {
// The test draws into the window, and here is none: what it draws goes to the picture of the lab instead. With LAB_PICS and a real OpenGL there is one of every place, taken where the measuring
// of it ends.
static PFNGLBINDFRAMEBUFFERPROC toWindow = nullptr;
static void windowed(bool on) {
  if (!scr.w || on == !!toWindow) return;
  if (!on) {
    gw_glBindFramebuffer = toWindow, toWindow = nullptr;
    return;
  }
  toWindow = gw_glBindFramebuffer;
  gw_glBindFramebuffer = [](GLenum t, GLuint f) { toWindow(t, f ? f : scr.fb); };
}
static void speedTest(const std::string &words) {
  static int w, h;
  w = scr.w ? scr.w : 1280, h = scr.w ? scr.h : 720;
  bench.o = trial::Order();
  bench.o.read((words + ",quit").c_str());  // or it waits for somebody who has read the results
  windowed(true);
  size_t heard = 0;
  bench.run(w, h, [&] {
    for (; scr.w && heard < trial::told.size(); heard++)
      if (const std::string &l = trial::told[heard]; !l.compare(0, 11, "span place=")) grab("bench_" + l.substr(11, l.find(' ', 11) - 11));
    return true;
  });
  windowed(false);
  front.quit = false;
}
// lab looks [place] [looks]: a place of the speed test as the game draws it, then in the simple and the rich look and in all that are tried against them, or in those that are named (tex+sun+haze).
// One picture each, called after what is different.
static void lookPictures(const char *place, int n, char **want) {
  static int w, h;
  w = scr.w, h = scr.h;
  bench.o = trial::Order();
  auto &L = trial::looks;
  windowed(true);
  bench.open(w, h, [] { return true; });
  for (const trial::Spot &s : trial::SPOTS) {
    if (strcmp(s.name, place)) continue;
    bench.go(s), bench.settle(s);
    if (!L.ready()) gwFail("the looks cannot be made");
    auto all = n ? decltype(L.tries("")){} : L.tries(trial::SIMPLE);
    if (!n) all.insert(all.begin(), {{"own", "", ""}, {"simple", "", trial::SIMPLE}, {"floor", "", "flat+one+nosky"}});
    for (int i = 0; i < n; i++) all.push_back({want[i], "", want[i]});
    for (auto &q : all) {
      if (!L.set(q.words)) continue;
      for (int k = 0; k < 3; k++) {
        game.draw(bench.view, 0, 0, w, h, 1);
        if (getenv("LAB_EACH")) grab(fmt("each_%d_%s", k, q.name.c_str()));
      }
      grab(fmt("look_%s_%s", place, q.name.c_str()));
    }
  }
  bench.close();
  windowed(false);
}
// lab thumbs [words of a test] [of another]: the speed test without a cable. A picture of its page in the menu, then every test that is named and all pages of its results, and at the end the text
// that a button puts on the clipboard. Through OpenGL ES with the buttons for fingers.
static void byHand(int n, char **want) {
  static int w, h;
  w = scr.w, h = scr.h;
  gTouch = touch.on = getenv("LAB_ES");
  front.title = true, game.mode = Game::TITLE, saves.dir.clear();
  auto menu = [](Front::Page p, int opt, const char *name) {
    front.go(p), front.opt = opt;
    play(.5f), shot(name);
  };
  menu(Front::OPTIONS, 10, "thumbs_options"), menu(Front::TEST, 0, "thumbs_tests");
  windowed(true);
  for (int i = 0; i < n; i++) {
    int page = 0, seen_ = 0;
    bench.o = trial::Order(), bench.o.read(want[i]);
    bench.run(w, h, [&] {
      if (bench.doing == trial::Bench::MEASURES) seen_ = 0;
      else if (++seen_ > 2) {  // it has been drawn
        grab(fmt("thumbs_%d_%d", i, page++));
        if (page == 1) bench.type(8);  // C
        seen_ = 0, bench.type(36);
      }
      return true;
    });
    printf("%s: %d pages, the text has %d letters now\n", want[i], page, (int)bench.letter().size());
  }
  windowed(false);
  if (n) front.opt = (int)Front::trials().size(), play(.5f), shot("thumbs_after"), bench.copy(), printf("%s", gwClip.c_str());
  gTouch = touch.on = false;
}
// What the test has said: the lines of one kind, each as its words behind the name
struct Said {
  std::map<std::string, std::string> k;
  float operator[](const char *n) const {
    const auto i = k.find(n);
    return i == k.end() ? NAN : (float)atof(i->second.c_str());
  }
  std::string word(const char *n) const {
    const auto i = k.find(n);
    return i == k.end() ? "" : i->second;
  }
};
static std::vector<Said> said(const char *kind) {
  std::vector<Said> o;
  for (const std::string &l : trial::told) {
    if (l.compare(0, strlen(kind) + 1, std::string(kind) + " ")) continue;
    Said s;
    for (size_t a = l.find(' '); a != std::string::npos;) {
      const size_t e = l.find('=', a), b = l.find(' ', a + 1);
      if (e != std::string::npos && (b == std::string::npos || e < b)) s.k[l.substr(a + 1, e - a - 1)] = l.substr(e + 1, b == std::string::npos ? b : b - e - 1);
      a = b;
    }
    o.push_back(s);
  }
  return o;
}
}  // namespace lab
