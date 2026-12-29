// The speed test: how many pictures a second this machine makes in eight places, and where the time of a picture goes. Included near the end of gridlock.cpp. The
// windows of Windows and Android start it, from OPTIONS (Front::trials) or because GRIDLOCK_BENCH asks for it (on a phone an extra of the intent does, see
// tools/phone/bench.sh), and the lab tries whether it still works.
//
// Two runs can only be compared if both show the same. So place, hour, weather, dice, the steps of the world and the number of lines are laid down here, nothing
// adjusts itself meanwhile, and every picture goes out as soon as it is done. The test plays with a game of its own: what he has saved stays as it is.
//
// What it can be asked for, words with commas or spaces between them:
//   short              every place once, about a minute. This is the usual one
//   long               in some places also what each part of the picture costs: it is left out, or done in a simpler way, and the time that saves is measured. The picture of the phone's own renderer has other parts than
//                      that of the PC's, see cuts() and pieces()
//   new, old           with the picture of the phone's own renderer (shared/phone.inc), or that of the PC's, whatever he has chosen in OPTIONS. Only in the app, and only with the word it is started with
//   scale=80           percent of the lines of the screen that are drawn
//   n=48               pictures in each place
//   only=street+rain   these places
//   parts=glow+lamps   these parts, in the long form
//   rounds=4           how often each part is tried there
//   tier=0             the quality, 0 to 2
//   lite               with the last resort of the renderer
// These are made of the PC's renderer. With the phone's own picture they are lost, and the results say so:
//   floor              the city in flat colours under one light and nothing else, the least that can be drawn of it: how quick the game could be at best
//   look=tex+sun+tone  in short shaders made of these pieces, see bench_looks.inc; look=simple and look=rich stand for two sets of them
//   looks              the long form then tries what every such piece costs, beside the simple look, and not the parts of a picture
//   near=150           nothing that stands farther away than so many metres
//   far                the long form tries what lies near, in the middle and far away, kind by kind, and not the parts of a picture
//   show               nothing is measured: he walks through each place in the game's own picture, the simple and the rich look, until somebody taps
// And these go with either again:
//   trace              more pictures of which every pass is timed by itself, for tools/phone/counters.py
//   quit               and then the program ends
// The results are on pages that stay until somebody has seen enough of them; in lines that begin with BENCH on stderr, which on a phone is its log; and in short beside the saved game, from
// where a button puts them on the clipboard, for whoever has no cable (see brief). tools/phone/bench.py makes tables of either.
namespace trial {
static const float RAD = PI / 180;
static std::vector<std::string> told;  // all of it, for whoever wants to read it in the program
static bool aloud = true;               // it goes to the log as well
static void say(const std::string &s) {
  told.push_back(s);
  if (aloud) fprintf(stderr, "BENCH %s\n", s.c_str());
}
static std::string plus(std::string &s, const char *k, double v, int digits = 2) { return s += fmt(" %s=%.*f", k, digits, v); }
template <class F>
static void eachWord(const std::string &l, F f) {  // the k=v of a line, one after the other
  for (size_t a = l.find(' '), b; a != std::string::npos; a = b) {
    b = l.find(' ', a + 1);
    if (const size_t e = l.find('=', a); e < b) f(l.substr(a + 1, e - a - 1), l.substr(e + 1, b == std::string::npos ? b : b - e - 1));
  }
}
// All of it in short, to be pasted into a message: the lines that matter, and of some only what nobody can find out without this machine, for calls and triangles are the same everywhere. The
// passes of a place get one line together (milliseconds of each drawn alone), and so do the parts that were tried there (milliseconds~spread).
static std::string brief(const std::vector<std::string> &all) {
  static const std::pair<const char *, const char *> KEEP[] = {  // nullptr: the whole line. What is not in here is left out
      {"begin", nullptr}, {"offers", nullptr}, {"lost", nullptr}, {"weight", nullptr}, {"whole", nullptr}, {"show", nullptr}, {"end", nullptr},
      {"place", " name rate mid low chip steps scene driver work ghz mcycles kmh limit x z out broken "}, {"memory", " place textures buffers "}};
  std::string o, row, head;
  bool weighed = false;  // the memory hardly changes from place to place
  auto close = [&] {
    if (!row.empty()) o += row + "\n";
    row.clear(), head.clear();
  };
  for (const std::string &l : all) {
    const std::string kind = l.substr(0, l.find(' '));
    if (kind == "pass" || kind == "without") {
      std::map<std::string, std::string> w;
      eachWord(l, [&](const std::string &k, const std::string &v) { w[k] = v; });
      const std::string h = (kind == "pass" ? "passes place=" : "costs place=") + w["place"];
      if (h != head) close(), row = head = h;
      row += kind == "pass" ? fmt(" %s=%.1f", w["name"].c_str(), atof(w["alone"].c_str())) : " " + w["part"] + "=" + w["chip"] + "~" + w["spread"];
      continue;
    }
    if (kind == "work") {  // of the steps of the processor those that take time
      close(), row = kind;
      eachWord(l, [&](const std::string &k, const std::string &v) {
        if (k == "place") row += " place=" + v;
        else if (const double ms = atof(v.c_str()); ms >= .3) plus(row, k.c_str(), ms, 1);
      });
      close();
      continue;
    }
    if (kind == "memory" && weighed) continue;
    weighed |= kind == "memory";
    for (auto &q : KEEP) {
      if (kind != q.first) continue;
      close(), row = q.second ? kind : l.substr(0, kind == "lost" ? 240 : l.size());
      if (q.second)
        eachWord(l, [&](const std::string &k, const std::string &v) {
          if (strstr(q.second, (" " + k + " ").c_str())) row += " " + k + "=" + v;
        });
      close();
    }
  }
  close();
  return o;
}

// ---- what it is asked for ----
// Two of the looks of bench_looks.inc: about what a weak phone could show, and what a good one
static const char *const SIMPLE = "tex+sun+above+haze+tone", *const RICH = "tex+sun+above+haze+tone+slant+tex2+lamps2+gloss";
struct Order {
  bool asked = false, deep = false, lite = false, far = false, looks = false, show = false, trace = false, quit = false;
  int picture = -1;           // 1 that of the phone's own renderer, 0 that of the PC's, -1: nobody has said. It has to be known at the start of the program: Window::run in android/window.inc
  float scale = 0, near = 0;  // 0: as this kind of machine usually draws; everything
  int n = 0, rounds = 4, tier = -1;
  std::string look;  // empty: the game's own picture
  std::vector<std::string> only, parts, strange;  // strange: words that nobody knows, for a slip of the pen would measure something else than was asked for
  static bool in(const std::vector<std::string> &v, const char *n) { return std::find(v.begin(), v.end(), n) != v.end(); }
  void read(const char *s) {
    std::string w;
    for (;; s++) {
      if (*s && *s != ',' && *s != ' ') {
        w += *s;
        continue;
      }
      const size_t e = w.find('=');
      const std::string k = w.substr(0, e), v = e == std::string::npos ? "" : w.substr(e + 1);
      auto list = [&](std::vector<std::string> &o) {
        o.assign(1, "");
        for (char c : v)
          if (c == '+')
            o.push_back("");
          else
            o.back() += c;
      };
      const float x = (float)atof(v.c_str());
      if (k == "new") picture = 1;
      if (k == "old") picture = 0;
      if (k == "long") asked = true;
      if (k == "lite") lite = v != "0";
      if (k == "floor") look = "flat+one+nosky";
      if (k == "look") look = v;
      if (k == "looks") looks = true;
      if (k == "far") far = true;
      if (k == "near" && x > 0) near = x;
      if (k == "show") show = true;
      if (k == "trace") trace = true;
      if (k == "quit") quit = true;
      if (k == "scale" && x > 0) scale = clampf(x * .01f, .1f, 1);
      if (k == "n" && x > 0) n = std::max(4, (int)x);
      if (k == "rounds" && x > 0) rounds = (int)x;
      if (k == "tier") tier = std::max(0, std::min(2, (int)x));
      if (k == "only") list(only);
      if (k == "parts") list(parts);
      if (!k.empty() && !in({"new", "old", "short", "long", "scale", "n", "only", "parts", "rounds", "tier", "lite", "floor", "look", "looks", "near", "far", "show", "trace", "quit"}, k.c_str())) strange.push_back(k);
      w.clear();
      if (!*s) break;
    }
    if (look == "simple" || (looks && look.empty())) look = SIMPLE;
    if (look == "rich") look = RICH;
    form();
  }
  void form() { deep = asked || looks || far || !parts.empty(); }  // the long one: "long" has been said, or something that belongs to it
};

// ---- where, when and what he does there ----
struct Spot {
  const char *name, *say;
  vec3 at;
  float yaw, hour, rain;
  int ride;  // a car, or one of these
  float kmh;
  int stars;
  float before;  // seconds that go by unseen: the street fills, he gets up to speed, the police find him
};
enum { FLIGHT = -1, WALKS = -2, STANDS = -3, SITS = -4 };
static const Spot SPOTS[] = {{"title", "TITLE VIEW", {0, 0, 0}, 0, 0, 0, FLIGHT, 0, 0, 1},
                             {"street", "HELL'S KITCHEN, DAY", {-66, 0, 1}, 0, 17, 0, WALKS, 0, 0, 4.8f},
                             {"times", "TIMES SQUARE, NIGHT", {497, 0, 352}, -96, 21.5f, 0, WALKS, 0, 0, 4.8f},
                             {"rain", "A STREET IN RAIN", {611, 0, 330}, -90, 15, 1, WALKS, 0, 0, 4.8f},
                             {"fast", "DRIVING FAST", {-458, 0, 700}, -90, 16, 0, VK_SPORT, 150, 0, 4.8f},
                             {"chase", "CHASED, THREE STARS", {616, 0, 800}, -90, 16, 0, VK_SEDAN, 60, 3, 9},
                             {"derby", "THE MUD BOWL", {0, 0, 0}, 0, 20.5f, 0, SITS, 0, 0, 4.8f},
                             {"river", "THE RIVER FRONT", {-472, 0, -60}, 180, 18.7f, 0, STANDS, 0, 0, 4.8f}};  // until version 3 of the test he stood on 11th Avenue here and saw no water

// ---- what a picture is made of: every OpenGL function the game knows is watched for the length of a few pictures ----
enum {
#define X(n, T) T_##n,
#include "../windows/gl_functions.inc"
#undef X
  T_N
};
static const char *const FN[] = {
#define X(n, T) #n,
#include "../windows/gl_functions.inc"
#undef X
};
struct Pass {
  GLuint fb = 0;
  int nth = 0;  // the how manieth time in this picture that something is drawn there
  long calls = 0, tris = 0, placed = 0, quick = 0, figures = 0, sent = 0, progs = 0;  // placed: triangles of things that are put somewhere one by one (lamp posts, cars, people), not part of the
                                                                                     // city. quick: triangles whose corners get by with a short program (Renderer::swift)
  GLbitfield wiped = 0;                    // what was cleared before the first thing was drawn. What was not has to be fetched back
  bool copied = false;                     // filled from another target
  double driver = 0, from = 0, till = 0;  // seconds in the driver; when the chip began and ended
  int mark = -1;
};
static struct Tap {
  enum How { COUNT, MARK, ALONE } how = COUNT;  // only count; have the chip note the end of every pass; or let it finish every pass before the next one is even told
  std::vector<Pass> pass;
  std::vector<int> times;     // by framebuffer: how often it has had its turn
  double spent[T_N] = {}, last = 0;
  long calls[T_N] = {}, early = 0;  // early: bytes that are sent before there is a target, which is most of them: bodies, places of things, lamps, smoke
  GLuint fb = 0;
  bool busy = false, quick = false;
  void begin(How h) {
    how = h, pass.clear(), times.clear(), fb = ~0u, early = 0;
    std::fill(spent, spent + T_N, 0.), std::fill(calls, calls + T_N, 0L);
  }
  void close() {
    if (pass.empty() || how == COUNT) return;
    busy = true;
    Pass &p = pass.back();
    const double t = gwNow();
    p.mark = gwMark();
    if (how == ALONE) p.from = std::max(t, last), p.till = last = finished(p.mark);
    busy = false;
  }
  static double finished(int mark) {  // waits for the chip and says when it was done with all it had been given. Not every machine can note that down; then it is now
    const double at = gwMarkTime(mark);
    gw_glFinish();
    return at ? at : gwNow();
  }
  void finish() {
    close();
    if (how != MARK) return;
    double e = 0;
    for (Pass &p : pass) p.from = e, p.till = e = std::max(e, gwMarkTime(p.mark));
  }
  void turn(GLuint q) {
    if (q == fb) return;
    close();
    fb = q;
    if (times.size() <= q) times.resize(q + 1, 0);
    pass.push_back(Pass());
    pass.back().fb = q, pass.back().nth = times[q]++;
  }
  void draw(GLenum mode, long n, long times_) {
    if (pass.empty()) return;
    Pass &p = pass.back();
    const long t = (mode == GL_TRIANGLES ? n / 3 : mode == GL_TRIANGLE_STRIP ? n - 2 : 0) * times_;
    p.calls++, p.figures += times_, p.tris += t, p.quick += quick * t;
  }
  void send(long n) { (pass.empty() ? early : pass.back().sent) += n; }
  static long texel(GLenum f, GLenum t) {
    return (f == GL_RED || f == GL_DEPTH_COMPONENT ? 1 : f == GL_RG ? 2 : f == GL_RGB ? 3 : 4) * (t == GL_FLOAT ? 4 : t == GL_UNSIGNED_SHORT || t == GL_SHORT || t == GL_HALF_FLOAT ? 2 : 1);
  }
  template <int I, class... A>
  void note(A... a) {
    const auto q = std::make_tuple(a...);
    (void)q;
    if constexpr (I == T_glBindFramebuffer) {
      if (std::get<0>(q) != GL_READ_FRAMEBUFFER) turn(std::get<1>(q));
    } else if constexpr (I == T_glDrawElements || I == T_glDrawElementsBaseVertex)
      draw(std::get<0>(q), std::get<1>(q), 1);
    else if constexpr (I == T_glDrawElementsInstanced) {
      draw(std::get<0>(q), std::get<1>(q), std::get<4>(q));
      if (!pass.empty()) pass.back().placed += (long)std::get<1>(q) / 3 * std::get<4>(q);
    }
    else if constexpr (I == T_glDrawArrays)
      draw(std::get<0>(q), std::get<2>(q), 1);
    else if constexpr (I == T_glDrawArraysInstanced)
      draw(std::get<0>(q), std::get<2>(q), std::get<3>(q));
    else if constexpr (I == T_glMultiDrawArrays)
      for (GLsizei i = 0; i < std::get<3>(q); i++) draw(std::get<0>(q), std::get<2>(q)[i], 1);
    else if constexpr (I == T_glClear) {
      if (!pass.empty() && !pass.back().calls) pass.back().wiped |= std::get<0>(q);
    } else if constexpr (I == T_glBlitFramebuffer) {
      if (!pass.empty()) pass.back().copied = true;
    } else if constexpr (I == T_glBufferData)
      send((long)std::get<1>(q));
    else if constexpr (I == T_glBufferSubData)
      send((long)std::get<2>(q));
    else if constexpr (I == T_glTexSubImage2D)
      send((long)std::get<4>(q) * std::get<5>(q) * texel(std::get<6>(q), std::get<7>(q)));
    else if constexpr (I == T_glTexSubImage3D)
      send((long)std::get<5>(q) * std::get<6>(q) * std::get<7>(q) * texel(std::get<8>(q), std::get<9>(q)));
    else if constexpr (I == T_glUseProgram) {
      if (!pass.empty()) pass.back().progs++;
      quick = false;
      for (auto &f : R.swift)
        for (const Prog &p : f) quick |= p.id && p.id == std::get<0>(q);
    }
  }
} tap;
template <int I, class F>
struct Hook;
template <int I, class R_, class... A>
struct Hook<I, R_(APIENTRY *)(A...)> {
  typedef R_(APIENTRY *F)(A...);
  inline static F real = nullptr;
  struct Watch {
    double t = gwNow();
    ~Watch() {
      t = gwNow() - t;
      tap.spent[I] += t, tap.calls[I]++;
      if (!tap.pass.empty()) tap.pass.back().driver += t;
    }
  };
  static R_ APIENTRY call(A... a) {
    if (tap.busy) return real(a...);  // what a mark needs is none of the game's calls
    tap.note<I>(a...);
    Watch w;
    return real(a...);
  }
};
static void listen(bool on) {
#define X(n, T)                                             \
  if (on)                                                   \
    Hook<T_##n, T>::real = gw_##n, gw_##n = Hook<T_##n, T>::call; \
  else                                                      \
    gw_##n = Hook<T_##n, T>::real;
#include "../windows/gl_functions.inc"
#undef X
}

// ---- parts of a picture that can be left out or done in a simpler way ----
struct Cost {  // of a picture: milliseconds of the graphics chip, of the processor by the clock and by what the game's thread worked, and that in millions of its cycles
  double chip = 0, draw = 0, work = 0, cycles = 0;
  double &operator[](int k) { return (&chip)[k]; }
};
struct Cut {
  std::string name, say;
  std::function<void()> on, off;
  float share = 0;      // of the lines, if it draws another number of them
  bool remakes = false;  // the renderer makes other targets for it, which takes a picture or two
  std::vector<Cost> with, without;  // turns, see Bench::turns()
  long calls = 0, tris = 0;         // what it saves
};
// Shaders with other words in them. The text is changed on its way to the driver, so that nothing in the game has to know of it. A shader that the driver does not take would end the game; here it
// only costs the part or the look that it was made for, and the driver's complaint is told.
typedef std::vector<std::pair<const char *, const char *>> Words;
static const Words *words = nullptr;
static std::vector<int> found;
static std::string refused;
static struct {
  PFNGLSHADERSOURCEPROC source = nullptr;
  PFNGLGETSHADERIVPROC shader = nullptr;
  PFNGLGETPROGRAMIVPROC program = nullptr;
} real_;
static bool reword(const Words &w, const std::function<void()> &make) {  // false: one of the words is not in there any more, or the driver has refused what came of it
  words = &w, found.assign(w.size(), 0), refused.clear();
  real_.source = gw_glShaderSource, real_.shader = gw_glGetShaderiv, real_.program = gw_glGetProgramiv;
  gw_glShaderSource = [](GLuint s, GLsizei n, const GLchar *const *p, const GLint *) {
    std::string all;
    for (GLsizei i = 0; i < n; i++) all += p[i];
    for (size_t k = 0; k < words->size(); k++) {
      const auto &q = (*words)[k];
      for (size_t at = 0; (at = all.find(q.first, at)) != std::string::npos; at += strlen(q.second)) all.replace(at, strlen(q.first), q.second), found[k]++;
    }
    const char *q = all.c_str();
    real_.source(s, 1, &q, nullptr);
  };
  gw_glGetShaderiv = [](GLuint s, GLenum what, GLint *o) {
    real_.shader(s, what, o);
    if (what != GL_COMPILE_STATUS || *o) return;
    char log[300] = "";
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    refused += log, *o = 1;
  };
  gw_glGetProgramiv = [](GLuint p, GLenum what, GLint *o) {
    real_.program(p, what, o);
    if (what != GL_LINK_STATUS || *o) return;
    char log[300] = "";
    if (refused.empty()) glGetProgramInfoLog(p, sizeof log, nullptr, log);
    refused += log[0] ? log : " it does not link", *o = 1;
  };
  make();
  gw_glShaderSource = real_.source, gw_glGetShaderiv = real_.shader, gw_glGetProgramiv = real_.program;
  bool ok = refused.empty();
  std::replace(refused.begin(), refused.end(), '\n', ' ');
  if (!ok) say("lost shader=\"" + refused.substr(0, 600) + "\"");
  for (size_t k = 0; k < w.size(); k++)
    if (!found[k]) ok = false, say(fmt("lost words=\"%.60s\"", w[k].first));
  return ok;
}

// The main pass with other targets. Four samples a point cost a chip that draws in tiles little as long as they stay in the tile; here all of them are written to
// memory and read again. ONE: a single sample. INSIDE: four in the tile, of which one point leaves it.
enum Samples { FOUR, ONE, INSIDE };
static struct Store {
  Samples how = FOUR;
  GLenum colour = 0, depth = 0;  // in another format, if not 0
  PFNGLTEXIMAGE2DMULTISAMPLEPROC image = nullptr;
  PFNGLBINDTEXTUREPROC bind = nullptr;
  PFNGLFRAMEBUFFERTEXTURE2DPROC attach = nullptr;
  void(APIENTRY *attachMs)(GLenum, GLenum, GLenum, GLuint, GLint, GLsizei) = nullptr;
  Prog alt[5];  // the passes that read single samples, for a plain picture
  bool made = false;
  bool ready() {
    static const Words W = {{"sampler2DMS", "sampler2D"},
                            {"for(int i=0;i<4;i++){ vec4 t=texelFetch(uMs,p,i)", "for(int i=0;i<1;i++){ vec4 t=texelFetch(uMs,p,i)"},
                            {"s.a*.25", "s.a"},
                            {"texelFetch(uMs,p,1)", "texelFetch(uMs,p,0)"},
                            {"texelFetch(uMs,p,2)", "texelFetch(uMs,p,0)"},
                            {"texelFetch(uMs,p,3)", "texelFetch(uMs,p,0)"},
                            {"textureSize(uDepth)", "textureSize(uDepth,0)"}};
    return made || (made = reword(W, [&] {
                      alt[0] = makeProg("resolve", VS_FULL, FS_RESOLVE), alt[1] = makeProg("depth resolve", VS_FULL, FS_LINZ), alt[2] = makeProg("half", VS_FULL, FS_HALF);
                      alt[3] = makeProg("reflection mix", VS_FULL, FS_SSRMIX), alt[4] = makeProg("post", VS_FULL, FS_POST);
                    }));
  }
  void change() {
    if (how != FOUR) std::swap(R.resolve, alt[0]), std::swap(R.linz, alt[1]), std::swap(R.half, alt[2]), std::swap(R.ssrMix, alt[3]), std::swap(R.post, alt[4]);
    R.W = 0;  // the next picture makes new targets
  }
} store;
static void storeOn(Samples how, GLenum colour, GLenum depth) {
  store.how = how, store.colour = colour, store.depth = depth;
  store.image = gw_glTexImage2DMultisample, store.bind = gw_glBindTexture, store.attach = gw_glFramebufferTexture2D;
  gw_glTexImage2DMultisample = [](GLenum t, GLsizei n, GLenum f, GLsizei w, GLsizei h, GLboolean fix) {
    const bool z = f == GL_DEPTH_COMPONENT32F;
    if (const GLenum other = z ? store.depth : store.colour) f = other;
    if (store.how == FOUR) return store.image(t, n, f, w, h, fix);
    gw_glTexImage2D(GL_TEXTURE_2D, 0, (GLint)f, w, h, 0, z ? GL_DEPTH_COMPONENT : GL_RGBA, f == GL_RGBA8 ? GL_UNSIGNED_BYTE : f == GL_DEPTH_COMPONENT24 ? GL_UNSIGNED_INT : GL_FLOAT, nullptr);
    for (GLenum p : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) gw_glTexParameteri(GL_TEXTURE_2D, p, z ? GL_NEAREST : GL_LINEAR);  // the last pass of a look stretches it over the screen
  };
  gw_glBindTexture = [](GLenum t, GLuint i) { store.bind(t == GL_TEXTURE_2D_MULTISAMPLE && store.how != FOUR ? GL_TEXTURE_2D : t, i); };
  gw_glFramebufferTexture2D = [](GLenum b, GLenum a, GLenum t, GLuint i, GLint l) {
    if (t != GL_TEXTURE_2D_MULTISAMPLE || store.how == FOUR)
      store.attach(b, a, t, i, l);
    else if (store.how == INSIDE)
      store.attachMs(b, a, GL_TEXTURE_2D, i, l, 4);
    else
      store.attach(b, a, GL_TEXTURE_2D, i, l);
  };
  store.change();
}
static void storeOff() {
  gw_glTexImage2DMultisample = store.image, gw_glBindTexture = store.bind, gw_glFramebufferTexture2D = store.attach;
  store.change();
  store.how = FOUR;
}

// Says of every target that is drawn over from edge to edge that its old picture is not wanted. Nobody says that in the game, and a chip that draws in tiles
// fetches it back from memory for nothing. deep: also that nobody will read the depth of the main pass, so that it need not be stored.
static struct Fresh {
  PFNGLBINDFRAMEBUFFERPROC bind = nullptr;
  PFNGLINVALIDATEFRAMEBUFFERPROC drop = nullptr;
  bool on = false, deep = false;
  GLenum rate = 0;  // how many points of the main pass share a colour, if the driver knows how to
  void(APIENTRY *share)(GLenum) = nullptr;
  GLuint now = 0;
  std::vector<GLuint> all, left;
  bool ready() { return drop || (drop = (PFNGLINVALIDATEFRAMEBUFFERPROC)gwGL("glInvalidateFramebuffer")); }
  void picture() {  // another one begins
    if (!on) return;
    all = {0, R.zT.fb, R.aoT.fb, R.aoB.fb, R.hdr.fb, R.halfT.fb, R.ssrT.fb};
    for (auto &b : R.bloom) all.push_back(b.fb);
    left = all;
  }
} fresh;
static void freshOn() {
  fresh.on = true;
  fresh.bind = gw_glBindFramebuffer;
  gw_glBindFramebuffer = [](GLenum t, GLuint f) {
    if (fresh.deep && fresh.now == R.msFb && f != fresh.now && t != GL_READ_FRAMEBUFFER) {
      const GLenum z = GL_DEPTH_ATTACHMENT;
      fresh.drop(t, 1, &z);
    }
    if (t != GL_READ_FRAMEBUFFER) {
      if (fresh.rate && (f == R.msFb) != (fresh.now == R.msFb)) fresh.share(f == R.msFb ? fresh.rate : 0x96A6);  // one by one again
      fresh.now = f;
    }
    fresh.bind(t, f);
    const auto i = std::find(fresh.left.begin(), fresh.left.end(), f);
    if (t == GL_READ_FRAMEBUFFER || i == fresh.left.end()) return;
    fresh.left.erase(i);  // the second time in a picture something is laid over what is there
    const GLenum what = f ? GL_COLOR_ATTACHMENT0 : 0x1800;
    fresh.drop(t, 1, &what);
  };
}
static void freshOff() { gw_glBindFramebuffer = fresh.bind, fresh.on = fresh.deep = false; }

// Textures without the many reads along a slanted surface.
static void blunt(bool on) {
  static const auto get = (void(APIENTRY *)(GLenum, GLenum, GLfloat *))gwGL("glGetTexParameterfv");
  static std::map<GLuint, float> was;
  const std::pair<GLenum, GLuint> T[] = {{GL_TEXTURE_2D, R.noise}, {GL_TEXTURE_2D, R.wear}, {GL_TEXTURE_2D, R.wave}, {GL_TEXTURE_2D, R.words}, {GL_TEXTURE_2D_ARRAY, R.atlas},
                                         {GL_TEXTURE_2D_ARRAY, R.leaf}, {GL_TEXTURE_2D_ARRAY, R.cloth}, {GL_TEXTURE_2D_ARRAY, R.port}};
  for (auto &q : T) {
    if (!q.second || !get) continue;
    Renderer::tex(TU_A, q.first, q.second);
    if (on) get(q.first, GL_TEXTURE_MAX_ANISOTROPY_EXT, &was[q.second]);
    glTexParameterf(q.first, GL_TEXTURE_MAX_ANISOTROPY_EXT, on ? 1 : was[q.second]);
  }
}

// Switches of the driver, set otherwise than the game wants them.
static struct Switches {
  PFNGLENABLEPROC enable = nullptr;
  PFNGLDISABLEPROC disable = nullptr;
  PFNGLUSEPROGRAMPROC use = nullptr;
  GLuint prog = 0;
} was;
static void solidLeaves(bool on) {  // what is cut out by its picture is not cut out sample by sample
  if (!on) {
    gw_glEnable = was.enable;
    return;
  }
  was.enable = gw_glEnable;
  gw_glEnable = [](GLenum c) {
    if (c != GL_SAMPLE_ALPHA_TO_COVERAGE) was.enable(c);
  };
}
static void oneSided(bool on) {  // every triangle shows from one side only, not just those of walls and roads
  if (!on) {
    gw_glDisable = was.disable, gw_glUseProgram = was.use;
    gw_glDisable(GL_CULL_FACE);
    return;
  }
  was.disable = gw_glDisable, was.use = gw_glUseProgram;
  gw_glUseProgram = [](GLuint p) { was.use(was.prog = p); };
  gw_glDisable = [](GLenum c) {
    bool solid = was.prog == R.depth.id || was.prog == R.depthCut.id;
    for (auto &p : R.scene) solid |= was.prog == p.id;
    if (c != GL_CULL_FACE || !solid) return was.disable(c);
    gw_glEnable(c);
    glFrontFace(GL_CCW);
  };
}

typedef std::array<Prog, FM_N> Dress;  // the materials of the scene once more
static std::vector<std::shared_ptr<Dress>> dresses;
static std::function<void()> dressed(const Words &w) {  // what changes the scene into these and, the second time, back again. Nothing if the words have gone from the shader
  auto p = std::make_shared<Dress>();
  if (!reword(w, [&] {
        for (int f = 0; f < FM_N; f++) (*p)[f] = Renderer::material(f, R.tier ? "" : "#define LOW\n");
      }))
    return {};
  dresses.push_back(p);
  return [p] {
    for (int f = 0; f < FM_N; f++) std::swap(R.scene[f], (*p)[f]);
  };
}

#include "bench_looks.inc"

static std::vector<Cut> cuts(bool far) {
  std::vector<Cut> o;
  auto add = [&](const std::string &n, const std::string &s, std::function<void()> on, std::function<void()> off, float share = 0, bool remakes = false) {
    o.push_back({n, s, std::move(on), std::move(off), share, remakes || share > 0, {}, {}});
  };
  auto leave = [&](const char *n, const char *s, uint32_t bits) { add(n, s, [bits] { R.omit |= bits; }, [was = R.omit] { R.omit = was; }); };
  auto dress = [&](const char *n, const char *s, const Words &w) {
    if (auto change = dressed(w)) add(n, s, change, change);
  };
  if (far) {  // what stands how far away, with the shadows it throws. Leaves, signs and fences are one kind of material and so one row
    static const struct {
      const char *name, *say;
      uint32_t kinds;
    } KIND[] = {{"buildings", "BUILDINGS", 1u << FM_BASE | 1u << FM_WALL | 1u << FM_RICH | 1u << FM_PANE}, {"streets", "ROADS AND LAND", 1u << FM_GROUND}, {"plants", "PLANTS, SIGNS, FENCES", 1u << FM_CUT | FAR_PLANTS},
                {"people", "PEOPLE", FAR_PEOPLE}, {"cars", "CARS", FAR_CARS}, {"things", "THINGS ON THE PAVEMENT", FAR_THINGS}, {"all", "EVERYTHING", ~0u}};
    static const float FROM[] = {0, 40, 150, 500, 1e9f};
    for (auto &k : KIND)
      for (int b = k.kinds == ~0u; b < 4; b++) {
        const Unseen w = {k.kinds, FROM[b], k.kinds == ~0u ? 1e9f : FROM[b + 1]};
        add(fmt("%s%.0f", k.name, FROM[b]), fmt(w.to < 1e8f ? "%s, %.0f TO %.0f M" : "%s FROM %.0f M ON", k.say, w.from, w.to), [w] { R.unseen = w; }, [was = R.unseen] { R.unseen = was; });
      }
    return o;
  }
  auto nothing = [] {};
  // how many points there are: what is left at a quarter of the lines has nothing to do with them
  add("lines100", "ALL THE LINES", nothing, nothing, 1);
  add("lines80", "80 % OF THE LINES", nothing, nothing, .8f);
  add("lines55", "55 % OF THE LINES", nothing, nothing, .55f);
  add("lines25", "25 % OF THE LINES", nothing, nothing, .25f);
  // whole passes
  leave("maps", "SHADOW MAPS", NO_MAPS);
  leave("first", "DEPTH OF THE WALLS FIRST", NO_FIRST);
  leave("break", "HALF DEPTH IN THE MIDDLE", NO_BREAK);
  leave("sky", "SKY AND CLOUDS", NO_SKY);
  leave("floats", "SMOKE, SPARKS, RAIN", NO_FLOATS);
  leave("occlusion", "OCCLUSION", NO_OCCLUSION);
  leave("air", "LAMPS IN THE AIR", NO_AIR);
  leave("reflections", "REFLECTIONS", NO_REFLECTIONS);
  leave("meter", "EXPOSURE METER", NO_METER);
  leave("glow", "GLOW", NO_GLOW);
  add("menus", "WRITING AND BUTTONS", [] { game.plain = true; }, [] { game.plain = false; });
  // what stands about
  leave("figures", "PEOPLE AND ANIMALS", NO_FIGURES);
  leave("cars", "CARS", NO_CARS);
  leave("plants", "TREES AND PLANTS", NO_PLANTS);
  leave("props", "THINGS ON THE PAVEMENT", NO_PROPS);
  static const char *fam[FM_N][2] = {{"base", "PAINT, CLOTH, METAL"}, {"ground", "ROADS AND PAVEMENTS"}, {"wall", "WALLS"}, {"rich", "ORNAMENT, STONE"}, {"cut", "LEAVES, SIGNS, FENCES"}, {"pane", "GLASS"}};
  for (int f = 0; f < FM_N; f++) leave(fam[f][0], fam[f][1], NO_FAMILY << f);
  add("lite", "COARSER, NO REFLECTIONS", [] { R.lite = true; }, [] { R.lite = false; });
  // what a point is asked for
  dress("shadowreads", "READING THE SHADOWS", {{"float shadowAt(vec3 p,vec3 n){", "float shadowAt(vec3 p,vec3 n){ return 1.;"}});
  dress("lamps", "LAMPS",
        {{"void lampsOn(vec3 p,vec3 n,vec3 v,float rough,float wrap,float coat,inout vec3 dif,inout vec3 spe,inout vec3 cs){",
          "void lampsOn(vec3 p,vec3 n,vec3 v,float rough,float wrap,float coat,inout vec3 dif,inout vec3 spe,inout vec3 cs){ return;"}});
  dress("mirrors", "FRONTS IN WINDOWS AND PAINT", {{"vec3 envAt(vec3 d,float rough,vec3 p){", "vec3 envAt(vec3 d,float rough,vec3 p){ return skyEnv(d,rough);"}});
  dress("haze", "HAZE", {{"vec3 fogged(vec3 c,vec3 p){", "vec3 fogged(vec3 c,vec3 p){ return c;"}});
  dress("water", "WAVES", {{"vec4 river(vec2 p,vec3 k,float amp){", "vec4 river(vec2 p,vec3 k,float amp){ return vec4(0.,0.,1e-4,0.);"}});
  dress("plain", "ALL MATERIALS AND LIGHT",
        {{"vec3 Ng=normalize(cross(dFdx(vP),dFdy(vP)));",
          "\n#ifdef P_CUT\n  oC=vec4(vC.rgb,1.); return;\n#else\n  oC=vec4(vC.rgb,0.); return;\n#endif\n  vec3 Ng=normalize(cross(dFdx(vP),dFdy(vP)));"}});
  dress("narrow", "WIDE NORMALS AND COLOURS",
        {{"out vec4 vN; out vec4 vC;", "out mediump vec4 vN; out mediump vec4 vC;"},
         {"in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC;", "in vec3 vP; in mediump vec4 vN; in vec2 vUV; in mediump vec4 vC;"},
         {"out vec3 vB; out vec3 vK;", "out mediump vec3 vB; out mediump vec3 vK;"},
         {"in vec3 vB; in vec3 vK;", "in mediump vec3 vB; in mediump vec3 vK;"}});
  {
    static Prog last;
    static const Words W = {{"vec2 u=q; float t=uTime;", "o=vec4(texture(uTex,q).rgb*uExp,1.); return; vec2 u=q; float t=uTime;"}};
    if (last.id || reword(W, [&] { last = makeProg("post", VS_FULL, FS_POST); })) add("grading", "COLOURS OF THE LAST PASS", [] { std::swap(R.post, last); }, [] { std::swap(R.post, last); });
  }
  add("slant", "SHARP TEXTURES ON A SLANT", [] { blunt(true); }, [] { blunt(false); });
  // how it is kept
  if (store.ready()) {
    add("onesample", "FOUR SAMPLES A POINT", [] { storeOn(ONE, 0, 0); }, storeOff, 0, true);
    store.attachMs = (decltype(store.attachMs))gwGL("glFramebufferTexture2DMultisampleEXT");
    if (store.attachMs && offers("GL_EXT_multisampled_render_to_texture2")) {
      add("inside", "SAMPLES THAT LEAVE THE TILE", [] { R.omit |= NO_BREAK, storeOn(INSIDE, 0, 0); }, [] { R.omit &= ~NO_BREAK, storeOff(); }, 0, true);
      add("inside32", "THE SAME, 32 BIT COLOURS", [] { R.omit |= NO_BREAK, storeOn(INSIDE, GL_R11F_G11F_B10F, 0); }, [] { R.omit &= ~NO_BREAK, storeOff(); }, 0, true);
    }
  }
  add("colour32", "64 BIT COLOURS", [] { storeOn(FOUR, GL_R11F_G11F_B10F, 0); }, storeOff, 0, true);
  add("depth24", "32 BIT DEPTH, NOT 24", [] { storeOn(FOUR, 0, GL_DEPTH_COMPONENT24); }, storeOff, 0, true);
  if (fresh.ready()) add("loads", "FETCHING OLD PICTURES", freshOn, freshOff);
  add("cover", "LEAVES CUT OUT BY THE SAMPLE", [] { solidLeaves(true); }, [] { solidLeaves(false); });
  add("backs", "BACKS OF THINGS", [] { oneSided(true); }, [] { oneSided(false); });
  static std::vector<std::thread> idle;
  add("helpers", "HELPERS OF THE PROCESSOR", [] { std::swap(crew.t, idle); }, [] { std::swap(crew.t, idle); });
  return o;
}

// The parts of the phone's own picture. Each is taken away, or done otherwise, and put beside the whole of it, behind a load that keeps the chip awake. Together they say what a triangle and what a point costs, and whose
// they are: all but the sky and what is cut out of cards goes through one short program.
static std::vector<Cut> pieces() {
  std::vector<Cut> o;
  auto add = [&](const char *n, const char *s, std::function<void()> on, std::function<void()> off, float share = 0, bool remakes = false) { o.push_back({n, s, std::move(on), std::move(off), share, remakes, {}, {}}); };
  auto leave = [&](const char *n, const char *s, uint16_t what) { add(n, s, [what] { pocket.less = what; }, [] { pocket.less = 0; }); };
  auto nothing = [] {};
  add("lines100", "ALL THE LINES", nothing, nothing, 1);
  add("lines58", "58 % OF THE LINES", nothing, nothing, .58f);
  leave("nothing", "NOTHING IN THE MAIN PASS", Pocket::L_ALL);
  leave("near", "NO CITY NEAR BY", Pocket::L_NEAR);
  leave("afar", "NO CITY FROM AFAR", Pocket::L_AFAR);
  leave("bodies", "NO PEOPLE, NO ANIMALS", Pocket::L_BODIES);
  leave("copies", "NO CARS, TREES, LAMP POSTS", Pocket::L_COPIES);
  leave("cuts", "NO LEAVES, SIGNS, FENCES", Pocket::L_CUTS);
  leave("trees", "NO TREES FROM AFAR", Pocket::L_TREES);
  leave("crowd", "NO CROWD IN THE STANDS", Pocket::L_CROWD);
  leave("sky", "NO SKY", Pocket::L_SKY);
  add("corners", "CORNERS WITHOUT THEIR POINTS", [] { pocket.corners = true; }, [] { pocket.corners = false; });
  add("twice", "EVERY SOLID TRIANGLE TWICE", [] { pocket.twice = true; }, [] { pocket.twice = false; });
  if (pocket.samples > 1) add("one", "ONE SAMPLE, NOT FOUR", [] { pocket.single(true); }, [] { pocket.single(false); }, 0, true);
  add("menus", "NO WRITING, BUTTONS, MAP", [] { game.plain = true; }, [] { game.plain = false; });
  return o;
}

struct Target {  // what the renderer draws into, by the number of its framebuffer
  GLuint fb;
  std::string name;
  int w, h;
  const char *form;
  int samples;
};
static std::vector<Target> targets(int pw, int ph) {
  std::vector<Target> o;
  if (R.phone) return {{pocket.fb, "main", R.W, R.H, "srgb8a8+d24s8", pocket.samples}, {0, "window", pw, ph, "rgba8", 1}};
  auto add = [&](const ::Target &t, const std::string &n, const char *f) {
    if (t.fb) o.push_back({t.fb, n, t.w, t.h, f, 1});
  };
  for (int c = 0; c < 4; c++) o.push_back({R.smFb[c], fmt("shadow%d", c), Renderer::SM, Renderer::SM, "d16", 1});
  for (int c = 0; c < 2; c++) o.push_back({R.keepFb[c], fmt("keep%d", c + 1), Renderer::SM, Renderer::SM, "d16", 1});
  o.push_back({R.roofFb, "roof", 512, 512, "d24", 1});
  o.push_back({R.msFb, "scene", R.W, R.H, store.colour == GL_RGBA8 ? "rgba8+d24" : store.colour == GL_R11F_G11F_B10F ? "r11g11b10f+d24" : store.colour ? "rgba16f+d24" : "rgba16f+d32f", store.how == ONE ? 1 : 4});
  add(R.zT, "halfdepth", "r32f"), add(R.aoT, "occlusion", "rg16f"), add(R.aoB, "blur", "rg8"), add(R.airT, "air", "r11g11b10f"), add(R.hdr, "resolve", "rgba16f");
  add(R.halfT, "half", "rgba16f"), add(R.ssrT, "reflections", "rgba16f"), add(R.refl, "mirror", "rgba16f"), add(R.eyeT, "meter", "rgba16f");
  for (int i = 0; i < Renderer::BL; i++) add(R.bloom[i], fmt("glow%d", i + 1), "r11g11b10f");
  o.push_back({0, "window", pw, ph, "rgba8", 1});
  return o;
}

// ---- what lies in the memory of the graphics chip ----
// The driver itself is asked how large everything is. What it puts beside that for its own use nobody can ask.
static void memory(const char *place, bool each) {
  typedef void(APIENTRY * Ask)(GLenum, GLenum, GLint *);
  static const auto level = (void(APIENTRY *)(GLenum, GLint, GLenum, GLint *))gwGL("glGetTexLevelParameteriv");
  static const auto isBuffer = (GLboolean(APIENTRY *)(GLuint))gwGL("glIsBuffer");
  static const Ask ask = (Ask)gwGL("glGetBufferParameteriv");
  std::vector<std::pair<double, std::string>> all;
  double textures = 0, buffers = 0, city = 0, far = 0;
  int n = 0;
  auto look = [&](const char *name, GLenum t, GLuint id) {
    if (!id || !level) return;
    Renderer::tex(TU_A, t, id);
    double sum = 0;
    GLint first[4] = {};
    for (GLint l = 0; l < 14; l++) {
      static const GLenum ASK[] = {0x1000, 0x1001, 0x8071, 0x9106, 0x805C, 0x805D, 0x805E, 0x805F, 0x884A};  // width, height, depth, samples; bits of red, green, blue, alpha, depth
      GLint v[9] = {};
      for (int k = 0; k < 9; k++) level(t, l, ASK[k], &v[k]);
      if (v[0] < 1 || v[1] < 1) break;
      if (!l) std::copy(v, v + 4, first);
      sum += (double)v[0] * v[1] * std::max(1, v[2]) * std::max(1, v[3]) * (v[4] + v[5] + v[6] + v[7] + (v[8] == 24 ? 32 : v[8])) / 8;
      if (t == GL_TEXTURE_2D_MULTISAMPLE || (v[0] == 1 && v[1] == 1)) break;
    }
    textures += sum;
    all.push_back({sum, fmt("%s size=%dx%dx%d samples=%d", name, first[0], first[1], first[2], first[3])});
  };
  const GLenum D2 = GL_TEXTURE_2D, DA = GL_TEXTURE_2D_ARRAY, MS = store.how == FOUR ? GL_TEXTURE_2D_MULTISAMPLE : GL_TEXTURE_2D;
  look("noise", D2, R.noise), look("wear", D2, R.wear), look("waves", D2, R.wave), look("words", D2, R.words), look("letters", D2, R.font), look("signs", DA, R.atlas), look("leaves", DA, R.leaf);
  look("cloth", DA, R.cloth), look("portraits", DA, R.port), look("crowd", DA, R.folkTex), look("bends", D2, R.defTex), look("lamps", D2, R.lDat), look("lampgrid", D2, R.lIdx), look("roofs", D2, R.roofTex);
  look("shadows", DA, R.smTex), look("keptshadows", DA, R.keepTex), look("scenecolour", MS, R.msCol), look("scenedepth", MS, R.msDep);
  const std::pair<const char *, const ::Target *> T[] = {{"resolve", &R.hdr}, {"mirror", &R.refl}, {"halfdepth", &R.zT}, {"half", &R.halfT}, {"reflections", &R.ssrT}, {"occlusion", &R.aoT}, {"blur", &R.aoB}, {"air", &R.airT}};
  for (auto &q : T) look(q.first, D2, q.second->tex);
  look("mirrordepth", D2, R.refl.depth);
  for (auto &b : R.bloom) look("glow", D2, b.tex);
  look("phone", D2, pocket.tex), look("wires", DA, pocket.fence), look("grades", GL_TEXTURE_3D, pocket.table);
  if (pocket.fb) textures += pocket.tw * pocket.th * 4., all.push_back({pocket.tw * pocket.th * 4., fmt("phonedepth size=%dx%dx1 samples=%d", pocket.tw, pocket.th, pocket.samples)});  // a buffer that cannot be asked how large it is
  for (GLuint id = 1, miss = 0; isBuffer && ask && miss < 4000; id++) {
    if (!isBuffer(id)) {
      miss++;
      continue;
    }
    GLint size = 0;
    glBindVertexArray(0), glBindBuffer(GL_ARRAY_BUFFER, id), ask(GL_ARRAY_BUFFER, 0x8764, &size);
    miss = 0, n++, buffers += size;
  }
  for (auto &t : W.tile)
    if (t) city += t->mesh.bytes + t->glass.bytes, far += t->far.bytes;
  std::sort(all.rbegin(), all.rend());
  for (auto &q : all)
    if (each && q.first > 2e5) say(fmt("texture mb=%.2f name=%s", q.first * 1e-6, q.second.c_str()));
  say(fmt("memory place=%s textures=%.1f buffers=%.1f of=%d nearcity=%.1f farcity=%.1f", place, textures * 1e-6, buffers * 1e-6, n, city * 1e-6, far * 1e-6));
}

// ---- the same city every time ----
static void quiet() {  // nobody about but the player, whatever has been going on
  crunch.leave(true);
  for (auto &c : cars.v) c.on = false;
  for (auto &a : traffic.ag) a.on = false;
  for (auto &s : traffic.slot) s = 0;
  for (auto &s : traffic.spot) s.car = -1;
  traffic.stray.clear();
  for (auto &h : lots.held) h.car = -1;
  for (auto &a : missions.act) a.on = false;
  for (auto &a : missions.host) a.on = false;
  for (auto &n : life.npc) n.on = false, n.rag = -1;
  for (auto &n : police.a) n.on = false, n.rag = -1;
  std::fill(std::begin(life.ragOf), std::end(life.ragOf), -1), std::fill(std::begin(police.ragOf), std::end(police.ragOf), -1);
  fires.clear(), fires.scar.clear(), fx.hearth.clear();
  gEnv.rain = gEnv.wet = gEnv.fog = gEnv.rate = 0;
  hero.dead = hero.busted = false;
  hero.hp = 1;
  hero.heat = 0;
  hero.veh = -1;
  game.mode = Game::PLAY;
  game.in = Input();
}
static void dice() {  // all of them as they are at the start of the program
  cars.r = Rng(808), fx.r = Rng(321), ears.r = Rng(606), debris.r = Rng(606), life.r = Rng(4242), traffic.r = Rng(313), police.r = Rng(9111), sk8.r = Rng(99), fires.r = Rng(4711);
  arsenal.r = Rng(9090), player.r = Rng(5150), fauna.r = Rng(717), places.r = Rng(1977), crunch.rng = Rng(1974), missions.r = Rng(2002), gRng = Rng(77);
}

struct Shot {  // one picture, seconds on the clock of gwNow()
  double begun = 0, sent = 0, told = 0, gone = 0, done = 0;  // the first of it goes to the driver; all of it has; it is handed to the screen; the chip is done with it
  int mark = -1;
};
// What this thread works: seconds, and millions of cycles. While it waits for the graphics chip its core is slowed down, and the same work takes more seconds, but as many cycles.
struct Toil {
  int core = -1;
  double ghz = gwCore(core), from = gwWorked(false), work = 0, cycles = 0;
  void done() {
    int c = -1;
    work = gwWorked(false) - from, ghz = (ghz + gwCore(c)) / 2, cycles = work * ghz * 1000;
  }
};
struct Result {
  const Spot *s = nullptr;
  int w = 0, h = 0;
  double rate = 0, avg = 0, mid = 0, low = 0, chip = 0, steps = 0, scene = 0, driver = 0, swap = 0, work = 0, full = 0;  // full: see Bench::weigh
  const char *limit = "";
};

struct Bench {
  bool on = false;      // while it runs, the window leaves everything to it
  bool key = false;     // somebody wants it to stop, or has seen enough of the page
  bool stop = false;    // of all of it
  bool broken = false;  // the window was gone for a moment: what was being measured says nothing
  Order o;
  std::vector<Result> all;
  std::vector<Cut> cut;
  std::vector<const Spot *> deep;  // the places where every part was tried
  const int *pw = nullptr, *ph = nullptr;
  std::function<bool()> pump;
  float share = 1;  // of the lines
  int tier = 0;     // the quality it measures
  View view;
  Pilot me;
  int car = -1;
  vec3 goal;
  double skew = 0;  // between the clock of the marks and gwNow()
  bool alive() { return pump() && !key; }

  // True once when somebody has asked for it: on the page of the menu, or before the program was started.
  bool due() {
    static const char *order = getenv("GRIDLOCK_BENCH");
    static bool first = true;
    if (first) first = false, recall();
    const char *const w = front.test ? front.test : order;
    if (!w) return false;
    (front.test ? front.test : order) = nullptr;
    if (!strcmp(w, "copy")) return copy(), false;
    o = Order(), o.read(w);
    return true;
  }

  // ---- what somebody does meanwhile ----
  // The window tells it. While it measures, ESC, the phone's "back" or two quick taps stop it; a single one was only a thumb that held the phone. On a page only its buttons do something.
  enum { MEASURES, SHOWS, PAGE } doing = MEASURES;
  bool wish = false;  // the results on the clipboard
  double tapped = -9;
  void hit(float x, float y) {  // with a finger or the mouse, in the units of the canvas
    const double t = gwNow();
    if (doing == PAGE) wish |= copies.has(x, y), key |= goes.has(x, y);
    if (doing == MEASURES) key |= stop |= t - tapped < 1;
    if (doing == SHOWS) key = true;
    tapped = t;
  }
  void type(int code) {  // a key by its number on a Mac, as everywhere
    enum { C = 8, ENTER = 36, SPACE = 49, ESC = 53 };
    if (doing == PAGE && code == C) wish = true;
    if (code == ESC) stop = true;
    if (code == ESC || (doing != MEASURES && (code == ENTER || code == SPACE))) key = true;
  }

  // ---- what stays of it ----
  // The results of the last tests in short, the oldest first, as many as go into one message. They also lie beside the saved game: a driver that falls over one of the short shaders takes the
  // whole program along, and then the last line still says how far it came.
  static const size_t LETTER = 20000;
  std::vector<std::string> past;
  std::string heard;  // what the page of the menu and the pages here say about them
  std::string letter() const {
    std::string o;
    for (const std::string &s : past) o += s;
    return o;
  }
  void note(const std::string &now = "") {  // now: what begins next
    past.back() = brief(told) + (now.empty() ? "" : "now " + now + "\n");
    if (past.back().size() > LETTER) past.back().resize(past.back().rfind('\n', LETTER) + 1);
    while (letter().size() > LETTER) past.erase(past.begin());
    keep();
  }
  void keep() const { Saves::write(saves.dir, "speedtest.txt", letter()); }
  void recall() {  // what the last start of the program has left
    std::string s;
    if (FILE *f = saves.dir.empty() ? nullptr : fopen((saves.dir + "/speedtest.txt").c_str(), "rb")) {
      char b[4096];
      for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0 && s.size() < 2 * LETTER;) s.append(b, n);
      fclose(f);
    }
    past.clear();
    for (size_t a = s.compare(0, 6, "begin ") ? std::string::npos : 0, b; a != std::string::npos; a = b) {  // one test after the other
      if (b = s.find("\nbegin ", a); b != std::string::npos) b++;
      past.push_back(s.substr(a, b == std::string::npos ? b : b - a));
    }
    heard = past.empty() || past.back().find("\nend ") != std::string::npos ? "" : "The last test did not get to its end. This copies how far it came, for a message.";
    front.results = (int)past.size(), front.heard = heard;
  }
  void copy() {
    const std::string s = "GRIDLOCK '02, SPEED TEST\n" + letter();
    const bool ok = gwCopy(s.c_str());
    front.heard = heard = ok ? fmt("Copied, %.0f KB. Now paste it into a message.", (double)s.size() / 1000) : "It could not be copied. Please take a picture of every page instead.";
    if (aloud) fprintf(stderr, "BENCH copied=%d letters=%d\n", ok, (int)s.size());
  }

  // ---- places ----
  void go(const Spot &s) {
    quiet(), dice();
    gTime = 440 * (floorf(gTime / 440) + 1);  // ten rounds of the traffic lights: they stand as they did. Never back, for much in the city waits for a time to come
    player.board = false;
    car = -1, me = Pilot();
    front.title = s.ride == FLIGHT;
    if (front.title) {
      game.mode = Game::TITLE;
      front.page = Front::HOME, front.sel = 0, front.leg = -1;
      view = front.fly(0);
      front.legT = 3, front.t = 9;  // past the fade, with the whole page there
      return;
    }
    const fair::Stand &S = fair::stand(0);
    vec3 at = s.ride == SITS ? vec3{S.at(S.deep * 3 + .25f), S.floor(3), fair::AZ - 6} : s.at;
    float yaw = s.yaw * RAD;
    W.stream(at, {0, 0, 0}, true);
    if (s.ride >= 0) {
      float d;
      vec3 along = yawDir(yaw);
      if (const int l = gMap.nearest(at, &d, along, false, 40); l >= 0) at = gMap.at(l, d, &along), yaw = atan2f(along.z, along.x);
      at.y = W.ground(at.x, at.z, 5).y;
      player.toFoot(at + vec3{0, 0, 6}, yaw);
      for (int k = 0; k < 3; k++) game.tick(true);  // the traffic notices that he is somewhere else and starts afresh. Not while his car stands there
      car = cars.spawn(s.ride, at, yaw, VM_PARKED);
      player.enter(car);
      player.wire = 0;
      Vehicle &c = cars.v[car];
      c.v = along * (s.kmh / 3.6f), c.mode = VM_SIM;
      for (float &w : c.wv) w = s.kmh / 3.6f / VEH[s.ride].wheelR;
    } else
      player.toFoot(s.ride == SITS ? at : vec3{at.x, W.ground(at.x, at.z, at.y + 5).y, at.z}, yaw);
    gEnv.hour = s.hour, gEnv.rain = gEnv.wet = s.rain;
    front.sky = 0;  // rain that was asked for stays: see Front::apply
    mcam.init = false, mcam.yaw = yaw;
    goal = hero.p + yawDir(yaw) * 900;
    while (s.ride == SITS && extras.due()) extras.make(), std::this_thread::sleep_for(std::chrono::milliseconds(1));  // the crowd is made on the first visit
  }
  void hands(const Spot &s) {  // what he does in the next picture
    bool *d = game.in.down;
    hero.hp = 1;
    if (s.stars) hero.heat = std::max(hero.heat, s.stars - .4f);
    if (s.ride == WALKS) d[K_UP] = true;
    if (s.ride < 0 || hero.veh != car) return;
    const VehCtl k = me.drive(cars.v[car], goal, {0, 0, 0}, std::max(12.f, s.kmh / 3.6f), true, 1 / 60.f);
    d[K_UP] = k.thr > .1f, d[K_DOWN] = k.brk > .1f || k.thr < -.1f, d[K_LEFT] = k.steer < -.12f, d[K_RIGHT] = k.steer > .12f;
  }
  bool settle(const Spot &s) {
    if (s.stars) police.raise((float)s.stars, s.stars);
    for (int k = 0; k < (int)(s.before * 60); k++) {
      if (k % 20 == 0 && !alive()) return false;
      if (s.ride >= 0) W.stream(hero.p, hero.v, true);  // traffic and police only appear where the ground has been built. Whoever drives ahead of it meets others every time
      hands(s);
      view = game.advance(1 / 60.f, true);
    }
    if (s.ride != FLIGHT) W.stream(hero.p, hero.v, true), gEnv.hour = s.hour;
    return true;
  }

  // ---- time ----
  void show(Shot &c, float dt, float share_, bool exact = false) {  // exact: the time of every single picture counts, not how many there are in a second
    fresh.picture();
    load.draw();
    R.lite = o.lite || R.lite, R.gpuMs = 0;
    game.draw(view, dt, 0, *pw, *ph, share_);
    c.sent = std::chrono::duration<double>(laps.when[Laps::SEND].time_since_epoch()).count() + skew;
    c.told = gwNow();
    gwSwap();
    laps(Laps::SWAP);
    c.gone = gwNow();
    c.mark = gwMark();
    if (exact && c.mark < 0) gw_glFinish(), c.gone = gwNow();  // it is asked again when nobody else can tell
  }
  static void settleMarks(std::vector<Shot> &q) {  // every mark is asked for once. A machine that cannot tell: the picture is done when it has been handed over
    for (Shot &c : q)
      if (!(c.done = gwMarkTime(c.mark))) c.done = c.gone;
  }
  static double chip(const Shot &c, const Shot &before) { return c.done - std::max(before.done, c.sent); }  // seconds the graphics chip was busy with it, or waited in the middle of it
  bool measure(const Spot &s, Result &r) {
    const int WARM = 8;
    std::vector<Shot> q;
    double ghz = 0, all0 = 0, cycles = 0, way = 0;  // way: metres
    std::map<int, int> cores;
    laps.on = true;
    broken = false;
    for (int k = 0; k < WARM + o.n; k++) {
      if (!alive()) return false;
      if (k == WARM) std::fill(laps.took, laps.took + Laps::N, 0.), std::fill(laps.work, laps.work + Laps::N, 0.), all0 = gwWorked(true);
      Toil w;
      Shot c;
      c.begun = gwNow();
      laps.start();
      hands(s);
      view = game.advance(1 / 60.f, true);
      game.mix();
      show(c, 1 / 60.f, share);
      q.push_back(c);
      if (k < WARM) continue;
      w.done();
      ghz += w.ghz, cores[w.core]++, cycles += w.cycles / o.n;
      way += len(flat(hero.veh >= 0 ? cars.v[hero.veh].v : hero.v)) / 60;
    }
    laps.on = false;
    const double all1 = gwWorked(true), n = o.n;
    settleMarks(q);
    std::vector<double> t;
    r.s = &s, r.w = R.W, r.h = R.H;
    double lag = 0;
    for (size_t k = WARM; k < q.size(); k++) {
      t.push_back((q[k].done - q[k - 1].done) * 1000);
      r.chip += chip(q[k], q[k - 1]) * 1000 / n, lag += (q[k].done - q[k].begun) * 1000 / n;
    }
    r.avg = (q.back().done - q[WARM - 1].done) * 1000 / n;
    std::sort(t.begin(), t.end());
    r.mid = t[t.size() / 2];
    const size_t worst = std::max<size_t>(1, t.size() / 100);
    for (size_t k = 0; k < worst; k++) r.low += t[t.size() - 1 - k] / worst;
    r.rate = 1000 / r.avg;
    for (int p = 0; p < Laps::N; p++) {
      const double ms = laps.took[p] * 1000 / n;
      (p <= Laps::EFFECTS ? r.steps : p == Laps::SWAP ? r.swap : p == Laps::SEND || (p >= Laps::SHADOWS && p <= Laps::FLAT) ? r.driver : r.scene) += ms;
      r.work += laps.work[p] * 1000 / n;
    }
    // The processor is asked first: a chip that has time left is given a lower clock until it is busy as well, so that its time alone says nothing
    r.limit = r.work > r.avg * .8 ? "PROCESSOR" : r.chip > r.avg * .9 ? "GRAPHICS" : "BOTH";
    std::string l = fmt("place name=%s", s.name);
    plus(l, "rate", r.rate, 1), plus(l, "avg", r.avg), plus(l, "mid", r.mid), plus(l, "low", r.low), plus(l, "chip", r.chip), plus(l, "steps", r.steps), plus(l, "scene", r.scene);
    plus(l, "driver", r.driver), plus(l, "swap", r.swap), plus(l, "work", r.work), plus(l, "all", (all1 - all0) * 1000 / n), plus(l, "lag", lag), plus(l, "ghz", ghz / n), plus(l, "mcycles", cycles, 1);
    int core = -1, most = 0;
    for (auto &c : cores)
      if (c.second > most) core = c.first, most = c.second;
    l += fmt(" kmh=%.1f core=%d size=%dx%d limit=%s x=%.1f z=%.1f", way / o.n * 60 * 3.6, core, r.w, r.h, r.limit, hero.p.x, hero.p.z);  // x, z: where he was in the end. Two runs of the same must agree
    if (s.ride >= 0 && hero.veh != car) l += " out=1";  // he has lost his car on the way
    if (broken) l += " broken=1";
    say(l);
    for (int how = 0; how < 2; how++) {
      std::string c = fmt("%s place=%s", how ? "work" : "cpu", s.name);
      for (int p = 0; p < Laps::N; p++) plus(c, PART[p], (how ? laps.work : laps.took)[p] * 1000 / n, 3);
      say(c);
    }
    say(fmt("span place=%s from=%.6f till=%.6f pictures=%d", s.name, q[WARM - 1].done, q.back().done, o.n));
    return true;
  }
  static constexpr const char *PART[Laps::N] = {"player", "traffic", "police",  "cars",     "fair",   "fights", "people", "animals", "jobs", "notes",   "effects", "camera", "tiles",
                                                "sound",  "city",    "figures", "vehicles", "things", "light",  "choice", "send",    "shadows", "main", "after",   "flat",   "swap"};

  // ---- what the last picture was made of, pass by pass, while the world stands still ----
  bool look(const Spot &s) {
    const std::vector<Target> to = targets(*pw, *ph);
    auto of = [&](GLuint fb) -> const Target * {
      for (auto &t : to)
        if (t.fb == fb) return &t;
      return nullptr;
    };
    laps.on = false;
    fresh.left.clear();
    auto still = [&](Tap::How h) {
      gw_glFinish();
      listen(true), tap.begin(h);
      const double t = gwNow();
      tap.last = t;
      game.draw(view, 0, 0, *pw, *ph, share);
      tap.finish(), listen(false);
      gwSwap();
      return t;
    };
    still(Tap::COUNT);
    const std::vector<Pass> one = tap.pass;
    long calls = 0, tris = 0, placed = 0, quick_ = 0, sent = tap.early;
    std::vector<std::pair<double, int>> top;
    double spent = 0;
    for (auto &p : one) calls += p.calls, tris += p.tris, placed += p.placed, quick_ += p.quick, sent += p.sent;
    for (int f = 0; f < T_N; f++) spent += tap.spent[f], top.push_back({tap.spent[f], f});
    std::sort(top.rbegin(), top.rend());
    std::string l = fmt("driver place=%s calls=%ld triangles=%ld placed=%ld quick=%ld sent=%ld", s.name, calls, tris, placed, quick_, sent);
    plus(l, "ms", spent * 1000);
    for (size_t k = 0; k < 9 && top[k].first > 0; k++) l += fmt(" %s=%.2f/%ld", FN[top[k].second] + 2, top[k].first * 1000, tap.calls[top[k].second]);
    say(l);
    std::vector<double> alone(one.size(), 0), row(one.size(), 0);
    const int N = o.trace ? 12 : 3;
    for (Tap::How h : {Tap::ALONE, Tap::MARK})
      for (int k = 0; k < N; k++) {
        if (!alive()) return false;
        const double t0 = still(h);
        if (tap.pass.size() != one.size()) continue;  // one of the wide shadow maps had its turn
        std::string b = fmt("beat place=%s how=%s at=%.6f", s.name, h == Tap::ALONE ? "alone" : "row", t0);
        for (size_t i = 0; i < one.size(); i++) {
          const Pass &p = tap.pass[i];
          if (!p.till) continue;  // no clock for it, see Tap::finished
          (h == Tap::ALONE ? alone : row)[i] += (i || h == Tap::ALONE ? p.till - p.from : p.till - t0) * 1000 / N;
          b += fmt(" %d:%.2f:%.2f", (int)i, (p.from - t0) * 1000, (p.till - t0) * 1000);
        }
        if (o.trace && h == Tap::ALONE) say(b);
      }
    for (size_t i = 0; i < one.size(); i++) {
      const Pass &p = one[i];
      const Target *t = of(p.fb);
      std::string q = fmt("pass place=%s i=%d name=%s", s.name, (int)i, t ? t->name.c_str() : "other");
      if (p.nth) q += fmt("+%d", p.nth);
      if (t) q += fmt(" size=%dx%d form=%s samples=%d", t->w, t->h, t->form, t->samples);
      const bool z = t && strstr(t->form, "+d"), only = t && t->form[0] == 'd';
      const GLbitfield need = z ? GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT : only ? GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT;
      q += fmt(" begins=%s calls=%ld triangles=%ld placed=%ld quick=%ld figures=%ld sent=%ld programs=%ld", (p.wiped & need) == need ? "cleared" : p.copied ? "copied" : R.phone && !p.fb && pocket.drop ? "dropped" : "loaded", p.calls, p.tris, p.placed, p.quick, p.figures, p.sent, p.progs);
      plus(q, "driver", p.driver * 1000), plus(q, "alone", alone[i]), plus(q, "row", row[i]);
      say(q);
    }
    return true;
  }

  // ---- and what each part of it costs ----
  // Pictures of the place as it stands, a few with everything and a few without the part, in turns, so that what changes slowly meanwhile does the same to both. The chip has no pause in
  // between: the first pictures of every turn still wait for what came before and do not count, and behind the last one comes another, for the corners of a picture are worked on while the
  // points of the one before it are.
  bool turns(const Spot &s, Cut &q) {
    struct Turn {
      size_t from, till;  // the pictures that count
    };
    const int N = q.remakes ? 5 : 3, SKIP = q.remakes ? 3 : 1;
    std::vector<Turn> o_;
    std::vector<Shot> shots;
    std::vector<Cost> cpu;
    bool ok = true;
    for (int t = 0; ok && t <= o.rounds * 2; t++) {
      const bool without = t % 2;
      if (without) q.on();
      o_.push_back({shots.size() + (size_t)SKIP, shots.size() + (size_t)N});
      for (int k = 0; k < N + (t == o.rounds * 2) && (ok = alive()); k++) {
        Toil w;
        Shot a;
        laps.start();
        a.begun = gwNow();
        show(a, 0, without && q.share > 0 ? q.share : share, true);
        w.done();
        shots.push_back(a);
        cpu.push_back({0, (a.told - a.begun) * 1000, w.work * 1000, w.cycles});
      }
      if (without) q.off();
    }
    settleMarks(shots);
    if (!ok) return false;
    std::string at[2];
    for (size_t t = 0; t < o_.size(); t++) {
      const Turn u = o_[t];
      Cost c;
      for (size_t i = u.from; i < u.till; i++) {
        cpu[i].chip = chip(shots[i], shots[i - 1]) * 1000, idle += load.n > 0 && shots[i].told > shots[i - 1].done;
        for (int k = 0; k < 4; k++) c[k] += cpu[i][k] / (double)(u.till - u.from);
      }
      (t % 2 ? q.without : q.with).push_back(c);
      at[t % 2] += fmt("%s%.6f:%.6f", t > 1 ? "/" : "", shots[u.from - 1].done, shots[u.till - 1].done);
    }
    if (o.trace) say(fmt("turns place=%s part=%s pictures=%d whole=%s without=%s", s.name, q.name.c_str(), N - SKIP, at[0].c_str(), at[1].c_str()));
    return true;
  }
  // The memory of a phone runs faster and slower by turns, half a second each or so, and a picture for which much is fetched and stored takes up to a third longer then. It says nobody how
  // fast it runs, but everybody gets the fast one now and then: of all turns the quickest third counts. spread: how far that lies apart.
  static double quick(const std::vector<Cost> &c, int what, double &spread) {
    std::vector<double> v;
    for (Cost q : c) v.push_back(q[what]);
    std::sort(v.begin(), v.end());
    const size_t n = (v.size() + 2) / 3;
    double m = 0;
    for (size_t k = 0; k < n; k++) m += v[k] / (double)n;
    spread = n ? (v[n - 1] - v[0]) / 2 : 0;
    return m;
  }
  bool light() const { return R.phone || !looks.now.empty(); }  // a picture that leaves the chip time to spare. Left to itself it slows down then, and its milliseconds say nothing
  // So what the chip needs for such a picture at full speed is measured behind a load that keeps it busy, in turns with a picture that lacks the main pass.
  bool weigh(const Spot &s, Result &r) {
    load.start(15);
    Cut q{"nothing", "", [w = o.look] { looks.set(w + "+nothing"); }, [w = o.look] { looks.set(w); }};
    if (R.phone) q.on = [] { pocket.less = Pocket::L_ALL; }, q.off = [] { pocket.less = 0; };
    idle = 0;
    const bool ok = turns(s, q);
    load.n = 0;
    if (!ok) return false;
    double a, b;
    const double all = quick(q.with, 0, a), main = all - quick(q.without, 0, b);
    r.full = std::max(0., all - load.ms);
    say(fmt("weight place=%s chip=%.2f main=%.2f spread=%.2f load=%.2f idle=%d", s.name, r.full, main, sqrt(a * a + b * b), load.ms, idle));
    return true;
  }
  int idle = 0;  // how many of the pictures that count the chip has had to wait for, load or not: their milliseconds are the processor's
  void count(long &calls, long &tris) {
    calls = tris = 0;
    listen(true), tap.begin(Tap::COUNT);
    game.draw(view, 0, 0, *pw, *ph, share);
    listen(false);
    gwSwap();
    for (auto &p : tap.pass) calls += p.calls, tris += p.tris;
  }
  bool dissect(const Spot &s, Result &r) {
    const bool behind = R.phone || o.looks;  // behind a load, see weigh()
    if (cut.empty() && !o.looks) cut = R.phone ? pieces() : cuts(o.far);
    if (cut.empty()) {
      cut.push_back({"lines100", "ALL THE LINES", [] {}, [] {}, 1, true, {}, {}});
      cut.push_back({"lines55", "55 % OF THE LINES", [] {}, [] {}, .55f, true, {}, {}});
      for (auto &q : looks.tries(o.look)) cut.push_back({q.name, q.say, [w = q.words] { looks.set(w); }, [w = o.look] { looks.set(w); }, 0, looks.remakes(o.look, q.words), {}, {}});
    }
    for (Cut &c : cut) c.with.clear(), c.without.clear();
    std::vector<Cost> whole;
    long calls, tris, c, t;
    count(calls, tris);
    if (behind) load.start(15);
    idle = 0;
    for (Cut &q : cut) {
      if (!o.parts.empty() && !Order::in(o.parts, q.name.c_str())) continue;
      note(fmt("place=%s part=%s", s.name, q.name.c_str()));
      q.on(), count(c, t), q.off();
      q.calls = calls - c, q.tris = tris - t;
      if (o.far && !q.calls && !q.tris) {  // nothing of that stands there
        q.with.push_back(Cost()), q.without.push_back(Cost());
        continue;
      }
      laps.on = true;
      const bool ok = turns(s, q);
      laps.on = false;
      if (!ok) return load.n = 0, false;
      whole.insert(whole.end(), q.with.begin(), q.with.end());
    }
    load.n = 0;
    static const char *KEY[] = {"chip", "draw", "work", "mcycles"};
    double d[2], m;
    std::string l = fmt("whole place=%s", s.name);
    for (int i = 0; i < 4; i++) {
      plus(l, KEY[i], quick(whole, i, d[0]));
      if (!i) plus(l, "spread", d[0]);
    }
    say(l + fmt(" calls=%ld triangles=%ld size=%dx%d load=%.2f idle=%d", calls, tris, R.W, R.H, behind ? load.ms : 0, idle));
    if (behind) r.full = std::max(0., quick(whole, 0, d[0]) - load.ms);
    if (std::find(deep.begin(), deep.end(), &s) == deep.end()) deep.push_back(&s);
    for (Cut &q : cut) {
      if (q.with.empty()) continue;
      l = fmt("without place=%s part=%s", s.name, q.name.c_str());
      for (int i = 0; i < 4; i++) {
        m = quick(q.with, i, d[0]) - quick(q.without, i, d[1]);
        plus(l, KEY[i], m);
        if (!i) plus(l, "spread", sqrt(d[0] * d[0] + d[1] * d[1])), saved.push_back({&s, q.name, q.say, m, sqrt(d[0] * d[0] + d[1] * d[1])});
      }
      say(l + fmt(" calls=%ld triangles=%ld", q.calls, q.tris));
    }
    return true;
  }
  struct Saving {
    const Spot *s;
    std::string name, say;
    double chip, spread;
  };
  std::vector<Saving> saved;

  // ---- the page with the results ----
  double loaded = 0;    // seconds the program took to start, from the window
  bool shown = false;  // everything is measured, and the page waits for somebody to touch it
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static const char *text(GLenum what) {
    static const auto get = (const GLubyte *(APIENTRY *)(GLenum))gwGL("glGetString");
    const char *t = get ? (const char *)get(what) : nullptr;
    return t ? t : "?";
  }
  const char *title() const { return o.looks || (R.phone && o.deep) ? "WHAT EACH PIECE COSTS" : o.deep ? "SPEED TEST, LONG" : o.look == SIMPLE ? "THE SIMPLE LOOK" : o.look == RICH ? "THE RICH LOOK" : o.look.empty() ? "THE GAME AS IT IS" : "SPEED TEST"; }
  // Below a page: a button that copies and one that goes on, large enough for a thumb. Nothing else on it does anything, so that nobody loses a page by picking the phone up.
  struct Button {
    float x = 0, y = 0, w = 0, h = 0;
    bool has(float px, float py) const { return px >= x && px < x + w && py >= y && py < y + h; }
  } copies, goes;
  static constexpr float FOOT = 78;  // so much of the height is theirs
  void foot(bool more) {
    const float h = 54, y = ink.H - h - 14;
    goes = {ink.W - 40 - 180, y, 180, h}, copies = {goes.x - 16 - 280, y, 280, h};
    for (const Button *b : {&copies, &goes}) {
      const bool c = b == &copies;
      ink.box(b->x, b->y, b->w, b->h, 10, C(c ? Ink::CAB : 0x4a4654));
      ink.text(FN_STEN, 24, b->x + b->w * .5f, b->y + h * .5f, C(c ? Ink::NIGHT : Ink::PAPER), c ? "COPY THE RESULTS" : more ? "NEXT PAGE" : "DONE", 0);
    }
    ink.fit(FN_BODY, 18, 40, y + h * .5f, C(Ink::PAPER), !heard.empty() ? heard : gTouch ? "" : "C copies, ENTER goes on", copies.x - 60);
  }
  void paper(const char *title) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    Renderer::tex(TU_NOISE, GL_TEXTURE_2D, R.noise);
    ink.begin(0, *pw, *ph);
    ink.box(0, 0, ink.W, ink.H, 0, C(0x14131a), C(0x2a2430));
    const float wide = ink.text(FN_STEN, 44, 40, 38, C(Ink::CAB), title);
    static const char *Q[] = {"LOW", "MEDIUM", "HIGH"};
    const float r = ink.W - 40;
    const float room = r - ink.text(FN_CAPS, 17, r, 26, C(Ink::PAPER), fmt("%.44s    ", text(GL_RENDERER)) + Front::built(), 1) - 40 - wide - 50;
    if (R.phone || choice.offered) ink.fit(FN_STEN, 28, 40 + wide + 26, 40, C(Ink::PAPER), R.phone ? "NEW PICTURE" : "OLD PICTURE", room);  // where there are two, whoever looks at the page has to know which it was
    const int lines = (int)(*ph * share + .5f);
    ink.text(FN_BODY, 16, r, 50, C(Ink::DUST), fmt("%d of %d lines, %s%s%s, %d pictures in each place", lines, *ph, !looks.now.empty() ? looks.now.c_str() : R.phone ? "new picture" : Q[tier], o.lite ? " lite" : "",
                                                   o.near > 0 ? fmt(", nothing beyond %.0f m", o.near).c_str() : "", o.n), 1);
    ink.checkRow(40, 68, ink.W - 80, 4, .85f);
  }
  void page(const Spot *now) {  // now: the place that is being measured
    paper(title());
    const float W = ink.W, x0 = 40, c[] = {W * .355f, W * .44f, W * .53f, W * .62f, W * .71f}, b0 = W * .74f, b1 = W - 40, row = (ink.H - 128 - FOOT - 24) / 8;
    static const char *head[] = {"A SECOND", "MIDDLE", "SLOWEST", "GRAPHICS", "PROCESSOR"};
    bool full = false;  // a look: the chip has time to spare and slows down, so what counts is what it needs at full speed
    double top = 36;
    for (auto &r : all) full |= r.full > 0, top = std::max(top, std::max(r.full > 0 ? r.full : r.chip, r.steps + r.scene + r.driver) * 1.03);
    for (int k = 0; k < 5; k++) ink.text(FN_CAPS, 15, c[k], 92, C(Ink::DUST), head[k], 1), ink.text(FN_BODY, 14, c[k], 110, C(Ink::DUST), k == 3 && full ? "ms, full speed" : k ? "ms" : "pictures", 1);
    auto at = [&](double ms) { return b0 + (float)(ms / top) * (b1 - b0); };
    for (double ms : {1000 / 60., 1000 / 30.}) {
      ink.box(at(ms) - 1, 118, 2, row * 8 + 10, 0, C(Ink::PAPER, .25f));
      ink.text(FN_CAPS, 15, at(ms), 100, C(Ink::DUST), ms < 20 ? "60" : "30", 0);
    }
    float y = 128 + row * .5f;
    for (auto &r : all) {
      ink.text(FN_CAPS, 19, x0, y, C(Ink::PAPER), r.s->say);
      ink.text(FN_STEN, 36, c[0], y, C(r.rate >= 59 ? Ink::GO : r.rate >= 29.5 ? Ink::CAB : Ink::STOP), fmt("%.0f", r.rate), 1);
      const double cpu = r.steps + r.scene + r.driver, gpu = r.full > 0 ? r.full : r.chip, v[] = {r.mid, r.low, gpu, cpu};
      for (int k = 0; k < 4; k++) ink.text(FN_BODY, 22, c[k + 1], y, C(k > 1 && (k == 2) == (r.limit[0] == 'G') && r.limit[0] != 'B' ? Ink::CAB : Ink::PAPER), fmt("%.1f", v[k]), 1);
      const float h = row * .28f;
      ink.box(b0, y - h - 1, at(gpu) - b0, h, 2, C(0xe06a3c));
      float x = b0;
      const std::pair<double, unsigned> part[] = {{r.steps, 0x7fb2e6}, {r.scene, 0x4a82c4}, {r.driver, 0x2f5688}};
      for (auto &q : part) ink.box(x, y + 1, (float)(q.first / top) * (b1 - b0), h, 2, C(q.second)), x += (float)(q.first / top) * (b1 - b0);
      y += row;
    }
    if (now) ink.text(FN_CAPS, 19, x0, y, C(Ink::CAB), now->say), ink.text(FN_BODY, 20, c[0], y, C(Ink::DUST), "is being measured ...", -1);
    const float f = ink.H - FOOT - 10;
    float x = x0;
    const std::pair<const char *, unsigned> key_[] = {{"graphics chip", 0xe06a3c}, {"steps of the world", 0x7fb2e6}, {"what is to be seen", 0x4a82c4}, {"drawing calls", 0x2f5688}};
    for (auto &q : key_) ink.box(x, f - 7, 14, 14, 2, C(q.second)), x += 20 + ink.text(FN_BODY, 16, x + 20, f, C(Ink::DUST), q.first) + 24;
    if (loaded > 0) ink.text(FN_BODY, 16, W - 40, f, C(Ink::DUST), fmt("started in %.1f s", loaded), 1);
    if (now)
      ink.text(FN_BODY, 18, x0, ink.H - 40, C(Ink::PAPER), gTouch ? "Leave it alone until the table is full. Two quick taps stop it." : "Leave it alone until the table is full. ESC stops it.");
    else
      foot(!saved.empty());
    ink.flush();
    gwSwap();
  }
  // What the long form has found: the parts that cost most first. Of the looks, and of the phone's own picture, also what is quicker instead: there the parts are put beside the whole. Returns whether there are more of
  // them than fit from this one on.
  static const size_t ROWS = 15;
  bool costs(size_t from) {
    paper(title());
    const bool beside = R.phone || o.looks;
    std::vector<std::pair<double, std::string>> by;  // the mean over the places, and which part it is
    for (auto &q : saved) {
      if (o.looks ? q.name == "lines100" : !R.phone && !q.name.compare(0, 5, "lines")) continue;  // the same once more, to see how it trembles; and another number of lines is no part of a picture
      auto i = std::find_if(by.begin(), by.end(), [&](auto &b) { return b.second == q.name; });
      if (i == by.end()) i = by.insert(by.end(), {0, q.name});
      i->first += q.chip / (double)deep.size();
    }
    std::sort(by.rbegin(), by.rend());
    const float W = ink.W, x0 = 40, step = std::min(200.f, (W - 500) / (float)std::max<size_t>(1, deep.size()));
    auto col = [&](size_t k) { return W - 40 - step * (float)(deep.size() - 1 - k); };
    for (size_t k = 0; k < deep.size(); k++) {
      std::string n = deep[k]->name;
      for (char &c : n) c = (char)toupper(c);
      ink.text(FN_CAPS, 17, col(k), 92, C(Ink::DUST), n, 1);
    }
    if (beside) std::reverse(by.begin(), by.end());  // what makes it slower first
    ink.fit(FN_BODY, 16, x0, 92, C(Ink::DUST), !beside ? "milliseconds of the graphics chip a picture is quicker without it" : R.phone ? "milliseconds of the graphics chip more (+) or less (-) than the whole of it"
                                                                                                                                : "milliseconds of the graphics chip more (+) or less (-) than the simple look", col(0) - x0 - 90);
    float y = 124;
    if (beside) {
      ink.text(FN_CAPS, 17, x0, y, C(Ink::CAB), R.phone ? "THE NEW PICTURE ITSELF, AT FULL SPEED" : "THE SIMPLE LOOK ITSELF, AT FULL SPEED");
      for (size_t c = 0; c < deep.size(); c++)
        for (auto &r : all)
          if (r.s == deep[c]) ink.text(FN_STEN, 22, col(c), y, C(Ink::CAB), fmt("%.1f", r.full), 1);
      y += 33;
    }
    for (size_t k = from; k < by.size() && k < from + ROWS; k++, y += 33) {
      if (k % 2) ink.box(x0 - 10, y - 16, W - 60, 32, 4, C(0xffffff, .04f));
      for (auto &q : saved) {
        if (q.name != by[k].second) continue;
        ink.text(FN_CAPS, 17, x0, y, C(Ink::PAPER), q.say);
        for (size_t c = 0; c < deep.size(); c++)
          if (deep[c] == q.s) {  // what is smaller than it trembles stays in the dark
            const double v = beside ? -q.chip : q.chip;
            ink.text(FN_BODY, 20, col(c), y, C(fabs(v) < q.spread ? Ink::DUST : v > 3 ? Ink::STOP : v > 1 ? Ink::CAB : v < -1 ? Ink::GO : Ink::PAPER, fabs(v) < q.spread ? .6f : 1), fmt(beside ? "%+.1f" : "%.1f", v), 1);
          }
      }
    }
    foot(from + ROWS < by.size());
    ink.flush();
    gwSwap();
    return from + ROWS < by.size();
  }

  // Nothing is measured: he walks through a place at the usual pace, in the game's own picture, the simple and the rich look, each of them until somebody taps. For eyes, and for pictures of
  // the screen.
  bool stroll(const Spot &s) {
    static const std::pair<const char *, const char *> LOOK[] = {{"", "THE GAME AS IT IS"}, {SIMPLE, "THE SIMPLE LOOK"}, {RICH, "THE RICH LOOK"}};
    for (auto &q : LOOK) {
      if (*q.first && !looks.ready()) return true;
      if (!looks.set(q.first)) continue;  // this driver does not take it
      note(fmt("show place=%s look=%s", s.name, *q.first ? q.first : "own"));
      go(s);
      if (!settle(s)) return false;
      doing = SHOWS;
      const double begun = gwNow();
      double last = begun, since = begun, each = 0;
      int n = 0, all_ = 0;
      while (alive()) {
        const double t = gwNow();
        if (n++, all_++; t - since > 1) each = (t - since) / n, since = t, n = 0;
        if (t - begun < 20)
          hands(s);
        else
          game.in.down[K_UP] = false;  // far enough
        const float dt = (float)std::min(.05, t - last);
        last = t;
        view = game.advance(dt);
        game.mix();
        game.draw(view, dt, 0, *pw, *ph, share);
        const std::string l = q.second + (each > 0 ? fmt(", %.0f A SECOND.  ", 1 / each) : std::string(".  ")) + (gTouch ? "A TAP SHOWS THE NEXT ONE" : "ENTER SHOWS THE NEXT ONE");
        ink.begin(0, *pw, *ph);
        const float w = ink.width(FN_CAPS, 18, l) + 28;
        ink.box(ink.W * .5f - w * .5f, 8, w, 30, 6, C(Ink::NIGHT, .8f));  // up there nothing of the game is ever written
        ink.text(FN_CAPS, 18, ink.W * .5f, 24, C(Ink::PAPER), l, 0);
        ink.flush();
        gwSwap();
      }
      const bool on_ = pump() && !stop;
      key = false, doing = MEASURES;
      say(fmt("show place=%s look=%s rate=%.1f seconds=%.1f", s.name, *q.first ? q.first : "own", all_ / (gwNow() - begun), gwNow() - begun));
      if (!on_) return false;
    }
    looks.set("");
    return true;
  }

  // ---- all of it ----
  struct Before {  // everything that will be changed, to put it back
    Front menu;
    Env sky;
    int tier, seat[2];
    float scale, budget;
    bool lite, off;
  };
  std::unique_ptr<Before> was;
  // The window lends its picture; the size may change while this runs. pump lets it see to what the system wants, and says false when the program is to end.
  void open(const int &pw_, const int &ph_, std::function<bool()> pump_) {
    pw = &pw_, ph = &ph_, pump = std::move(pump_);
    on = true, key = stop = wish = broken = shown = false, doing = MEASURES, heard.clear();
    all.clear(), saved.clear(), deep.clear(), told.clear();
    was.reset(new Before{front, gEnv, R.tier, {cam.mode, mcam.mode}, R.scale, R.budget, R.lite, saves.off});
    saves.off = true;  // from here on nothing is written
    SaveData d;
    d.jobs = (1u << DEF_N) - 1;  // all jobs are done, so nobody rings
    saves.apply(d);
    missions.call.clear();
    gDash.clearJob();
    gDash.line.clear();
    for (auto &b : hud.book) b.done = true;  // and nobody explains anything
    cam.mode = mcam.mode = 0;
    front.cars = 1, front.shake = true, front.look = -1;
    if (o.tier >= 0) R.choose(o.tier);
    tier = R.tier;
    R.budget = 0, R.lite = false;
    if (o.near > 0) R.unseen = {~0u, o.near, 1e9f};
#ifdef __ANDROID__
    const float usual = .8f;
    const int many = 48;
#else
    const float usual = std::min(1.f, 1700.f / (float)*pw);  // as in the game
    const int many = 240;
#endif
    share = o.scale > 0 ? o.scale : usual;
    if (!o.n) o.n = many;
    skew = gwNow() - std::chrono::duration<double>(Laps::Clock::now().time_since_epoch()).count();
    gwHold(false);
  }
  void close() {  // back to the title, as if nothing had happened
    looks.end(), pocket.whole(), load.end();
    R.omit = 0, R.unseen = Unseen(), game.plain = false;
    gwHold(true);
    for (auto &q : dresses)
      for (Prog &p : *q) glDeleteProgram(p.id);
    dresses.clear(), cut.clear();
    quiet();
    saves.apply(saves.held);
    front = was->menu;
    front.title = true, front.leg = -1, front.pageT = 9;
    front.results = (int)past.size(), front.heard = heard;
    if (o.quit) front.quit = true;
    gEnv = was->sky;
    cam.mode = was->seat[0], mcam.mode = was->seat[1];
    R.choose(was->tier);
    R.scale = was->scale, R.lite = was->lite, R.budget = was->budget;
    game.mode = Game::TITLE, game.in = Input(), game.acc = 0;
    saves.off = was->off;
    on = key = false;
  }
  void run(const int &pw_, const int &ph_, std::function<bool()> pump_) {
    open(pw_, ph_, std::move(pump_));
    say(fmt("begin version=4 built=\"%s\" form=%s chip=\"%s\" driver=\"%.90s\" screen=%dx%d scale=%.0f tier=%d lite=%d look=%s near=%.0f pictures=%d at=%.6f loaded=%.1f picture=%s%s", __DATE__,
            o.deep ? "long" : "short", text(GL_RENDERER), text(GL_VERSION), *pw, *ph, share * 100, R.tier, o.lite, o.look.empty() ? "own" : o.look.c_str(), o.near, o.n, gwNow(), loaded, R.phone ? "new" : "old",
            choice.fell.empty() ? "" : (" fell=\"" + choice.fell + "\"").c_str()));
    if (o.picture >= 0 && o.picture != (int)R.phone) say(fmt("lost word=%s", o.picture ? "new" : "old"));  // it cannot be changed any more, see android/window.inc
    if (R.phone) {
      if (!o.look.empty()) say("lost look=" + o.look), o.look.clear();
      for (const auto &q : {std::make_pair(&o.looks, "looks"), std::make_pair(&o.far, "far"), std::make_pair(&o.show, "show")})
        if (*q.first) say(std::string("lost word=") + q.second), *q.first = false;
      o.form();
    }
    if (!o.look.empty() || o.show) {
      const bool can = looks.ready();
      say("offers " + looks.offer);
      if (!can || !looks.set(o.look)) say("lost look=" + o.look);  // what follows is the game's own picture
    }
    for (auto &n : o.only)
      if (std::none_of(std::begin(SPOTS), std::end(SPOTS), [&](const Spot &s) { return s.name == n; })) o.strange.push_back(n);
    for (auto &w : o.strange) say("lost word=" + w);
    static const char *const DEEP[] = {"title", "street", "times", "rain", "derby"};
    bool ok = true;
    past.push_back("");
    if (o.show) gwHold(true);
    for (const Spot &s : SPOTS) {
      if (!ok || !(o.only.empty() || Order::in(o.only, s.name))) continue;
      if (o.show) {
        ok = stroll(s);
        continue;
      }
      note(fmt("place=%s", s.name));
      page(&s);
      Result r;
      for (int again = 0; again < 3; again++) {  // once more if the window was gone for a moment
        r = Result();
        go(s);
        ok = settle(s) && measure(s, r) && look(s) && (!light() || o.deep || weigh(s, r));
        if (!ok || !broken) break;
      }
      if (r.s) memory(s.name, all.empty()), all.push_back(r);
      if (ok && o.deep && (!o.only.empty() || std::find_if(std::begin(DEEP), std::end(DEEP), [&](const char *n) { return !strcmp(n, s.name); }) != std::end(DEEP))) ok = dissect(s, all.back());
    }
    say(fmt("end at=%.6f%s", gwNow(), ok ? "" : " stopped=1"));
    note();
    if (past.back().find("\nplace ") == std::string::npos && past.back().find("\nshow ") == std::string::npos) past.pop_back(), keep();  // stopped before there was anything to tell
    if (!ok && !o.show) heard = "The test was stopped.";
    shown = ok && !o.quit && !o.show;
    if (shown) doing = PAGE;
    for (size_t from = 0, p = 0; shown; p++) {
      key = false;
      bool more = false;
      while (alive()) {
        if (wish) wish = false, copy();
        if (p == 0)
          page(nullptr), more = !saved.empty();
        else
          more = costs(from);
        gwSleep(.05);
      }
      if (!key || stop || !more) break;
      if (p) from += ROWS;
    }
    shown = false;
    close();
  }
};
}  // namespace trial
static trial::Bench bench;
