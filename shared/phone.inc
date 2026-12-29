// The picture as a phone gets it: a renderer of its own beside the one of the PC, for the whole run, if the game is started with GRIDLOCK_PHONE=1 or if he has chosen NEW PICTURE in the app (Choice). What is decided about
// it stands in docs/reports/phone_renderer.md. Included by gridlock.cpp behind Renderer, whose eye for what can be seen it shares (see, pick, hang); its corners come from phone_mesh.inc, its programs from phone_glsl.inc.
//
// Two passes, and nobody reads a picture before the last one. A phone's chip draws tile by tile in a small memory of its own and is slow whenever a whole picture has to go to the large one or come back:
//   main     four samples a point that never leave the tile, of which one point comes out; everything cleared at the start, the depth thrown away at the end. People, cars and things first, then the city near
//            by, the city from afar, what a picture cuts out, the sky
//   window   its old content thrown away at the start; the picture is stretched into it, and all text follows in the same pass at the full sharpness of the screen
// This is the first picture, part 2b. What is not there yet, shadows, lamps, panes, smoke, rain and more, costs nothing here either: section 13 of the design says which line brings each of them.
#include "phone_glsl.inc"
#ifndef APIENTRY
#define APIENTRY
#endif
static void *driver(const char *name) {  // something of the graphics driver that the game calls nowhere else, or null
#ifdef GW_PLATFORM
  return gwGL(name);
#else
  return nullptr;
#endif
}
static bool offers(const char *extension) {
  static const auto stri = (const GLubyte *(APIENTRY *)(GLenum, GLuint))driver("glGetStringi");
  static const auto geti = (void(APIENTRY *)(GLenum, GLint *))driver("glGetIntegerv");
  GLint n = 0;
  if (stri && geti) geti(GL_NUM_EXTENSIONS, &n);
  for (GLint i = 0; i < n; i++)
    if (const GLubyte *e = stri(GL_EXTENSIONS, (GLuint)i); e && !strcmp((const char *)e, extension)) return true;
  return false;
}

static_assert(M_PAINT == 19, "ahead() in phone_glsl.inc knows paint by this number");
static struct Pocket {
  enum How : uint8_t { STEPS, METRES, COPIES, HOWS };  // how a corner says where it is, see CORNER_GLSL
  static constexpr const char *HOW[HOWS] = {"", "#define METRES\n", "#define COPIES\n"}, *NAME[HOWS] = {"", " far", " piece"};
  struct Shader : Prog {
    GLint at = -1, step = -1;  // where the origin and the step of a range go
  };
  Shader plain[HOWS], front[2], land[2], cut[HOWS], tree[2], crowd, sky, last;
  std::vector<std::pair<std::string, GLuint>> names;  // of all of them, for whoever counts what they do
  struct Day {  // the block of this name in phone_glsl.inc, which says what everything is
    mat4 vp;
    vec4 eye, sun, sunC, mean, up, side, back, glow, haze, hazeD, pane, bulb, sky[6];
  } day;
  GLuint ubo = 0, fence = 0, domeVao = 0;
  int domeN = 0;
  std::vector<InstP> piece;
  std::vector<const GpuMesh *> all;  // the still city and what moves, the nearest first

  // ---- the target of the main pass ----
  GLuint fb = 0, tex = 0, deep = 0;
  int tw = 0, th = 0, samples = 1;  // how large it is, how many samples a point has in the tile
  void(APIENTRY *drop)(GLenum, GLsizei, const GLenum *) = nullptr;  // glInvalidateFramebuffer
  void(APIENTRY *attach)(GLenum, GLenum, GLenum, GLuint, GLint, GLsizei) = nullptr;
  void(APIENTRY *room)(GLenum, GLsizei, GLenum, GLsizei, GLsizei) = nullptr;
  void unmake() {
    if (fb) glDeleteFramebuffers(1, &fb), glDeleteTextures(1, &tex), glDeleteRenderbuffers(1, &deep);
    fb = tex = deep = 0, tw = th = 0;
  }
  // One for all rungs, as large as the highest of them: a lower one draws into a part of it, and a change of resolution makes nothing anew.
  void fit(int w, int h) {
    w = (w + 31) & ~31, h = (h + 31) & ~31;
    if (fb && w <= tw && h <= th && tw - w <= 64 && th - h <= 64) return;
    unmake();
    tw = w, th = h;
    tex = makeTex(w, h, GL_SRGB8_ALPHA8, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glGenRenderbuffers(1, &deep);
    glBindRenderbuffer(GL_RENDERBUFFER, deep);
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    if (samples > 1) {
      attach(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0, samples);
      room(GL_RENDERBUFFER, samples, GL_DEPTH24_STENCIL8, w, h);
    } else {
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
      glRenderbufferStorageMultisample(GL_RENDERBUFFER, 0, GL_DEPTH24_STENCIL8, w, h);
    }
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, deep);
  }

  // ---- the table of the last pass ----
  // From light as the main pass has pressed it together to what the screen gets: the curve, contrast and colour that FS_POST works out for every point, 32 steps along each axis, which count in roots.
  static const int T = 32;
  GLuint table = 0;
  float night = -9, sat_ = 0;  // what it is made for
  int layer = T;               // the next one that is still as it was
  static uint32_t graded(vec3 c, float nt, float st) {
    c = c * c;
    c = c / std::max(.001f, 1 - std::max(c.x, std::max(c.y, c.z)));
    auto film = [](float x) { return powf(sat((x * (2.51f * x + .03f)) / (x * (2.43f * x + .59f) + .14f)), 1 / 2.2f); };
    c = {film(c.x), film(c.y), film(c.z)};
    const float l = dot(c, vec3{.299f, .587f, .114f});
    c = lerp(vec3{l, l, l}, c, st * lerp(1.f, .45f + .55f * smooth(.02f, .32f, l), nt));
    c = lerp(c, c * c * (vec3{3, 3, 3} - c * 2), .24f * (1 - .45f * nt));
    c = c * lerp(lerp(vec3{1.005f, 1, .995f}, vec3{.97f, 1, 1.05f}, nt), vec3{1.035f, 1, .945f}, smooth(.12f, .80f, l)) + vec3{.012f, .008f, .004f} * ((1 - l) * (1 - nt));
    auto ten = [](float x) { return (uint32_t)lrintf(sat(x) * 1023); };
    return ten(c.x) | ten(c.y) << 10 | ten(c.z) << 20 | 3u << 30;
  }
  void colours(float nt, float st) {  // it changes as slowly as the evening: one layer for each picture then. All at once when the hour jumps
    const bool jump = fabsf(nt - night) > .1f || fabsf(st - sat_) > .1f;
    if (jump || (layer == T && (fabsf(nt - night) > 1 / 64.f || fabsf(st - sat_) > 1 / 64.f))) night = nt, sat_ = st, layer = 0;
    if (layer == T) return;
    static std::vector<uint32_t> px(T * T);
    glActiveTexture(GL_TEXTURE0 + TU_B);
    glBindTexture(GL_TEXTURE_3D, table);
    for (int k = jump ? T : 1; k-- && layer < T; layer++) {
      for (int i = 0; i < T * T; i++) px[i] = graded(vec3{(float)(i % T), (float)(i / T), (float)layer} * (1.f / (T - 1)), night, sat_);
      glTexSubImage3D(GL_TEXTURE_3D, 0, 0, 0, layer, T, T, 1, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV, px.data());
    }
  }

  // ---- made once ----
  Shader made(const std::string &name, const char *vs, const char *fs, const std::string &defs) {
    Shader p;
    (Prog &)p = makeProg(name.c_str(), (std::string(CORNER_GLSL) + vs).c_str(), (std::string(POINT_GLSL) + fs).c_str(), defs + DAY_GLSL, false, false);
    if (const GLuint k = glGetUniformBlockIndex(p.id, "Day"); k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 1);
    p.at = p.u("uAt"), p.step = p.u("uStep"), names.push_back({name, p.id});
    return p;
  }
  void init(const std::function<void(float)> &show) {
    drop = (decltype(drop))driver("glInvalidateFramebuffer");
    attach = (decltype(attach))driver("glFramebufferTexture2DMultisampleEXT"), room = (decltype(room))driver("glRenderbufferStorageMultisampleEXT");
    if (attach && room && offers("GL_EXT_multisampled_render_to_texture") && !getenv("GRIDLOCK_NO_EXT")) samples = 4;
    // Some say that they can and then cannot, with this format or with a stencil. So a small target is made first and asked about, while there is still a choice
    for (const auto whole = (GLenum(APIENTRY *)(GLenum))driver("glCheckFramebufferStatus"); whole; samples = 1) {
      fit(64, 64);
      const GLenum is = whole(GL_FRAMEBUFFER);
      unmake();
      if (is == GL_FRAMEBUFFER_COMPLETE) break;
      if (samples == 1) giveUp(fmt("The graphics driver cannot draw into a picture of the phone's renderer (%x).", is));
    }
    const std::string one = samples > 1 ? "" : "#define ONE\n";
    for (int k = 0; k < HOWS; k++) {
      plain[k] = made(std::string("phone plain") + NAME[k], VS_PLAIN, FS_PLAIN, HOW[k]);
      cut[k] = made(std::string("phone cut") + NAME[k], VS_CUT, FS_CUT, HOW[k] + one);
      if (k < COPIES) front[k] = made(std::string("phone front") + NAME[k], VS_FRONT, FS_FRONT, HOW[k]);  // things in copies have hardly a window: theirs are plain
      if (k < COPIES) land[k] = made(std::string("phone land") + NAME[k], VS_LAND, FS_PLAIN, HOW[k]);
      if (k < COPIES) tree[k] = made(std::string("phone tree") + NAME[k], VS_TREE, FS_TREE, HOW[k] + one + "#define ALONE\n");
      show(.1f + .1f * (k + 1));
    }
    crowd = made("phone crowd", VS_CROWD, FS_PLAIN, std::string(HOW[COPIES]) + "#define ALONE\n");
    sky = made("phone sky", VS_SKY, FS_DOME, HOW[METRES]), last = made("phone last", VS_LAST, FS_LAST, HOW[METRES]);
    last.use(), last.i("uPic", TU_A), last.i("uTable", TU_B);
    glGenBuffers(1, &ubo);
    glGenTextures(1, &table);
    glBindTexture(GL_TEXTURE_3D, table);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGB10_A2, T, T, T, 0, GL_RGBA, GL_UNSIGNED_INT_2_10_10_10_REV, nullptr);
    for (GLenum p : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_3D, p, GL_CLAMP_TO_EDGE);
    for (GLenum p : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_3D, p, GL_LINEAR);
    wires(), vault();
  }
  static constexpr float MESH = .085f;  // metres from one wire of a fence to the next, as FS_SCENE has it
  void wires() {  // one mesh of a fence, 64 points wide, and its smaller copies: from afar their mean is a grey veil
    const int N = 64, F = 4;
    std::vector<uint32_t> px(N * N);
    for (int y = 0; y < N; y++)
      for (int x = 0; x < N; x++) {
        int on = 0;
        for (int k = 0; k < F * F; k++) {
          const float u = (x + (k % F + .5f) / F) / N, v = (y + (k / F + .5f) / F) / N, a = fabsf(u + v - floorf(u + v) - .5f), b = fabsf(u - v - floorf(u - v) - .5f);
          on += .5f - std::max(a, b) < .10f;
        }
        px[y * N + x] = 0xffffff | (uint32_t)(on * 255 / (F * F)) << 24;
      }
    glGenTextures(1, &fence);
    glBindTexture(GL_TEXTURE_2D_ARRAY, fence);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, N, N, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
  }
  void vault() {  // the dome of the sky: rings that lie closest where its colours change fastest, above the horizon
    static const float HIGH[] = {-90, -9, -1.8f, 0, 2.5f, 6, 10.5f, 16, 24, 36, 54, 90};
    const int R_ = (int)(sizeof HIGH / sizeof *HIGH), S = 24;
    std::vector<vec3> p;
    std::vector<uint16_t> i;
    for (int r = 0; r < R_; r++)
      for (int s = 0; s <= S; s++) {
        const float e = HIGH[r] * PI / 180, a = TAU * s / S;
        p.push_back({cosf(e) * cosf(a), sinf(e), cosf(e) * sinf(a)});
        if (r + 1 == R_ || s == S) continue;
        const uint16_t k = (uint16_t)(r * (S + 1) + s), u = (uint16_t)(k + S + 1);
        if (r) i.insert(i.end(), {k, u, (uint16_t)(k + 1)});
        if (r + 2 < R_) i.insert(i.end(), {(uint16_t)(k + 1), u, (uint16_t)(u + 1)});
      }
    GLuint b[2];
    glGenVertexArrays(1, &domeVao), glGenBuffers(2, b);
    glBindVertexArray(domeVao), glBindBuffer(GL_ARRAY_BUFFER, b[0]), glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b[1]);
    glBufferData(GL_ARRAY_BUFFER, p.size() * sizeof(vec3), p.data(), GL_STATIC_DRAW), glBufferData(GL_ELEMENT_ARRAY_BUFFER, i.size() * 2, i.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0), glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(vec3), nullptr);
    domeN = (int)i.size();
  }

  // ---- what a picture can do without for once, or do twice, to see what that costs. Only the speed test sets these (pieces() in bench.inc) ----
  // the still city near by; from afar; all that is made anew in every picture; things in copies; what a picture cuts out of any of them. And what belongs to none of these: the trees from afar, the crowd in the stands
  enum Less : uint16_t { L_NEAR = 1, L_AFAR = 2, L_BODIES = 4, L_COPIES = 8, L_CUTS = 16, L_SKY = 32, L_TREES = 64, L_CROWD = 128, L_ALL = 255 };
  uint16_t less = 0;
  bool twice = false;     // every solid triangle once more, behind itself: it goes the whole way, and only its points are thrown away before they get a colour
  bool corners = false;   // into eight by eight points, so that hardly a triangle meets one
  Shader spare[HOWS + 2];  // what single() needs, and while it is on what it has taken the place of
  void single(bool on) {   // one sample a point in place of four, and back: what is cut out has other programs then, and the next picture makes the target anew
    if (!on && !spare[0].id) return;
    for (int k = 0; k < HOWS + 2; k++) {
      const int how = k < HOWS ? k : k - HOWS;
      if (!spare[k].id) spare[k] = k < HOWS ? made("phone cut, one sample", VS_CUT, FS_CUT, std::string(HOW[how]) + "#define ONE\n") : made("phone tree, one sample", VS_TREE, FS_TREE, std::string(HOW[how]) + "#define ONE\n#define ALONE\n"), names.pop_back();
      std::swap(k < HOWS ? cut[how] : tree[how], spare[k]);
    }
    samples = on ? 1 : 4, unmake();
  }
  void whole() {  // all of it is there again, once, and nothing of this stays in the memory
    if (samples == 1 && spare[0].id) single(false);
    for (Shader &p : spare)
      if (p.id) glDeleteProgram(p.id), p = Shader();
    less = 0, twice = corners = false;
  }
  template <class F>
  void put(bool solid, F draw) const {
    draw();
    if (twice && solid) glDepthFunc(GL_LESS), draw(), glDepthFunc(GL_LEQUAL);
  }

  // ---- the light of this moment ----
  // Taken from what Renderer::environment() has worked out for the PC. There every point asks the sky, the lamps and the shadow maps; here all of that is a handful of colours.
  void hours(const View &v, const mat4 &vp, float ground) {
    const FrameU &f = R.fr;
    auto rgb = [](const vec4 &c) { return vec3{c.x, c.y, c.z}; };
    auto with = [](vec3 c, float w) { return vec4{c.x, c.y, c.z, w}; };
    const float nt = f.envA.x, light = f.pal[16].w, gain = f.envB.y, high = expf(-std::max(v.eye.y, 0.f) / f.fog.y), side = 1 / std::max(1e-3f, sqrtf(f.sky.x * f.sky.x + f.sky.z * f.sky.z));
    const vec3 wall = lerp(vec3{1, 1, 1}, vec3{1.42f, 1.33f, 1.20f}, light) * .5f;  // what sunny walls throw back, as ambient() has it. A half: two colours of light become their mean, and how far each goes to either side of it
    day.vp = vp;
    day.eye = with(v.eye, 0);
    day.sun = with(R.sun, 1 + .06f * std::max(0.f, ground)), day.sunC = with(R.sunCol, 8 * gain * lerp(.6f, 2.2f, nt));
    day.mean = with((rgb(f.pal[8]) + rgb(f.pal[9])) * wall, 0), day.up = with((rgb(f.pal[8]) - rgb(f.pal[9])) * wall, 0);
    day.side = with((rgb(f.pal[10]) - rgb(f.pal[11])) * wall, f.sky.x * side), day.back = with((rgb(f.pal[10]) + rgb(f.pal[11])) * wall, f.sky.z * side);
    day.glow = with(v.eye.x < -1985 ? vec3{0, 0, 0} : rgb(f.pal[17]) * (nt * .8f), 0);  // no lamps in the hills
    day.haze = with(rgb(f.pal[7]), R.exposure);
    day.hazeD = with(rgb(f.pal[6]) - rgb(f.pal[7]), (f.fog.x * high + f.fog.z * std::min(high, 1.f) / 550) / logf(2));  // the second part is thick near by and grows no more after some hundred metres: here it is stretched over the way one sees in a street
    // Glass: a dark room, and a sixth of what stands opposite, which is half sky. Lamps in a room: warm, and by night never so bright that the window burns out
    const vec3 front = vec3{.28f, .225f, .185f} * (rgb(f.pal[8]) * .42f + rgb(f.pal[9]) * .30f + R.sunCol * .10f);
    day.pane = with(vec3{.030f, .034f, .044f} * light + lerp(rgb(f.pal[3]), front, .5f) * .16f, f.envA.w);
    const vec3 bulb = vec3{.95f, .74f, .50f} * (.34f * gain);
    day.bulb = with(bulb * std::min(1.f, exp2f(lerp(3.f, -.1f, nt)) / (bulb.x * R.exposure)), f.envB.x);
    for (int k = 0; k < 6; k++) day.sky[k] = with(rgb(f.pal[k]), k == 0 ? f.sky.x : k == 1 ? f.sky.y : k == 2 ? f.sky.z : k == 3 ? f.fog.w : 0);
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof day, &day, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 1, ubo);
  }

  // ---- drawing ----
  enum Group : uint8_t { BODIES, CLOSE, AFAR };  // all that moves; the city near by; the city from afar
  static Group group(const Renderer::Run &r) { return r.vao == R.dyn.vao ? BODIES : r.metres ? AFAR : CLOSE; }
  static bool closed(int sort) { return sort == KN_SOLID || sort == KN_FRONT; }  // the far sides of closed bodies need no drawing
  static void cull(bool yes) { yes ? glEnable(GL_CULL_FACE) : glDisable(GL_CULL_FACE); }
  static void origin(const Shader &p, const Slim::Range &r) { glUniform3f(p.at, r.at.x, r.at.y, r.at.z), glUniform3f(p.step, r.step.x, r.step.y, r.step.z); }
  void play(int sort, Group g, const Shader &p) const {  // p is in use
    GLuint vao = 0;
    const Slim::Range *in = nullptr;
    for (const Renderer::Run &r : R.runs[sort]) {
      if (group(r) != g) continue;
      if (r.vao != vao) glBindVertexArray(vao = r.vao);
      if (!r.in) {
        put(sort < KN_SIGN, [&] { glDrawElements(GL_TRIANGLES, (GLsizei)r.n, GL_UNSIGNED_INT, (void *)(size_t)(r.first * 4)); });
        continue;
      }
      if (r.in != in && !r.metres) origin(p, *r.in);
      in = r.in;
      put(sort < KN_SIGN, [&] { glDrawElementsBaseVertex(GL_TRIANGLES, (GLsizei)r.n, GL_UNSIGNED_SHORT, (void *)(size_t)(r.first * 2), (GLint)in->base); });
    }
  }
  static bool folk(const Renderer::Batch &b) { return R.iv[(size_t)b.at].pose[0] > .5f; }  // of a crowd that moves: such a mesh has no other pieces
  // Things in copies, or people: the crowd: the pieces of the kinds from .. to, neighbours in one call. Each of them is a single range.
  void copies(const std::vector<Renderer::Batch> &some, int from, int to, const Shader &p, bool people = false) const {
    for (auto &b : some) {
      if (folk(b) != people) continue;
      const GpuMesh &m = *b.m;
      bool ready = false;
      for (size_t c = 0; c < m.ch.size();) {
        const Chunk &q = m.ch[c++];
        uint32_t n = q.n[b.lod];
        if (q.fam < from || q.fam > to || !n) continue;
        for (; c < m.ch.size() && m.ch[c].fam <= to && closed(m.ch[c].fam) == closed(q.fam) && m.ch[c].first[b.lod] == q.first[b.lod] + n; c++) n += m.ch[c].n[b.lod];
        if (!ready) {
          if (!m.vaoI) {
            m.layout(m.vaoI);
            for (int a = 5; a < 10; a++) glEnableVertexAttribArray(a), glVertexAttribDivisor(a, 1);
          }
          const size_t at = (size_t)b.at * sizeof(InstP);
          glBindVertexArray(m.vaoI);
          glBindBuffer(GL_ARRAY_BUFFER, R.ivb);
          for (int a = 0; a < 3; a++) glVertexAttribPointer(5 + a, 4, GL_FLOAT, 0, sizeof(InstP), (void *)(at + a * 16));
          glVertexAttribPointer(8, 4, GL_HALF_FLOAT, 0, sizeof(InstP), (void *)(at + offsetof(InstP, tint)));
          glVertexAttribPointer(9, 4, GL_UNSIGNED_BYTE, 1, sizeof(InstP), (void *)(at + offsetof(InstP, has)));
          origin(p, m.r[0]);
          ready = true;
        }
        cull(closed(q.fam));
        put((int)q.fam < KN_SIGN, [&] { glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)n, GL_UNSIGNED_SHORT, (void *)(size_t)(q.first[b.lod] * 2), b.n); });
      }
    }
  }
  void solids(Group g) {
    for (int k : {KN_THING, KN_SOLID, KN_FRONT, KN_LAND}) {
      Shader &p = (k == KN_FRONT ? front : k == KN_LAND ? land : plain)[g == CLOSE ? STEPS : METRES];
      p.use(), cull(closed(k)), play(k, g, p);
    }
  }
  // How much of the sun reaches a leaf that looks at it, and how much every leaf: in FS_SCENE 1/1.45 and .45/1.45, and what shines through from behind; but most of them lie in the shadow of others, near by and from
  // afar. Until line 4 brings shadows this is their mean, fitted to today's pictures of the park and the lake: without it crowns were twice as bright by day, in rain and at night they are right as they are
  static constexpr float DIRECT = .35f, THROUGH = .16f;
  void cutOuts(const std::vector<Renderer::Batch> &some) {
    // unit: where its pictures are; pull, times, layers, direct, through, leaf, edge: see VS_CUT and FS_CUT
    static const struct {
      int sort, unit;
      float pull, times, layers, direct, through, leaf, edge;
    } CUT[] = {{KN_SIGN, TU_ATLAS, 5e-7f, 1, 255, 1, 0, 0, .02f}, {KN_LEAF, TU_LEAF, 0, 1, 255, DIRECT, THROUGH, 1, .02f}, {KN_FENCE, TU_WEAR, 0, Slimmer::METRES / MESH, 0, 1, 0, 0, 1}};
    cull(false);
    if (samples > 1) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    for (auto &q : CUT)
      for (int k = 0; k < HOWS; k++) {
        Shader &p = cut[k];
        p.use(), p.i("uPage", q.unit), p.f("uPull", q.pull), p.v2("uTimes", q.times, q.layers), p.v2("uSunny", q.direct, q.through), p.f("uCrown", q.leaf), p.f("uEdge", q.edge);
        if (k == COPIES) {
          if (!(less & L_COPIES)) copies(some, q.sort, q.sort, p);
        } else if (k == STEPS) {
          if (!(less & L_NEAR)) play(q.sort, CLOSE, p);
        } else {
          if (!(less & L_BODIES)) play(q.sort, BODIES, p);
          if (!(less & L_AFAR)) play(q.sort, AFAR, p);
        }
      }
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
  }
  void woods() {  // the trees from afar: cards that turn to the eye
    cull(false);
    if (samples > 1) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
    const vec3 leafy = vec3{day.mean.x, day.mean.y, day.mean.z} + vec3{day.back.x, day.back.y, day.back.z} * .45f + vec3{day.sunC.x, day.sunC.y, day.sunC.z} * THROUGH;  // what comes from either side has the mean over all leaves
    for (int k = 0; k < 2; k++) {
      Shader &p = tree[k];
      p.use(), p.f("uReach", R.q().wood[1]), p.v3("uLeafy", leafy), p.v3("uBeam", R.sun * DIRECT);
      play(KN_TREE, k == STEPS ? CLOSE : AFAR, p);
    }
    glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
  }
  // One tree sits for its portrait (Flora::sit), drawn of its slim corners. take: the camera; right, up: what that is for it; wood: how light wood is beside the colour of the leaves
  static void sitting(Shader &p, const GpuMesh &g, const mat4 &take, vec3 right, vec3 up, float wood) {
    p.m("uTake", take), p.v3("uRight", right), p.v3("uOver", up), origin(p, g.r[0]);
    glBindVertexArray(g.vao);
    for (const Chunk &q : g.ch) p.f("uWood", q.fam == KN_LEAF ? 0 : wood), glDrawElements(GL_TRIANGLES, (GLsizei)q.n[0], GL_UNSIGNED_SHORT, (void *)(size_t)(q.first[0] * 2));
  }
  static uint16_t half(float f) {  // for colours: neither negative nor huge, and what is below a sixteen thousandth is nought
    uint32_t x;
    memcpy(&x, &f, 4);
    const int e = (int)(x >> 23) - 112;
    return (uint16_t)(f <= 0 || e <= 0 ? 0 : e > 30 ? 0x7bff : e << 10 | (x >> 13 & 1023));
  }
  void send(vec3 eye) {  // the pieces that R.pick() has found
    piece.resize(R.iv.size());
    for (size_t k = 0; k < piece.size(); k++) {
      const InstV &a = R.iv[k];
      InstP &b = piece[k];
      memcpy(b.m, a.m, sizeof b.m);
      const vec3 t = a.tint[3] > 0 ? Slimmer::dyed({a.tint[0], a.tint[1], a.tint[2]}) : vec3{1, 1, 1};
      b.tint[0] = half(t.x), b.tint[1] = half(t.y), b.tint[2] = half(t.z), b.tint[3] = half(-a.tint[3]);
      const float x = a.m[3] - eye.x, z = a.m[11] - eye.z, to = (x * day.side.w + z * day.back.w) / sqrtf(x * x + z * z + 1e-4f) * .5f + .5f;  // toSun() of the programs
      b.has[0] = (uint8_t)(to * to * to * 255 + .5f), b.has[1] = (uint8_t)a.pose[0], b.has[2] = (uint8_t)a.pose[1], b.has[3] = (uint8_t)(a.pose[2] * 255 + .5f);
    }
    glBindBuffer(GL_ARRAY_BUFFER, R.ivb);
    if (!piece.empty()) glBufferData(GL_ARRAY_BUFFER, piece.size() * sizeof(InstP), piece.data(), GL_STREAM_DRAW);
  }

  void draw(const View &v, float ground, GLuint outFb, int outW, int outH) {  // ground: how high the land lies below the eye
    // what is to be seen
    const Renderer::Shot s = R.aim(v, (float)outW / outH);  // the shape of the window: that of a rung is rounded to whole points, and would show a little more or less
    R.environment();
    R.lights.clear(), R.bulbs.clear(), R.halos.clear(), R.defN = 0;  // whoever moves asks for them, and nobody here shows them yet
    R.sortInsts();
    hours(v, s.VP, ground);
    laps(Laps::LIGHT);
    const Cull view(s.VP, true);
    R.hang(view, s.VP, v.eye);
    const float px = 2 * tanf(v.fov * .5f) / (.8f * outH) * R.q().small * R.coarse * (R.lite ? 1.4f : 1);  // how large a detail has to be: the same on every rung, so that nothing changes its shape with the resolution. .8: the rung that is meant to be the usual one. lite: the last resort of the governor, as in Renderer::prepare
    const std::vector<Renderer::Batch> some = R.pick(view, v.eye, px, 0, 1e9f, &R.veil, Renderer::SOLID);
    laps(Laps::CHOICE);
    R.dyn.flow(R.moving, nullptr);
    send(v.eye);
    laps(Laps::SEND);
    R.nearFirst(all, v.eye);
    R.see(view, all, v.eye, px, 0, 1e9f, &R.veil);
    laps(Laps::CHOICE);
    colours(R.fr.envA.x, v.sat);
    const float most = std::min(1.f, 1080.f / std::max(1, std::min(outW, outH)));  // a phone's window has no more lines than that, and that of a PC draws no more
    fit(std::max(R.W, (int)ceilf(outW * most)), std::max(R.H, (int)ceilf(outH * most)));

    // main. Nothing but a clear of the whole target, without a frame round it, tells the chip that it need not fetch what was there: colour, depth and stencil, or some fetch all three for the sake of the one
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    corners ? glViewport(0, 0, 8, 8) : glViewport(0, 0, R.W, R.H);
    glDisable(GL_SCISSOR_TEST), glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST), glDepthFunc(GL_LEQUAL), glDepthMask(GL_TRUE);
    glFrontFace(GL_CCW);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);
    glEnable(GL_FRAMEBUFFER_SRGB);  // on a phone it cannot be otherwise
    Renderer::tex(TU_ATLAS, GL_TEXTURE_2D_ARRAY, R.atlas), Renderer::tex(TU_LEAF, GL_TEXTURE_2D_ARRAY, R.leaf), Renderer::tex(TU_WEAR, GL_TEXTURE_2D_ARRAY, fence), Renderer::tex(TU_WOOD, GL_TEXTURE_2D_ARRAY, R.port), Renderer::tex(TU_FOLK, GL_TEXTURE_2D_ARRAY, R.folkTex);
    if (!(less & L_BODIES)) solids(BODIES);
    if (!(less & L_COPIES)) plain[COPIES].use(), copies(some, KN_THING, KN_FRONT, plain[COPIES]);
    if (!(less & L_CROWD)) crowd.use(), copies(some, KN_THING, KN_FRONT, crowd, true);
    if (!(less & L_NEAR)) solids(CLOSE);
    if (!(less & L_AFAR)) solids(AFAR);
    if (!(less & L_CUTS)) cutOuts(some);
    if (!(less & L_TREES)) woods();
    cull(false);  // the dome shows its inner side
    if (!(less & L_SKY)) {
      sky.use();
      glBindVertexArray(domeVao);
      glDrawElements(GL_TRIANGLES, domeN, GL_UNSIGNED_SHORT, nullptr);
    }
    static const GLenum GONE[] = {GL_DEPTH_ATTACHMENT, GL_STENCIL_ATTACHMENT};
    if (drop) drop(GL_FRAMEBUFFER, 2, GONE);
    laps(Laps::MAIN);

    // window
    glBindFramebuffer(GL_FRAMEBUFFER, outFb);
    const GLenum old = outFb ? GL_COLOR_ATTACHMENT0 : 0x1800;  // GL_COLOR: what the system gives has another name for it
    if (drop) drop(GL_FRAMEBUFFER, 1, &old);
    glViewport(0, 0, outW, outH);
    glDisable(GL_DEPTH_TEST), glDisable(GL_FRAMEBUFFER_SRGB);
    last.use();
    Renderer::tex(TU_A, GL_TEXTURE_2D, tex), Renderer::tex(TU_B, GL_TEXTURE_3D, table);
    // From the middle of the first point of the picture to the middle of its last one, so that nothing beyond the part that was drawn is ever read. Without stretching each point hits its own
    const float sx = (R.W - 1.f) / std::max(1, outW - 1), sy = (R.H - 1.f) / std::max(1, outH - 1);
    const vec4 span{.5f * outW * sx / tw, .5f * outH * sy / th, (.5f + .5f * (outW - 1) * sx) / tw, (.5f + .5f * (outH - 1) * sy) / th};
    glUniform4fv(last.u("uSpan"), 1, &span.x);
    last.v2("uFade", v.fade, v.fade * .125f);
    glBindVertexArray(R.emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    Renderer::tex(TU_NOISE, GL_TEXTURE_2D, R.noise);  // for whoever writes over it now: the torn edges of paint and tape (Ink)
    laps(Laps::AFTER);
  }
  // After a picture with nothing written on it, what a driver keeps to itself: a target that is none, or a window with one flat colour. Asked once, before he gets to see the first picture, for it waits for the chip. "": all is well
  std::string wrong(GLuint outFb, int outW, int outH) const {
    static const auto whole = (GLenum(APIENTRY *)(GLenum))driver("glCheckFramebufferStatus");
    static const auto read = (void(APIENTRY *)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *))driver("glReadPixels");
    if (!whole || !read) return "";
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    if (const GLenum is = whole(GL_FRAMEBUFFER); is != GL_FRAMEBUFFER_COMPLETE) return fmt("its target is not complete (%x)", is);
    glBindFramebuffer(GL_FRAMEBUFFER, outFb);
    std::vector<uint8_t> px((size_t)outW * 4);
    int lo = 255, hi = 0;
    for (int k = 1; k < 8; k++) {
      read(0, outH * k / 8, outW, 1, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
      for (int i = 0; i < outW; i++) lo = std::min(lo, (int)px[(size_t)i * 4 + 1]), hi = std::max(hi, (int)px[(size_t)i * 4 + 1]);
    }
    return hi - lo < 24 ? fmt("there is nothing to be seen (%d to %d)", lo, hi) : "";
  }
} pocket;

void Renderer::initPhone(const std::function<void(float)> &show) {
  std::thread people([] { peopleMeshes(); });  // while the programs are made
  pocket.init(show);
  ui = makeProg("ui", VS_UI, FS_UI, "", false, false);
  glGenVertexArrays(1, &emptyVao);
  makeLeaves();
  glGenBuffers(1, &ivb);
  defs.resize(DMAX * (LN + 1));  // cars write their dents there; line 12 reads them
  flatShapes();
  people.join();
}
void Renderer::drawPhone(const View &v, float ground, GLuint outFb, int outW, int outH) { pocket.draw(v, ground, outFb, outW, outH); }
