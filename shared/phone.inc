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
  enum How : uint8_t { STEPS, METRES, COPIES, BENT, HOWS };  // how a corner says where it is, see CORNER_GLSL. BENT: as COPIES, but what is drawn has been dented
  static constexpr const char *HOW[HOWS] = {"", "#define METRES\n", "#define COPIES\n", "#define COPIES\n#define BENT\n"}, *NAME[HOWS] = {"", " far", " piece", " bent"};
  static std::string card(int how) { return std::string(HOW[how]) + (how == BENT ? "#define CARD\n" : ""); }  // for what is cut out of a picture
  struct Shader : Prog {
    GLint at = -1, step = -1;  // where the origin and the step of a range go
  };
  Shader plain[BENT], front[2], land[2], cut[HOWS], tree[2], bent, crowd, sky, last;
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

  // ---- dents ----
  // What blows have done to a body: seven by three by four nodes that have moved (Vehicle::d). The PC's program blends them for every corner by itself, and their slopes too, and works out how the sheet folds: some 500
  // steps. Here all of that is worked out once for each node, when a blow has moved it, and lies in a small texture of 107 KB that the chip blends: a row for every body that was dented near by lately.
  struct Body {
    vec3 half;
    float cy;
  };
  struct Dent {
    vec3 d[LN];
    uint8_t body;   // which of `kinds` it is
    bool fresh;     // not in the texture yet
    uint32_t seen;  // the last picture that asked for it, 0: none
  };
  static constexpr int KNOTS = 2 * LX * LY * LZ;
  std::vector<Dent> dent;
  std::vector<Body> kinds;
  GLuint dents = 0;
  uint32_t turn = 1;  // of the pictures
  int row(vec3 half, float cy, const vec3 *d) {
    int old = 0;
    for (int k = 0; k < (int)dent.size(); k++) {
      if (!memcmp(dent[k].d, d, sizeof dent[k].d) && kinds[dent[k].body].half.x == half.x && kinds[dent[k].body].cy == cy) return dent[k].seen = turn, k;
      if (dent[k].seen < dent[old].seen) old = k;
    }
    if (dent[old].seen == turn) return -1;  // so many in one picture: the others stay whole, as today
    size_t b = 0;
    while (b < kinds.size() && (kinds[b].half.x != half.x || kinds[b].cy != cy)) b++;
    if (b == kinds.size() && b < 24) kinds.push_back({half, cy});
    if (b == 24) return -1;
    Dent &q = dent[old];
    memcpy(q.d, d, sizeof q.d), q.body = (uint8_t)b, q.fresh = true, q.seen = turn;
    return old;
  }
  // For each node: how far it has moved and how much the sheet is squeezed there, as bend() in VS_SCENE; and how a face turns that lies there, as a vector w: n + cross(w, n) is the way it looks now. The whole of that
  // would be a matrix, three reads more. But at a node lies either a flank, or the front, or the roof, and for a face that looks along one axis two numbers say it exactly; where two of them meet it is their mean.
  static void knots(vec3 half, const vec3 *d, vec4 *to) {
    for (int k = 0; k < LZ; k++)
      for (int j = 0; j < LY; j++)
        for (int i = 0; i < LX; i++) {
          vec3 m[3];         // where a step along x, up, along z leads now: the mean of both sides
          float along[2]{};  // and how much is left of one along x and z, at the side where that is less
          for (int a = 0; a < 3; a++) {
            const int at = a == 0 ? i : a == 1 ? j : k, n = a == 0 ? LX : a == 1 ? LY : LZ, step = a == 0 ? LY * LZ : a == 1 ? LZ : 1, here = (i * LY + j) * LZ + k;
            const float per = (n - 1) * .5f / (a == 0 ? half.x : a == 1 ? half.y : half.z);
            const vec3 lo = at ? (d[here] - d[here - step]) * per : vec3{0, 0, 0}, hi = at < n - 1 ? (d[here + step] - d[here]) * per : vec3{0, 0, 0};
            m[a] = at && at < n - 1 ? (lo + hi) * .5f : lo + hi;
            if (a == 0) along[0] = -std::min(lo.x, hi.x);
            if (a == 2) along[1] = -std::min(lo.z, hi.z);
          }
          const float shear = clampf((fabsf(m[0].y) + fabsf(m[0].z) + fabsf(m[2].x) + fabsf(m[2].y)) * .5f, 0, .5f), squeezed = clampf(along[0], 0, .8f) + .8f * clampf(along[1], 0, .8f) + .37f * shear, far = len(d[(i * LY + j) * LZ + k]);
          m[0].x += 1, m[1].y += 1, m[2].z += 1;
          const vec3 x = cross(m[1], m[2]), y = cross(m[2], m[0]), z = cross(m[0], m[1]);  // which way a face looks now that looked along x, up, along z
          auto by = [](float f) { return 1 / std::max(f, .3f); };                        // none turns round altogether
          const bool front = i == 0 || i == LX - 1, flank = k == 0 || k == LZ - 1, roof = j != 1 || !(front || flank);
          auto mean = [](bool a, float p, bool b, float q) { return a == b ? (p + q) * .5f : a ? p : q; };
          vec4 *o = to + (k * LY + j) * 2 * LX + i;
          const vec3 &e = d[(i * LY + j) * LZ + k];
          o[0] = {e.x, e.y, e.z, squeezed};
          o[LX] = {mean(roof, y.z * by(y.y), flank, -z.y * by(z.z)), mean(front, -x.z * by(x.x), flank, z.x * by(z.z)), mean(front, x.y * by(x.x), roof, -y.x * by(y.y)), std::max(smooth(.10f, .42f, far), std::min(1.f, squeezed * 1.3f))};
        }
  }
  // What a blow leaves on lacquer, 4 m along the body and 2.8 m up and across (Slimmer::beaten), 256 KB with its smaller copies. R: scuffs where something rubbed along it, and a little bare metal where a fold is sharp enough to
  // crack the paint, both in patches and as FS_SCENE has them; G: how dark a fold is on the side that looks down. Both for the worst there is
  GLuint scuff = 0;
  static uint32_t chance(uint32_t x, uint32_t y) { return x = x * 73856093u ^ y * 19349663u, x = (x ^ x >> 15) * 2246822519u, x = (x ^ x >> 13) * 3266489917u, x ^ x >> 16; }
  static float cloud(float x, float y) {  // as the red of uNoise: six layers, each twice as fine as the one before and half as strong
    float sum = 0, a = .5f;
    for (int f = 8; f <= 256; f *= 2, a *= .5f) {
      const float u = x * f, v = y * f, i = floorf(u), j = floorf(v), p = u - i, q = v - j, s = p * p * (3 - 2 * p), t = q * q * (3 - 2 * q);
      auto at = [&](int k, int l) { return (chance((uint32_t)((int)i + k + f * 977), (uint32_t)((int)j + l + f * 131)) & 0xffff) * (1 / 65535.f); };
      sum += a * lerp(lerp(at(0, 0), at(1, 0), s), lerp(at(0, 1), at(1, 1), s), t);
    }
    return (sum / .984f - .5f) * 1.5f + .5f;
  }
  void scuffs() {
    const int N = 256;
    std::vector<uint8_t> px(N * N * 2);
    parallel(N, [&](int j) {
      for (int i = 0; i < N; i++) {
        const float x = (i + .5f) * (4.f / N), s = (j + .5f) * (2.8f / N), y = (s - .8f) / 1.15f;  // on a flank .9 m from the middle
        const float n = cloud(x * .42f + .28f, y * .42f), m = cloud(1.17f + x * .9f, y * 1.3f + x * .9f), lines = cloud(x * .55f + .45f, y * 4.6f), f = Slimmer::folds(x, s);
        const float rub = smooth(.55f, .72f, n * .5f + m * .5f + .035f) * (smooth(.40f, .64f, lines) * .9f + .1f), crack = smooth(.16f, .46f, smooth(.045f, .075f, fabsf(f)) * .6f * (.35f + 1.3f * m) * smooth(.42f, .60f, n + .05f));
        px[(j * N + i) * 2] = MB::b8(std::max(rub * .62f, crack * .75f)), px[(j * N + i) * 2 + 1] = MB::b8(clampf(.16f + (Slimmer::folds(x, s + .02f) - Slimmer::folds(x, s - .02f)) * (1.1f / .04f), 0, .5f));
      }
    });
    scuff = makeTex(N, N, GL_RG8, GL_RG, GL_UNSIGNED_BYTE, px.data(), true, GL_MIRRORED_REPEAT);
    glGenerateMipmap(GL_TEXTURE_2D), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  }
  void hammer() {  // the rows that are new go to the texture
    static std::vector<vec4> px(KNOTS);
    for (size_t k = 0; k < dent.size(); k++) {
      if (!dent[k].fresh) continue;
      dent[k].fresh = false;
      knots(kinds[dent[k].body].half, dent[k].d, px.data());
      glActiveTexture(GL_TEXTURE0 + TU_DEF), glBindTexture(GL_TEXTURE_3D, dents);
      glTexSubImage3D(GL_TEXTURE_3D, 0, 0, (GLint)k * LY, 0, 2 * LX, LY, LZ, GL_RGBA, GL_FLOAT, px.data());
    }
    turn++;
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
      if (k < BENT) plain[k] = made(std::string("phone plain") + NAME[k], VS_PLAIN, FS_PLAIN, HOW[k]);
      cut[k] = made(std::string("phone cut") + NAME[k], VS_CUT, FS_CUT, card(k) + one);
      if (k < COPIES) front[k] = made(std::string("phone front") + NAME[k], VS_FRONT, FS_FRONT, HOW[k]);  // things in copies have hardly a window: theirs are plain
      if (k < COPIES) land[k] = made(std::string("phone land") + NAME[k], VS_LAND, FS_PLAIN, HOW[k]);
      if (k < COPIES) tree[k] = made(std::string("phone tree") + NAME[k], VS_TREE, FS_TREE, HOW[k] + one + "#define ALONE\n");
      show(.1f + .1f * (k + 1));
    }
    bent = made("phone bent", VS_BENT, FS_BENT, HOW[BENT]);
    dent.resize(Renderer::DMAX), scuffs();
    static_assert(LX == 7 && LY == 3 && LZ == 4 && Renderer::DMAX == 80, "knot() in phone_glsl.inc counts them");
    glGenTextures(1, &dents);
    glBindTexture(GL_TEXTURE_3D, dents);
    glTexImage3D(GL_TEXTURE_3D, 0, GL_RGBA16F, 2 * LX, LY * Renderer::DMAX, LZ, 0, GL_RGBA, GL_FLOAT, nullptr);
    for (GLenum p : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_3D, p, GL_CLAMP_TO_EDGE);
    for (GLenum p : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_3D, p, GL_LINEAR);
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
  // the still city near by; from afar; all that is made anew in every picture; things in copies; what a picture cuts out of any of them. And what belongs to none of these: the trees from afar, the crowd in the stands.
  // DENTS leaves nothing out: whatever has been dented is whole again
  enum Less : uint16_t { L_NEAR = 1, L_AFAR = 2, L_BODIES = 4, L_COPIES = 8, L_CUTS = 16, L_SKY = 32, L_TREES = 64, L_CROWD = 128, L_ALL = 255, L_DENTS = 256 };
  uint16_t less = 0;
  bool twice = false;     // every solid triangle once more, behind itself: it goes the whole way, and only its points are thrown away before they get a colour
  bool corners = false;   // into eight by eight points, so that hardly a triangle meets one
  Shader spare[HOWS + 2];  // what single() needs, and while it is on what it has taken the place of
  void single(bool on) {   // one sample a point in place of four, and back: what is cut out has other programs then, and the next picture makes the target anew
    if (!on && !spare[0].id) return;
    for (int k = 0; k < HOWS + 2; k++) {
      const int how = k < HOWS ? k : k - HOWS;
      if (!spare[k].id) spare[k] = k < HOWS ? made("phone cut, one sample", VS_CUT, FS_CUT, card(how) + "#define ONE\n") : made("phone tree, one sample", VS_TREE, FS_TREE, std::string(HOW[how]) + "#define ONE\n#define ALONE\n"), names.pop_back();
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
  enum Who : uint8_t { STILL, DENTED, FOLK };
  Who who(const Renderer::Batch &b) const {  // pick() has put together what is of one sort. FOLK: of a crowd that moves
    const InstV &v = R.iv[(size_t)b.at];
    return v.pose[0] > .5f ? FOLK : v.def > .5f && !(less & L_DENTS) ? DENTED : STILL;
  }
  // Things in copies: the pieces of the kinds from .. to, neighbours in one call. Each of them is a single range.
  void copies(const std::vector<Renderer::Batch> &some, int from, int to, const Shader &p, Who these) const {
    for (auto &b : some) {
      if (who(b) != these) continue;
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
  const Shader &beaten(Shader &p) const {  // for BENT, which is in use: where the dents are, and the sizes of the bodies
    static_assert(sizeof(Body) == 16, "a vec4 for the program");
    Body b[24];
    for (size_t k = 0; k < kinds.size(); k++) b[k] = {vec3{.5f / kinds[k].half.x, .5f / kinds[k].half.y, .5f / kinds[k].half.z}, kinds[k].cy};
    if (!kinds.empty()) glUniform4fv(p.u("uBody"), (GLsizei)kinds.size(), &b[0].half.x);
    return p.i("uDent", TU_DEF), p.i("uScuff", TU_CLOTH), p;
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
        if (k == BENT && q.sort != KN_SIGN) continue;  // lettering and plates are all that such a body has of these
        p.use(), p.i("uPage", q.unit), p.f("uPull", q.pull), p.v2("uTimes", q.times, q.layers), p.v2("uSunny", q.direct, q.through), p.f("uCrown", q.leaf), p.f("uEdge", q.edge);
        if (k >= COPIES) {
          if (!(less & L_COPIES)) copies(some, q.sort, q.sort, k == BENT ? beaten(p) : p, k == BENT ? DENTED : STILL);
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
    for (const Chunk &q : g.ch) p.f("uWood", (int)q.fam == KN_LEAF ? 0 : wood), glDrawElements(GL_TRIANGLES, (GLsizei)q.n[0], GL_UNSIGNED_SHORT, (void *)(size_t)(q.first[0] * 2));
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
      if (const int row = (int)a.def - 1; row >= 0) b.has[1] = (uint8_t)row, b.has[2] = dent[(size_t)row].body;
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
    const std::vector<Renderer::Batch> some = R.pick(view, v.eye, px, 0, 1e9f, &R.veil, Renderer::EACH);
    laps(Laps::CHOICE);
    R.dyn.flow(R.moving, nullptr);
    send(v.eye), hammer();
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
    Renderer::tex(TU_ATLAS, GL_TEXTURE_2D_ARRAY, R.atlas), Renderer::tex(TU_LEAF, GL_TEXTURE_2D_ARRAY, R.leaf), Renderer::tex(TU_WEAR, GL_TEXTURE_2D_ARRAY, fence), Renderer::tex(TU_WOOD, GL_TEXTURE_2D_ARRAY, R.port), Renderer::tex(TU_FOLK, GL_TEXTURE_2D_ARRAY, R.folkTex), Renderer::tex(TU_DEF, GL_TEXTURE_3D, dents), Renderer::tex(TU_CLOTH, GL_TEXTURE_2D, scuff);
    if (!(less & L_BODIES)) solids(BODIES);
    if (!(less & L_COPIES)) plain[COPIES].use(), copies(some, KN_THING, KN_FRONT, plain[COPIES], STILL), bent.use(), copies(some, KN_THING, KN_FRONT, beaten(bent), DENTED);
    if (!(less & L_CROWD)) crowd.use(), copies(some, KN_THING, KN_FRONT, crowd, FOLK);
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
  flatShapes();
  people.join();
}
int Renderer::defRowPhone(vec3 half, float cy, const vec3 *d) { return pocket.row(half, cy, d); }
void Renderer::drawPhone(const View &v, float ground, GLuint outFb, int outW, int outH) { pocket.draw(v, ground, outFb, outW, outH); }
