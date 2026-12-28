// The corner of the phone's renderer: 24 bytes in two streams where the PC gets 32 in one, and indices of 16 bits where it gets 32. What is decided about it stands in
// docs/reports/phone_renderer.md, sections 4 and 13. slim() makes it out of what cook() has made, on any thread. The triangles, their order and the levels of detail stay as they are, only the corners
// are numbered anew. Nobody draws with it yet: that is part 2b of docs/reports/phone_orders.md.
//
// A mesh falls into ranges of at most 65,536 corners and REACH steps a side, and a place is stored in steps from the origin of its range. The steps are powers of two of a metre, and places are rounded
// on one grid for the whole world and not from the origin. So one place comes out the same to the last bit from every range and every tile that has it, and no crack can open between them.
struct Slim {
  struct Spot {  // stream 1, 8 bytes: all that the shadow maps read, and the chip when it sorts triangles into its tiles
    int16_t x, y, z;  // steps from the origin of its range
    int16_t w;        // 0 .. 32767: how far paint comes forward from the wall it lies on, or how much a leaf stirs (line 6 of section 12 will tell the stem from the tip)
  };
  struct Coat {  // stream 2, 16 bytes: all else
    uint32_t n;     // the way it faces, ten bits an axis as in GVtx; the upper two bits: how uv is measured, see uv()
    int16_t uv[2];  // repeats of its tile, or where on its page
    uint8_t c[4];   // root of the colour, already linear and darkened as VS_SCENE does it; own light
    uint8_t m[4];   // picture, kind, share, shade: see Slimmer::coat
  };
  struct Range {  // the corners base .. base + n; each lies at at + step * what is stored
    vec3 at, step;
    uint32_t base, n;
  };
  struct Piece : Chunk {  // of: the range its corners lie in, for each level. Its indices count from the base of that range
    uint16_t of[LODS];
  };
  static constexpr int REACH = 65280, MANY = 65536;                               // of a range: steps along a side, that is 255 m where a step is 1/256 m; corners
  static constexpr float FINE = 1 / 256.f;                                          // metres to a step near by. What each kind of tile takes from afar: World::steps
  std::vector<Spot> p;
  std::vector<vec3> loose;  // in place of p for bodies that are made anew in every picture: metres, for they stand all over the city
  std::vector<Coat> v;
  std::vector<uint16_t> i;
  std::vector<Range> r;
  std::vector<Piece> ch;
  size_t bytes() const { return p.size() * sizeof(Spot) + loose.size() * sizeof(vec3) + v.size() * sizeof(Coat) + i.size() * 2; }

  // ---- and back. The corner shader has to do the same sums; they stand beside each. aP: GL_SHORT as it is (or three GL_FLOAT), aN: GL_INT_2_10_10_10_REV, aUV: GL_SHORT, aC and aM: GL_UNSIGNED_BYTE,
  // these four normalised. uAt and uStep belong to the range, so they change with its base.
  static vec3 place(const Range &r, const Spot &s) { return r.at + r.step * vec3{(float)s.x, (float)s.y, (float)s.z}; }  // vec3 p=aP.xyz*uStep+uAt;      exact, for both are whole numbers of steps
  static float pull(const Spot &s) { return s.w * (1 / 32767.f); }                                                      // aP.w*3.05185e-5
  static vec3 way(const Coat &c) {                                                                                      // aN.xyz
    auto q = [&](int s) { return std::max(-1.f, ((int32_t)(c.n << (22 - s)) >> 22) * (1 / 511.f)); };
    return {q(0), q(10), q(20)};
  }
  static vec2 uv(const Coat &c) {  // aUV*(aN.w<0.?1.:aN.w>0.?256.:32.)      a page; what repeats up to 32 times either way; what is longer still
    const float k = (c.n >> 30 == 3 ? 1.f : c.n >> 30 == 1 ? 256.f : 32.f) / 32767.f;
    return {c.uv[0] * k, c.uv[1] * k};
  }
  static vec3 colour(const Coat &c) {  // aC.rgb*aC.rgb
    const vec3 k = vec3{(float)c.c[0], (float)c.c[1], (float)c.c[2]} / 255;
    return k * k;
  }
  static float glow(const Coat &c) { return c.c[3] / 255.f; }  // aC.a
};
static_assert(sizeof(Slim::Spot) == 8 && sizeof(Slim::Coat) == 16, "24 bytes for a corner");

// Makes slim corners. One mesh after the other may be added: the last range stays open, so that neighbours lie in one range and can be drawn with one call.
struct Slimmer {
  static constexpr uint32_t NONE = ~0u;
  static constexpr float METRES = 8;  // to one repeat of any pattern. Line 3 of section 12 bakes the tiles, and then each has a size of its own
  // What a corner owes to its triangle. Where two of them share a corner and this differs, the corner is made twice.
  struct Lie {
    int16_t u, v;             // sixteens of repeats, or whole pages, that are taken away: a pattern looks the same without them
    uint8_t mat, par;         // material and parameter. Today the chip takes them from the last corner of a triangle (flat); here they are among what is blended from corner to corner, so all three have to say the same
    uint8_t picture, turned;  // of a leaf; turned: bit 0 mirrored, from bit 1 on 1 + the quarter of the picture that it shows
    uint64_t all() const {
      uint64_t k;
      return memcpy(&k, this, sizeof k), k;
    }
  };
  struct Own {  // a corner of the open range: its place in steps of the whole world, the corner it was made of, and the one that was made of the same before
    int q[3];
    uint32_t was, next;
    uint64_t lie;
  };
  Slim o;
  std::vector<Own> open;
  std::vector<uint32_t> newest;  // for each corner of the mesh at hand the last one made of it in the open range
  size_t mine = 0;               // from here on the corners of the open range are made of the mesh at hand
  int lo[3], hi[3];              // of the open range, steps
  vec3 step, inv, zero;          // inv: one through step. zero: from where the steps are counted: the middle of a thing in copies, else that of the world
  bool copies = false;           // a thing in many copies: it may take the colour of the piece, and it is one range however large it is

  // ---- what a corner is made of ----
  enum Kind : uint8_t { TILED, GROUND, SIGN, LEAF, OWN };  // uv: metres along the face; none, the place in the world counts, as in FS_SCENE; the page and where on it; a card; numbers with a meaning of their own
  static Kind kindOf(uint8_t mat, uint8_t par) {
    static const std::array<Kind, 256> K = [] {
      std::array<Kind, 256> k = {};
      for (Mat m : {M_ASPHALT, M_PAINT, M_SIDEWALK, M_PAVER, M_GRASS, M_EARTH, M_WATER}) k[m] = GROUND;
      k[M_ROCK] = GROUND;   // line 4 of section 12 lays it from the side it faces
      k[M_RIVER] = GROUND;  // line 10: how deep it is, and how far the next wall
      k[M_SIGN] = SIGN, k[M_LEAF] = LEAF;
      for (Mat m : {M_SCREEN, M_SKIN, M_FUR}) k[m] = OWN;
      k[M_LAND] = OWN;  // how far the road and the track are
      k[M_TREE] = OWN;  // how large it is, with the signs of its corner
      return k;
    }();
    return mat == M_CLOTH && par & 31 ? OWN : K[mat];  // cloth: round and along somebody's body, or something that hangs in the street
  }
  static bool hedge(uint8_t par) { return par > 191; }  // the one picture of leaves that repeats
  static vec2 across(const GVtx &g, Kind k) { return k == GROUND ? vec2{g.p.x, g.p.z} : g.uv; }
  static Lie lie(const GVtx &a, const GVtx &b, const GVtx &c) {
    Lie o{0, 0, c.m[0], c.m[3], 0, 0};
    const Kind k = kindOf(o.mat, o.par);
    if (k == OWN) return o;
    const vec2 p = across(a, k), q = across(b, k), r = across(c, k),
               mid{(std::min(p.x, std::min(q.x, r.x)) + std::max(p.x, std::max(q.x, r.x))) * .5f, (std::min(p.y, std::min(q.y, r.y)) + std::max(p.y, std::max(q.y, r.y))) * .5f};
    if (k == SIGN) {
      o.u = (int16_t)std::max(0.f, floorf(mid.x));
    } else if (k == LEAF && !hedge(o.par)) {  // see leafUV and leafLayer: one picture for each unit, every second one mirrored, and small cards get another one
      o.u = (int16_t)floorf(mid.x), o.v = (int16_t)floorf(mid.y);
      const int par = o.par;
      const vec2 s = q - p, t = r - p;
      const float metres = par > 12 ? 0 : sqrtf(len(cross(b.p - a.p, c.p - a.p)) / std::max(1e-9f, fabsf(s.x * t.y - s.y * t.x)));  // of the card to a unit
      o.picture = (uint8_t)(par > 112 ? 3 : par > 76 ? 5 : par > 54 ? 4 : par > 35 ? 9 : par > 25 ? 8 : par > 12 ? 7 : metres > 1.15f ? 0 : metres > .66f ? 1 : 6);
      o.turned = (uint8_t)((((uint32_t)(uint16_t)o.u * 73856093u ^ (uint32_t)(uint16_t)o.v * 19349663u) * 2654435761u) >> 31);
      if (o.picture == 9) o.turned |= (uint8_t)((1 + std::max(0, std::min(3, (par - 38) / 4))) << 1);
    } else {
      const float k16 = 16 * (k == LEAF ? 1 : METRES);
      o.u = (int16_t)lrintf(mid.x / k16), o.v = (int16_t)lrintf(mid.y / k16), o.picture = k == LEAF ? 2 : 0;
    }
    return o;
  }
  static vec2 uvOf(const GVtx &g, Kind k, const Lie &l) {
    vec2 u = across(g, k);
    switch (k) {
      case OWN:
        return u;
      case SIGN:
        return {u.x - l.u, u.y};
      case LEAF:
        if (!hedge(l.par)) {
          u = {u.x - l.u, u.y - l.v};
          if (l.turned & 1) u.x = 1 - u.x;
          if (const int q = (l.turned >> 1) - 1; q >= 0) u = {(clampf(u.x, .01f, .99f) + (q & 1)) * .5f, (clampf(u.y, .01f, .99f) + (q >> 1)) * .5f};
          return u;
        }
        return {u.x - 16 * l.u, u.y - 16 * l.v};
      default:
        return {u.x * (1 / METRES) - 16 * l.u, u.y * (1 / METRES) - 16 * l.v};
    }
  }
  // The colour as VS_SCENE hands it to the points, and of that the root, for eight bits are too few for the dark ones. Neighbours mostly have the same: the last one is kept.
  uint32_t dyed = 0;
  uint8_t dye[3] = {}, raw = 255;
  void colour(const GVtx &g, uint8_t mat, uint8_t *to) {
    static const std::array<float, 256> LIN = [] {
      std::array<float, 256> t;
      for (int i = 0; i < 256; i++) t[i] = powf(i / 255.f, 2.2f);
      return t;
    }();
    const uint32_t c = g.c[0] | g.c[1] << 8 | g.c[2] << 16;
    const uint8_t land = mat == M_LAND;  // no colour but how much of what lies there. Line 4 makes two tiles and a colour of it
    if (c != dyed || land != raw) {
      dyed = c, raw = land;
      vec3 k{LIN[g.c[0]], LIN[g.c[1]], LIN[g.c[2]]};
      if (const float l = (k.x + k.y + k.z) * .33f; land) k = vec3{(float)g.c[0], (float)g.c[1], (float)g.c[2]} / 255;
      else k *= .94f - .30f * l * sqrtf(l);
      dye[0] = MB::b8(sqrtf(k.x)), dye[1] = MB::b8(sqrtf(k.y)), dye[2] = MB::b8(sqrtf(k.z));
    }
    memcpy(to, dye, 3);
  }
  static bool glows(uint8_t mat, uint8_t par) {  // elsewhere that byte says something else: how a front is put together, which half of a portrait shows, how many centimetres somebody measures round, what hair he has
    return mat != M_FACADE && mat != M_TREE && !(mat == M_CLOTH && par & 31) && !(mat == M_SKIN && par & 128);
  }
  // The four bytes at the end. What they are for stands in section 4 of the design; what is not known yet has a plain value, and the line of section 12 that brings it is named.
  //   picture  the layer of its array: the page of a sign, one of the pictures of leaves, the portrait of a tree. All others: their material, until line 3 has baked the tiles.
  //   kind     what else a program has to know: of a sign bit 0: it has no holes, bit 1: bare metal behind; of a tree from afar who is left out first. All others: the parameter of today, until lines 4, 5 and
  //            9 put the second ground, the seed of the house, or how much it mirrors here.
  //   share    of a thing in copies: 255 if it takes the colour of the piece. What stands still: how much light of the lamps gets there; all of it until line 7. Of a front line 5 makes home or office of it.
  //   shade    how much of the sky it sees; all of it until line 4.
  Slim::Coat coat(const GVtx &g, const Lie &l) {
    const Kind k = kindOf(l.mat, l.par);
    const vec2 u = uvOf(g, k, l);
    const float most = std::max(fabsf(u.x), fabsf(u.y)), to = 32767 / (most <= 1 ? 1.f : most <= 32 ? 32.f : 256.f);
    Slim::Coat o;
    o.n = (g.n & 0x3fffffff) | (most <= 1 ? 3u : most <= 32 ? 0u : 1u) << 30;
    o.uv[0] = (int16_t)lrintf(clampf(u.x * to, -32767, 32767)), o.uv[1] = (int16_t)lrintf(clampf(u.y * to, -32767, 32767));
    colour(g, l.mat, o.c);
    o.c[3] = glows(l.mat, l.par) ? g.m[2] : 0;
    const bool tree = l.mat == M_TREE;
    o.m[0] = k == SIGN ? (uint8_t)l.u : k == LEAF ? l.picture : tree ? l.par : l.mat;
    o.m[1] = k == SIGN ? (uint8_t)((l.par > 127) + (g.m[1] < 174) * 2) : tree ? g.m[1] : l.par;
    o.m[2] = !copies || (g.c[3] < 128 && l.mat != M_FACADE) || l.mat == M_CARPAINT || l.mat == M_LEAF ? 255 : 0;  // as VS_SCENE decides it
    o.m[3] = 255;
    return o;
  }
  static int16_t forward(uint8_t mat) { return mat == M_PAINT || mat == M_SIGN || mat == M_LEAF ? 32767 : 0; }

  // ---- ranges ----
  int corner(const Cooked &c, uint32_t w, const Lie &l, uint64_t key) {  // its number in the open range, -1: there is no room for it
    for (uint32_t k = newest[w]; k != NONE; k = open[k].next)
      if (open[k].lie == key) return (int)k;
    return make(c, w, l, key);
  }
  int make(const Cooked &c, uint32_t w, const Lie &l, uint64_t key) {
    if (open.size() == Slim::MANY) return -1;
    const GVtx &g = c.v[w];
    const vec3 p = (g.p - zero) * inv;
    const int q[3] = {(int)lrintf(p.x), (int)lrintf(p.y), (int)lrintf(p.z)};
    int a[3], b[3];
    for (int k = 0; k < 3; k++) a[k] = std::min(lo[k], q[k]), b[k] = std::max(hi[k], q[k]);
    if (std::max(b[0] - a[0], std::max(b[1] - a[1], b[2] - a[2])) > (copies ? Slim::MANY : Slim::REACH)) return -1;
    memcpy(lo, a, sizeof lo), memcpy(hi, b, sizeof hi);
    open.push_back({{q[0], q[1], q[2]}, w, newest[w], key});
    o.v.push_back(coat(g, l));
    return (int)(newest[w] = (uint32_t)open.size() - 1);
  }
  struct Mark {
    size_t n;
    int lo[3], hi[3];
  };
  Mark mark() const {
    Mark m;
    m.n = open.size(), memcpy(m.lo, lo, sizeof lo), memcpy(m.hi, hi, sizeof hi);
    return m;
  }
  void drop(size_t n) {  // the corners from n on
    for (; open.size() > n; open.pop_back(), o.v.pop_back()) newest[open.back().was] = open.back().next;
  }
  void back(const Mark &m) {  // as if nothing had been made since
    drop(m.n), memcpy(lo, m.lo, sizeof lo), memcpy(hi, m.hi, sizeof hi);
  }
  void fresh() {
    for (int k = 0; k < 3; k++) lo[k] = 1 << 30, hi[k] = -(1 << 30);
  }
  void close() {
    if (open.empty()) return;
    int at[3];
    for (int k = 0; k < 3; k++) at[k] = copies ? 0 : (((lo[k] + hi[k]) >> 1) + 64) & ~127;  // near the middle: REACH leaves room for the half metre by which that may miss it
    o.r.push_back({vec3{(float)at[0], (float)at[1], (float)at[2]} * step + zero, step, (uint32_t)o.p.size(), (uint32_t)open.size()});
    for (const Own &e : open) {
      Lie l;
      memcpy(&l, &e.lie, sizeof l);
      o.p.push_back({(int16_t)(e.q[0] - at[0]), (int16_t)(e.q[1] - at[1]), (int16_t)(e.q[2] - at[2]), forward(l.mat)});
    }
    for (size_t k = mine; k < open.size(); k++) newest[open[k].was] = NONE;
    open.clear(), mine = 0, fresh();
  }
  bool triangle(const Cooked &c, uint32_t t, uint16_t *to) {
    const uint32_t *w = &c.i[t];
    const Lie l = lie(c.v[w[0]], c.v[w[1]], c.v[w[2]]);
    const uint64_t key = l.all();
    const size_t had = open.size();
    for (int k = 0; k < 3; k++) {
      const int n = corner(c, w[k], l, key);
      if (n < 0) return drop(had), false;  // the box may stay a little too large: it is no larger than a range may be
      to[t + k] = (uint16_t)n;
    }
    return true;
  }
  static bool again(const Chunk &q, int l) { return l && q.first[l] == q.first[l - 1] && q.n[l] == q.n[l - 1]; }  // the level before leaves nothing out either: see the end of cook()
  bool whole(const Cooked &c, const Chunk &q, uint16_t *to) {  // all levels of a piece in the open range, or nothing of it
    const Mark m = mark();
    for (int l = 0; l < LODS; l++)
      for (uint32_t t = q.first[l], e = again(q, l) ? t : t + q.n[l]; t < e; t += 3)
        if (!triangle(c, t, to)) return back(m), false;
    return true;
  }
  void add(const Cooked &c, vec3 fine, const vec3 *middle = nullptr) {  // middle: it is a thing in many copies, and this its own middle
    // A triangle that is longer than a range asks for coarser steps, and they hold for the whole mesh, or its parts would no longer meet. All that is known to be so large lies far away: water, ridges, the
    // city beyond the map
    vec3 big = c.hi - c.lo;
    if (std::max(big.x / fine.x, std::max(big.y / fine.y, big.z / fine.z)) >= Slim::REACH && !middle) {
      big = {};
      for (size_t t = 0; t + 2 < c.i.size(); t += 3) {
        const vec3 p = c.v[c.i[t]].p, q = c.v[c.i[t + 1]].p, r = c.v[c.i[t + 2]].p;
        auto side = [](float a, float b, float d) { return std::max(a, std::max(b, d)) - std::min(a, std::min(b, d)); };
        big = {std::max(big.x, side(p.x, q.x, r.x)), std::max(big.y, side(p.y, q.y, r.y)), std::max(big.z, side(p.z, q.z, r.z))};
      }
      for (auto k : {std::make_pair(big.x, &fine.x), std::make_pair(big.y, &fine.y), std::make_pair(big.z, &fine.z)})
        while (k.first / *k.second >= Slim::REACH - 1) *k.second *= 2;
    }
    if (!open.empty() && (len(fine - step) > 0 || middle || copies)) close();
    if (open.empty()) fresh();
    step = fine, inv = {1 / fine.x, 1 / fine.y, 1 / fine.z}, zero = middle ? *middle : vec3{0, 0, 0}, copies = middle, mine = open.size();
    newest.assign(c.v.size(), NONE);
    const uint32_t i0 = (uint32_t)o.i.size();
    if (o.v.empty()) o.v.reserve(c.v.size() + 64), o.p.reserve(c.v.size() + 64), open.reserve(std::min<size_t>(c.v.size() + 64, Slim::MANY));  // hardly any are made twice
    o.i.resize(i0 + c.i.size());
    uint16_t *to = o.i.data() + i0;
    auto piece = [&](const Chunk &q) {
      Slim::Piece p;
      (Chunk &)p = q;
      for (int l = 0; l < LODS; l++) p.first[l] += i0, p.of[l] = (uint16_t)o.r.size();
      return p;
    };
    for (const Chunk &q : c.ch) {
      if (whole(c, q, to) || (close(), whole(c, q, to))) {
        o.ch.push_back(piece(q));
        continue;
      }
      // Too large even for a range of its own: it becomes several pieces, in each level as many as that one needs, all of them seen when the whole one is
      const size_t p0 = o.ch.size();
      for (int l = 0; l < LODS; l++) {
        size_t k = p0;
        auto run = [&](uint32_t a, uint32_t e) {
          if (k == o.ch.size()) {
            o.ch.push_back(piece(q));
            for (uint32_t &n : o.ch.back().n) n = 0;
          }
          o.ch[k].first[l] = i0 + a, o.ch[k].n[l] = e - a, o.ch[k++].of[l] = (uint16_t)o.r.size();
        };
        if (again(q, l)) {
          for (; k < o.ch.size(); k++) o.ch[k].first[l] = o.ch[k].first[l - 1], o.ch[k].n[l] = o.ch[k].n[l - 1], o.ch[k].of[l] = o.ch[k].of[l - 1];
          continue;
        }
        uint32_t a = q.first[l], t = a;
        for (const uint32_t e = a + q.n[l]; t < e; t += 3)
          if (!triangle(c, t, to)) {
            if (t > a) run(a, t);
            a = t, close(), triangle(c, t, to);
          }
        if (t > a) run(a, t);
      }
    }
  }
  Slim done() {
    close();
    return std::move(o);
  }
};
// What stands still. fine: metres to a step; tiles that touch each other need the same, or their borders would no longer meet
static Slim slim(const Cooked &c, float fine = Slim::FINE) {
  Slimmer s;
  s.add(c, {fine, fine, fine});
  return s.done();
}
// A thing of which there are many copies: 65,534 steps from end to end along each axis, whatever its size, counted from its middle.
static Slim slimCopies(const Cooked &c) {
  vec3 lo{1e9f, 1e9f, 1e9f}, hi = -lo;
  for (const GVtx &g : c.v) lo = {std::min(lo.x, g.p.x), std::min(lo.y, g.p.y), std::min(lo.z, g.p.z)}, hi = {std::max(hi.x, g.p.x), std::max(hi.y, g.p.y), std::max(hi.z, g.p.z)};
  const vec3 middle = (lo + hi) * .5f, a = hi - middle, b = middle - lo;  // as it is rounded, for some small things stand far from their own zero
  auto fine = [](float a, float b) { return std::max(1e-6f, std::max(a, b)) / 32767; };  // some are flat
  Slimmer s;
  s.add(c, {fine(a.x, b.x), fine(a.y, b.y), fine(a.z, b.z)}, &middle);
  return s.done();
}
// The crowd: where a corner is, act() reads by its number in folkTex, so every one of them keeps it, and all bodies together have to fit into one range. Its places have the steps of that texture.
static Slim slimCrowd(const std::vector<Cooked> &all) {
  Slim o;
  Slimmer s;
  s.copies = true;
  const float k = 1 / 8192.f;
  for (const Cooked &c : all) {
    const uint32_t v0 = (uint32_t)o.v.size(), i0 = (uint32_t)o.i.size();
    for (const GVtx &g : c.v) {
      o.p.push_back({(int16_t)lrintf(clampf(g.p.x / k, -32767, 32767)), (int16_t)lrintf(clampf(g.p.y / k, -32767, 32767)), (int16_t)lrintf(clampf(g.p.z / k, -32767, 32767)), 0});
      o.v.push_back(s.coat(g, {0, 0, g.m[0], g.m[3], 0, 0}));
    }
    for (uint32_t w : c.i) o.i.push_back((uint16_t)(w + v0));
    for (const Chunk &q : c.ch) {
      Slim::Piece p;
      (Chunk &)p = q;
      for (int l = 0; l < LODS; l++) p.first[l] += i0, p.of[l] = 0;
      o.ch.push_back(p);
    }
  }
  o.r.push_back({{0, 0, 0}, {k, k, k}, 0, (uint32_t)o.v.size()});
  return o;
}
// Whatever brew() makes anew for every picture: 28 bytes, for the place stays in metres. There is no time to look for equal corners, so all keep their order, and a range is a window of numbers that several
// pieces share. o keeps its memory. The pull of paint has no room here; only signs would need it, and they are drawn by themselves. A triangle whose corners name different materials (some 350 a picture, where a
// sleeve ends at a hand) stays as it is: line 12 of section 12 has to keep them apart.
static void slimBodies(const Cooked &c, Slim &o) {
  Slimmer s;
  const size_t nv = c.v.size();
  o.p.clear(), o.r.clear(), o.ch.clear();
  o.loose.resize(nv), o.v.resize(nv), o.i.resize(c.i.size());
  auto far_ = [](float u) { return (int16_t)(u > 256 * Slimmer::METRES ? 16 : u < -256 * Slimmer::METRES ? -16 : 0); };  // 256 repeats are all that uv can tell, and some of them count from the middle of the city
  for (size_t k = 0; k < nv; k++) {
    const GVtx &g = c.v[k];
    Slimmer::Lie l{0, 0, g.m[0], g.m[3], 0, 0};
    if (const auto kind = Slimmer::kindOf(l.mat, l.par); kind == Slimmer::TILED || kind == Slimmer::GROUND) {
      const vec2 u = Slimmer::across(g, kind);
      l.u = far_(u.x), l.v = far_(u.y);
    }
    o.loose[k] = g.p, o.v[k] = s.coat(g, l);
  }
  for (const Chunk &q : c.ch) {
    uint32_t in = Slimmer::NONE, a = q.first[0];  // the range of the piece that is being made, and where it begins
    auto piece = [&](uint32_t end) {
      Slim::Piece p;
      (Chunk &)p = q;
      for (int l = 0; l < LODS; l++) p.first[l] = a, p.n[l] = end - a, p.of[l] = (uint16_t)in;
      o.ch.push_back(p), a = end;
    };
    for (uint32_t t = a, e = a + q.n[0]; t < e; t += 3) {
      uint32_t w[3] = {c.i[t], c.i[t + 1], c.i[t + 2]};
      if (const uint8_t m = c.v[w[2]].m[0]; m == M_SIGN || m == M_LEAF) {  // here the triangle says which page is meant
        const Slimmer::Lie l = Slimmer::lie(c.v[w[0]], c.v[w[1]], c.v[w[2]]);
        for (uint32_t k : w) o.v[k] = s.coat(c.v[k], l);
      }
      uint32_t lo = std::min(w[0], std::min(w[1], w[2])), hi = std::max(w[0], std::max(w[1], w[2]));
      if (hi - lo >= (uint32_t)Slim::MANY) {  // nobody makes such a triangle, but if somebody did, it would get corners of its own
        lo = (uint32_t)o.v.size(), hi = lo + 2;
        for (int j = 0; j < 3; j++) o.loose.push_back(o.loose[w[j]]), o.v.push_back(Slim::Coat(o.v[w[j]])), w[j] = lo + j;
      }
      auto holds = [&](uint32_t k) { return lo >= o.r[k].base && hi < o.r[k].base + Slim::MANY; };
      uint32_t k = in;
      if (k == Slimmer::NONE || !holds(k))
        for (k = 0; k < o.r.size() && !holds(k);) k++;
      if (k == o.r.size()) o.r.push_back({{0, 0, 0}, {1, 1, 1}, hi < (uint32_t)Slim::MANY ? 0 : lo - std::min(lo, 8192u), 0});  // some room below, for the corners of a body do not come in their order
      if (k != in && t > a) piece(t);
      in = k;
      o.r[k].n = std::max(o.r[k].n, hi + 1 - o.r[k].base);
      for (int j = 0; j < 3; j++) o.i[t + j] = (uint16_t)(w[j] - o.r[k].base);
    }
    if (q.n[0]) piece(q.first[0] + q.n[0]);
  }
}
