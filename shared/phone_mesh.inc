// The corner of the phone's renderer: 24 bytes in two streams where the PC gets 32 in one, and indices of 16 bits where it gets 32. What is decided about it stands in
// docs/reports/phone_renderer.md, sections 4 and 13. The triangles, their order and the levels of detail stay as they are, only the corners are numbered anew. Four ways lead here, all but the last on
// whichever thread has cooked the mesh, see press():   slim()        what stands still near by, and the hills from some hundred metres
//                                                      slimCopies()  a thing in many copies
//                                                      loosened()    the city from afar: 28 bytes, for its places stay in metres, and one range however large it is
//                                                      brew()        bodies, 28 bytes, anew for every picture: with slimBody()
//
// A mesh falls into ranges of at most 65,536 corners and REACH steps a side, and a place is stored in steps from the origin of its range. The steps are powers of two of a metre, and places are rounded
// on one grid for the whole world and not from the origin. So one place comes out the same to the last bit from every range and every tile that has it, and no crack can open between them.
struct Slim {
  struct Spot {  // stream 1, 8 bytes: all that the shadow maps read, and the chip when it sorts triangles into its tiles
    int16_t x, y, z;  // steps from the origin of its range
    int16_t w;        // 32767: it is paint and comes forward from the wall it lies on. Of what can be dented: how far the sheet metal folds there, see Slimmer::folded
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
  static constexpr int REACH = 65280, MANY = 65536;    // of a range: steps along a side, that is 255 m where a step is 1/256 m; corners
  static constexpr float FINE = 1 / 256.f;             // metres to a step near by. What each kind of tile takes from afar: World::steps
  std::vector<Spot> p;
  std::vector<vec3> loose;  // in place of p for bodies that are made anew in every picture and for the city from afar: metres
  std::vector<Coat> v;
  std::vector<uint16_t> i;     // each counts from the base of its range, see Chunk::of
  std::vector<uint32_t> wide;  // in place of i where there are no ranges
  std::vector<Range> r;
  std::vector<Chunk> ch;
  std::vector<uint16_t> in;  // of bodies: which range each of them has
  size_t bytes() const { return p.size() * sizeof(Spot) + loose.size() * sizeof(vec3) + v.size() * sizeof(Coat) + i.size() * 2 + wide.size() * 4; }
  void room(const std::vector<const Mesh *> &src);
  void sort(const Mesh &m, const std::vector<uint8_t> &key, uint32_t *at, uint32_t v0);
  static constexpr uint32_t NOWHERE = ~0u;

  // ---- and back. The corner shader has to do the same sums; they stand beside each. aP: GL_SHORT as it is (or three GL_FLOAT), aN: GL_INT_2_10_10_10_REV, aUV: GL_SHORT, aC and aM: GL_UNSIGNED_BYTE,
  // these four normalised. uAt and uStep belong to the range, so they change with its base.
  static vec3 place(const Range &r, const Spot &s) { return r.at + r.step * vec3{(float)s.x, (float)s.y, (float)s.z}; }  // vec3 p=aP.xyz*uStep+uAt;      exact, for both are whole numbers of steps
  static float pull(const Spot &s) { return s.w == 32767; }                                                             // aP.w>32766.5
  static vec3 way(const Coat &c) {                                                                                      // aN.xyz
    auto q = [&](int s) { return std::max(-1.f, ((int32_t)(c.n << (22 - s)) >> 22) * (1 / 511.f)); };
    return {q(0), q(10), q(20)};
  }
  static vec2 uv(const Coat &c) {  // aUV*(aN.w<-.1?1.:aN.w>.6?256.:32.)      a page; what repeats up to 32 times either way; what is longer still. Before OpenGL 4.2 the nought of two bits is a third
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
  bool wide = false;             // the city from afar: one range without an end, see loosened()

  // ---- what a corner is made of ----
  enum Kind : uint8_t { TILED, GROUND, SIGN, LEAF, FRONT, OWN };  // uv: metres along the face; none, the place in the world counts, as in FS_SCENE; the page and where on it; a card; windows and floors; numbers with a meaning of their own
  static Kind kindOf(uint8_t mat, uint8_t par) {
    static const std::array<Kind, 256> K = [] {
      std::array<Kind, 256> k = {};
      for (Mat m : {M_ASPHALT, M_PAINT, M_SIDEWALK, M_PAVER, M_GRASS, M_EARTH, M_WATER}) k[m] = GROUND;
      k[M_ROCK] = GROUND;   // line 4 of section 12 lays it from the side it faces
      k[M_RIVER] = GROUND;  // line 10: how deep it is, and how far the next wall
      k[M_SIGN] = SIGN, k[M_LEAF] = LEAF, k[M_FACADE] = k[M_CURTAIN] = k[M_WINDOW] = FRONT;
      for (Mat m : {M_SCREEN, M_SKIN, M_FUR}) k[m] = OWN;
      k[M_LAND] = OWN;  // how far the road and the track are
      k[M_TREE] = OWN;  // see tree()
      return k;
    }();
    return mat == M_CLOTH && par & 31 ? OWN : K[mat];  // cloth: round and along somebody's body, or something that hangs in the street
  }
  static bool hedge(uint8_t par) { return par > 191; }  // the one picture of leaves that repeats
  static vec2 across(const GVtx &g, Kind k) { return k == GROUND ? vec2{g.p.x, g.p.z} : g.uv; }
  static constexpr float HOUSE = 128;                       // metres of uv after which the next house of a row begins, see FS_SCENE
  static vec2 bay(uint8_t mat, uint8_t wide) {  // metres from one window to the next, along and up, as FS_SCENE has them
    return mat == M_FACADE ? vec2{wide == 255 ? 3.2f : 1 + wide * .016f, 3.4f} : mat == M_CURTAIN ? vec2{1.6f, 3.9f} : vec2{3.1f, 3.3f};
  }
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
    } else if (k == FRONT) {  // whole houses, and sixteen floors each
      o.picture = c.c[3];
      const vec2 P = bay(o.mat, o.picture);
      o.u = (int16_t)floorf(mid.x / (o.mat == M_WINDOW ? 16 * P.x : HOUSE)), o.v = (int16_t)lrintf(mid.y / (16 * P.y));
    } else {
      const float k16 = 16 * (k == LEAF ? 1 : METRES);
      o.u = (int16_t)lrintf(mid.x / k16), o.v = (int16_t)lrintf(mid.y / k16), o.picture = k == LEAF ? 2 : 0;
    }
    return o;
  }
  // What can be dented (CarArt::init says when it sends that) has two more things to tell. uv of its lacquer: where on the body it is, for the marks that a blow leaves, along it and at a slant up its flanks and across its
  // roof, 8 and 5.6 metres to one, so that a whole bus stays below that. And how far a corner rises or sinks when the sheet is squeezed there to nothing, for sheet metal does not shrink, it folds: from -32766 to 32766 for
  // RISE either way. The pattern is that of folds() and crease() in VS_SCENE for a blow from the front; there it is worked out in every picture anew, a hundred and sixty steps for each corner. p: on the undented body
  static inline bool soft = false;
  static constexpr float RISE = .125f;
  static vec2 beaten(vec3 p) { return {p.x * (1 / 8.f), (p.z * .9f + p.y * 1.15f) * (1 / 5.6f)}; }
  static float folds(float x, float s, float w) {  // s: as in beaten(). w: they do not run straight
    auto fold = [](float x) { return x = fabsf(x - floorf(x) - .5f) * 2, x * x * 1.7f + x * .3f - 1; };
    const float u = .5f + .5f * sinf(x * 2.3f - s * 3.7f + w * 3), v = 1 - .75f * u;
    return (.085f * fold(x * 1.7f + s * .95f + w) * (.35f + .65f * u) + .075f * fold(x * 2.1f - s * 1.4f - w * .8f + .3f) * v + .022f * fold(x * 4.3f + s * 2.7f + w * 2 + .1f) * (1 - fabsf(u * 2 - 1) * .6f)) * .55f;
  }
  static float folds(float x, float s) { return folds(x, s, sinf(s * 1.7f + x * 2.9f) * .30f + sinf(x * 4.7f - s * 3.1f + 1) * .17f); }
  static int16_t folded(vec3 p) { return (int16_t)lrintf(clampf(folds(p.x, p.z * .9f + p.y * 1.15f) / RISE, -1, 1) * 32766); }
  static vec2 uvOf(const GVtx &g, Kind k, const Lie &l) {
    vec2 u = across(g, k);
    switch (k) {
      case OWN:
        return u;
      case SIGN:
        return {u.x - l.u, u.y};
      case TILED:
        if (soft && l.mat == M_CARPAINT) return beaten(g.p);
        return {u.x * (1 / METRES) - 16 * l.u, u.y * (1 / METRES) - 16 * l.v};
      case FRONT: {
        const vec2 P = bay(l.mat, l.picture);
        return {l.mat == M_WINDOW ? u.x / P.x - 16 * l.u : (u.x - HOUSE * l.u) / P.x, u.y / P.y - 16 * l.v};
      }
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
  // Shop windows and boards are white today, for FS_SCENE paints what is to be seen in them and asks no corner. Until lines 5 and 7 of section 12 do that here, they need a colour and a light of their own (its root;
  // own light): a shop is a dim room by day and a lit one at night, and a board has a colour for each of its channels.
  static const uint8_t *standIn(uint8_t mat, uint8_t par) {
    static const uint8_t SHOP[4] = {73, 65, 57, 47};
    static const std::array<std::array<uint8_t, 4>, 16> BOARD = [] {
      std::array<std::array<uint8_t, 4>, 16> t;
      for (int i = 0; i < 16; i++)
        for (int k = 0; k < 4; k++) t[i][k] = k == 3 ? 40 : MB::b8(sqrtf(.12f + .06f * cosf(i * 2.4f + k * 2.1f)));
      return t;
    }();
    return mat == M_SHOPWIN ? SHOP : mat == M_SCREEN ? BOARD[(par + 8) >> 4 & 15].data() : nullptr;
  }
  // What the pattern of a material leaves of the colour of its corners, in the mean: how bright it still is, and how much of its hue. FS_SCENE lays that pattern over it for every point; nobody does so here yet, and
  // without these numbers streets would be too dark and lawns too green. Measured with "lab tones" and tools/dev/tones.py. The tiles of line 3 are to have a mean that changes nothing, so these stay.
  struct Tone {
    float times, hue;
  };
  static Tone toneOf(uint8_t mat) {
    static const std::array<Tone, 256> T = [] {
      std::array<Tone, 256> t;
      t.fill({1, 1});
      t[M_BRICK] = {1.08f, .64f}, t[M_ASPHALT] = {1.31f, 1}, t[M_SIDEWALK] = {.75f, .95f}, t[M_METAL] = {.91f, .82f}, t[M_WOOD] = {.88f, .96f}, t[M_PLY] = {.85f, .80f}, t[M_CLOTH] = {1.04f, .79f};
      t[M_STONE] = {.84f, 1}, t[M_PAVER] = {.76f, 1}, t[M_CARPAINT] = {.85f, .56f}, t[M_PAINT] = {.81f, 1}, t[M_ROOF] = {.74f, .87f}, t[M_CORRUGATE] = {.71f, .85f}, t[M_GRASS] = {.76f, .75f}, t[M_ROCK] = {.85f, .73f};
      t[M_WATER] = {1.05f, .50f}, t[M_RIVER] = {.95f, .45f};  // from straight above .44 and .40; but mostly one looks along it, and then it has the brightness of the sky. Until line 10 lets it mirror that
      t[M_LENS] = {.91f, 1}, t[M_HULL] = {1, .87f}, t[M_EARTH] = {.77f, .82f}, t[M_FACADE] = {.95f, .80f};
      t[M_SKIN] = {.92f, .70f}, t[M_FUR] = {.85f, .80f}, t[M_GRIP] = {.80f, 1}, t[M_SIGN] = {.90f, 1}, t[M_LEAF] = {1, .86f};  // these as they stand in FS_SCENE
      return t;
    }();
    return T[mat];
  }
  static vec3 toned(vec3 k, Tone t) {
    const float l = dot(k, vec3{.25f, .66f, .09f});
    return (vec3{l, l, l} + (k - vec3{l, l, l}) * t.hue) * t.times;
  }
  static vec3 dyed(vec3 tint) {  // what becomes of the colour that a piece brings along: lacquer and leaves both lose some of their hue in FS_SCENE, and what is bright is darkened as VS_SCENE does it, here beside white, for the corner has been darkened by itself
    const vec3 t = toned(vec3{powf(tint.x, 2.2f), powf(tint.y, 2.2f), powf(tint.z, 2.2f)}, {1, .75f});
    const float l = (t.x + t.y + t.z) * .33f;
    return t * ((.94f - .30f * l * sqrtf(l)) / (.94f - .30f * .985f));
  }
  // Trees from afar, by kind (Growth), for one of ten metres, as Flora::sit has photographed them: half the width and half the height of the picture and how high its middle lies; what its light is multiplied by to be the
  // colour of the leaves near by; how much brighter than the plant they are (0: dead wood, which has a colour of its own).
  struct Sitter {
    vec3 size, dye;
    float pale;
  };
  static inline Sitter sitter[8] = {};
  static vec3 spot(const GVtx &g) { return g.m[0] == M_TREE ? g.p - vec3{g.uv.x * 5, g.uv.y * 10, 0} : g.p; }  // where a corner lies: all four of such a card at the foot of its tree, see VS_TREE
  // The corner of such a card, as VS_TREE reads it. today: aUV how large the tree is, with the signs of the corner; the way it faces: whether it is mirrored; par: kind, shape, turned by a quarter
  static void tree(const GVtx &g, uint8_t par, Slim::Coat &o) {
    const Sitter &t = sitter[par >> 2 & 7];
    const int cell = par >> 1;  // of the picture from right above
    root(t.pale > 0 ? dyed(vec3{g.c[0] / 255.f, g.c[1] / 255.f, g.c[2] / 255.f} * t.pale) * t.dye : t.dye, o.c);
    o.c[3] = g.m[1];
    o.m[0] = MB::b8(1.4f / t.size.x), o.m[1] = (uint8_t)((cell & 3) * 8), o.m[2] = (uint8_t)((cell >> 2) * 8), o.m[3] = par & 1 ? 255 : 0;
  }
  static void treeAt(const GVtx &g, uint8_t par, Slim::Coat &o) {  // and what differs from corner to corner
    const Sitter &t = sitter[par >> 2 & 7];
    const float s = fabsf(g.uv.x), side = g.uv.x > 0 ? 1.f : -1.f, turn = (int32_t)(g.n << 22) < 0 ? -1.f : 1.f;
    auto ten = [](float f) { return (uint32_t)((int)(clampf(f, -1, 1) * 511 + 512.5f) - 512) & 1023; };
    const vec2 u{side * t.size.x * s, (g.uv.y > 0 ? 1.f : -1.f) * t.size.y * s};
    auto whole = [](float f) { return (int16_t)((int)(clampf(f * (32767 / 32.f), -32767, 32767) + 32768.5f) - 32768); };
    o.n = ten(t.size.z * s / 32) | ten(((par & 3) + .5f + side * turn * .49f) * .25f) << 10 | ten((par >> 2) / 8.f) << 20, o.uv[0] = whole(u.x), o.uv[1] = whole(u.y);
  }
  // What lies on the ground of the hills. Its corner holds no colour but how many leaves lie there, how much of it is bare rock, how much is mud, and how bright it is; uv: metres to the edge of the asphalt and of the
  // track. par, from half on: it is the wood as one sees it from above, and then the first two say which colours its trees have and how many of them are firs. Each has the mean colour of what FS_SCENE paints there; line
  // 4 makes two tiles of it.
  static vec3 land(const GVtx &g, uint8_t par) {
    const float a = g.c[0] / 255.f, b = g.c[1] / 255.f, bright = g.m[1] / 255.f;
    if (par > 127) {
      static const vec3 K[] = {{.375f, .070f, .019f}, {.458f, .120f, .021f}, {.463f, .200f, .025f}, {.452f, .226f, .028f}, {.263f, .086f, .023f}, {.257f, .180f, .033f}, {.375f, .070f, .019f}, {.458f, .120f, .021f}};
      const int i = (int)(a * 3.99f + .4f);
      return toned(lerp((K[i] + K[i + 1] + K[i + 2]) / 3, {.075f, .120f, .055f}, b), {.40f + .20f * bright, .85f});
    }
    vec3 c = lerp(vec3{.134f, .115f, .048f}, vec3{.095f, .056f, .021f}, smooth(.30f, .62f, a)) * (.70f + .55f * bright);
    c = lerp(c, vec3{.130f, .124f, .111f} * (.8f + .4f * bright), smooth(.36f, .60f, b));
    c = lerp(c, {.165f, .145f, .118f}, smooth(1.75f, .95f, g.uv.x));
    c = lerp(c, {.128f, .098f, .066f}, smooth(.30f, -.25f, g.uv.y));
    return lerp(c, {.052f, .037f, .024f}, g.c[2] / 255.f * smooth(.30f, -.6f, g.uv.y));
  }
  static void root(vec3 k, uint8_t *to) { to[0] = MB::b8(sqrtf(k.x)), to[1] = MB::b8(sqrtf(k.y)), to[2] = MB::b8(sqrtf(k.z)); }
  // The colour as VS_SCENE hands it to the points, linear and the bright ones darkened, and of that the root, for eight bits are too few for the dark ones.
  static void colour(const GVtx &g, uint8_t mat, uint8_t *to) {
    static const std::array<float, 256> LIN = [] {
      std::array<float, 256> t;
      for (int i = 0; i < 256; i++) t[i] = powf(i / 255.f, 2.2f);
      return t;
    }();
    const vec3 k{LIN[g.c[0]], LIN[g.c[1]], LIN[g.c[2]]};
    const float l = (k.x + k.y + k.z) * .33f;
    root(toned(k * (.94f - .30f * l * sqrtf(l)), toneOf(mat)), to);
  }
  // A wall with windows: how large they are, in shares of a bay and of a floor; whether people live there or work, or whether all of it is glass; a number for the house. What FS_SCENE works out for every point from its
  // table of styles is the same all over a wall. Line 5 puts a tile in the place of that.
  static void front(const GVtx &g, const Lie &l, Slim::Coat &o) {
    static const vec3 STYLE[] = {{.62f, .90f, 2.75f}, {.74f, .85f, 2.85f}, {1.34f, .95f, 2.45f}, {.72f, .72f, 2.92f}, {1.34f, .62f, 3.04f}, {1.46f, .98f, 3.18f}, {1.30f, .72f, 3.02f}, {.70f, .90f, 2.80f}},  // half the width, sill, head
                      GLASS[] = {{.10f, .22f, .22f}, {.20f, .13f, .07f}, {.22f, .24f, .25f}, {.035f, .038f, .045f}, {.07f, .20f, .13f}, {.09f, .17f, .30f}};
    const vec2 P = bay(l.mat, l.picture);
    float wide = .35f, high = .36f;  // the glass alone, whose frame is modelled: it ends before these do
    o.m[2] = 0;
    if (l.mat == M_FACADE) {
      const int s = std::min(7, (l.par + 1) >> 5);
      const vec3 w = (s == 0 || s == 7) && P.x < 2.65f ? vec3{.56f, .85f, 2.70f} : STYLE[s];
      wide = w.x * (s == 0 || s == 7 ? 1 : std::min(P.x / 3.2f, 1.2f)) / P.x, high = (w.z - w.y) * .5f / P.y, o.m[2] = s > 2 && s < 6 ? 128 : 0;
    } else if (l.mat == M_CURTAIN)
      wide = .47f, high = .37f, o.m[2] = 255, root(GLASS[std::min(5, (l.par * 8 + 127) / 255)] * .55f, o.c);
    if (l.mat != M_WINDOW && abs((int32_t)(g.n << 12) >> 22) > 357) wide = -.5f, root({.183f, .170f, .153f}, o.c);  // looks up or down: the flat top of a box whose walls are one of these
    o.m[0] = MB::b8((wide + .5f) / 1.5f), o.m[1] = MB::b8(high), o.c[3] = (uint8_t)(l.par * 37 + l.u * 101 + l.picture * 7);
  }
  // How much it shines by itself. Of some that byte says something else today: which half of a portrait shows, how many centimetres somebody measures round, what hair he has.
  static uint8_t own(const GVtx &g, uint8_t mat, uint8_t par) {
    if (mat == M_LAND || (mat == M_CLOTH && par & 31) || (mat == M_SKIN && par & 128)) return 0;
    return mat == M_GLOW ? (uint8_t)std::min(255, g.m[2] + 18) : g.m[2];                           // lamps and neon burn even where their byte is nought: with 1.5 in FS_SCENE
  }
  // The four bytes at the end. What they are for stands in section 4 of the design; what is not known yet has a plain value, and the line of section 12 that brings it is named.
  //   picture  the layer of its array: the page of a sign, one of the pictures of leaves. Of walls with windows see front(), of trees from afar tree(). All others: their material, until line 3 has baked the tiles.
  //   kind     what else a program has to know: of a sign bit 0: it has no holes, bit 1: bare metal behind. All others: the parameter of today, until lines 4, 5 and 9 put the second ground, the seed of the house,
  //            or how much it mirrors here.
  //   share    of a thing in copies: 255 if it takes the colour of the piece. What stands still: how much light of the lamps gets there; all of it until line 7. Of a front line 5 makes home or office of it.
  //   shade    how much of the sky it sees; all of it until line 4.
  // Returns whether the next corner of the same paint would get the same.
  bool dress(const GVtx &g, const Lie &l, Kind k, Slim::Coat &o) const {
    if (l.mat == M_TREE) return tree(g, l.par, o), true;
    const bool piece = copies && ((g.c[3] < 128 && l.mat != M_FACADE) || l.mat == M_CARPAINT || l.mat == M_LEAF);  // it takes that colour, as VS_SCENE decides it
    static const uint8_t GLASS[4] = {60, 68, 78, 0};  // the few windows that things in copies have: no program for fronts draws those, so they are dark glass
    if (const uint8_t *s = k == FRONT && copies ? GLASS : standIn(l.mat, l.par)) memcpy(o.c, s, 4);
    else {
      if (l.mat == M_LAND) root(land(g, l.par), o.c);
      else colour(g, l.mat, o.c);
      o.c[3] = own(g, l.mat, l.par);
    }
    o.m[0] = k == SIGN ? (uint8_t)l.u : k == LEAF ? l.picture : l.mat;
    o.m[1] = k == SIGN ? (uint8_t)((l.par > 127) + (g.m[1] < 174) * 2) : l.par;
    o.m[2] = !copies || piece ? 255 : 0;
    o.m[3] = 255;
    if (k == FRONT && !copies) front(g, l, o);
    return (k != FRONT || copies) && l.mat != M_LAND;  // those two ask for the place too
  }
  static void lay(uint32_t n, vec2 u, Slim::Coat &o) {  // and the way it faces, and uv
    const float most = std::max(fabsf(u.x), fabsf(u.y)), to = most <= 1 ? 32767.f : most <= 32 ? 32767 / 32.f : 32767 / 256.f;
    auto whole = [&](float f) { return (int16_t)((int)(clampf(f * to, -32767, 32767) + 32768.5f) - 32768); };
    o.n = (n & 0x3fffffff) | (most <= 1 ? 3u : most <= 32 ? 0u : 1u) << 30, o.uv[0] = whole(u.x), o.uv[1] = whole(u.y);
  }
  // The corner itself. Neighbours mostly have the same paint, and that is most of the work: it is kept until it changes.
  uint64_t paint = 0, owed = 0;  // of the one before: colour, light and material; what it owed to its triangle
  bool same = false;
  Kind kind = OWN;
  Slim::Coat worn;
  Slim::Coat coat(const GVtx &g, const Lie &l) {
    uint64_t p;
    memcpy(&p, g.c, sizeof p);
    if (const uint64_t w = l.all(); p != paint || w != owed || !same) paint = p, owed = w, kind = kindOf(l.mat, l.par), same = dress(g, l, kind, worn);
    l.mat == M_TREE ? treeAt(g, l.par, worn) : lay(g.n, uvOf(g, kind, l), worn);
    return worn;
  }
  static int16_t forward(uint8_t mat) { return mat == M_PAINT || mat == M_SIGN || mat == M_LEAF ? 32767 : 0; }

  // ---- ranges ----
  int corner(const Cooked &c, uint32_t w, const Lie &l, uint64_t key) {  // its number in the open range, -1: there is no room for it
    for (uint32_t k = newest[w]; k != NONE; k = open[k].next)
      if (open[k].lie == key) return (int)k;
    return make(c, w, l, key);
  }
  int make(const Cooked &c, uint32_t w, const Lie &l, uint64_t key) {
    if (open.size() == Slim::MANY && !wide) return -1;
    const GVtx &g = c.v[w];
    const vec3 p = (spot(g) - zero) * inv;
    const int q[3] = {(int)lrintf(p.x), (int)lrintf(p.y), (int)lrintf(p.z)};
    int a[3], b[3];
    for (int k = 0; k < 3; k++) a[k] = std::min(lo[k], q[k]), b[k] = std::max(hi[k], q[k]);
    if (std::max(b[0] - a[0], std::max(b[1] - a[1], b[2] - a[2])) > (copies ? Slim::MANY : Slim::REACH) && !wide) return -1;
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
      const int16_t w = copies && soft && l.mat != M_PAINT ? folded(vec3{(float)e.q[0], (float)e.q[1], (float)e.q[2]} * step + zero) : forward(l.mat);
      o.p.push_back({(int16_t)(e.q[0] - at[0]), (int16_t)(e.q[1] - at[1]), (int16_t)(e.q[2] - at[2]), w});
    }
    for (size_t k = mine; k < open.size(); k++) newest[open[k].was] = NONE;
    open.clear(), mine = 0, fresh();
  }
  template <class I>
  bool triangle(const Cooked &c, uint32_t t, I *to) {
    const uint32_t *w = &c.i[t];
    const Lie l = lie(c.v[w[0]], c.v[w[1]], c.v[w[2]]);
    const uint64_t key = l.all();
    const size_t had = open.size();
    for (int k = 0; k < 3; k++) {
      const int n = corner(c, w[k], l, key);
      if (n < 0) return drop(had), false;  // the box may stay a little too large: it is no larger than a range may be
      to[t + k] = (I)n;
    }
    return true;
  }
  static bool again(const Chunk &q, int l) { return l && q.first[l] == q.first[l - 1] && q.n[l] == q.n[l - 1]; }  // the level before leaves nothing out either: see the end of cook()
  template <class I>
  bool whole(const Cooked &c, const Chunk &q, I *to) {  // all levels of a piece in the open range, or nothing of it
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
    step = fine, inv = {1 / fine.x, 1 / fine.y, 1 / fine.z}, zero = middle ? *middle : vec3{0, 0, 0}, copies = middle, same = false, mine = open.size();
    newest.assign(c.v.size(), NONE);
    const uint32_t i0 = (uint32_t)o.i.size();
    if (o.v.empty()) o.v.reserve(c.v.size() + 64), o.p.reserve(c.v.size() + 64), open.reserve(std::min<size_t>(c.v.size() + 64, Slim::MANY));  // hardly any are made twice
    o.i.resize(i0 + c.i.size());
    uint16_t *to = o.i.data() + i0;
    auto piece = [&](const Chunk &q) {
      Chunk p = q;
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
// What stands still. fine: metres to a step along each axis; tiles that touch each other need the same, or their borders would no longer meet
static Slim slim(const Cooked &c, vec3 fine = {Slim::FINE, Slim::FINE, Slim::FINE}) {
  Slimmer s;
  s.add(c, fine);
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
      o.ch.push_back(q);
      for (uint32_t &f : o.ch.back().first) f += i0;
    }
  }
  o.r.push_back({{0, 0, 0}, {k, k, k}, 0, (uint32_t)o.v.size()});
  return o;
}
// The city from afar, all of which GpuMesh::share() puts into one set of buffers: places in metres and indices of 32 bits, so that neighbours become one call wherever they lie. The places are rounded all the
// same, as slim() would do it with these steps, or hairlines would open where such a tile lies beside one near by. How far paint comes forward has no room here; the programs know it from the material.
static Slim loosened(const Cooked &c, vec3 fine) {
  Slimmer s;
  s.wide = true, s.fresh();
  s.step = fine, s.inv = {1 / fine.x, 1 / fine.y, 1 / fine.z}, s.zero = {0, 0, 0};
  s.newest.assign(c.v.size(), Slimmer::NONE);
  s.o.v.reserve(c.v.size() + 64), s.open.reserve(c.v.size() + 64);
  s.o.wide.resize(c.i.size()), s.o.ch = c.ch;
  for (const Chunk &q : c.ch) s.whole(c, q, s.o.wide.data());
  s.o.loose.reserve(s.open.size());
  for (const Slimmer::Own &e : s.open) s.o.loose.push_back(vec3{(float)e.q[0], (float)e.q[1], (float)e.q[2]} * fine);
  return std::move(s.o);
}
// Takes the old corners away from a mesh that has been cooked and puts the phone's in their place; make: one of the functions above. What the phone's picture does not draw yet is left out, so that nothing of it is
// kept or sent.
template <class F>
static void press(Cooked &c, F make) {
  if (std::any_of(c.ch.begin(), c.ch.end(), [](const Chunk &q) { return !drawn(q.fam); })) {
    std::vector<Chunk> was;
    std::vector<uint32_t> i;
    for (const Chunk &q : c.ch)
      if (drawn(q.fam)) was.push_back(q);
    c.ch = was;
    for (int l = 0; l < LODS; l++)  // in the same order, or neighbours would no longer join into one call
      for (size_t k = 0; k < was.size(); k++) {
        const Chunk &q = was[k];
        const bool again = Slimmer::again(q, l);
        c.ch[k].first[l] = again ? c.ch[k].first[l - 1] : (uint32_t)i.size();
        if (!again) i.insert(i.end(), c.i.begin() + q.first[l], c.i.begin() + q.first[l] + q.n[l]);
      }
    c.i.swap(i);
  }
  c.slim = std::make_shared<Slim>(make(c));
  c.ch.swap(c.slim->ch), c.slim->ch.clear(), c.slim->ch.shrink_to_fit();
  c.v = {}, c.i = {};
}
size_t Cooked::bytes() const { return slim ? slim->bytes() : v.size() * sizeof(GVtx) + i.size() * 4; }

// ---- bodies: made anew for every picture by brew(), which sorts their triangles ----
// Room for the corners of all of them, as they come: there is no time to look for equal ones. So a range is a window of numbers that several bodies share, and small indices do. in: the range of each.
void Slim::room(const std::vector<const Mesh *> &src) {
  size_t n = 0;
  bool small = true;
  r.clear(), in.clear();
  for (const Mesh *m : src) {
    const size_t k = m->v.size();
    small &= k <= (size_t)MANY;
    if (r.empty() || n + k - r.back().base > (size_t)MANY) r.push_back({{0, 0, 0}, {1, 1, 1}, (uint32_t)n, 0});
    r.back().n = (uint32_t)(n + k - r.back().base), in.push_back((uint16_t)(r.size() - 1)), n += k;
  }
  loose.resize(n), v.resize(n);
  if (!small) r.clear(), std::fill(in.begin(), in.end(), (uint16_t)0);  // a single one of more than 65,536 corners: large indices this once
}
// The indices of one body, whose first corner has the number v0 in its range, each triangle to where those with its key go: see brew(). at: by key, moves on; NOWHERE: that kind is not drawn
void Slim::sort(const Mesh &m, const std::vector<uint8_t> &key, uint32_t *at, uint32_t v0) {
  auto deal = [&](auto *to) {
    typedef std::remove_reference_t<decltype(*to)> I;
    const uint32_t *w = m.i.data();
    for (const uint8_t q : key) {
      if (const uint32_t k = at[q]; k != NOWHERE) to[k] = (I)(w[0] + v0), to[k + 1] = (I)(w[1] + v0), to[k + 2] = (I)(w[2] + v0), at[q] = k + 3;
      w += 3;
    }
  };
  wide.empty() ? deal(i.data()) : deal(wide.data());
}
// The corners of one body, and the box round it. A triangle whose corners name different materials (some 350 a picture, where a sleeve ends at a hand) stays as it is: line 12 of section 12 has to keep them apart.
static void slimBody(const Mesh &m, vec3 *at, Slim::Coat *to, vec3 &lo, vec3 &hi) {
  static thread_local Slimmer s;
  const Vtx *v = m.v.data();
  const size_t n = m.v.size();
  vec3 a{1e9f, 1e9f, 1e9f}, b = -a;
  for (size_t k = 0; k < n; k++) {
    const vec3 p = at[k] = v[k].p;
    a = {std::min(a.x, p.x), std::min(a.y, p.y), std::min(a.z, p.z)}, b = {std::max(b.x, p.x), std::max(b.y, p.y), std::max(b.z, p.z)};
  }
  lo = a, hi = b;
  static_assert(offsetof(Vtx, m) == offsetof(Vtx, c) + 4, "colour, light and material are compared as one");
  bool cards = false;
  for (size_t k = 0, e; k < n; k = e) {  // corners of the same paint follow each other, mostly a whole limb: what becomes of it is worked out once, for this runs thirty thousand times in every picture of a full street
    for (e = k + 1; e < n && !memcmp(v[e].c, v[k].c, 8);) e++;
    const GVtx g = packed(v[k]);
    const Slimmer::Lie l{0, 0, g.m[0], g.m[3], 0, 0};
    const Slimmer::Kind kind = Slimmer::kindOf(l.mat, l.par);
    const bool card = kind == Slimmer::SIGN || kind == Slimmer::LEAF, tiled = kind == Slimmer::TILED, ground = kind == Slimmer::GROUND;
    Slim::Coat o;
    cards |= card;
    if (!s.dress(g, l, kind, o) || card) {
      for (size_t j = k; j < e; j++) to[j] = s.coat(packed(v[j]), l);
      continue;
    }
    auto near_ = [](float u) { return u *= 1 / Slimmer::METRES, u > 256 ? u - 256 : u < -256 ? u + 256 : u; };  // 256 repeats are all that uv can tell, and some of them count from the middle of the city
    for (size_t j = k; j < e; j++) {
      const vec2 u = ground ? vec2{v[j].p.x, v[j].p.z} : v[j].uv;
      Slimmer::lay(packed(v[j]).n, tiled || ground ? vec2{near_(u.x), near_(u.y)} : u, o), to[j] = o;
    }
  }
  for (size_t t = 0; cards && t + 2 < m.i.size(); t += 3) {
    const uint32_t *w = &m.i[t];
    if (const uint8_t q = m.v[w[2]].m[0]; q != M_SIGN && q != M_LEAF) continue;
    const GVtx g[3] = {packed(m.v[w[0]]), packed(m.v[w[1]]), packed(m.v[w[2]])};  // here the triangle says which page is meant
    const Slimmer::Lie l = Slimmer::lie(g[0], g[1], g[2]);
    for (int j = 0; j < 3; j++) to[w[j]] = s.coat(g[j], l);
  }
}
