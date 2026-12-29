// lab beside [folder] [what]: what the phone's picture has to have in common with today's at LOW, each in a scene of its own with nothing round it but the sky: how light a tree is near by, as a model, and from afar, as its
// portrait; how much of the sky a wood covers; the outlines of people in a crowd. Either renderer can play it. It prints a line for each number, and the outlines go into the folder; suite phone plays it with today's renderer
// in a second program beside itself and holds the two against each other (besideWrong).
namespace lab {
typedef std::vector<uint8_t> Points;  // three bytes for each point of a picture
struct Beside {
  std::map<std::string, std::vector<double>> n;
  std::map<std::string, Points> outline;  // a byte for each point: does something stand there?
  std::string dir;                        // where outlines and pictures go, if anywhere
  void tell(const std::string &name, const std::vector<double> &v) {
    n[name] = v;
    std::string l = "beside " + name + ":";
    for (double q : v) l += fmt(" %.5g", q);
    printf("%s\n", l.c_str()), fflush(stdout);
  }
  static std::string file(std::string name) { return std::replace(name.begin(), name.end(), ' ', '_'), name + ".outline"; }
  void draw(const std::string &name, const Points &with, const Points &sky) {
    const int w = scr.w, h = scr.h;
    Points o((size_t)w * h, 1);  // all that the sky does not reach from the edge of the picture: a hub cap may be as bright as the sky, it is inside all the same
    std::vector<int> at;
    auto reach = [&](int i) {
      if (!o[i]) return;
      for (int k = 0; k < 3; k++)
        if (abs(with[i * 3 + k] - sky[i * 3 + k]) >= 30) return;
      o[i] = 0, at.push_back(i);
    };
    for (int x = 0; x < w; x++) reach(x), reach((h - 1) * w + x);
    for (int y = 0; y < h; y++) reach(y * w), reach(y * w + w - 1);
    while (!at.empty()) {
      const int i = at.back(), x = i % w;
      at.pop_back();
      if (x) reach(i - 1);
      if (x < w - 1) reach(i + 1);
      if (i >= w) reach(i - w);
      if (i < w * (h - 1)) reach(i + w);
    }
    if (!dir.empty())
      if (FILE *f = fopen((dir + "/" + file(name)).c_str(), "wb")) fwrite(o.data(), 1, o.size(), f), fclose(f);
    outline[name] = o;
  }
  void read(const char *text) {  // what the other program has said
    std::istringstream in(text);
    for (std::string l; std::getline(in, l);) {
      const size_t c = l.find(':');
      if (l.compare(0, 7, "beside ") || c == std::string::npos) continue;
      std::istringstream v(l.substr(c + 1));
      const std::string name = l.substr(7, c - 7);
      for (double q; v >> q;) n[name].push_back(q);
    }
  }
  Points other(const std::string &name) const {  // the outline that lies in the folder
    Points o((size_t)scr.w * scr.h);
    FILE *f = fopen((dir + "/" + file(name)).c_str(), "rb");
    const size_t k = f ? fread(o.data(), 1, o.size(), f) : 0;
    if (f) fclose(f);
    return k == o.size() ? o : Points();
  }
};
static Beside mineIs;
static float apart(const Points &a, const Points &b) {  // two outlines: the share of the points of the first that only one of them has
  if (a.size() != b.size() || a.empty()) return 9;
  size_t n = 0, d = 0;
  for (size_t i = 0; i < a.size(); i++) n += a[i], d += a[i] != b[i];
  return (float)d / std::max<size_t>(1, n);
}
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
static const std::array<double, 256> LIGHT = [] {
  std::array<double, 256> t;
  for (int i = 0; i < 256; i++) t[i] = pow(i / 255., 2.2);
  return t;
}();
struct Seen_ {  // what stands before a sky: the share of the picture that it covers, a point at an edge as much as it has of it, its colour there, as light, and the points that are all covered
  double cover = 0, light = 0, c[3] = {};
  std::vector<uint32_t> at;
  void lit(const Points &p) {  // the light of these points in another picture, at night for instance, when nobody could tell a tree from the sky
    for (double &q : c) q = 0;
    for (uint32_t i : at)
      for (int k = 0; k < 3; k++) c[k] += LIGHT[p[i + k]] / at.size();
    light = c[0] * .25 + c[1] * .66 + c[2] * .09;
  }
};
static Seen_ against(const Points &with, const Points &sky, int least = 10) {
  Seen_ o;
  std::vector<int> d;
  auto off = [&](size_t i) { return std::max(abs(with[i] - sky[i]), std::max(abs(with[i + 1] - sky[i + 1]), abs(with[i + 2] - sky[i + 2]))); };
  for (size_t i = 0; i < with.size(); i += 3)
    if (const int q = off(i); q >= least) d.push_back(q);
  if (d.empty()) return o;
  std::nth_element(d.begin(), d.begin() + d.size() / 2, d.end());
  const int most = d[d.size() / 2];
  for (size_t i = 0; i < with.size(); i += 3)
    if (const int q = off(i); q >= least) {
      o.cover += std::min(1., (double)q / most);
      if (q * 2 >= most) o.at.push_back((uint32_t)i);
    }
  o.cover /= with.size() / 3, o.lit(with);
  return o;
}
static void send(GpuMesh &g, const Mesh &m) {  // as a tile near by is sent
  Cooked c = cook(m, 0);
  if (gPhone) press(c, [](const Cooked &q) { return slim(q); });
  g.commit(c);
}
static const char *const GROWS[] = {"oak", "maple", "birch", "pine", "spruce", "snag"};
// One tree of each kind, as a model and as a card, from the same place
static void crowns() {
  quiet(), alone = true, clean();
  const vec3 at{-2060, 90, 414};
  W.stream({at.x, 0, at.z}, {0, 0, 0}, true);
  static const struct { const char *name; float up; } FROM[] = {{"", 0}, {" from above", .5f}, {" from right above", .97f}};
  static const struct { const char *name; float hour; } WHEN[] = {{"at three", 15}, {"at noon", 12}, {"in the evening", 19.2f}, {"at night", 22}};  // the first one says which points of the picture the tree has
  for (auto &f : FROM)
    for (int k = 0; k < GR_TREES; k++) {
      double sum[4][2][2] = {};  // by hour, of the model and of the card: cover, light
      for (int side = 0; side < 4; side++) {
        Plant q;
        q.p = at, q.kind = (uint8_t)k, q.var = (uint8_t)(side & 1), q.yaw = .4f + side * 1.7f, q.size = k == GR_PINE ? 1.8f : 1.5f, q.rank = 0;
        Rng r(k * 7 + side);
        Woods::paint(q, Woods::hue(k, at.x + side * 60, at.z, r));
        GpuMesh card;
        Mesh m;
        MB b(&m);
        Flora::card(b, q), send(card, m);
        const float a = side * PI / 2 + .3f, D = 60, flat_ = sqrtf(1 - f.up * f.up);
        const vec3 mid = at + vec3{0, 5 * q.size, 0};
        const View v = from(mid + vec3{cosf(a) * flat_, f.up, sinf(a) * flat_} * D, mid, 2 * atanf(6.5f * q.size / D));
        Seen_ s[2];
        for (int h = 0; h < 4; h++) {
          gEnv.hour = WHEN[h].hour;
          const Points sky = h ? Points() : onlyThis(v, {});
          for (int c = 0; c < 2; c++) {
            const Points p = onlyThis(v, [&] {
              if (c) return R.statics.push_back(&card);
              mat4 X = mAt(q.p, q.yaw);
              for (int e = 0; e < 11; e++) X.m[e] *= q.size;
              const vec3 t = q.tint() * (1 / Flora::PALE);
              R.inst(&flora.m[k][q.var][1], X, {t.x, t.y, t.z, 1});
            });
            h ? s[c].lit(p) : (void)(s[c] = against(p, sky));
            if (!mineIs.dir.empty() && side < 2) grab(fmt("%s_%.0f_%.0f_%d%s", GROWS[k], WHEN[h].hour, f.up * 10, side, c ? "_card" : ""));
            sum[h][c][0] += s[c].cover / 4, sum[h][c][1] += s[c].light / 4;
          }
        }
        card.free();
      }
      for (int h = 0; h < 4; h++) mineIs.tell(std::string(GROWS[k]) + " " + WHEN[h].name + f.name, {sum[h][0][0], sum[h][0][1], sum[h][1][0], sum[h][1][1], sum[h][1][0] / sum[h][0][0], sum[h][1][1] / sum[h][0][1]});  // cover and light of the model, those of the card, and the card by the model
    }
}
// A piece of wood of the size of half a block, the trees that would stand there in the hills, from as far away and as large as on the phone: what it covers
static void woodland() {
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
      if (!mineIs.dir.empty() && !side) grab(fmt("wood_%.0f_%.0f", f.far_, f.up * 100));
      const Seen_ s = against(p, sky);
      sum[0] += s.cover * scr.w * scr.h / 4, sum[1] += s.light / 4;
    }
    mineIs.tell(f.name, {sum[0], sum[1]});
  }
  g.free();
}
// People of a crowd in a row, in what they do, at the three degrees of detail
static void rows() {
  quiet(), alone = true, clean(), people_();
  const vec3 at{-2060, 90, 414};
  W.stream({at.x, 0, at.z}, {0, 0, 0}, true);
  gEnv.hour = 15;
  static const Extras::Pose P[] = {{Extras::SIT + 2, Extras::SIT + 2, 0}, {Extras::SIP, Extras::SIP, 0}, {Extras::CLAP, Extras::CLAP + 1, .5f}, {Extras::RISE, Extras::UP, .3f}, {Extras::UP, Extras::UP + 1, .7f}, {Extras::BRAVO, Extras::BRAVO + 1, 0},
                                   {Extras::WALK + 1, Extras::WALK + 2, .5f}, {Extras::RUN + 7, Extras::RUN, .5f}, {Extras::CHAINS, Extras::CHAINS, 0}, {Extras::FLY, Extras::FLY, 0}, {Extras::LEAN + 1, Extras::LEAN + 2, .4f}, {Extras::STAND + 3, Extras::STAND + 4, .6f}};
  for (int d = 0; d < Extras::LODS * 2; d++) {
    const View v = from(at + vec3{0, .5f, 14}, at + vec3{0, .4f, 0}, .24f);
    const Points sky = onlyThis(v, {}), p = onlyThis(v, [&] {
                                        for (int i = 0; i < 6; i++) extras.show((uint32_t)(i + 6 * (43 * (i * 7 % 16) + 11)), mTrans(at + vec3{(i - 2.5f) * 1.1f, 0, 0}) * mQuat(qaxis({0, 1, 0}, -PI / 2 + .5f)), P[i + d % 2 * 6], d < 2 ? 1.f : d < 4 ? 20.f : 90.f);
                                      });
    const std::string name = fmt("a crowd, detail %d, %s", d / 2, d % 2 ? "under way and on the rides" : "in the stands");
    if (!mineIs.dir.empty()) grab(name);
    const Seen_ s = against(p, sky);
    mineIs.draw(name, p, sky), mineIs.tell(name, {s.cover, s.light, s.c[0], s.c[1], s.c[2]});
  }
}
// Cars that have been through something, from three sides, five metres away: as the garage draws them, but for their panes, which the phone does not draw yet
static void wrecks() {
  quiet(), alone = true, clean();
  const vec3 at{-2060, 90, 414};
  W.stream({at.x, 0, at.z}, {0, 0, 0}, true);
  gEnv.hour = 15;
  static const struct { const char *name; int kind; vec3 from; float deep; int blows; } CAR[] = {{"a sedan that nothing has happened to", VK_SEDAN, {0, 0, 0}, 0, 0}, {"a sedan that has met a wall", VK_SEDAN, {1, 0, 0}, .55f, 0}, {"a compact that was hit from the side", VK_COMPACT, {0, 0, 1}, .35f, 0},
                                                                                                 {"a van that was hit from behind", VK_VAN, {-1, 0, 0}, .45f, 0}, {"a sports car that has met a wall", VK_SPORT, {1, 0, 0}, .45f, 0}, {"a car after a derby", VK_BANGER, {0, 0, 0}, 0, 14}};
  static Snap snap;
  for (auto &q : CAR) {
    static Vehicle c;
    c = Vehicle(), c.kind = q.kind, c.gen = 77, c.p = at, c.q = quat();
    const VehSpec &s = c.s();
    float full = 0;
    for (int n = 0; n < LN && q.deep > 0; n++) {  // every node of that side is pushed in, the lower ones less
      const vec3 rest = latticeRest(s, n / (LY * LZ), n / LZ % LY, n % LZ), e = (rest - vec3{0, s.cy, 0}) * vec3{1 / s.half.x, 1 / s.half.y, 1 / s.half.z};
      if (dot(e, q.from) < .99f) continue;
      for (int k = 0; k < 4; k++) dent(c, n, rest, -q.from, q.deep * .25f * (.85f - .15f * e.y), full);
    }
    Rng r(9);
    if (q.blows) batter(c, r, q.blows);
    for (VehS &o : snap.veh_) o = VehS();
    VehS &o = snap.veh_[0];
    o.kind = (int16_t)q.kind, o.p = at, o.q = quat(), o.col = {.42f, .05f, .04f}, o.gen = 77;
    if (q.deep > 0 || q.blows) o.dent = (int16_t)gDents.put(c.d);
    for (float &w : o.susp) w = SUSP_REST;
    static const struct { const char *name; vec3 to; } FROM[] = {{"before", {.80f, .22f, .55f}}, {"beside", {.12f, .18f, -.98f}}, {"behind", {-.75f, .40f, .52f}}};
    for (auto &f : FROM) {
      const vec3 mid = at + vec3{0, s.cy, 0};
      const View v = from(mid + norm(f.to) * (5 + s.half.x), mid, .85f);
      const Points sky = onlyThis(v, {}), p = onlyThis(v, [&] {
                                          cars.draw(snap, v);
                                          if (!gPhone) R.insts.erase(std::remove_if(R.insts.begin(), R.insts.end(), [](const Renderer::Inst &w) { return std::all_of(w.m->ch.begin(), w.m->ch.end(), [](const Chunk &g) { return g.fam == FM_PANE; }); }), R.insts.end());
                                        });
      const std::string name = fmt("%s, from %s", q.name, f.name);
      if (!mineIs.dir.empty()) grab(name);
      const Seen_ w = against(p, sky);
      mineIs.draw(name, p, sky), mineIs.tell(name, {w.cover, w.light, w.c[0], w.c[1], w.c[2]});
    }
  }
}
static void everything(const char *what = nullptr) {
  auto wanted = [&](const char *n) { return !what || strstr(n, what); };
  if (wanted("crowns")) crowns();
  if (wanted("woodland")) woodland();
  if (wanted("crowd")) rows();
  if (wanted("wrecks")) wrecks();
}
// Today's renderer in a second program. It begins at once and is read when it is needed
struct Today {
  std::string dir;
  FILE *f = nullptr;
  Today() {
    char t[] = "/tmp/besideXXXXXX";
    dir = mkdtemp(t) ? t : ".";
    f = popen(fmt("env -u GRIDLOCK_PHONE -u LAB_PICS \"%s\" beside \"%s\" 2>/dev/null", getenv("LAB_SELF"), dir.c_str()).c_str(), "r");
  }
  Beside is() {
    Beside o;
    std::string all;
    char b[4096];
    for (size_t k; f && (k = fread(b, 1, sizeof b, f)) > 0;) all.append(b, k);
    if (f) pclose(f), f = nullptr;
    o.dir = dir, o.read(all.c_str());
    return o;
  }
  ~Today() {
    if (dir.size() > 5 && system(("rm -r \"" + dir + "\"").c_str())) printf("cannot take %s away\n", dir.c_str());
  }
};
static int beside(const char *dir, const char *what) {
  if (dir && strcmp(dir, "-")) mineIs.dir = dir, setenv("LAB_PICS", dir, 1);
  everything(what);
  if (const GLenum e = scr.error()) printf("OpenGL error %x\n", e);
  return 0;
}
}  // namespace lab
