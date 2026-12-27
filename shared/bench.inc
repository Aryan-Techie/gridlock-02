// The speed test: how many pictures a second this machine makes in eight places, and where the time of a picture goes. Included near the end of gridlock.cpp. The
// windows of Windows and Android start it, from OPTIONS or because GRIDLOCK_BENCH asks for it (on a phone an extra of the intent does, see tools/phone/bench.sh),
// and the lab tries whether it still works.
//
// Two runs can only be compared if both show the same. So place, hour, weather, dice, the steps of the world and the number of lines are laid down here, nothing
// adjusts itself meanwhile, and every picture goes out as soon as it is done. The test plays with a game of its own and writes nothing: what he has saved stays.
//
// What it can be asked for, words with commas or spaces between them:
//   short              every place once, about a minute. This is the usual one
//   long               in some places also what each part of the picture costs: it is left out, or done in a simpler way, and the time that saves is measured
//   scale=80           percent of the lines of the screen that are drawn
//   n=48               pictures in each place
//   only=street+rain   these places
//   parts=glow+lamps   these parts, in the long form
//   rounds=2           how often each part is tried there
//   tier=0             the quality, 0 to 2
//   lite               with the last resort of the renderer
//   trace              more pictures of which every pass is timed by itself, for tools/phone/counters.py
//   quit               and then the program ends
// The results are on a page that stays until somebody touches it, and in lines that begin with BENCH on stderr, which on a phone is its log.
namespace trial {
static const float RAD = PI / 180;
static void say(const std::string &s) { fprintf(stderr, "BENCH %s\n", s.c_str()); }
static std::string plus(std::string &s, const char *k, double v, int digits = 2) { return s += fmt(" %s=%.*f", k, digits, v); }

// ---- what it is asked for ----
struct Order {
  bool deep = false, lite = false, trace = false, quit = false;
  float scale = 0;  // 0: as this kind of machine usually draws
  int n = 0, rounds = 2, tier = -1;
  std::vector<std::string> only, parts;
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
      if (k == "long") deep = true;
      if (k == "lite") lite = v != "0";
      if (k == "trace") trace = true;
      if (k == "quit") quit = true;
      if (k == "scale" && x > 0) scale = clampf(x * .01f, .1f, 1);
      if (k == "n" && x > 0) n = std::max(4, (int)x);
      if (k == "rounds" && x > 0) rounds = (int)x;
      if (k == "tier") tier = std::max(0, std::min(2, (int)x));
      if (k == "only") list(only);
      if (k == "parts") list(parts), deep = true;
      w.clear();
      if (!*s) return;
    }
  }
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
                             {"river", "THE RIVER FRONT", {-268, 0, 330}, 180, 18.7f, 0, STANDS, 0, 0, 4.8f}};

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
  long calls = 0, tris = 0, figures = 0, sent = 0, progs = 0;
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
  long calls[T_N] = {};
  GLuint fb = 0;
  bool busy = false;
  void begin(How h) {
    how = h, pass.clear(), times.clear(), fb = ~0u;
    std::fill(spent, spent + T_N, 0.), std::fill(calls, calls + T_N, 0L);
  }
  void close() {
    if (pass.empty() || how == COUNT) return;
    busy = true;
    Pass &p = pass.back();
    const double t = gwNow();
    p.mark = gwMark();
    if (how == ALONE) p.from = std::max(t, last), p.till = last = gwMarkTime(p.mark), gw_glFinish();
    busy = false;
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
    p.calls++, p.figures += times_, p.tris += (mode == GL_TRIANGLES ? n / 3 : mode == GL_TRIANGLE_STRIP ? n - 2 : 0) * times_;
  }
  void send(long n) {
    if (!pass.empty()) pass.back().sent += n;
  }
  static long texel(GLenum f, GLenum t) {
    return (f == GL_RED || f == GL_DEPTH_COMPONENT ? 1 : f == GL_RG ? 2 : f == GL_RGB ? 3 : 4) * (t == GL_FLOAT ? 4 : t == GL_UNSIGNED_SHORT || t == GL_SHORT || t == GL_HALF_FLOAT ? 2 : 1);
  }
  template <int I, class... A>
  void note(A... a) {
    const auto q = std::make_tuple(a...);
    (void)q;
    if constexpr (I == T_glBindFramebuffer) {
      if (std::get<0>(q) != GL_READ_FRAMEBUFFER) turn(std::get<1>(q));
    } else if constexpr (I == T_glDrawElements)
      draw(std::get<0>(q), std::get<1>(q), 1);
    else if constexpr (I == T_glDrawElementsInstanced)
      draw(std::get<0>(q), std::get<1>(q), std::get<4>(q));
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
    else if constexpr (I == T_glUseProgram) {
      if (!pass.empty()) pass.back().progs++;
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

struct Target {  // what the renderer draws into, by the number of its framebuffer
  GLuint fb;
  std::string name;
  int w, h;
  const char *form;
  int samples;
};
static std::vector<Target> targets(int pw, int ph) {
  std::vector<Target> o;
  auto add = [&](const ::Target &t, const std::string &n, const char *f) {
    if (t.fb) o.push_back({t.fb, n, t.w, t.h, f, 1});
  };
  for (int c = 0; c < 4; c++) o.push_back({R.smFb[c], fmt("shadow%d", c), Renderer::SM, Renderer::SM, "d16", 1});
  for (int c = 0; c < 2; c++) o.push_back({R.keepFb[c], fmt("keep%d", c + 1), Renderer::SM, Renderer::SM, "d16", 1});
  o.push_back({R.roofFb, "roof", 512, 512, "d24", 1});
  o.push_back({R.msFb, "scene", R.W, R.H, "rgba16f+d32f", 4});
  add(R.zT, "halfdepth", "r32f"), add(R.aoT, "occlusion", "rg16f"), add(R.aoB, "blur", "rg8"), add(R.airT, "air", "r11g11b10f"), add(R.hdr, "resolve", "rgba16f");
  add(R.halfT, "half", "rgba16f"), add(R.ssrT, "reflections", "rgba16f"), add(R.refl, "mirror", "rgba16f"), add(R.eyeT, "meter", "rgba16f");
  for (int i = 0; i < Renderer::BL; i++) add(R.bloom[i], fmt("glow%d", i + 1), "r11g11b10f");
  o.push_back({0, "window", pw, ph, "rgba8", 1});
  return o;
}

// ---- parts of a picture that can be left out or done in a simpler way ----
struct Cut {
  std::string name, say;
  std::function<void()> on, off;
  float share = 0;                       // of the lines, if it draws another number of them
  std::vector<double> chip, draw, work;  // milliseconds it saves: the graphics chip, the processor by the clock, and what the game's thread worked
};
// Shaders with other words in them. The text is changed on its way to the driver, so that nothing in the game has to know of it.
typedef std::vector<std::pair<const char *, const char *>> Words;
static const Words *words = nullptr;
static std::vector<int> found;
static PFNGLSHADERSOURCEPROC source_ = nullptr;
static bool reword(const Words &w, const std::function<void()> &make) {  // false: one of the words is not in there any more
  words = &w, found.assign(w.size(), 0), source_ = gw_glShaderSource;
  gw_glShaderSource = [](GLuint s, GLsizei n, const GLchar *const *p, const GLint *) {
    std::string all;
    for (GLsizei i = 0; i < n; i++) all += p[i];
    for (size_t k = 0; k < words->size(); k++) {
      const auto &q = (*words)[k];
      for (size_t at = 0; (at = all.find(q.first, at)) != std::string::npos; at += strlen(q.second)) all.replace(at, strlen(q.first), q.second), found[k]++;
    }
    const char *q = all.c_str();
    source_(s, 1, &q, nullptr);
  };
  make();
  gw_glShaderSource = source_;
  bool ok = true;
  for (size_t k = 0; k < w.size(); k++)
    if (!found[k]) ok = false, say(fmt("lost words=\"%.60s\"", w[k].first));
  return ok;
}
static bool offers(const char *extension) {
  static const auto stri = (const GLubyte *(APIENTRY *)(GLenum, GLuint))gwGL("glGetStringi");
  static const auto geti = (void(APIENTRY *)(GLenum, GLint *))gwGL("glGetIntegerv");
  GLint n = 0;
  if (stri && geti) geti(GL_NUM_EXTENSIONS, &n);
  for (GLint i = 0; i < n; i++)
    if (const GLubyte *e = stri(GL_EXTENSIONS, (GLuint)i); e && !strcmp((const char *)e, extension)) return true;
  return false;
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
    gw_glTexImage2D(GL_TEXTURE_2D, 0, (GLint)f, w, h, 0, z ? GL_DEPTH_COMPONENT : GL_RGBA, GL_FLOAT, nullptr);
    for (GLenum p : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) gw_glTexParameteri(GL_TEXTURE_2D, p, GL_NEAREST);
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
// fetches it back from memory for nothing.
static struct Fresh {
  PFNGLBINDFRAMEBUFFERPROC bind = nullptr;
  PFNGLINVALIDATEFRAMEBUFFERPROC drop = nullptr;
  bool on = false;
  std::vector<GLuint> all, left;
} fresh;
static void freshOn() {
  fresh.on = true;
  fresh.all = {0, R.zT.fb, R.aoT.fb, R.aoB.fb, R.hdr.fb, R.halfT.fb, R.ssrT.fb};
  for (auto &b : R.bloom) fresh.all.push_back(b.fb);
  fresh.bind = gw_glBindFramebuffer;
  gw_glBindFramebuffer = [](GLenum t, GLuint f) {
    fresh.bind(t, f);
    const auto i = std::find(fresh.left.begin(), fresh.left.end(), f);
    if (t == GL_READ_FRAMEBUFFER || i == fresh.left.end()) return;
    fresh.left.erase(i);  // the second time in a picture something is laid over what is there
    const GLenum what = f ? GL_COLOR_ATTACHMENT0 : 0x1800;
    fresh.drop(t, 1, &what);
  };
}
static void freshOff() { gw_glBindFramebuffer = fresh.bind, fresh.on = false; }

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
static std::vector<Cut> cuts() {
  std::vector<Cut> o;
  auto add = [&](const char *n, const char *s, std::function<void()> on, std::function<void()> off, float share = 0) { o.push_back({n, s, std::move(on), std::move(off), share, {}, {}, {}}); };
  auto leave = [&](const char *n, const char *s, uint32_t bits) { add(n, s, [bits] { R.omit |= bits; }, [bits] { R.omit &= ~bits; }); };
  auto dress = [&](const char *n, const char *s, const Words &w) {
    auto p = std::make_shared<Dress>();
    if (!reword(w, [&] {
          for (int f = 0; f < FM_N; f++) (*p)[f] = Renderer::material(f, R.tier ? "" : "#define LOW\n");
        }))
      return;
    dresses.push_back(p);
    auto change = [p] {
      for (int f = 0; f < FM_N; f++) std::swap(R.scene[f], (*p)[f]);
    };
    add(n, s, change, change);
  };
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
    add("onesample", "FOUR SAMPLES A POINT", [] { storeOn(ONE, 0, 0); }, storeOff);
    store.attachMs = (decltype(store.attachMs))gwGL("glFramebufferTexture2DMultisampleEXT");
    if (store.attachMs && offers("GL_EXT_multisampled_render_to_texture2")) {
      add("inside", "SAMPLES THAT LEAVE THE TILE", [] { R.omit |= NO_BREAK, storeOn(INSIDE, 0, 0); }, [] { R.omit &= ~NO_BREAK, storeOff(); });
      add("inside32", "THE SAME, 32 BIT COLOURS", [] { R.omit |= NO_BREAK, storeOn(INSIDE, GL_R11F_G11F_B10F, 0); }, [] { R.omit &= ~NO_BREAK, storeOff(); });
    }
  }
  add("colour32", "64 BIT COLOURS", [] { storeOn(FOUR, GL_R11F_G11F_B10F, 0); }, storeOff);
  add("depth24", "32 BIT DEPTH, NOT 24", [] { storeOn(FOUR, 0, GL_DEPTH_COMPONENT24); }, storeOff);
  if ((fresh.drop = (PFNGLINVALIDATEFRAMEBUFFERPROC)gwGL("glInvalidateFramebuffer"))) add("loads", "FETCHING OLD PICTURES", freshOn, freshOff);
  add("cover", "LEAVES CUT OUT BY THE SAMPLE", [] { solidLeaves(true); }, [] { solidLeaves(false); });
  add("backs", "BACKS OF THINGS", [] { oneSided(true); }, [] { oneSided(false); });
  static std::vector<std::thread> idle;
  add("helpers", "HELPERS OF THE PROCESSOR", [] { std::swap(crew.t, idle); }, [] { std::swap(crew.t, idle); });
  return o;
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
struct Cost {  // milliseconds a picture, see Cut
  double chip = 0, draw = 0, work = 0;
};
struct Result {
  const Spot *s = nullptr;
  int w = 0, h = 0;
  double rate = 0, avg = 0, mid = 0, low = 0, chip = 0, steps = 0, scene = 0, driver = 0, swap = 0, work = 0;
  const char *limit = "";
};

struct Bench {
  bool on = false;      // while it runs, the window leaves everything to it
  bool key = false;     // somebody wants it to stop, or has seen enough of the page
  bool broken = false;  // the window was gone for a moment: what was being measured says nothing
  Order o;
  std::vector<Result> all;
  std::vector<Cut> cut;
  std::vector<const Spot *> deep;  // the places where every part was tried
  const int *pw = nullptr, *ph = nullptr;
  std::function<bool()> pump;
  float share = 1;  // of the lines
  View view;
  Pilot me;
  int car = -1;
  vec3 goal;
  double skew = 0;  // between the clock of the marks and gwNow()
  bool alive() { return pump() && !key; }

  // True once when somebody has asked for it: on the page with the options, or before the program was started.
  bool due() {
    static const char *order = getenv("GRIDLOCK_BENCH");
    if (!front.test && !order) return false;
    o = Order();
    if (!front.test) o.read(order);
    front.test = false, order = nullptr;
    return true;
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
      hands(s);
      view = game.advance(1 / 60.f, true);
    }
    if (s.ride != FLIGHT) W.stream(hero.p, hero.v, true), gEnv.hour = s.hour;
    return true;
  }

  // ---- time ----
  void show(Shot &c, float dt, float share_) {
    R.lite = o.lite || R.lite, R.gpuMs = 0;
    game.draw(view, dt, 0, *pw, *ph, share_);
    c.sent = std::chrono::duration<double>(laps.when[Laps::SEND].time_since_epoch()).count() + skew;
    c.told = gwNow();
    gwSwap();
    laps(Laps::SWAP);
    c.gone = gwNow();
    c.mark = gwMark();
  }
  static void close(std::vector<Shot> &q) {  // every mark is asked for once. A machine that cannot tell: the picture is done when it has been handed over
    for (Shot &c : q)
      if (!(c.done = gwMarkTime(c.mark))) c.done = c.gone;
  }
  static double chip(const Shot &c, const Shot &before) { return c.done - std::max(before.done, c.sent); }  // seconds the graphics chip was busy with it, or waited in the middle of it
  bool measure(const Spot &s, Result &r) {
    const int WARM = 8;
    std::vector<Shot> q;
    double ghz = 0, all0 = 0;
    std::map<int, int> cores;
    laps.on = true;
    broken = false;
    for (int k = 0; k < WARM + o.n; k++) {
      if (!alive()) return false;
      if (k == WARM) std::fill(laps.took, laps.took + Laps::N, 0.), std::fill(laps.work, laps.work + Laps::N, 0.), all0 = gwWorked(true);
      int core = -1;
      const float f = gwCore(core);
      if (k >= WARM) ghz += f, cores[core]++;
      Shot c;
      c.begun = gwNow();
      laps.start();
      hands(s);
      view = game.advance(1 / 60.f, true);
      game.mix();
      show(c, 1 / 60.f, share);
      q.push_back(c);
    }
    laps.on = false;
    const double all1 = gwWorked(true), n = o.n;
    close(q);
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
    r.limit = r.chip > r.avg * .9 ? "GRAPHICS" : r.work > r.avg * .8 ? "PROCESSOR" : "BOTH";
    std::string l = fmt("place name=%s", s.name);
    plus(l, "rate", r.rate, 1), plus(l, "avg", r.avg), plus(l, "mid", r.mid), plus(l, "low", r.low), plus(l, "chip", r.chip), plus(l, "steps", r.steps), plus(l, "scene", r.scene);
    plus(l, "driver", r.driver), plus(l, "swap", r.swap), plus(l, "work", r.work), plus(l, "all", (all1 - all0) * 1000 / n), plus(l, "lag", lag), plus(l, "ghz", ghz / n);
    int core = -1, most = 0;
    for (auto &c : cores)
      if (c.second > most) core = c.first, most = c.second;
    l += fmt(" core=%d size=%dx%d limit=%s", core, r.w, r.h, r.limit);
    if (s.ride >= 0 && hero.veh != car) l += " out=1";  // he has lost his car on the way
    if (broken) l += " broken=1";
    say(l);
    for (int how = 0; how < 2; how++) {
      std::string c = fmt("%s place=%s", how ? "work" : "cpu", s.name);
      for (int p = 0; p < Laps::N; p++) plus(c, PART[p], (how ? laps.work : laps.took)[p] * 1000 / n, 3);
      say(c);
    }
    if (o.trace)  // when every picture was ready, for whoever puts the counters of the chip beside it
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
    long calls = 0, tris = 0, sent = 0;
    std::vector<std::pair<double, int>> top;
    double spent = 0;
    for (auto &p : one) calls += p.calls, tris += p.tris, sent += p.sent;
    for (int f = 0; f < T_N; f++) spent += tap.spent[f], top.push_back({tap.spent[f], f});
    std::sort(top.rbegin(), top.rend());
    std::string l = fmt("driver place=%s calls=%ld triangles=%ld sent=%ld", s.name, calls, tris, sent);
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
      const bool z = t && strstr(t->form, "d32f"), only = t && t->form[0] == 'd';
      const GLbitfield need = z ? GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT : only ? GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT;
      q += fmt(" begins=%s calls=%ld triangles=%ld figures=%ld sent=%ld programs=%ld", (p.wiped & need) == need ? "cleared" : p.copied ? "copied" : "loaded", p.calls, p.tris, p.figures, p.sent, p.progs);
      plus(q, "driver", p.driver * 1000), plus(q, "alone", alone[i]), plus(q, "row", row[i]);
      say(q);
    }
    return true;
  }

  // ---- and what each part of it costs ----
  // k pictures of the place as it stands. The first ones still wait for what came before and do not count.
  bool still(float share_, int k, int skip, Cost &c) {
    std::vector<Shot> q;
    c = Cost();
    for (int i = 0; i < k; i++) {
      if (!alive()) return false;
      if (fresh.on) fresh.left = fresh.all;
      Shot a;
      laps.start();
      a.begun = gwNow();
      const double w = gwWorked(false);
      show(a, 0, share_);
      if (i >= skip) c.draw += (a.told - a.begun) * 1000 / (k - skip), c.work += (gwWorked(false) - w) * 1000 / (k - skip);
      q.push_back(a);
    }
    close(q);
    for (int i = skip; i < k; i++) c.chip += chip(q[(size_t)i], q[(size_t)i - 1]) * 1000 / (k - skip);
    return true;
  }
  bool dissect(const Spot &s) {
    if (cut.empty()) cut = cuts();
    for (Cut &c : cut) c.chip.clear(), c.draw.clear(), c.work.clear();
    const int K = 7, SKIP = 3;
    std::vector<Cost> whole;
    laps.on = true;
    Cost a, b, c;
    if (!still(share, K, SKIP, a)) return false;
    for (int turn = 0; turn < o.rounds; turn++)
      for (Cut &q : cut) {
        if (!o.parts.empty() && !Order::in(o.parts, q.name.c_str())) continue;
        q.on();
        const bool ok = still(q.share > 0 ? q.share : share, K, SKIP, c);
        q.off();
        if (!ok || !still(share, K, SKIP, b)) return false;
        whole.push_back(b);  // between two pictures with everything, so that a chip that gets warm does no harm
        q.chip.push_back((a.chip + b.chip) / 2 - c.chip), q.draw.push_back((a.draw + b.draw) / 2 - c.draw), q.work.push_back((a.work + b.work) / 2 - c.work);
        a = b;
      }
    laps.on = false;
    auto sum = [](const std::vector<double> &v, double &spread) {
      double m = 0, lo = 1e9, hi = -1e9;
      for (double x : v) m += x / (double)v.size(), lo = std::min(lo, x), hi = std::max(hi, x);
      spread = v.empty() ? 0 : (hi - lo) / 2;
      return m;
    };
    double lo = 1e9, hi = 0, mean = 0, draw = 0, work = 0, d;
    for (auto &w : whole) lo = std::min(lo, w.chip), hi = std::max(hi, w.chip), mean += w.chip / whole.size(), draw += w.draw / whole.size(), work += w.work / whole.size();
    say(fmt("whole place=%s chip=%.2f from=%.2f till=%.2f draw=%.2f work=%.2f size=%dx%d", s.name, mean, lo, hi, draw, work, R.W, R.H));
    for (Cut &q : cut) {
      if (q.chip.empty()) continue;
      std::string l = fmt("without place=%s part=%s", s.name, q.name.c_str());
      plus(l, "chip", sum(q.chip, d)), plus(l, "spread", d), plus(l, "draw", sum(q.draw, d)), plus(l, "work", sum(q.work, d));
      say(l);
    }
    if (std::find(deep.begin(), deep.end(), &s) == deep.end()) deep.push_back(&s);
    for (Cut &q : cut) saved.push_back({&s, q.name, q.say, q.chip.empty() ? 0 : sum(q.chip, d), q.chip.empty() ? 0 : sum(q.draw, d)});
    return true;
  }
  struct Saving {
    const Spot *s;
    std::string name, say;
    double chip, draw;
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
  void paper(const char *title) {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    Renderer::tex(TU_NOISE, GL_TEXTURE_2D, R.noise);
    ink.begin(0, *pw, *ph);
    ink.box(0, 0, ink.W, ink.H, 0, C(0x14131a), C(0x2a2430));
    ink.text(FN_STEN, 44, 40, 38, C(Ink::CAB), title);
    static const char *Q[] = {"LOW", "MEDIUM", "HIGH"};
    const float r = ink.W - 40;
    ink.text(FN_CAPS, 17, r, 26, C(Ink::PAPER), text(GL_RENDERER), 1);
    ink.text(FN_BODY, 16, r, 50, C(Ink::DUST), fmt("%d x %d of %d x %d, %s%s, %d pictures in each place", R.W, R.H, *pw, *ph, Q[R.tier], o.lite ? " lite" : "", o.n), 1);
    ink.checkRow(40, 68, ink.W - 80, 4, .85f);
  }
  void page(const Spot *now) {  // now: the place that is being measured
    paper("SPEED TEST");
    const float W = ink.W, x0 = 40, c[] = {W * .355f, W * .44f, W * .53f, W * .62f, W * .71f}, b0 = W * .74f, b1 = W - 40, row = (ink.H - 128 - 46) / 8;
    static const char *head[] = {"A SECOND", "MIDDLE", "SLOWEST", "GRAPHICS", "PROCESSOR"};
    for (int k = 0; k < 5; k++) ink.text(FN_CAPS, 15, c[k], 92, C(Ink::DUST), head[k], 1), ink.text(FN_BODY, 14, c[k], 110, C(Ink::DUST), k ? "ms" : "pictures", 1);
    double top = 36;
    for (auto &r : all) top = std::max(top, std::max(r.chip, r.steps + r.scene + r.driver) * 1.03);
    auto at = [&](double ms) { return b0 + (float)(ms / top) * (b1 - b0); };
    for (double ms : {1000 / 60., 1000 / 30.}) {
      ink.box(at(ms) - 1, 118, 2, ink.H - 118 - 46, 0, C(Ink::PAPER, .25f));
      ink.text(FN_CAPS, 15, at(ms), 100, C(Ink::DUST), ms < 20 ? "60" : "30", 0);
    }
    float y = 128 + row * .5f;
    for (auto &r : all) {
      ink.text(FN_CAPS, 19, x0, y, C(Ink::PAPER), r.s->say);
      ink.text(FN_STEN, 36, c[0], y, C(r.rate >= 59 ? Ink::GO : r.rate >= 29.5 ? Ink::CAB : Ink::STOP), fmt("%.0f", r.rate), 1);
      const double cpu = r.steps + r.scene + r.driver, v[] = {r.mid, r.low, r.chip, cpu};
      for (int k = 0; k < 4; k++) ink.text(FN_BODY, 22, c[k + 1], y, C(k > 1 && (k == 2) == (r.limit[0] == 'G') && r.limit[0] != 'B' ? Ink::CAB : Ink::PAPER), fmt("%.1f", v[k]), 1);
      const float h = row * .28f;
      ink.box(b0, y - h - 1, at(r.chip) - b0, h, 2, C(0xe06a3c));
      float x = b0;
      const std::pair<double, unsigned> part[] = {{r.steps, 0x7fb2e6}, {r.scene, 0x4a82c4}, {r.driver, 0x2f5688}};
      for (auto &q : part) ink.box(x, y + 1, (float)(q.first / top) * (b1 - b0), h, 2, C(q.second)), x += (float)(q.first / top) * (b1 - b0);
      y += row;
    }
    if (now) ink.text(FN_CAPS, 19, x0, y, C(Ink::CAB), now->say), ink.text(FN_BODY, 20, c[0], y, C(Ink::DUST), "is being measured ...", -1);
    const float f = ink.H - 22;
    float x = x0;
    const std::pair<const char *, unsigned> key_[] = {{"graphics chip", 0xe06a3c}, {"steps of the world", 0x7fb2e6}, {"what is to be seen", 0x4a82c4}, {"drawing calls", 0x2f5688}};
    for (auto &q : key_) ink.box(x, f - 7, 14, 14, 2, C(q.second)), x += 20 + ink.text(FN_BODY, 16, x + 20, f, C(Ink::DUST), q.first) + 24;
    if (!now) ink.text(FN_BODY, 16, W - 40, f, C(Ink::DUST), (loaded > 0 ? fmt("started in %.1f s     ", loaded) : std::string()) + (gTouch ? "tap to go on" : "any key to go on"), 1);
    ink.flush();
    gwSwap();
  }
  // What the long form has found: the parts that cost most first. Returns whether there are more of them than fit from this one on.
  bool costs(size_t from) {
    paper("WHAT IT COSTS");
    std::vector<std::pair<double, std::string>> by;  // the mean over the places, and which part it is
    for (auto &q : saved) {
      if (q.name.compare(0, 5, "lines") == 0) continue;  // another number of lines is no part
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
    ink.text(FN_BODY, 16, x0, 92, C(Ink::DUST), "milliseconds of the graphics chip a picture is quicker without it");
    const size_t N = 17;
    float y = 124;
    for (size_t k = from; k < by.size() && k < from + N; k++, y += 33) {
      if (k % 2) ink.box(x0 - 10, y - 16, W - 60, 32, 4, C(0xffffff, .04f));
      for (auto &q : saved) {
        if (q.name != by[k].second) continue;
        ink.text(FN_CAPS, 17, x0, y, C(Ink::PAPER), q.say);
        for (size_t c = 0; c < deep.size(); c++)
          if (deep[c] == q.s) ink.text(FN_BODY, 20, col(c), y, C(q.chip > 3 ? Ink::STOP : q.chip > 1 ? Ink::CAB : Ink::PAPER), fmt("%.1f", q.chip), 1);
      }
    }
    ink.text(FN_BODY, 16, W - 40, ink.H - 22, C(Ink::DUST), gTouch ? "tap to go on" : "any key to go on", 1);
    ink.flush();
    gwSwap();
    return from + N < by.size();
  }

  // ---- all of it ----
  // The window lends its picture; the size may change while this runs. pump lets it see to what the system wants, and says false when the program is to end.
  void run(const int &pw_, const int &ph_, std::function<bool()> pump_) {
    pw = &pw_, ph = &ph_, pump = std::move(pump_);
    on = true, key = broken = shown = false;
    all.clear(), saved.clear(), deep.clear();
    // Everything that will be changed, to put it back.
    const Front menu = front;
    const Env sky = gEnv;
    const int tier = R.tier, seat[2] = {cam.mode, mcam.mode};
    const float scale = R.scale, budget = R.budget;
    const bool lite = R.lite, off = saves.off;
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
    R.budget = 1e9f, R.lite = false;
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
    double boot = 0;
#ifdef __ANDROID__
    timespec t;
    clock_gettime(CLOCK_BOOTTIME, &t);
    boot = (double)t.tv_sec + (double)t.tv_nsec * 1e-9 - gwNow();  // what the counters of the chip go by
#endif
    say(fmt("begin version=1 built=\"%s\" form=%s chip=\"%s\" driver=\"%.90s\" screen=%dx%d scale=%.0f tier=%d lite=%d pictures=%d at=%.6f boot=%.6f loaded=%.1f", __DATE__, o.deep ? "long" : "short",
            text(GL_RENDERER), text(GL_VERSION), *pw, *ph, share * 100, R.tier, o.lite, o.n, gwNow(), boot, loaded));
    gwHold(false);
    static const char *const DEEP[] = {"title", "street", "times", "rain", "derby"};
    bool ok = true;
    for (const Spot &s : SPOTS) {
      if (!ok || !(o.only.empty() || Order::in(o.only, s.name))) continue;
      page(&s);
      Result r;
      for (int again = 0; again < 3; again++) {  // once more if the window was gone for a moment
        r = Result();
        go(s);
        ok = settle(s) && measure(s, r) && look(s);
        if (!ok || !broken) break;
      }
      if (r.s) all.push_back(r);
      if (ok && o.deep && (!o.only.empty() || std::find_if(std::begin(DEEP), std::end(DEEP), [&](const char *n) { return !strcmp(n, s.name); }) != std::end(DEEP))) ok = dissect(s);
    }
    R.omit = 0, game.plain = false;
    gwHold(true);
    say(fmt("end at=%.6f%s", gwNow(), ok ? "" : " stopped=1"));
    shown = ok && !o.quit;
    for (size_t from = 0, p = 0; shown; p++) {
      key = false;
      bool more = false;
      while (alive()) {
        if (p == 0)
          page(nullptr), more = !saved.empty();
        else
          more = costs(from);
        gwSleep(.05);
      }
      if (!key || !more) break;
      if (p) from += 17;
    }
    shown = false;
    for (auto &q : dresses)
      for (Prog &p : *q) glDeleteProgram(p.id);
    dresses.clear(), cut.clear();
    // Back to the title, as if nothing had happened.
    quiet();
    saves.apply(saves.held);
    front = menu;
    front.title = true, front.page = Front::HOME, front.leg = -1, front.pageT = 0;
    if (o.quit) front.quit = true;
    gEnv = sky;
    cam.mode = seat[0], mcam.mode = seat[1];
    R.choose(tier);
    R.scale = scale, R.lite = lite, R.budget = budget;
    game.mode = Game::TITLE, game.in = Input(), game.acc = 0;
    saves.off = off;
    on = key = false;
  }
};
}  // namespace trial
static trial::Bench bench;
