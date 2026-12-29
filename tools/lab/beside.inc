// lab beside [folder] [what]: what the phone's picture has to have in common with today's at LOW, each in a scene of its own with nothing round it but the sky: how light a tree is near by, as a model, and from afar, as its
// portrait, and how much of the sky a wood covers. Played by either renderer it prints a line for each, "beside <name> <number>"; suite phone plays it with today's in a second program beside itself and holds the two against each other.
namespace lab {
typedef std::vector<uint8_t> Points;  // three bytes for each point of a picture
static Points onlyThis(const View &v, const std::function<void()> &what, int warm = 2) {
  static const Mesh none;
  game.also = [&] {
    R.statics.clear(), R.glassy.clear(), R.fades.clear(), R.insts.clear(), R.lights.clear(), R.halos.clear(), R.bulbs.clear(), R.moving.assign(1, &none);
    if (what) what();
  };
  game.plain = true, R.scale = 1, R.budget = 0;
  for (int k = 0; k < warm; k++) game.draw(v, 0, scr.fb, scr.w, scr.h, 1);
  game.plain = false, game.also = nullptr;
  readPicture();
  return drawn;
}
struct Seen_ {  // what stands before a sky: the share of the picture that it covers, a point at an edge as much as it has of it, and its colour there, as light
  double cover = 0, light = 0, c[3] = {};
};
static Seen_ against(const Points &with, const Points &sky, int least = 10) {
  static const std::array<double, 256> LIGHT = [] {
    std::array<double, 256> t;
    for (int i = 0; i < 256; i++) t[i] = pow(i / 255., 2.2);
    return t;
  }();
  Seen_ o;
  auto off = [&](size_t i) { return std::max(abs(with[i] - sky[i]), std::max(abs(with[i + 1] - sky[i + 1]), abs(with[i + 2] - sky[i + 2]))); };
  for (int turn = 0; turn < 2; turn++) {  // first the colour of what is all there, then how much of it there is
    double n = 0, c[3] = {};
    int most = 0;
    std::vector<int> d;
    for (size_t i = 0; i < with.size(); i += 3)
      if (const int q = off(i); q >= least) d.push_back(q);
    if (d.empty()) return o;
    std::nth_element(d.begin(), d.begin() + d.size() / 2, d.end()), most = d[d.size() / 2];
    for (size_t i = 0; i < with.size(); i += 3) {
      const int q = off(i);
      if (q < least) continue;
      if (turn) o.cover += std::min(1., (double)q / most);
      if (q * 2 < most) continue;
      n++;
      for (int k = 0; k < 3; k++) c[k] += LIGHT[with[i + k]];
    }
    for (int k = 0; k < 3; k++) o.c[k] = c[k] / std::max(1., n);
  }
  o.cover /= with.size() / 3, o.light = o.c[0] * .25 + o.c[1] * .66 + o.c[2] * .09;
  return o;
}
static void send(GpuMesh &g, const Mesh &m) {  // as a tile near by is sent
  Cooked c = cook(m, 0);
  if (gPhone) press(c, [](const Cooked &q) { return slim(q); });
  g.commit(c);
}
static const char *const GROWS[] = {"oak", "maple", "birch", "pine", "spruce", "snag"};
// One tree of each kind, as a model and as a card, from the same place
static void crowns(const char *dir) {
  quiet(), alone = true, clean();
  const vec3 at{-2060, 90, 414};
  W.stream({at.x, 0, at.z}, {0, 0, 0}, true);
  static const struct { const char *name; float hour, up; } LOOK[] = {{"at noon", 12, 0}, {"at three", 15, 0}, {"at three from above", 15, .5f}, {"at three from right above", 15, .97f}, {"in the evening", 19.2f, 0}, {"at night", 22, 0}};
  for (auto &l : LOOK)
    for (int k = 0; k < GR_TREES; k++) {
      gEnv.hour = l.hour;
      double sum[2][5] = {};
      for (int side = 0; side < 4; side++) {
        Plant q;
        q.p = at, q.kind = (uint8_t)k, q.var = (uint8_t)(side & 1), q.yaw = .4f + side * 1.7f, q.size = k == GR_PINE ? 1.8f : 1.5f, q.rank = 0;
        Rng r(k * 7 + side);
        Woods::paint(q, Woods::hue(k, at.x + side * 60, at.z, r));
        static GpuMesh card[2];
        static int turn = 0;
        GpuMesh &g = card[turn ^= 1];
        Mesh m;
        MB b(&m);
        Flora::card(b, q), send(g, m);
        const float a = side * PI / 2 + .3f, D = 60;
        const vec3 mid = at + vec3{0, 5 * q.size, 0}, eye = mid + vec3{cosf(a) * sqrtf(1 - l.up * l.up), l.up, sinf(a) * sqrtf(1 - l.up * l.up)} * D;
        const View v = from(eye, mid, 2 * atanf(6.5f * q.size / D));
        const Points sky = onlyThis(v, {});
        for (int card_ = 0; card_ < 2; card_++) {
          const Points p = onlyThis(v, [&] {
            if (card_) return R.statics.push_back(&g);
            mat4 X = mAt(q.p, q.yaw);
            for (int e = 0; e < 11; e++) X.m[e] *= q.size;
            const vec3 c = q.tint() * (1 / Flora::PALE);
            R.inst(&flora.m[k][q.var][1], X, {c.x, c.y, c.z, 1});
          });
          if (dir && side < 2) grab(fmt("%s_%.0f_%.0f_%d%s", GROWS[k], l.hour, l.up * 10, side, card_ ? "_card" : ""));
          const Seen_ s = against(p, sky);
          for (int c = 0; c < 3; c++) sum[card_][c] += s.c[c] / 4;
          sum[card_][3] += s.cover / 4, sum[card_][4] += s.light / 4;
        }
        g.free();
      }
      const std::string n = std::string(GROWS[k]) + " " + l.name;
      printf("beside %s: %.4f %.4f %.4f %.4f   model cover %.4f light %.4f (%.3f %.3f %.3f) card cover %.4f light %.4f (%.3f %.3f %.3f) card/model: cover %.2f light %.2f\n", n.c_str(), sum[0][3], sum[0][4], sum[1][3], sum[1][4], sum[0][3], sum[0][4], sum[0][0], sum[0][1], sum[0][2], sum[1][3], sum[1][4], sum[1][0],
             sum[1][1], sum[1][2], sum[1][3] / sum[0][3], sum[1][4] / sum[0][4]);
      fflush(stdout);
    }
}
// A piece of wood of the size of half a block, the trees that would stand there in the hills, from as far away and as large as on the phone: what it covers
static void woodland(const char *dir) {
  quiet(), alone = true, clean();
  const vec3 at{-2060, 90, 414};
  W.stream({at.x, 0, at.z}, {0, 0, 0}, true);
  gEnv.hour = 15;
  Mesh m;
  MB b(&m);
  Rng r(5);
  for (int j = 0; j < 9; j++)
    for (int i = 0; i < 9; i++) {
      Plant q = Woods::one(-2300 + (i + r.r(.1f, .9f)) * 7.5f, 300 + (j + r.r(.1f, .9f)) * 7.5f, 200, .9f, r);
      q.p = at + vec3{(i - 4 + r.r(-.4f, .4f)) * 7.5f, 0, (j - 4 + r.r(-.4f, .4f)) * 7.5f};
      Flora::card(b, q);
    }
  GpuMesh g;
  send(g, m);
  static const struct { const char *name; float far_, up; } FROM[] = {{"a wood from 100 m", 100, .06f}, {"a wood from 400 m", 400, .06f}, {"a wood from 1500 m", 1500, .04f}, {"a wood from above, 250 m", 250, .5f}, {"a wood from right above, 200 m", 200, .95f}};
  for (auto &f : FROM) {
    double sum[2] = {};
    for (int side = 0; side < 4; side++) {
      const float a = side * PI / 2 + .4f;
      const vec3 mid = at + vec3{0, 6, 0}, eye = mid + vec3{cosf(a) * sqrtf(1 - f.up * f.up), f.up, sinf(a) * sqrtf(1 - f.up * f.up)} * f.far_;
      const View v = from(eye, mid, scr.h / 864.f);
      const Points sky = onlyThis(v, {}), p = onlyThis(v, [&] { R.statics.push_back(&g); });
      if (dir && !side) grab(fmt("wood_%.0f_%.0f", f.far_, f.up * 100));
      const Seen_ s = against(p, sky);
      sum[0] += s.cover * scr.w * scr.h / 4, sum[1] += s.light / 4;
    }
    printf("beside %s: %.1f %.4f   points, light\n", f.name, sum[0], sum[1]);
  }
  g.free();
}
static int beside(const char *dir, const char *what) {
  if (dir && !strcmp(dir, "-")) dir = nullptr;
  if (dir) setenv("LAB_PICS", dir, 1);
  auto wanted = [&](const char *n) { return !what || strstr(n, what); };
  if (wanted("crowns")) crowns(dir);
  if (wanted("woodland")) woodland(dir);
  if (const GLenum e = scr.error()) printf("OpenGL error %x\n", e);
  return 0;
}
}  // namespace lab
