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
static double colourOff(const GVtx &g, bool land, bool dyed, const uint8_t *c) {  // steps by which the root that is stored misses it. dyed: the colour of its piece comes to it, and only then VS_SCENE darkens it
  double k[3], worst = 0;
  for (int i = 0; i < 3; i++) k[i] = land ? g.c[i] / 255. : pow(g.c[i] / 255., 2.2);
  const double dark = land || dyed ? 1 : .94 - .30 * pow((k[0] + k[1] + k[2]) * .33, 1.5);
  for (int i = 0; i < 3; i++) worst = std::max(worst, fabs(sqrt(k[i] * dark) * 255 - c[i]));
  return worst;
}
static bool lights(int mat, int par) {  // FS_SCENE makes light of the third byte of the material
  if (among(mat, {M_FACADE, M_TREE})) return false;
  if (mat == M_CLOTH && par % 32) return false;
  return mat != M_SKIN || par < 128;
}
static int byteOfLight(const GVtx &g, int mat, int par) {  // and where another byte has its place in the slim corner
  return mat == M_FACADE ? g.c[3] : mat == M_LAND ? g.m[1] : mat == M_SHOPWIN ? 56 : mat == M_SCREEN ? 90 : !lights(mat, par) ? 0 : std::min(255, g.m[2] + (mat == M_GLOW ? 18 : 0));
}
// The three corners of one triangle: uv, and the bytes that hang on the whole triangle. m: its material; vId is flat, so it comes from the last corner
static void holdTriangle(const GVtx *const g[3], const Slim::Coat *const s[3], Held &h, std::map<std::pair<int, int>, int> &turned, const std::string &name) {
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
  } else if (byItself(m)) {
    for (int k = 0; k < 3; k++) off(k, was[k].x - is[k].x, was[k].y - is[k].y);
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
    const vec3 at = s.p.empty() ? s.loose[n] : Slim::place(r, s.p[n]), d = at - g.p;
    // Rounding alone is half a step. The step of a thing in copies is no power of two, so there the sums themselves miss by a part in eight million
    for (const auto &e : {std::make_pair(d.x, std::make_pair(r.step.x, g.p.x)), std::make_pair(d.y, std::make_pair(r.step.y, g.p.y)), std::make_pair(d.z, std::make_pair(r.step.z, g.p.z))}) {
      const double o = std::max(0., fabs((double)e.first) - (form == COPIES ? fabs(e.second.second) * 1.2e-7 : 0));
      h.place = std::max(h.place, form == BODIES ? o * 1e9 : o / e.second.first), h.metres = std::max(h.metres, o);
    }
    if (form != CROWD && !spots.put(g.p, at)) h.wrong(h.crack, fmt("%s: a crack at %.3f %.3f %.3f", name.c_str(), g.p.x, g.p.y, g.p.z));
    if (others && shared(g.p) && !others->put(g.p, at)) h.wrong(h.crack, fmt("%s: a crack to its neighbour at %.3f %.3f %.3f", name.c_str(), g.p.x, g.p.y, g.p.z));
    if ((q.n & 0x3fffffff) != (g.n & 0x3fffffff)) h.wrong(h.way, name + ": the way it faces");
    const vec3 way = Slim::way(q);
    for (const auto &e : {std::make_pair(way.x, 0), std::make_pair(way.y, 10), std::make_pair(way.z, 20)})
      if (fabsf(e.first - std::max(-1.f, ((int)(g.n >> e.second & 1023) ^ 512) / 511.f - 512 / 511.f)) > 1e-5f) h.wrong(h.way, name + ": the way it faces, unpacked");
    const bool copies = form == COPIES || form == CROWD, dyed = copies && (among(m, {M_CARPAINT, M_LEAF}) || (g.c[3] < 128 && m != M_FACADE));  // VS_SCENE: who takes the colour of the piece
    if (!among(m, {M_SHOPWIN, M_SCREEN})) h.colour = std::max(h.colour, colourOff(g, m == M_LAND, dyed, q.c));
    else if (*std::min_element(q.c, q.c + 3) > 200) h.wrong(h.bytes, fmt("%s: material %d has no colour of its own", name.c_str(), m));  // today FS_SCENE paints what is in there
    if (q.c[3] != byteOfLight(g, m, par)) h.wrong(h.bytes, fmt("%s: own light %d of material %d, %d, where the byte says %d", name.c_str(), q.c[3], m, par, g.m[2]));
    if (!among(m, {M_SIGN, M_LEAF}) && (m == M_TREE ? q.m[0] != par || q.m[1] != g.m[1] : q.m[0] != m || q.m[1] != par)) h.wrong(h.bytes, fmt("%s: material %d, %d has become %d, %d", name.c_str(), m, par, q.m[0], q.m[1]));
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
        auto inside = [&](vec3 a, vec3 b) { return fabsf(p.c.x - q.c.x) <= a.x - b.x + 1e-3f && fabsf(p.c.y - q.c.y) <= a.y - b.y + 1e-3f && fabsf(p.c.z - q.c.z) <= a.z - b.z + 1e-3f; };
        const bool box = form == BODIES ? inside(q.h, p.h) : !memcmp(&p.c, &q.c, sizeof q.c) && !memcmp(&p.h, &q.h, sizeof q.h);  // of bodies each range has a box of its own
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
          }
          if (!ok) break;
          const bool one = !memcmp(&g[0]->m[3], &g[2]->m[3], 1) && !memcmp(&g[1]->m[3], &g[2]->m[3], 1) && g[0]->m[0] == g[2]->m[0] && g[1]->m[0] == g[2]->m[0];
          if (one || (form != BODIES && form != CROWD)) holdTriangle(g, v, h, turned, name);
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
