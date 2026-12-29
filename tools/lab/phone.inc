// The phone's renderer, as far as it can be tried without a picture: the slim corner (shared/phone_mesh.inc). What slim() makes is unpacked and held against what cook() or brew() has made. What has to come
// out is worked out here a second time, from what VS_SCENE and FS_SCENE do with a corner today, so that a mistake in one of the two shows.
//   suite phone     tiles of every kind, all things in copies, whatever moves at six places, the crowd, and meshes made up to be nasty; a few seconds
//   lab phone       the same for every tile there is, in fifteen seconds, and the table of bytes in docs/reports/phone_renderer.md, 13. LAB_SAY=1 names the tiles that had to be cut
namespace lab {
struct Held {  // what came of holding slim corners against others: the worst of each
  long corners = 0, given = 0, tris = 0, mixed = 0, pieces = 0, more = 0, ranges = 0, calls[2] = {};  // corners made; those cook() has sent; triangles, and those whose corners name different materials; pieces, and how many of
                                                                                                         // them only a cut has made; calls for the whole mesh at its finest, before and after
  double place = 0, metres = 0, uv = 0, colour = 0;                                       // in steps of their format, metres: the same in metres
  long way = 0, bytes = 0, order = 0, over = 0, crack = 0;                                 // directions and bytes that differ, triangles that are not the same, limits passed, places that are no longer one
  size_t was[2] = {}, is[2] = {};                                                          // bytes of corners and of indices
  double cook = 0, slim = 0;                                                               // seconds of work
  std::string where;                                                                       // the first thing that was wrong
  void wrong(long &n, const std::string &what) {
    n++;
    if (where.empty()) where = what;
  }
  void add(const Held &h) {
    corners += h.corners, given += h.given, tris += h.tris, mixed += h.mixed, pieces += h.pieces, more += h.more, ranges += h.ranges, way += h.way, bytes += h.bytes, order += h.order, over += h.over, crack += h.crack, cook += h.cook, slim += h.slim;
    place = std::max(place, h.place), metres = std::max(metres, h.metres), uv = std::max(uv, h.uv), colour = std::max(colour, h.colour);
    for (int k = 0; k < 2; k++) was[k] += h.was[k], is[k] += h.is[k], calls[k] += h.calls[k];
    if (where.empty()) where = h.where;
  }
  bool good() const { return place <= .505 && uv <= .52 && colour <= .51 && !way && !bytes && !order && !over && !crack; }
  std::string say() const { return fmt("place off by %.3f steps, uv %.3f, colour %.3f; wrong: %ld directions, %ld bytes, %ld triangles, %ld limits, %ld cracks%s%s", place, uv, colour, way, bytes, order, over, crack, where.empty() ? "" : "; first: ", where.c_str()); }
};
enum Form { STILL, COPIES, BODIES, CROWD, LOOSE };  // LOOSE: the city from afar, places in metres

// ---- what a corner has to say ----
static bool among(int m, std::initializer_list<int> l) { return std::find(l.begin(), l.end(), m) != l.end(); }
static bool byPlace(int m) { return among(m, {M_ASPHALT, M_PAINT, M_SIDEWALK, M_PAVER, M_GRASS, M_ROCK, M_EARTH, M_WATER, M_RIVER}); }                      // FS_SCENE takes vP.xz and no uv
static bool byItself(const uint8_t *m) { return among(m[0], {M_SCREEN, M_SKIN, M_FUR, M_LAND, M_TREE}) || (m[0] == M_CLOTH && m[3] % 32); }                // uv is no pattern of metres
static double colourOff(const GVtx &g, int mat, const uint8_t *c) {  // steps by which the root that is stored misses it
  double k[3], worst = 0;
  for (int i = 0; i < 3; i++) k[i] = pow(g.c[i] / 255., 2.2);
  const double dark = .94 - .30 * pow((k[0] + k[1] + k[2]) * .33, 1.5), grey = k[0] * .25 + k[1] * .66 + k[2] * .09;
  const Slimmer::Tone t = Slimmer::toneOf((uint8_t)mat);  // measured, see tones.inc
  for (int i = 0; i < 3; i++) worst = std::max(worst, fabs(std::min(1., sqrt(std::max(0., grey + (k[i] - grey) * t.hue) * dark * t.times)) * 255 - c[i]));
  return worst;
}
static std::vector<double> table(const char *text, const char *begins) {  // the numbers of a table in the text of a shader
  std::vector<double> o;
  const char *p = strstr(text, begins);
  if (!p) return o;
  for (p += strlen(begins); *p && *p != ';'; p++)
    if ((isdigit(*p) || *p == '.') && !isalnum(p[-1]) && p[-1] != '.') {
      char *e;
      o.push_back(strtod(p, &e)), p = e - 1;
    }
  return o;
}
// Walls with windows. FS_SCENE has a table of eight styles, and one of six kinds of glass
static bool fronts(int mat) { return among(mat, {M_FACADE, M_CURTAIN, M_WINDOW}); }
static std::string frontWrong(const GVtx &g, const Slim::Coat &s, int mat, int par, int wide) {  // wide: the byte of the width of a bay
  static const auto WR = table(FS_SCENE, "WR[8]=vec4[8]("), TN = table(FS_SCENE, "TN[6]=vec3[6](");
  if (WR.size() != 32 || TN.size() != 18) return fmt("the tables of FS_SCENE are not where they were (%zu, %zu numbers)", WR.size(), TN.size());
  const bool lid = mat != M_WINDOW && fabsf(Slim::way(s).y) > .7f;
  const double half = s.m[0] / 255. * 1.5 - .5, high = s.m[1] / 255., P = mat == M_FACADE ? wide < 255 ? 1 + wide * .016 : 3.2 : mat == M_CURTAIN ? 1.6 : 3.1;
  auto near_ = [](double a, double b) { return fabs(a - b) < .005; };
  if (lid) return half > -.4 ? "a flat top with windows" : "";
  if (mat == M_WINDOW) return half * P < .72 || (high + .243 - high) * 3.3 > .9 || (2 * high + .243) * 3.3 < 2.7 ? "glass that ends before its frame begins" : s.m[2] ? "a home that is an office" : "";
  if (mat == M_CURTAIN) {
    const int k = std::min(5, (int)(par / 255. * 8 + .5));
    for (int i = 0; i < 3; i++)
      if (fabs(sqrt(TN[k * 3 + i] * .55) * 255 - s.c[i]) > 1) return "the glass of a tower has another colour";
    return half * P < .7 || high < .3 || s.m[2] != 255 ? "a tower that is not all glass" : "";
  }
  const int k = std::min(7, (par + 1) >> 5), old = k == 0 || k == 7;
  const double w = old && P < 2.65 ? .56 : WR[k * 4] * (old ? 1 : std::min(P / 3.2, 1.2)), lo = old && P < 2.65 ? .85 : WR[k * 4 + 1], up = old && P < 2.65 ? 2.7 : WR[k * 4 + 2];
  if (!near_(half, w / P) || !near_(high, (up - lo) / 2 / 3.4)) return fmt("windows of style %d, a bay of %.2f m: %.2f by %.2f m, not %.2f by %.2f", k, P, half * P * 2, high * 6.8, w * 2, up - lo);
  if (s.m[2] != (k > 2 && k < 6 ? 128 : 0)) return "homes and offices mixed up";
  return colourOff(g, mat, s.c) > .51 ? "the colour of the wall" : "";
}
// A tree from afar. All four corners of its card lie at its foot, and what VS_SCENE works out for each of them of the table uWood is in the corner already: see VS_TREE
static vec3 footOf(const GVtx &g) { return g.p - vec3{g.uv.x * 5, g.uv.y * 10, 0}; }
static std::string treeWrong(const GVtx &g, const Slim::Coat &q, int par) {
  const vec4 D = R.wood[par >> 2];
  const float s = fabsf(g.uv.x), side = g.uv.x > 0 ? 1.f : -1.f, over = g.uv.y > 0 ? 1.f : -1.f, mirrored = (g.n & 1023) > 511 ? -1.f : 1.f;
  const vec2 u = Slim::uv(q);
  const vec3 n = Slim::way(q);
  auto near_ = [](float a, float b, float most) { return fabsf(a - b) <= most; };
  if (!near_(u.x, side * D.x * s, .001f) || !near_(u.y, over * D.y * s, .001f)) return fmt("a card of %.2f by %.2f m, not %.2f by %.2f", u.x, u.y, side * D.x * s, over * D.y * s);
  if (!near_(n.x * 32, D.z * s, .033f)) return fmt("its middle is %.2f m high, not %.2f", n.x * 32, D.z * s);
  if (!near_(n.y, ((par & 3) + (side * mirrored > 0 ? .99f : .01f)) / 4, .0011f) || !near_(n.z * 8, (float)(par >> 2), .01f)) return fmt("its picture begins at %.3f of layer %.2f", n.y, n.z * 8);
  if (q.c[3] != g.m[1]) return "who is left out first";
  if (!near_(q.m[0] / 255.f, 1.4f / D.x, .0021f) || q.m[1] != (par >> 1 & 3) * 8 || q.m[2] != (par >> 3) * 8 || q.m[3] != (par & 1 ? 255 : 0)) return fmt("its picture from right above: %d %d %d %d", q.m[0], q.m[1], q.m[2], q.m[3]);
  return *std::max_element(q.c, q.c + 3) < 40 ? "it has no colour" : "";
}
static bool lights(int mat, int par) {  // FS_SCENE makes light of the third byte of the material
  if (among(mat, {M_FACADE, M_TREE})) return false;
  if (mat == M_CLOTH && par % 32) return false;
  return mat != M_SKIN || par < 128;
}
static int byteOfLight(const GVtx &g, int mat, int par) {  // and where another byte has its place in the slim corner
  return mat == M_LAND ? 0 : mat == M_SHOPWIN ? 47 : mat == M_SCREEN ? 40 : !lights(mat, par) ? 0 : std::min(255, g.m[2] + (mat == M_GLOW ? 18 : 0));
}
// The three corners of one triangle: uv, and the bytes that hang on the whole triangle. m: its material; vId is flat, so it comes from the last corner
static void holdTriangle(const GVtx *const g[3], const Slim::Coat *const s[3], Held &h, std::map<std::pair<int, int>, int> &turned, const std::string &name, bool copies) {
  const uint8_t *m = g[2]->m;
  vec2 was[3], is[3], lo{1e9f, 1e9f}, hi{-1e9f, -1e9f};
  double step[3];
  for (int k = 0; k < 3; k++) {
    was[k] = byPlace(m[0]) ? vec2{g[k]->p.x, g[k]->p.z} : g[k]->uv, is[k] = Slim::uv(*s[k]);
    lo = {std::min(lo.x, was[k].x), std::min(lo.y, was[k].y)}, hi = {std::max(hi.x, was[k].x), std::max(hi.y, was[k].y)};
    step[k] = (s[k]->n >> 30 == 3 ? 1 : s[k]->n >> 30 == 0 ? 32 : 256) / 32767.;
  }
  const vec2 mid = (lo + hi) * .5f;
  auto off = [&](int k, double du, double dv) {
    const double o = std::max(fabs(du), fabs(dv)) / step[k];
    if (!(o <= .51) && h.where.empty()) h.where = fmt("%s: uv %.4f %.4f of material %d, %d has become %.4f %.4f", name.c_str(), was[k].x, was[k].y, m[0], m[3], is[k].x, is[k].y);
    h.uv = std::max(h.uv, o);
  };
  if (m[0] == M_SIGN) {
    for (int k = 0; k < 3; k++) {
      off(k, was[k].x - s[k]->m[0] - is[k].x, was[k].y - is[k].y);
      if ((is[k].x < -.001f || is[k].x > 1.001f) && lo.x > -.001f) h.wrong(h.bytes, fmt("%s: a sign runs over its page, u %.4f %.4f %.4f", name.c_str(), was[0].x, was[1].x, was[2].x));
      if (s[k]->m[1] != (m[3] > 127) + 2 * (m[1] / 255. < .68)) h.wrong(h.bytes, name + ": a sign, its holes or its back");
    }
  } else if (m[0] == M_LEAF && m[3] / 255. <= .75) {
    const float par = m[3] / 255.f;
    const vec2 a = was[1] - was[0], b = was[2] - was[0];
    const float metres = sqrtf(len(cross(g[1]->p - g[0]->p, g[2]->p - g[0]->p)) / std::max(1e-9f, fabsf(a.x * b.y - a.y * b.x)));
    auto layer = [&](float metres) { return par > .44f ? 3 : par > .3f ? 5 : par > .215f ? 4 : par > .14f ? 9 : par > .10f ? 8 : par > .05f ? 7 : metres > 1.15f ? 0 : metres > .66f ? 1 : 6; };  // leafLayer
    const vec2 unit{floorf(mid.x), floorf(mid.y)};
    double best[2] = {};
    for (int way = 0; way < 2; way++)
      for (int k = 0; k < 3; k++) {
        vec2 f = was[k] - unit;
        if (way) f.x = 1 - f.x;
        if (const float q = floorf((par * 255 - 40) / 4 + .5f); par > .14f && par < .215f) f = {(clampf(f.x, .01f, .99f) + fmodf(q, 2)) * .5f, (clampf(f.y, .01f, .99f) + floorf(q * .5f)) * .5f};
        best[way] = std::max(best[way], std::max(fabs(f.x - is[k].x), fabs(f.y - is[k].y)) / step[k]);
      }
    const int way = best[1] < best[0];
    h.uv = std::max(h.uv, best[way]);
    if (fabs(best[1] - best[0]) > 1)
      if (const auto q = turned.insert({{(int)unit.x, (int)unit.y}, way}); q.first->second != way) h.wrong(h.bytes, name + ": half of a leaf is mirrored");
    for (int k = 0; k < 3; k++)
      if (s[k]->m[0] != layer(metres * .999f) && s[k]->m[0] != layer(metres * 1.001f)) h.wrong(h.bytes, fmt("%s: picture %d of a leaf of %.2f m, parameter %d", name.c_str(), s[k]->m[0], metres, m[3]));
  } else if (fronts(m[0])) {  // windows and floors; whole houses and sixteen floors at a time may be missing
    const double P = m[0] == M_FACADE ? g[2]->c[3] < 255 ? 1 + g[2]->c[3] * .016 : 3.2 : m[0] == M_CURTAIN ? 1.6 : 3.1, H = m[0] == M_FACADE ? 3.4 : m[0] == M_CURTAIN ? 3.9 : 3.3;
    const double nu = m[0] == M_WINDOW ? 16 * P * round((was[0].x / P - is[0].x) / 16) : 128 * floor(mid.x / 128), nv = 16 * round((was[0].y / H - is[0].y) / 16);
    auto miss = [](double is, double was) { return std::max(0., fabs(is) - fabs(was) * 2.4e-7); };  // counted in windows the numbers are large, and the sums themselves miss by a part in four million
    for (int k = 0; k < 3; k++) {
      off(k, miss((was[k].x - nu) / P - is[k].x, was[k].x / P), miss(was[k].y / H - nv - is[k].y, was[k].y / H));
      if (const std::string e = copies ? s[k]->c[3] || s[k]->c[1] > 90 ? "glass that shines" : "" : frontWrong(*g[k], *s[k], m[0], m[3], g[2]->c[3]); !e.empty()) h.wrong(h.bytes, name + ": " + e);  // things in copies have no windows with rooms
    }
  } else if (byItself(m)) {
    for (int k = 0; k < 3 && m[0] != M_TREE; k++) off(k, was[k].x - is[k].x, was[k].y - is[k].y);
  } else {  // a pattern: whole repeats may be missing, for all three alike
    const double T = m[0] == M_LEAF ? 1 : 8;
    const double nu = round(was[0].x / T - is[0].x), nv = round(was[0].y / T - is[0].y);
    for (int k = 0; k < 3; k++) off(k, was[k].x / T - nu - is[k].x, was[k].y / T - nv - is[k].y);
    if (m[0] == M_LEAF)
      for (int k = 0; k < 3; k++)
        if (s[k]->m[0] != 2) h.wrong(h.bytes, name + ": a hedge without its picture");
  }
}
// ---- a whole mesh ----
struct Spots {  // where every place of before lies now: one place, one answer
  struct Mix {
    size_t operator()(const std::array<uint32_t, 3> &k) const { return ((k[0] * 73856093u ^ k[1] * 19349663u ^ k[2] * 83492791u) * 0x9E3779B97F4A7C15ull) >> 20; }
  };
  std::unordered_map<std::array<uint32_t, 3>, vec3, Mix> at;
  std::mutex mx;
  bool put(vec3 was, vec3 is) {
    was = was + vec3{0, 0, 0};  // -0 is 0
    std::array<uint32_t, 3> k;
    memcpy(&k, &was, sizeof k);
    std::lock_guard<std::mutex> l(mx);
    const auto q = at.insert({k, is});
    return !memcmp(&q.first->second, &is, sizeof is);
  }
};
// Holds the pieces of s from ch0 on, made of c, against it, and returns the first one that belongs to the next mesh. others: what lies where in other meshes; shared: which places have to agree with them. grid: the
// steps on which places in metres have been rounded
static size_t hold(const Cooked &c, const Slim &s, Form form, Held &h, const std::string &name, size_t ch0 = 0, Spots *others = nullptr, const std::function<bool(vec3)> &shared = {}, vec3 grid = {1, 1, 1}) {
  const size_t i0 = c.ch.empty() || ch0 >= s.ch.size() ? 0 : s.ch[ch0].first[0] - c.ch[0].first[0];
  const Slim::Range whole{{0, 0, 0}, grid, 0, (uint32_t)s.v.size()};  // where there are no ranges
  std::vector<uint32_t> of(s.v.size(), ~0u);  // which old corner each new one has been held against
  std::vector<uint16_t> as(s.v.size());
  std::vector<char> used(s.r.size());
  std::map<std::pair<int, int>, int> turned;
  Spots spots;
  h.given += (long)c.v.size();
  auto corner = [&](uint32_t w, uint32_t n, const Slim::Range &r, int m, int par) {  // m, par: the material and parameter of its triangle
    if (of[n] == w && as[n] == (m << 8 | par)) return;
    of[n] = w, as[n] = (uint16_t)(m << 8 | par);
    const GVtx &g = c.v[w];
    const Slim::Coat &q = s.v[n];
    const vec3 was = m == M_TREE ? footOf(g) : g.p, at = s.p.empty() ? s.loose[n] : Slim::place(r, s.p[n]), d = at - was;
    // Rounding alone is half a step. The step of a thing in copies is no power of two, so there the sums themselves miss by a part in eight million
    for (const auto &e : {std::make_pair(d.x, std::make_pair(r.step.x, was.x)), std::make_pair(d.y, std::make_pair(r.step.y, was.y)), std::make_pair(d.z, std::make_pair(r.step.z, was.z))}) {
      const double o = std::max(0., fabs((double)e.first) - (form == COPIES ? fabs(e.second.second) * 1.2e-7 : 0));
      h.place = std::max(h.place, form == BODIES ? o * 1e9 : o / e.second.first), h.metres = std::max(h.metres, o);
    }
    if (m == M_TREE) {
      if (const std::string e = treeWrong(g, q, par); !e.empty()) h.wrong(h.bytes, name + ": a tree from afar: " + e);
      return;
    }
    if (form != CROWD && !spots.put(g.p, at)) h.wrong(h.crack, fmt("%s: a crack at %.3f %.3f %.3f", name.c_str(), g.p.x, g.p.y, g.p.z));
    if (others && shared(g.p) && !others->put(g.p, at)) h.wrong(h.crack, fmt("%s: a crack to its neighbour at %.3f %.3f %.3f", name.c_str(), g.p.x, g.p.y, g.p.z));
    if ((q.n & 0x3fffffff) != (g.n & 0x3fffffff)) h.wrong(h.way, name + ": the way it faces");
    const vec3 way = Slim::way(q);
    for (const auto &e : {std::make_pair(way.x, 0), std::make_pair(way.y, 10), std::make_pair(way.z, 20)})
      if (fabsf(e.first - std::max(-1.f, ((int)(g.n >> e.second & 1023) ^ 512) / 511.f - 512 / 511.f)) > 1e-5f) h.wrong(h.way, name + ": the way it faces, unpacked");
    if (fronts(m)) return;  // see holdTriangle
    const bool copies = form == COPIES || form == CROWD, dyed = copies && (among(m, {M_CARPAINT, M_LEAF}) || g.c[3] < 128);  // VS_SCENE: who takes the colour of the piece
    if (!among(m, {M_SHOPWIN, M_SCREEN, M_LAND})) h.colour = std::max(h.colour, colourOff(g, m, q.c));
    else if (*std::min_element(q.c, q.c + 3) > 200 || *std::max_element(q.c, q.c + 3) < 40) h.wrong(h.bytes, fmt("%s: material %d has no colour of its own", name.c_str(), m));  // today FS_SCENE paints what is in there
    if (q.c[3] != byteOfLight(g, m, par)) h.wrong(h.bytes, fmt("%s: own light %d of material %d, %d, where the byte says %d", name.c_str(), q.c[3], m, par, g.m[2]));
    if (!among(m, {M_SIGN, M_LEAF}) && (q.m[0] != m || q.m[1] != par)) h.wrong(h.bytes, fmt("%s: material %d, %d has become %d, %d", name.c_str(), m, par, q.m[0], q.m[1]));
    if (q.m[2] != (dyed || !copies ? 255 : 0) || q.m[3] != 255) h.wrong(h.bytes, fmt("%s: share or shade of material %d", name.c_str(), m));
    if (!s.p.empty() && Slim::pull(s.p[n]) != (form != CROWD && among(m, {M_PAINT, M_SIGN, M_LEAF}) ? 1.f : 0.f)) h.wrong(h.bytes, fmt("%s: how far material %d comes forward", name.c_str(), m));
  };
  size_t k = ch0;
  std::vector<std::pair<uint32_t, uint32_t>> joined[2];  // of each family: where the last call ends, and its range
  int fam = -1;
  for (const Chunk &q : c.ch) {
    size_t e = k;
    for (int l = 0; l < LODS; l++) {
      uint32_t at = q.first[l];
      const uint32_t end = at + q.n[l];
      for (size_t j = k; at < end; j++) {
        if (j >= s.ch.size() || s.ch[j].first[l] != at + i0 || !s.ch[j].n[l] || s.ch[j].n[l] > end - at) {
          h.wrong(h.order, fmt("%s: level %d of a piece breaks off", name.c_str(), l));
          break;
        }
        const Chunk &p = s.ch[j];
        e = std::max(e, j + 1);
        const bool box = form == BODIES || (!memcmp(&p.c, &q.c, sizeof q.c) && !memcmp(&p.h, &q.h, sizeof q.h));  // of bodies each range has a box of its own: see below
        if (p.of[l] >= std::max<size_t>(1, s.r.size()) || p.fam != q.fam || p.ring != q.ring || !box) {
          h.wrong(h.order, name + ": a piece without its range, its family or its box");
          break;
        }
        const Slim::Range &r = s.r.empty() ? whole : s.r[p.of[l]];
        if (!s.r.empty()) used[p.of[l]] = 1;
        if (!l) {
          const uint32_t was = joined[0].empty() || fam != q.fam ? ~0u : joined[0].back().first;
          if (j == k && was != q.first[0]) h.calls[0]++;
          if (j == k) joined[0].assign(1, {q.first[0] + q.n[0], 0});
          if (joined[1].empty() || fam != q.fam || joined[1].back().first != p.first[0] || joined[1].back().second != p.of[0]) h.calls[1]++;
          joined[1].assign(1, {p.first[0] + p.n[0], p.of[0]}), fam = q.fam;
        }
        for (uint32_t t = 0; t < p.n[l]; t += 3) {
          const GVtx *g[3];
          const Slim::Coat *v[3];
          bool ok = true;
          const uint8_t *last = c.v[c.i[at + t + 2]].m;
          for (int j = 0; j < 3; j++) {
            const uint32_t w = c.i[at + t + j], n = s.wide.empty() ? s.i[at + i0 + t + j] : s.wide[at + i0 + t + j];
            const uint8_t *m = form == BODIES || form == CROWD ? c.v[w].m : last;  // there no corner is made twice
            if (n >= r.n || r.base + n >= s.v.size()) {
              h.wrong(h.over, name + ": an index beyond its range"), ok = false;
              break;
            }
            corner(w, r.base + n, r, m[0], m[3]), g[j] = &c.v[w], v[j] = &s.v[r.base + n];
            if (form != BODIES) continue;
            if (const vec3 d = s.loose[r.base + n] - p.c; fabsf(d.x) > p.h.x + 1e-3f || fabsf(d.y) > p.h.y + 1e-3f || fabsf(d.z) > p.h.z + 1e-3f) h.wrong(h.order, name + ": a corner outside the box of its piece");
          }
          if (!ok) break;
          if (form != BODIES && form != CROWD) {  // each once more by itself: coat() keeps the paint of the corner before, and must not do so where another corner would get another one
            static thread_local Slimmer alone;
            const Slimmer::Lie l = Slimmer::lie(*g[0], *g[1], *g[2]);
            for (int j = 0; j < 3; j++) {
              alone.copies = form == COPIES, alone.same = false;
              if (const Slim::Coat q = alone.coat(*g[j], l); memcmp(&q, v[j], sizeof q)) h.wrong(h.bytes, fmt("%s: a corner of material %d has the paint of its neighbour", name.c_str(), last[0]));
            }
          }
          const bool one = !memcmp(&g[0]->m[3], &g[2]->m[3], 1) && !memcmp(&g[1]->m[3], &g[2]->m[3], 1) && g[0]->m[0] == g[2]->m[0] && g[1]->m[0] == g[2]->m[0];
          if (one || (form != BODIES && form != CROWD)) holdTriangle(g, v, h, turned, name, form == COPIES || form == CROWD);
          h.tris++, h.mixed += !one && !l;
        }
        at += p.n[l];
      }
    }
    h.pieces += (long)std::max<size_t>(1, e - k), h.more += (long)std::max<size_t>(1, e - k) - 1, k = std::max(e, k + 1);
  }
  for (size_t j = 0; j < s.r.size(); j++) {
    if (!used[j]) continue;
    const Slim::Range &r = s.r[j];
    h.ranges++;
    const bool fits = r.n <= 65536 && r.base + r.n <= s.v.size();
    if (!fits) h.wrong(h.over, name + ": a range with too many corners");
    if (form != STILL || !fits) continue;
    int lo[3] = {1 << 20, 1 << 20, 1 << 20}, hi[3] = {-(1 << 20), -(1 << 20), -(1 << 20)};
    for (uint32_t n = r.base; n < r.base + r.n; n++)
      for (const auto &e : {std::make_pair(0, s.p[n].x), std::make_pair(1, s.p[n].y), std::make_pair(2, s.p[n].z)}) lo[e.first] = std::min<int>(lo[e.first], e.second), hi[e.first] = std::max<int>(hi[e.first], e.second);
    for (int a = 0; a < 3; a++)
      if (hi[a] - lo[a] > 255 * 256) h.wrong(h.over, name + ": a range longer than 255 m");
    for (float v : {r.at.x / r.step.x, r.at.y / r.step.y, r.at.z / r.step.z, log2f(r.step.x), log2f(r.step.y), log2f(r.step.z)})
      if (v != roundf(v)) h.wrong(h.over, name + ": an origin or a step that is not on the grid");
  }
  for (uint32_t w : of) h.corners += w != ~0u;
  return k;
}
// ---- what there is to try ----
static void weigh(const Cooked &c, const Slim &s, Held &h) { h.was[0] = c.v.size() * sizeof(GVtx), h.was[1] = c.i.size() * 4, h.is[1] = s.i.size() * 2 + s.wide.size() * 4, h.is[0] = s.bytes() - h.is[1]; }
static Held tried(const Cooked &c, Form form, const std::string &name, double cooked, vec3 fine = {Slim::FINE, Slim::FINE, Slim::FINE}, Spots *others = nullptr, const std::function<bool(vec3)> &shared = {}) {
  Held h;
  const double a = busy();
  const Slim s = form == COPIES ? slimCopies(c) : form == LOOSE ? loosened(c, fine) : slim(c, fine);
  h.slim = busy() - a, h.cook = cooked;
  if (hold(c, s, form, h, name, 0, others, shared, fine) != s.ch.size() || s.i.size() + s.wide.size() != c.i.size()) h.wrong(h.order, name + ": pieces or indices that belong to nobody");
  if (form == COPIES && s.r.size() > 1) h.wrong(h.over, name + ": a thing in copies has to be one range");  // it is drawn without a base
  weigh(c, s, h);
  return h;
}
// Bodies have no old mesh any more that the new one is made of: brew() makes either from the same parts
static Held triedBodies(const GpuMesh::Bodies &of, const std::string &name) {
  Held h;
  static Cooked was, is;
  static Slim s;
  const double a = busy();
  brew(of, nullptr, was);
  const double b = busy();
  brew(of, nullptr, is, &s);
  h.slim = busy() - b, h.cook = b - a;
  size_t left = 0;
  for (const Chunk &q : was.ch) left += ::drawn(q.fam) ? 0 : q.n[0];
  was.ch.erase(std::remove_if(was.ch.begin(), was.ch.end(), [](const Chunk &q) { return !::drawn(q.fam); }), was.ch.end());  // what the phone does not draw yet
  s.ch = is.ch;
  if (hold(was, s, BODIES, h, name) != s.ch.size() || s.i.size() + s.wide.size() + left != was.i.size()) h.wrong(h.order, name + ": pieces or indices that belong to nobody");
  weigh(was, s, h);
  return h;
}
enum Look_ { NEAR_, PANES, AFAR };
static const char *const KINDS[] = {"blocks", "Hudson shore", "East River shore", "park", "north end", "south end", "bridge", "New Jersey", "water, horizon", "hills", "ridges", "massifs", "city beyond"};
static Held tileHeld(const Tile &t, Look_ look, Spots *others = nullptr, const std::function<bool(vec3)> &shared = {}) {
  Kit k;
  look == AFAR ? World::buildFar(t, k) : World::buildNear(t, k);
  const Mesh &m = look == PANES ? k.glass : k.mesh;
  const double a = busy();
  const Cooked c = cook(m, look == PANES ? 32 : look == NEAR_ ? t.kind == TK_HILL ? 40 : 16 : among(t.kind, {TK_HILL, TK_RIDGE, TK_MASSIF, TK_OUTER}) ? 960 : 128);  // as World::prepare, run and init do it
  return tried(c, look == AFAR && t.kind != TK_HILL ? LOOSE : STILL, fmt("%s, tile %d%s", KINDS[t.kind], t.id, look == AFAR ? " from afar" : look == PANES ? ", panes" : ""), busy() - a, look == AFAR ? World::steps(t.kind) : vec3{Slim::FINE, Slim::FINE, Slim::FINE}, others, shared);  // the hills from afar come one by one as he goes, all others at the start: World::run, init
}
static Held heldCopies, heldBodies;  // what has gone through GpuMesh::shown
static void watchMeshes() {          // before the game starts: everything it sends in copies, and from then on whatever moves
  GpuMesh::shown = [](const Cooked &c, const GpuMesh::Bodies *of) {
    static int n = 0;
    if (of) heldBodies.add(triedBodies(*of, fmt("picture %d", n++)));
    else heldCopies.add(tried(c, COPIES, fmt("thing %d", n++), 0));
  };
}
static void bodiesAt(const char *name) {
  for (auto &p : PLACES)
    if (!strcmp(p.name, name)) goTo(p), game.draw(seen, 1 / 60.f, 0, 1600, 900, 1);
}
static Held crowdHeld() {
  Held h;
  extras.dress();
  for (int rich = 0; rich < 2; rich++) {
    const Extras::Cast cast = Extras::make(extras.look, rich);
    const Slim s = slimCrowd(cast.body);
    size_t k = 0, i = 0;
    uint32_t v0 = 0;
    for (const Cooked &c : cast.body) {
      k = hold(c, s, CROWD, h, "crowd", k);
      for (uint32_t w : c.i)
        if (i >= s.i.size() || s.i[i++] != w + v0) h.wrong(h.order, "the crowd: a corner has another number than in its texture");
      v0 += (uint32_t)c.v.size(), h.was[0] += c.v.size() * sizeof(GVtx), h.was[1] += c.i.size() * 4;
    }
    if ((int)s.v.size() != cast.n || k != s.ch.size() || s.r.size() != 1) h.wrong(h.order, "the crowd: not all of it in one range");
    h.is[1] += s.i.size() * 2, h.is[0] += s.bytes() - s.i.size() * 2;
  }
  h.ranges = 2;  // each of the two in one, but every body has been held by itself
  return h;
}
// ---- meshes made up to be nasty ----
static Mesh strip(int corners, float step, bool pattern = false) {  // a band of triangles, each of which shares two corners with the one before
  Mesh m;
  MB b(&m);
  for (int k = 0; k < corners; k++) b.st = S(rgb(0x406080 + (k & 63)), M_STONE, .5f), b.vert({k * step, k & 1 ? .5f : 0, 0}, {0, 0, 1}, pattern ? vec2{k * step, k & 1 ? .5f : 0} : vec2{});
  for (int k = 0; k + 2 < corners; k++) k & 1 ? b.tri(k, k + 2, k + 1) : b.tri(k, k + 1, k + 2);
  return m;
}
// Where a tile near by lies beside one that is still drawn from afar: how many places both looks have, and how many of them come apart. Along the border they may, for that opens nothing
struct Meet {
  long both = 0, high = 0, across = 0, along = 0;
  float most = 0;
};
static Meet meet(const Spots &near_, const Spots &afar) {
  std::set<float> x, z;
  for (auto &t : W.tile) x.insert({t->x0, t->x1}), z.insert({t->z0, t->z1});
  Meet o;
  for (auto &q : afar.at)
    if (const auto n = near_.at.find(q.first); n != near_.at.end()) {
      vec3 was;
      memcpy(&was, &q.first, sizeof was);
      const vec3 d = q.second - n->second;
      o.both++, o.high += d.y != 0, o.across += (d.x != 0 && x.count(was.x)) || (d.z != 0 && z.count(was.z));
      if (d.x != 0 || d.z != 0) o.along++, o.most = std::max(o.most, std::max(fabsf(d.x), fabsf(d.z)));
    }
  return o;
}
static std::vector<const Tile *> tilesAround(vec3 p, float r) {
  std::vector<const Tile *> o;
  for (auto &t : W.tile)
    if (!World::distant(t->kind) && t->dist(p) < r) o.push_back(t.get());
  return o;
}
// ---- whole pictures ----
// What goes to the driver while a picture is made. Set up before the game starts, for the corners are sent then.
static struct Watched {
  struct Draw {
    GLuint vao;
    size_t first, n;  // indices
    int base, pieces;
    GLenum type;
  };
  std::vector<Draw> draw;
  GLuint vao = 0;
  long corners[64] = {}, targets = 0;      // how often a corner was described, by the bytes from one to the next: 32 is the old one; how often something to draw into was made
  std::function<bool(const Draw &)> lose;  // to try the checker: what a mistake would leave out
  bool take(size_t at, GLsizei n, GLenum t, int base, int k) {
    const Draw d{vao, at / (t == GL_UNSIGNED_INT ? 4 : 2), (size_t)n, base, k, t};
    if (lose && lose(d)) return false;
    return draw.push_back(d), true;
  }
} watched;
static void watchDriver() {
  static auto vao_ = gw_glBindVertexArray;
  static auto elements_ = gw_glDrawElements;
  static auto from_ = gw_glDrawElementsBaseVertex;
  static auto pieces_ = gw_glDrawElementsInstanced;
  static auto point_ = gw_glVertexAttribPointer;
  static auto target_ = gw_glGenFramebuffers;
  gw_glGenFramebuffers = [](GLsizei n, GLuint *id) { watched.targets += n, target_(n, id); };
  gw_glBindVertexArray = [](GLuint a) { watched.vao = a, vao_(a); };
  gw_glDrawElements = [](GLenum m, GLsizei n, GLenum t, const void *at) { if (watched.take((size_t)at, n, t, 0, 1)) elements_(m, n, t, at); };
  gw_glDrawElementsBaseVertex = [](GLenum m, GLsizei n, GLenum t, const void *at, GLint base) { if (watched.take((size_t)at, n, t, base, 1)) from_(m, n, t, at, base); };
  gw_glDrawElementsInstanced = [](GLenum m, GLsizei n, GLenum t, const void *at, GLsizei k) { if (watched.take((size_t)at, n, t, 0, k)) pieces_(m, n, t, at, k); };
  gw_glVertexAttribPointer = [](GLuint a, GLint n, GLenum t, GLboolean norm, GLsizei step, const void *at) {
    if (t == GL_INT_2_10_10_10_REV) watched.corners[std::min(63, (int)step)]++;  // the way it faces: every corner of the city has one, and nothing else
    point_(a, n, t, norm, step, at);
  };
}
// The ground of the hills has the mean colour of what lies there: what FS_SCENE paints is known by its hue
static std::string landWrong() {
  auto at = [](int leaves, int rock, int mud, int par, float track = 9) {
    GVtx g{};
    g.uv = {9, track}, g.c[0] = (uint8_t)leaves, g.c[1] = (uint8_t)rock, g.c[2] = (uint8_t)mud, g.m[1] = 128;
    return Slimmer::land(g, (uint8_t)par);
  };
  const vec3 grass = at(0, 0, 0, 0), leaves = at(255, 0, 0, 0), rock = at(0, 255, 0, 0), mud = at(0, 0, 255, 0, -2), maples = at(100, 0, 0, 255), firs = at(100, 255, 0, 255);
  if (!(grass.y > leaves.y && leaves.x / leaves.y > 1.4f && leaves.x / leaves.y > grass.x / grass.y)) return "leaves are not redder than grass";
  if (!(rock.z > .8f * rock.x && rock.x < 1.2f * rock.z)) return "rock is not grey";
  if (!(mud.x < .6f * grass.x && mud.x < .7f * rock.x)) return "mud is not the darkest";
  if (!(maples.x > 1.5f * maples.y && firs.y > 1.3f * firs.x)) return "maples and firs have each other's colours";
  return "";
}
typedef std::vector<std::string> Wrong;
static std::string first(const Wrong &w) { return w.empty() ? "" : fmt(": %zu wrong, first: %s", w.size(), w[0].c_str()); }
static void pictureOf(const View &v, float scale = 1) {
  tile::turns.clear(), tile::did = {}, watched.draw.clear();
  R.scale = scale;
  game.draw(v, 0, scr.fb, scr.w, scr.h, scale);
}
// Two passes, one after the other: section 2 of docs/reports/phone_renderer.md
static Wrong passesWrong() {
  Wrong w;
  auto must = [&](bool ok, const char *what) { if (!ok) w.push_back(what); };
  const auto &t = tile::turns;
  if (t.size() != 2 || t[0].fb != pocket.fb || t[1].fb != scr.fb) return {fmt("%zu passes, not the main one and then the window", t.size())};
  const GLbitfield all = GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT;
  must(t[0].wiped == all, "colour, depth and stencil of the main pass are not all cleared from edge to edge before anything is drawn");
  must(t[0].draws > 9, "hardly anything is drawn in the main pass");
  must(t[0].gone.count(GL_DEPTH_ATTACHMENT) && t[0].gone.count(GL_STENCIL_ATTACHMENT), "depth and stencil are not thrown away after the last thing was drawn");
  must(!t[0].gone.count(GL_COLOR_ATTACHMENT0) && t[0].fresh.empty(), "the picture itself is thrown away");
  must(t[1].fresh.count(GL_COLOR_ATTACHMENT0), "the old content of the window is fetched back");
  must(t[1].gone.empty() && !t[1].wiped, "the window is cleared or thrown away after it has been drawn");
  must(tile::did.merged == (pocket.samples > 1) && !tile::did.stored && !tile::did.fetched, "something else leaves the tile than one finished picture, or something is fetched into it");
  return w;
}
// Is everything there that can be seen? What the city has handed over is held against what the driver has got: each piece of a tile in one of its levels, and each thing in copies as often as there are of it
static Wrong leftOut(const View &v, int *tiles = nullptr, int *things = nullptr) {
  Wrong w;
  const Cull view(R.aim(v, (float)scr.w / scr.h).VP, true);
  const float px = 2 * tanf(v.fov * .5f) / (.8f * scr.h) * R.q().small * R.coarse;
  auto covered = [&](GLuint vao, uint32_t first, uint32_t n, int base, int pieces) {
    return std::any_of(watched.draw.begin(), watched.draw.end(), [&](const Watched::Draw &d) { return d.vao == vao && d.base == base && d.pieces == pieces && d.first <= first && d.first + d.n >= first + n; });
  };
  auto there = [&](const GpuMesh &m, const std::string &name) {
    if (view.out(m.c, m.h) || R.veil.hides(m.c, m.h)) return false;
    for (const Chunk &q : m.ch) {
      if (view.out(q.c, q.h) || R.veil.hides(q.c, q.h)) continue;
      const vec3 gap{std::max(0.f, fabsf(q.c.x - v.eye.x) - q.h.x), std::max(0.f, fabsf(q.c.y - v.eye.y) - q.h.y), std::max(0.f, fabsf(q.c.z - v.eye.z) - q.h.z)};
      const int l = Renderer::level(px * len(gap));
      if (q.n[l] && !covered(m.vao, q.first[l], q.n[l], m.r.empty() ? 0 : (int)m.r[q.of[l]].base, 1)) w.push_back(fmt("%s: a piece of kind %d at %.0f %.0f %.0f", name.c_str(), q.fam, q.c.x, q.c.y, q.c.z));
    }
    return true;
  };
  auto shows = [](const GpuMesh &m) {  // while a tile changes its look there are two of them, and one is drawn: the one of which there is more
    for (auto &q : R.fades)
      if (q.m == &m) return q.rest ? q.k < .5f : q.k >= .5f;
    return std::find(R.statics.begin(), R.statics.end(), &m) != R.statics.end();
  };
  int n = 0, k = 0;
  for (auto &t : W.tile) {
    const bool near_ = shows(t->mesh), afar = shows(t->far);
    if (near_ && afar) w.push_back(fmt("tile %d is to be drawn twice", t->id));
    if (t->state == Tile::LIVE && t->mesh.n && !near_ && !afar) w.push_back(fmt("tile %d is live and neither of its looks is handed over", t->id));
    if (near_ || afar) n += there(near_ ? t->mesh : t->far, fmt("%s, tile %d%s", KINDS[t->kind], t->id, near_ ? "" : " from afar"));
  }
  for (auto &b : R.pick(view, v.eye, px, 0, 1e9f, &R.veil, Renderer::SOLID))
    for (const Chunk &q : b.m->ch)
      if (q.n[b.lod]) {
        k += b.n;
        if (!covered(b.m->vaoI, q.first[b.lod], q.n[b.lod], 0, b.n)) w.push_back(fmt("%d things of a kind, %d corners, part of kind %d", b.n, b.m->n, q.fam));
      }
  if (tiles) *tiles = n;
  if (things) *things = k;
  return w;
}
// Brightness of a wall in the sun, of a street and of the sky away from it, 0 .. 255, each filling the middle of a picture
struct Tones {
  float wall = 0, street = 0, sky = 0;
};
static Tones tones(float hour, float fade = 1) {
  gEnv.hour = hour;
  auto middle = [&](View v) {
    v.fade = fade;
    game.plain = true;
    pictureOf(v), readPicture();
    game.plain = false;
    double sum = 0;
    int n = 0;
    for (int y = scr.h * 3 / 8; y < scr.h * 5 / 8; y++)
      for (int x = scr.w * 3 / 8; x < scr.w * 5 / 8; x++, n++) sum += drawn[(y * scr.w + x) * 3] * .3 + drawn[(y * scr.w + x) * 3 + 1] * .59 + drawn[(y * scr.w + x) * 3 + 2] * .11;
    return (float)(sum / n);
  };
  Tones o;
  const vec3 here{-66, 1.7f, 1}, to = norm(vec3{Env::orb(15, 15).x, 0, Env::orb(15, 15).z});
  float best = 0;
  View wall;
  for (auto &t : W.tile)  // the largest wall near by that looks at the afternoon's sun, from twelve metres before it
    for (size_t i = 0; t->state == Tile::LIVE && i + 2 < t->mesh.wall.size(); i += 3) {
      const vec3 *p = &t->mesh.wall[i], n = cross(p[1] - p[0], p[2] - p[0]), c = (p[0] + p[1] + p[2]) / 3;
      if (const float a = len(n); a > best && dot(n, to) > .6f * a && len(c - here) < 90 && c.y < 40) best = a, wall = from(c + n * (12 / a), c, .5f);
    }
  o.wall = middle(wall);
  o.street = middle(from(here, here + vec3{4, -2.4f, .5f}, .5f));
  o.sky = middle(from({-474, 3, 330}, vec3{-474, 3, 330} + vec3{-to.x, .7f, -to.z}, .5f));
  return o;
}
static std::array<int, 4> inMemory() {  // all that lies in the memory of the graphics chip: textures, buffers, programs, targets
  std::array<int, 4> n{};
  static const char *const IS[] = {"glIsTexture", "glIsBuffer", "glIsProgram", "glIsFramebuffer"};
  for (int k = 0; k < 4; k++)
    if (const auto is = (GLboolean(APIENTRY *)(GLuint))gwGL(IS[k]))
      for (GLuint id = 1; id < 6000; id++) n[k] += is(id);
  n[3] -= tile::helper != 0;  // that one is the lab's own
  return n;
}
// The rungs of the resolution: nothing but the size of the picture may change. mistake: called before each picture, to try the checker
static Wrong rungsWrong(const View &v, const std::function<void()> &mistake = {}) {
  Wrong w;
  auto shape = [] {
    std::vector<std::array<size_t, 5>> o;
    for (auto &d : watched.draw) o.push_back({d.vao, d.first, d.n, (size_t)d.base, (size_t)d.pieces});
    return o;
  };
  auto small = [] {  // the picture in blocks of eight by eight points
    std::vector<float> o((size_t)(scr.w / 8) * (scr.h / 8) * 3);
    for (int y = 0; y < scr.h / 8 * 8; y++)
      for (int x = 0; x < scr.w / 8 * 8; x++)
        for (int c = 0; c < 3; c++) o[(size_t)(y / 8 * (scr.w / 8) + x / 8) * 3 + c] += drawn[(size_t)(y * scr.w + x) * 3 + c] / 64.f;
    return o;
  };
  // The first picture ever may be on the lowest rung, and R.scale may say something else, as in the speed test: its target has room for all of them
  pocket.unmake(), R.scale = .8f, game.draw(v, 0, scr.fb, scr.w, scr.h, .55f);
  const long low = watched.targets;
  pictureOf(v), readPicture();
  if (watched.targets != low) w.push_back("the target of the lowest rung has no room for the highest one");
  const auto sent = shape();
  const auto had = inMemory();
  const auto is = small();
  const long made = watched.targets;
  for (float scale : {.8f, .64f, .55f, 1.f}) {
    if (mistake) mistake();
    pictureOf(v, scale), readPicture();
    const std::string at = fmt("at %.0f %%: ", scale * 100);
    if (R.W != (int)(scr.w * scale) || R.H != (int)(scr.h * scale)) w.push_back(at + fmt("the picture is %d x %d", R.W, R.H));
    if (shape() != sent) w.push_back(at + "other triangles");
    if (inMemory() != had || watched.targets != made) w.push_back(at + "something has been made anew");
    const auto now = small();
    float off = 0;
    for (size_t k = 0; k < now.size(); k++) off += fabsf(now[k] - is[k]) / now.size();
    if (off > (scale < 1 ? 4.5f : 0)) w.push_back(at + fmt("the picture has moved or changed, by %.2f of 255 in the mean", off));
    for (auto &q : passesWrong()) w.push_back(at + q);
  }
  R.scale = 1;
  return w;
}
// What lies in the buffers of a mesh, read back, against what should be there. slices: how much crosses the bus at a time, as while he drives; 0: all of it at once
static std::string sentWrong(const Cooked &c, size_t slice) {
  static const auto map = (void *(APIENTRY *)(GLenum, GLintptr, GLsizeiptr, GLbitfield))gwGL("glMapBufferRange");
  static const auto unmap = (GLboolean(APIENTRY *)(GLenum))gwGL("glUnmapBuffer");
  GpuMesh m;
  size_t at = 0;
  int slices = 0;
  if (!slice) m.commit(c);
  for (bool done = !slice; !done; slices++) {
    size_t room = slice;
    done = m.feed(c, at, room);
    if (!done && room) return "a slice was not filled";
    if (slices > 9999) return "it never ends";
    glBindBuffer(GL_ARRAY_BUFFER, R.ivb);  // much else happens between two pictures
  }
  if (slice && slices != (int)((c.bytes() + slice - 1) / slice)) return fmt("%d slices for %zu bytes", slices, c.bytes());
  std::string o;
  for (auto &q : m.loads(*c.slim)) {
    glBindBuffer(GL_ARRAY_BUFFER, q.id);
    const void *is = map(GL_ARRAY_BUFFER, 0, (GLsizeiptr)q.n, 1);  // GL_MAP_READ_BIT
    if (!is || memcmp(is, q.from, q.n)) o = fmt("%s are not what was sent", q.to == GL_ELEMENT_ARRAY_BUFFER ? "the indices" : q.id == m.vb ? "the places" : "the second bytes");
    if (is) unmap(GL_ARRAY_BUFFER);
  }
  if (o.empty() && (m.n != std::accumulate(c.ch.begin(), c.ch.end(), 0, [](int n, const Chunk &q) { return n + (int)q.n[0]; }) || m.r.size() != c.slim->r.size())) o = "it does not know its pieces";
  m.free();
  return o;
}
// How many points each program of the main pass gives a colour to, for each point of the picture: more than one together, for some are drawn over again. What lies behind something that was drawn before is not counted.
// Only the OpenGL of the desktop can tell that.
static std::map<std::string, double> pointsOf(const std::function<void()> &draw) {
  static std::map<std::string, double> sum;
  static std::string name;
  static GLuint query = 0;
  static bool runs = false, main_ = false;
  static PFNGLUSEPROGRAMPROC use_ = nullptr;
  static PFNGLBINDFRAMEBUFFERPROC bind_ = nullptr;
  static const auto turn = [](bool on) {
    if (runs) {
      GLuint64 n = 0;
      glEndQuery(0x8914), glGetQueryObjectui64v(query, GL_QUERY_RESULT, &n);  // GL_SAMPLES_PASSED
      sum[name] += (double)n / ((double)R.W * R.H);
    }
    if ((runs = on && main_ && !name.empty())) glBeginQuery(0x8914, query);
  };
  if (!query) glGenQueries(1, &query);
  sum.clear(), name.clear(), main_ = false, use_ = gw_glUseProgram, bind_ = gw_glBindFramebuffer;
  gw_glUseProgram = [](GLuint p) {
    turn(false), use_(p), name.clear();
    for (auto &q : pocket.names)
      if (q.second == p) name = q.first.substr(6);  // "phone ..."
    turn(true);
  };
  gw_glBindFramebuffer = [](GLenum t, GLuint f) { turn(false), bind_(t, f), main_ = f == pocket.fb, turn(true); };
  draw(), turn(false);
  gw_glUseProgram = use_, gw_glBindFramebuffer = bind_;
  return sum;
}
// lab counts: what a picture asks of a phone at the eight places of the speed test, drawn at 80 % of the lines. By today's way with LAB_ES=1 LAB_TIER=0, with GRIDLOCK_PHONE=1 by that of the phone's renderer.
// LAB_SIZE=2400x1080 is the owner's phone; how fine the parts are that are drawn hangs on it. Of the phone's picture also whose the triangles are, by the pieces of the speed test, and without LAB_ES=1 whose the points
static void phoneCounts() {
  static int w, h;
  w = scr.w, h = scr.h;
  trial::aloud = false, windowed(true);
  bench.o = trial::Order(), bench.open(w, h, [] { return true; });
  bench.share = R.scale = .8f;
  printf("%-8s %8s %8s %6s %6s %7s %9s\n", "", "1000 tri", "in main", "calls", "in main", "passes", "KB sent");
  for (const trial::Spot &s : trial::SPOTS) {
    bench.go(s), bench.settle(s);
    for (int k = 0; k < 4; k++) game.draw(bench.view, 0, 0, w, h, .8f);  // the wide shadow maps have had their turn
    const int N = 6;  // they take turns in these too
    long calls = 0, tris = 0, sent = 0, passes_ = 0, main_[2] = {};
    for (int k = 0; k < N; k++) {
      long c, t;
      bench.view = game.advance(1 / 60.f);
      bench.count(c, t), calls += c, tris += t, sent += trial::tap.early;
      for (auto &p : trial::tap.pass) {
        sent += p.sent, passes_ += p.calls > 0;
        if (p.fb == (R.phone ? pocket.fb : R.msFb)) main_[0] += p.tris, main_[1] += p.calls;
      }
    }
    printf("%-8s %8.1f %8.1f %6.0f %6.0f %7.1f %9.0f\n", s.name, tris / 1e3 / N, main_[0] / 1e3 / N, (double)calls / N, (double)main_[1] / N, (double)passes_ / N, sent / 1e3 / N);
    trial::aloud = true, trial::memory(s.name, &s == trial::SPOTS + 1), trial::aloud = false;
    while (scr.error()) {}  // the OpenGL of the desktop does not know all that is asked there
    if (R.phone) {
      long all[2], c, t;
      std::string l = "         of the last one, 1000 triangles / calls:";
      bench.count(all[0], all[1]);
      for (trial::Cut &q : trial::pieces())
        if (q.share == 0 && q.name != "one" && q.name != "corners") q.on(), bench.count(c, t), q.off(), l += fmt(" %s %+.1f/%+ld", q.name.c_str(), (t - all[1]) / 1e3, c - all[0]);
      pocket.whole();
      printf("%s\n", l.c_str());
      if (!getenv("LAB_ES")) {
        l = "         points for each one of the picture:";
        double sum = 0;
        for (auto &q : pointsOf([] { game.draw(bench.view, 0, 0, w, h, .8f); })) l += fmt(" %s %.3f", q.first.c_str(), q.second), sum += q.second;
        printf("%s, together %.2f\n", l.c_str(), sum);
      }
    }
    fflush(stdout);
  }
  if (const GLenum e = scr.error()) printf("OpenGL error %x\n", e);
}
// lab phone: every tile, and the table
static void phoneTable() {
  tapGl();
  std::mutex mx;
  std::vector<std::pair<std::string, Held>> row;
  static std::array<Held, 13> sum[3];
  static std::array<int, 13> count[3];
  Spots border[2];
  parallel((int)W.tile.size() * 3, [&](int i) {
    const Tile &t = *W.tile[i / 3];
    const Look_ look = (Look_)(i % 3);
    if (look != AFAR && World::distant(t.kind)) return;
    const Held h = tileHeld(t, look, &border[look == AFAR], [&](vec3 p) { return std::min(std::min(fabsf(p.x - t.x0), fabsf(p.x - t.x1)), std::min(fabsf(p.z - t.z0), fabsf(p.z - t.z1))) < .25f; });
    std::lock_guard<std::mutex> l(mx);
    if (h.was[0]) sum[look][t.kind].add(h), count[look][t.kind]++;
    if (h.more && getenv("LAB_SAY")) printf("cut: %ld pieces of tile %d, %s, middle %.0f %.0f\n", h.more, t.id, KINDS[t.kind], (t.x0 + t.x1) / 2, (t.z0 + t.z1) / 2);
  });
  printf("places at the borders of tiles that were compared: %zu near, %zu from afar\n", border[0].at.size(), border[1].at.size());
  const Meet m = meet(border[0], border[1]);
  printf("places that tiles have near by and from afar: %ld; in another height %ld, across the border %ld, along it %ld by up to %.2f mm\n", m.both, m.high, m.across, m.along, m.most * 1000);
  static const char *const LOOK[] = {"near", "panes", "from afar"};
  Held near_, afar;
  for (int l = 0; l < 3; l++)
    for (int k = 0; k < 13; k++)
      if (count[l][k]) row.push_back({fmt("%s, %s (%d)", KINDS[k], LOOK[l], count[l][k]), sum[l][k]}), (l == AFAR ? afar : near_).add(sum[l][k]);
  row.push_back({"all tiles near", near_}), row.push_back({"all tiles from afar", afar});
  row.push_back({"things in copies", heldCopies}), row.push_back({"crowd, both", crowdHeld()});
  for (auto &p : PLACES) heldBodies = Held(), bodiesAt(p.name), row.push_back({std::string("moving: ") + p.name, heldBodies});
  printf("%-34s | %9s %7s %6s %6s | %8s %8s | %8s %8s %4s | %6s %5s %6s | %6s %6s | %6s %6s\n", "", "corners", "twice %", "mixed", "off mm", "MB then", "indices", "MB now", "indices", "%", "ranges", "cut", "pieces", "calls", "now", "slim s", "% cook");
  for (auto &q : row) {
    const Held &h = q.second;
    const double M = 1048576;
    printf("%-34s | %9ld %7.2f %6ld %6.2f | %8.2f %8.2f | %8.2f %8.2f %4.0f | %6ld %5ld %6ld | %6ld %6ld | %6.3f %6.1f\n", q.first.c_str(), h.given, 100. * (h.corners - h.given) / std::max(1L, h.given), h.mixed, h.metres * 1000, h.was[0] / M, h.was[1] / M, h.is[0] / M, h.is[1] / M,
           100. * (h.is[0] + h.is[1]) / std::max<size_t>(1, h.was[0] + h.was[1]), h.ranges, h.more, h.pieces, h.calls[0], h.calls[1], h.slim, h.cook ? 100 * h.slim / h.cook : 0);
    if (!h.good()) printf("    NOT GOOD: %s\n", h.say().c_str());
  }
}
}  // namespace lab
