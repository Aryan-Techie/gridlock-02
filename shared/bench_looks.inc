// The same city in the short shaders that a renderer made for phones could have. Included by bench.inc. A look is put together from pieces, so that the real chip can tell what each of them
// costs. How it looks is not the point, only that it does what such a renderer would have to do: its patterns are of the right size, number and format and nothing more, its walls have no windows.
// When phones have a renderer of their own, this can go.
//
// The pieces, words with + between them:
//   tex                         the colours of the corners times a pattern from a packed texture (ASTC with 6x6 points to a block). etc, rgba: from one in ETC2, from one that is not packed.
//                               What is cut out by its picture (leaves, signs, trees far off) reads that picture instead
//   bi                          the pattern comes from the nearest of its smaller copies, not from between two of them
//   slant                       it is read up to four times where a surface lies slanted
//   tex2                        and a second one that bends the light, as joints and grain do
//   sun                         light from all round and the sun, with one look at the shadow maps. sun0: without that look and without the maps. sun4: with four
//   above                       one look at a map that shows the light of all street lamps from above
//   lamps2, lamps4, lamps8      so many lamps one by one, the nearest ones. lampsgrid: all, found as the game finds them
//   gloss                       a mirror image of the surroundings from a small picture, and a highlight, the more the smoother something is
//   haze, tone                  the haze. The colours as they go to the screen: the last pass only copies them
//   full                        32 bits for every number, not 16
//   corner                      light and haze from the corners of the triangles; every point only reads its pattern and the shadow
//   still                       what is neither dented nor blown about by the wind gets a short program for its corners, in the shadow maps too. The one of the game holds dents, crowds and
//                               wind for everybody. Leaves, signs and fences stay with it. The picture is the same
//   one                         one sample a point, not four that stay in the tile
//   post, wide                  a pass of its own makes the colours for the screen, from 32 or from 64 bits a point (instead of tone)
//   first                       the depth of the walls goes first
//   pairs, fours                two points or two by two get one colour, while edges stay as sharp as they are
//   x2, x4                      only details that are so many times as large as usual
//   to500, to150                nothing that stands farther away than so many metres
//   nosky, nomaps, noleaves     without the sky; the shadow maps are not drawn anew; without leaves, signs and fences. "nothing": without anything in the main pass
//   flat                        and nothing else of all this: the colours of the corners under one light, the least there can be
//   simple, rich                short for SIMPLE and RICH in bench.inc

// The street lamps, as the renderer hands them over for every picture: from there come the nearest ones, which take the place of the puddles in the Frame block (a look draws none), and a map of
// the light that all of them throw on the ground. It is painted anew when he has gone so far that it would end in sight.
static struct Lamps {
  static const int N = 256;                  // points and metres along a side of the map
  static constexpr float SIDE = 384;
  PFNGLTEXSUBIMAGE2DPROC part = nullptr;
  PFNGLBUFFERDATAPROC data = nullptr;
  std::vector<vec4> all;  // three to a lamp, see Renderer::gridLights
  GLuint map = 0;
  int on = 0;  // the unit the shaders read it from
  vec3 at{1e9f, 0, 0};
  size_t shown = 0;
  void paint() {
    std::vector<vec3> px((size_t)N * N);
    const float step = SIDE / N, x0 = at.x - SIDE / 2, z0 = at.z - SIDE / 2;
    for (size_t i = 0; i < all.size(); i += 3) {
      const vec4 A = all[i], B = all[i + 1], D = all[i + 2];
      if (D.w > .5f || A.w <= 0) continue;  // a headlight is somewhere else in the next picture
      const float r = 1 / sqrtf(A.w), h = std::max(.5f, A.y - at.y);
      for (int y = std::max(1, (int)((A.z - r - z0) / step)); y <= std::min(N - 2, (int)((A.z + r - z0) / step)); y++)  // the rim stays dark
        for (int x = std::max(1, (int)((A.x - r - x0) / step)); x <= std::min(N - 2, (int)((A.x + r - x0) / step)); x++) {
          const float dx = x0 + (x + .5f) * step - A.x, dz = z0 + (y + .5f) * step - A.z, d2 = dx * dx + dz * dz + h * h, w = 1 - d2 * A.w, up = h / sqrtf(d2);
          if (w > 0) px[(size_t)y * N + x] += vec3{B.x, B.y, B.z} * (w * w / (1 + d2 * A.w * 7) * up * (B.w > 0 ? smooth(0, .45f, (up - B.w) / (1 - B.w)) : 1));
        }
    }
    glActiveTexture(GL_TEXTURE0 + TU_A);  // the renderer is in the middle of a picture and has just bound the bends of the cars
    if (!map) map = makeTex(N, N, GL_R11F_G11F_B10F, GL_RGB, GL_FLOAT, nullptr);
    glBindTexture(GL_TEXTURE_2D, map);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R11F_G11F_B10F, N, N, 0, GL_RGB, GL_FLOAT, px.data());
  }
  void give(FrameU &f) {
    const vec3 eye{f.grid.x + Renderer::GRID * Renderer::CELL * .5f, 0, f.grid.y + Renderer::GRID * Renderer::CELL * .5f};
    if (len(flat(eye - at)) > 60 || !all.empty() != (shown > 0)) at = {eye.x, terrainY(eye.x, eye.z), eye.z}, shown = all.size(), paint();
    Renderer::tex(on, GL_TEXTURE_2D, map);
    glActiveTexture(GL_TEXTURE0 + TU_A);
    std::vector<std::pair<float, size_t>> near;
    for (size_t i = 0; i < all.size(); i += 3)
      if (all[i + 2].w < .5f) near.push_back({len(vec3{all[i].x - eye.x, 0, all[i].z - eye.z}), i});
    std::sort(near.begin(), near.end());
    for (size_t i = 0; i < 8; i++) f.pud[i] = i < near.size() ? all[near[i].second] : vec4{eye.x, -900, eye.z, 1}, f.pud[i + 8] = i < near.size() ? all[near[i].second + 1] : vec4{};  // too few: some that reach nobody
    f.rip[0] = {at.x - SIDE / 2, at.z - SIDE / 2, 1 / SIDE, at.y};
    all.clear();  // whoever lights none by day does not say so
  }
} lamps;
static void lampsOn() {
  lamps.part = gw_glTexSubImage2D, lamps.data = gw_glBufferData;
  gw_glTexSubImage2D = [](GLenum t, GLint l, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum k, const void *p) {
    if (w == 3 && k == GL_FLOAT) lamps.all.assign((const vec4 *)p, (const vec4 *)p + 3 * h);
    lamps.part(t, l, x, y, w, h, f, k, p);
  };
  gw_glBufferData = [](GLenum t, GLsizeiptr n, const void *p, GLenum u) {
    if (t != GL_UNIFORM_BUFFER || n != (GLsizeiptr)sizeof(FrameU)) return lamps.data(t, n, p, u);
    FrameU f = *(const FrameU *)p;
    lamps.give(f);
    lamps.data(t, n, &f, u);
  };
}
static void lampsOff() { gw_glTexSubImage2D = lamps.part, gw_glBufferData = lamps.data, lamps.at.x = 1e9f; }

static struct Looks {
  std::string now;  // "": the game's own picture
  std::string offer;  // what the driver can do of all this, for whoever reads the results
  std::map<std::string, std::shared_ptr<Dress>> made;
  typedef std::array<std::array<Prog, 2>, 3> Swift;  // for corners that keep still: what is solid, glass, depth alone; each for what belongs to the city and for single things
  std::map<std::string, std::shared_ptr<Swift>> swift;
  Prog last[3], sky[2];  // last: the picture as it is; made for the screen; from flat colours. sky: ready for the screen, and not
  GLuint pattern[3] = {}, around = 0;
  bool inside = false, astc = false, etc2 = false;  // what the driver offers
  Unseen usual;
  enum { ON_SKIN = TU_FOLK + 1, ON_ABOVE, ON_AROUND };  // units the game does not know
  static bool has(const std::string &w, const char *k) { return ("+" + w + "+").find(std::string("+") + k + "+") != std::string::npos; }
  static std::string without(const std::string &w, const char *k) {
    std::string s = "+" + w + "+";
    const size_t at = s.find(std::string("+") + k + "+");
    if (at != std::string::npos) s.erase(at, strlen(k) + 1);
    return s.size() > 2 ? s.substr(1, s.size() - 2) : std::string("flat");
  }

  // ---- the pictures it reads ----
  // Eight patterns, 1024 points a side, each a square of 256 that repeats: asphalt, bricks, slabs, plaster, and what stands out on them
  static uint8_t grain(int layer, int x, int y) {
    x &= 255, y &= 255;
    uint32_t h = (uint32_t)(x * 374761393 + y * 668265263 + (layer & 3) * 69069);
    h = (h ^ h >> 13) * 1274126177u;
    const int k = layer & 3, row = y >> 4, bx = (x + (row & 1 ? 16 : 0)) & 31;
    const bool joint = k == 1 ? (y & 15) < 2 || bx < 2 : k == 2 && ((x & 127) < 2 || (y & 127) < 2);
    return (uint8_t)((joint ? 96 : 150 + (k == 1 ? (int)((row * 37 + ((x + (row & 1 ? 16 : 0)) >> 5) * 91) % 29) : 0)) + (int)(h >> 27));
  }
  static void etc(const uint8_t *g, uint8_t *o) {  // sixteen shades of grey, in columns, as ETC2 packs them
    static const int T[8][2] = {{2, 8}, {5, 17}, {9, 29}, {13, 42}, {18, 60}, {24, 80}, {33, 106}, {47, 183}};
    int base[2], best[2] = {0, 0};
    uint32_t bits = 0;
    for (int s = 0; s < 2; s++) {
      int sum = 0, off = 1 << 30;
      for (int i = 0; i < 8; i++) sum += g[s * 8 + i];
      base[s] = std::min(15, (sum / 8 + 8) / 17);
      uint32_t keep = 0;
      for (int t = 0; t < 8; t++) {
        int e = 0;
        uint32_t b = 0;
        for (int i = 0; i < 8; i++) {
          const int d = g[s * 8 + i] - base[s] * 17, far = abs(abs(d) - T[t][0]) > abs(abs(d) - T[t][1]), v = abs(abs(d) - T[t][far]);
          e += v * v, b |= (uint32_t)far << (s * 8 + i) | (uint32_t)(d < 0) << (s * 8 + i + 16);
        }
        if (e < off) off = e, best[s] = t, keep = b;
      }
      bits |= keep;
    }
    for (int c = 0; c < 3; c++) o[c] = (uint8_t)(base[0] << 4 | base[1]);
    o[3] = (uint8_t)(best[0] << 5 | best[1] << 2), o[4] = (uint8_t)(bits >> 24), o[5] = (uint8_t)(bits >> 16), o[6] = (uint8_t)(bits >> 8), o[7] = (uint8_t)bits;
  }
  static void astc6(const uint8_t *g, uint8_t *o) {  // and 36 of them, in rows, as ASTC does: the darkest, the brightest, and for each of the points which of four steps between them it is
    const int lo = *std::min_element(g, g + 36), hi = *std::max_element(g, g + 36);
    std::fill(o, o + 16, 0);
    const uint32_t head = 0x108u | (uint32_t)lo << 17 | (uint32_t)hi << 25;  // a step of two bits for every point, one pair of greys
    for (int i = 0; i < 4; i++) o[i] = (uint8_t)(head >> (8 * i));
    o[4] = (uint8_t)(hi >> 7);
    for (int i = 0; i < 72; i++)  // written from the far end of the block backwards
      if ((hi > lo ? ((g[i / 2] - lo) * 6 + (hi - lo)) / (2 * (hi - lo)) : 0) >> (i & 1) & 1) o[15 - i / 8] |= (uint8_t)(128 >> (i & 7));
  }
  static GLuint patterns(int form) {  // 0 ASTC, 1 ETC2, 2 as they are
    static const auto packed = (void(APIENTRY *)(GLenum, GLint, GLenum, GLsizei, GLsizei, GLsizei, GLint, GLsizei, const void *))gwGL("glCompressedTexImage3D");
    const int N = 8, S = 1024, B = form == 0 ? 6 : form == 1 ? 4 : 1, BYTES = form == 0 ? 16 : form == 1 ? 8 : 4;
    GLuint t;
    glGenTextures(1, &t);
    Renderer::tex(TU_A, GL_TEXTURE_2D_ARRAY, t);
    std::vector<uint8_t> tile[8], o;
    for (int l = 0; l < N; l++) {
      tile[l].resize(256 * 256);
      for (int i = 0; i < 65536; i++) tile[l][i] = grain(l, i & 255, i >> 8);
    }
    for (int level = 0, s = S, q = 256; s; level++, s /= 2, q = std::max(1, q / 2)) {
      const int blocks = (s + B - 1) / B;
      o.assign((size_t)blocks * blocks * BYTES * N, 0);
      uint8_t *p = o.data();
      for (int l = 0; l < N; l++)
        for (int y = 0; y < blocks; y++)
          for (int x = 0; x < blocks; x++, p += BYTES) {
            auto at = [&](int i, int j) { return tile[l][(size_t)(((y * B + j) % q) * q + (x * B + i) % q)]; };
            if (form == 2) {
              p[0] = p[1] = p[2] = at(0, 0), p[3] = 255;
            } else if (form == 1) {
              uint8_t g[16];
              for (int i = 0; i < 16; i++) g[i] = at(i >> 2, i & 3);
              etc(g, p);
            } else {
              uint8_t g[36];
              for (int i = 0; i < 36; i++) g[i] = at(i % 6, i / 6);
              astc6(g, p);
            }
          }
      if (form == 2)
        glTexImage3D(GL_TEXTURE_2D_ARRAY, level, GL_RGBA8, s, s, N, 0, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
      else if (packed)
        packed(GL_TEXTURE_2D_ARRAY, level, form ? 0x9274 : 0x93B4, s, s, N, 0, (GLsizei)o.size(), o.data());
      if (q > 1)
        for (auto &v : tile) {
          std::vector<uint8_t> h((size_t)(q / 2) * (q / 2));
          for (int i = 0; i < (int)h.size(); i++) {
            const int x = i % (q / 2) * 2, y = i / (q / 2) * 2;
            h[i] = (uint8_t)((v[y * q + x] + v[y * q + x + 1] + v[(y + 1) * q + x] + v[(y + 1) * q + x + 1]) / 4);
          }
          v = h;
        }
    }
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
    return t;
  }
  static GLuint surroundings() {  // the upper half of what stands round him, laid flat: straight up in the middle, the horizon at the rim, with houses. The fourth number: clouds
    const int N = 256;
    std::vector<uint8_t> o((size_t)N * N * 4);
    Rng r(12);
    float tall[64];
    for (float &h : tall) h = r.r(.04f, .34f);
    for (int i = 0; i < N * N; i++) {
      const float x = (i % N + .5f) / N * 2 - 1, y = (i / N + .5f) / N * 2 - 1, q = std::min(1.f, x * x + y * y), up = (1 - q) / (1 + q), a = (atan2f(y, x) / TAU + .5f) * 64;
      const bool house = up < tall[(int)a & 63];
      const vec3 c = house ? vec3{.40f, .34f, .29f} * (fmodf(a * 4, 1.f) > .5f && fmodf(up * 40, 1.f) > .4f ? .45f : 1.f) : lerp(vec3{.80f, .86f, .92f}, vec3{.30f, .48f, .85f}, sqrtf(up));
      const float cloud = house ? 0 : smooth(.45f, .75f, .5f + .25f * sinf(x * 9 + 2 * sinf(y * 5)) + .25f * sinf(y * 13 + 3 * sinf(x * 4)));
      for (int k = 0; k < 4; k++) o[(size_t)i * 4 + k] = MB::b8(k == 3 ? cloud : (&c.x)[k]);
    }
    glActiveTexture(GL_TEXTURE0 + TU_A);
    const GLuint t = makeTex(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
    mips();
    return t;
  }

  // ---- the shaders ----
  // Everything that is no place in the world is reckoned in 16 bits. A sum is as long as the longest number in it, so what stays the same for the whole picture is brought to 16 bits first.
  static std::string halves(bool full) { return full ? "#define HALF highp\n" : "#ifdef GL_ES\n#define HALF mediump\n#else\n#define HALF\n#endif\n"; }
  static const std::string &frame() {  // the block that every shader has the sun, the haze and the lamps from
    static const std::string s = std::string(GLSL_COMMON).substr(0, std::string(GLSL_COMMON).find("uniform vec3 uCam;")) + "uniform vec3 uCam;\n";
    return s;
  }
  // The light that needs no look at the shadows. n: which way the surface looks, at: where it is; adds to l
  static std::string light(const std::string &w, const char *at, bool corner) {
    std::string s = "HALF vec3 l; { HALF vec3 up=uPal[8].rgb,dn=uPal[9].rgb; l=mix(dn,up,n.y*.5+.5); }\n";
    if (has(w, "above")) s += std::string(corner ? "l+=textureLod(uAbove,(" : "l+=texture(uAbove,(") + at + ".xz+n.xz*1.5-uRip[0].xy)*uRip[0].z" + (corner ? ",0." : "") + ").rgb*(clamp(1.3-(" + at + ".y-uRip[0].w)*.12,0.,1.)*(.6+.4*n.y));\n";
    for (const char *k : {"2", "4", "8"})
      if (has(w, (std::string("lamps") + k).c_str()))
        s += std::string("for(int i=0;i<") + k + ";i++){ vec4 A=uPud[i]; HALF vec3 L=A.xyz-" + at + ",B=uPud[i+8].rgb; HALF float r=A.w,d=dot(L,L)+.01,x=max(1.-d*r,0.); l+=B*(x*x/(1.+d*r*7.)*max(dot(n,L)*inversesqrt(d),0.)); }\n";
    return s;
  }
  static std::string tone(const std::string &w) {  // the curve of the last pass of the game, near enough
    return has(w, "tone") ? "{ HALF float ex=uExp; k=min(k*ex,60.); k=mix(vec3(dot(k,vec3(.25,.66,.09))),k,1.1); k=max(k,0.); k=sqrt(clamp(k*(2.51*k+.03)/(k*(2.43*k+.59)+.14),0.,1.)); }\n" : "";
  }
  // What the corners hand over: their colour, and in the fourth number how brightly it glows by itself; the way they face, and there how smooth it is. The bytes for that mean something else on
  // some materials (cloth, skin, fur, far trees; the fronts of houses), and the ground of the hills keeps other things than a colour in its four bytes.
  static std::string corners(const std::string &w) {
    std::string s = "float glow=m==11||m==18||m==32||m==34?0.:m==16?aM.z*2.6+.19:aM.z; if(m==33) c=mix(vec3(.11,.10,.05),vec3(.17,.10,.035),aC.r)*(.6+.6*aC.a); if(m==30) c=.5+.5*cos(vec3(0.,2.1,4.2)+aM.w*47.); vN.w=m==28||m==29?.35:m==11||m==18||m==32||m==33?0.:max(1.-aM.y*1.15,0.);\n";
    if (!has(w, "corner")) return s + "vC=vec4(c,glow);";
    return s + "{ vec3 n=normalize(vN.xyz); " + light(w, "w.xyz", true) + "float f=length(uCam-w.xyz); vL=c*uSunCol*max(dot(n,uSun),0.); vC=vec4(c*(l+glow*8.*uGain)," + (has(w, "haze") ? "1.-exp(-f*uFog.x)" : "0.") + "); }";
  }
  enum Kind { SOLID, CUT, PANE };
  static std::string points(const std::string &w, Kind kind) {
    if (has(w, "flat")) return "in vec4 vN; in vec4 vC; out vec4 oC; void main(){ oC=vec4(vC.rgb*(.45+.55*max(dot(normalize(vN.xyz),uSun),0.)),1.); }\n";
    const bool corner = has(w, "corner"), soft = has(w, "sun") || has(w, "sun4"), sun = soft || has(w, "sun0"), own = kind == SOLID && (has(w, "tex") || has(w, "etc") || has(w, "rgba"));
    std::string s = "in vec3 vP; in HALF vec4 vN; in HALF vec4 vC; flat in int vId; out HALF vec4 oC;\nuniform HALF sampler2DArray uSkin; uniform HALF sampler2D uAround; uniform HALF sampler2DArrayShadow uShadow;\n";
    s += corner ? "in HALF vec3 vL;\n" : "uniform HALF sampler2D uAbove;\n";
    if (kind == CUT) s += "in vec2 vUV; in vec2 vTop; uniform HALF sampler2DArray uAtlas;\n";
    s += "void main(){ HALF vec3 k=vC.rgb,n=normalize(vN.xyz),p=vec3(1.); HALF float a=1.,s=1.; ";
    s += corner ? "float f=length(uCam-vP);\n" : "HALF float glow=vC.a*8.; vec3 e=uCam-vP; float f=length(e); HALF vec3 v=e/f; if(dot(n,v)<0.) n=-n;\n";
    if (kind == CUT) {
      s += R"GLSL(int id=vId&255; float par=float((vId>>8)&255)/255.;
  if(id==12){ vec2 X=dFdx(vUV),Y=dFdy(vUV); HALF vec4 t=textureGrad(uLeaf,vec3(leafUV(vUV,par,X,Y),leafLayer(par,length(dFdx(vP))/max(length(X),1e-7))),X,Y); if(t.a<.5) discard; p*=(t.r*1.35+.10)*(.60+.62*t.b); }
  else if(id==6){ HALF vec4 t=texture(uAtlas,vec3(fract(vUV.x),vUV.y,floor(vUV.x))); if(t.a<.4) discard; p*=t.rgb;)GLSL";
      s += corner ? " }" : " glow*=mix(1.,2.8,uNight); }";
      s += R"GLSL(
  else if(id==34){ HALF vec4 t=portrait(vUV,vId)+crown(vTop,vId); if(t.a<.42) discard; p*=max(t.b/t.a-.28,0.)*1.7; }
  else { vec2 g=abs(fract(vec2(vUV.x+vUV.y,vUV.x-vUV.y)/.085)-.5); if(.5-max(g.x,g.y)>.13) discard; }
)GLSL";
    }
    if (kind == PANE) s += "k*=.3; a=.35;\n";
    if (own) s += "vec2 q=(abs(n.y)>.7?vP.xz:vec2(vP.x+vP.z,vP.y))*.25; float layer=float(vId&7); p*=texture(uSkin,vec3(q,layer)).rgb*1.65;\n";
    if (own && has(w, "tex2") && !corner) s += "{ HALF vec3 g=texture(uSkin,vec3(q.yx*1.7,float((vId+4)&7))).rgb-.6; n=normalize(n+(g-n*dot(g,n))*.5); }\n";
    if (soft) {
      s += "{ int c=f<11.?0:f<44.?1:f<160.?2:3; vec3 t=(uSh[c]*vec4(vP+n*(.03+f*.004),1.)).xyz*.5+.5; ";
      s += has(w, "sun4") ? "s=0.; for(int i=0;i<4;i++) s+=.25*texture(uShadow,vec4(t.xy+(vec2(i&1,i>>1)-.5)*.0015,float(c),t.z-.0003)); }\n" : "s=texture(uShadow,vec4(t.xy,float(c),t.z-.0003)); }\n";
    }
    if (corner) {
      s += std::string("k=(k") + (sun ? "+vL*s" : "") + ")*p;\n";
    } else if (!sun && !has(w, "above")) {
      s += "{ HALF vec3 sd=uSun; k*=p*(.45+.55*max(dot(n,sd),0.)); }\n";
    } else {
      s += "HALF vec3 sc=uSunCol,sd=uSun; HALF float gain=uGain;\n" + light(w, "vP", false);
      if (sun) s += "l+=sc*(max(dot(n,sd),0.)*s);\n";
      if (has(w, "lampsgrid")) s += "{ vec3 d=vec3(0.),g=d,x=d; lampsOn(vP,n,v,.6,0.,0.,d,g,x); l+=d+g; }\n";
      s += "k*=p*(l+glow*gain);\n";
      if (has(w, "gloss")) s += std::string("{ HALF vec3 r=reflect(-v,n),up=uPal[8].rgb; HALF float o=1.-max(dot(n,v),0.); o*=o; k+=texture(uAround,r.xz/(1.+abs(r.y))*.5+.5).rgb*up*(vN.w*(.08+.6*o*o))") + (sun ? "+sc*(vN.w*s*pow(max(dot(r,sd),0.),48.))" : "") + "; }\n";
    }
    if (has(w, "haze")) s += corner ? "{ HALF vec3 hz=uPal[7].rgb; k=mix(k,hz,vC.a); }\n" : "{ HALF vec3 h1=uPal[7].rgb,h2=uPal[6].rgb,sd=uSun; HALF float z=1.-exp(-f*uFog.x),x=max(-dot(v,sd),0.); k=mix(k,mix(h1,h2,x*x),z); }\n";
    return s + tone(w) + "oC=vec4(k,a); }\n";
  }
  // Which of the patterns: bricks, slabs, asphalt, plaster
  static const char *layer() { return "(m==1||m==29?1:m==3||m==14||m==15?2:m==2||m==19||m==27||m==10?0:3+4*(m&1))"; }
  // The short program for corners. It hands over to the points what VS_SCENE does, and reckons it in the same way, so that nothing in the picture changes
  static std::string quick(const std::string &w) {
    const std::string own = "void main(){\n#ifdef PLACED\n  vec4 q=vec4(aP,1.),w=vec4(dot(aI0,q),dot(aI1,q),dot(aI2,q),1.);\n#else\n  vec4 w=vec4(aP,1.);\n#endif\n  gl_Position=uVP*w;\n";
    return std::string(has(w, "corner") ? frame() + "uniform sampler2D uAbove;\nout HALF vec3 vL;\n" : "") + R"GLSL(layout(location=0) in vec3 aP; uniform mat4 uVP;
#ifdef PLACED
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in vec4 aTint;
#endif
#ifdef COLOUR
layout(location=1) in vec4 aN; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM; out vec3 vP; out HALF vec4 vN; out HALF vec4 vC; flat out int vId;
#endif
)GLSL" + own + R"GLSL(#ifdef COLOUR
  int m=int(aM.x*255.+.5); vec3 n=aN.xyz,c=aC.rgb;
#ifdef PLACED
  vN=vec4(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n),0.); if((m==17||(aC.w<.5&&m!=29))&&aTint.w>0.) c*=aTint.rgb; if(aTint.w<0.) c=mix(c,vec3(.11,.105,.10),-aTint.w);
#else
  vN=vec4(n,0.);
#endif
  if(m!=33){ c=pow(c,vec3(2.2)); c*=.94-.30*pow(dot(c,vec3(.33)),1.5); }
  if(m==19) gl_Position.z-=gl_Position.w*5e-7;
)GLSL" + (has(w, "flat") ? "vC=vec4(c,aM.y);" : corners(w)) + "\n  vP=w.xyz; vId=" + layer() + ";\n#endif\n}\n";
  }
  static std::shared_ptr<Swift> swifts(const std::string &w) {
    auto o = std::make_shared<Swift>();
    const std::string half = halves(has(w, "full") || has(w, "flat")), vs = quick(w);
    for (int k = 0; k < 3; k++)
      for (int one = 0; one < 2; one++) {
        const std::string defs = std::string(k < 2 ? "#define COLOUR\n#define LOW\n" : "") + (one ? "#define PLACED\n" : "") + half, fs = k < 2 ? (has(w, "lampsgrid") ? "" : frame()) + points(w, k ? PANE : SOLID) : "void main(){}";
        Prog &p = (*o)[k][one];
        if (!reword({}, [&] { p = makeProg(k == 2 ? "look, still, depth" : k ? "look, still, glass" : "look, still", vs.c_str(), fs.c_str(), defs, false, k < 2 && has(w, "lampsgrid")); })) return {};
        p.use(), p.i("uSkin", ON_SKIN), p.i("uAbove", ON_ABOVE), p.i("uAround", ON_AROUND);
      }
    return o;
  }
  static std::string put(std::string s, const char *a, const char *b) {
    for (size_t at = 0; (at = s.find(a, at)) != std::string::npos; at += strlen(b)) s.replace(at, strlen(a), b);
    return s;
  }
  // The shaders of a look: one for all that is solid, one for what is cut out by a picture, one for glass. The corners go the way they go in the game, they only hand over other things.
  static std::shared_ptr<Dress> dress(const std::string &w) {
    const bool grid = has(w, "lampsgrid");
    const std::string half = halves(has(w, "full") || has(w, "flat")), way = corners(w), first = frame() + "uniform sampler2D uAbove;\nlayout(location=0) in vec3 aP;";
    Words q = {{"out vec4 vN; out vec4 vC;", has(w, "corner") ? "out HALF vec4 vN; out HALF vec4 vC; out HALF vec3 vL;" : "out HALF vec4 vN; out HALF vec4 vC;"}};
    if (!has(w, "flat")) q.push_back({"vC=vec4(c,aM.y);", way.c_str()});
    if (has(w, "corner")) q.push_back({"layout(location=0) in vec3 aP;", first.c_str()});
    const size_t common = q.size();
    static const char *const NAME[] = {"look", "look, cut out", "look, glass"}, *const FAMILY[] = {"P_GROUND", "P_CUT", "P_PANE"};
    Prog p[3];
    for (int k = 0; k < 3; k++) {
      q.resize(common);
      const std::string which = std::string("vId=") + layer() + "|int(aM.w";
      if (k == SOLID && !has(w, "flat")) q.push_back({"vId=m|int(aM.w", which.c_str()});
      const std::string more = k == CUT ? put(put(LEAF_GLSL, "uniform sampler2DArray", "uniform HALF sampler2DArray") + WOOD_GLSL, "uniform sampler2DArray uPort", "uniform HALF sampler2DArray uPort") : "",
                        defs = std::string("#define COLOUR\n#define LOW\n#define ") + FAMILY[k] + "\n" + half + more, fs = (grid ? "" : frame()) + points(w, (Kind)k);
      if (!reword(q, [&] { p[k] = makeProg(NAME[k], VS_SCENE, fs.c_str(), defs, false, grid); })) return {};
      p[k].use(), p[k].i("uSkin", ON_SKIN), p[k].i("uAbove", ON_ABOVE), p[k].i("uAround", ON_AROUND);
    }
    auto d = std::make_shared<Dress>();
    for (int f = 0; f < FM_N; f++) (*d)[f] = p[f == FM_CUT ? CUT : f == FM_PANE ? PANE : SOLID];
    return d;
  }
  static void drop(Dress &d) {
    for (int f : {(int)FM_BASE, (int)FM_CUT, (int)FM_PANE}) glDeleteProgram(d[f].id);
  }
  void quicken(const std::string &w) {  // the short programs to their places in the renderer, or none
    for (int f = 0; f <= FM_N; f++)
      for (int one = 0; one < 2; one++) R.swift[f][one] = has(w, "still") && f != FM_CUT ? (*swift[look(w).shader])[f == FM_N ? 2 : f == FM_PANE][one] : Prog();
  }

  // ---- putting one on ----
  struct Look {
    std::string shader;  // the words that matter to it
    Samples samples = FOUR;
    GLenum colour = 0, rate = 0;  // rate: how many points share a colour
    float coarse = 1, to = 0;     // to: metres, 0: everything
    uint32_t omit = 0;
  };
  Look look(const std::string &w) const {
    Look l;
    if (w.empty()) return l;
    for (const char *k : {"tex", "etc", "rgba", "tex2", "sun", "sun0", "sun4", "above", "lamps2", "lamps4", "lamps8", "lampsgrid", "gloss", "haze", "tone", "full", "corner", "flat", "still"})
      if (has(w, k)) l.shader += std::string("+") + (!strcmp(k, "etc") || !strcmp(k, "rgba") ? "tex" : k);
    l.samples = has(w, "one") || !inside ? ONE : INSIDE;
    l.colour = has(w, "wide") ? GL_RGBA16F : has(w, "post") ? GL_R11F_G11F_B10F : GL_RGBA8;
    l.rate = has(w, "fours") ? 0x96A9 : has(w, "pairs") ? 0x96A8 : 0;  // two by two; two by one
    l.coarse = has(w, "x2") ? 2 : has(w, "x4") ? 4 : 1;
    l.to = has(w, "to150") ? 150 : has(w, "to500") ? 500 : 0;
    l.omit = NO_BREAK | NO_HALF | NO_FLOATS | NO_OCCLUSION | NO_AIR | NO_REFLECTIONS | NO_METER | NO_GLOW | NO_RESOLVE;
    if (!has(w, "first")) l.omit |= NO_FIRST;
    if (!(has(w, "sun") || has(w, "sun4")) || has(w, "nomaps")) l.omit |= NO_MAPS;
    if (has(w, "nosky")) l.omit |= NO_SKY;
    if (has(w, "noleaves")) l.omit |= NO_FAMILY << FM_CUT;
    if (has(w, "nothing")) l.omit |= NO_SKY | NO_FIRST | (uint32_t)((1 << FM_N) - 1) * NO_FAMILY;
    return l;
  }
  bool remakes(const std::string &a, const std::string &b) const { return look(a).samples != look(b).samples || look(a).colour != look(b).colour; }
  bool ready() {
    static const auto str = (const char *(APIENTRY *)(GLenum))gwGL("glGetString");
    const char *v = str ? str(GL_VERSION) : nullptr;
    etc2 = (v && strstr(v, "OpenGL ES")) || offers("GL_ARB_ES3_compatibility");
    store.attachMs = (decltype(store.attachMs))gwGL("glFramebufferTexture2DMultisampleEXT");
    inside = store.attachMs && offers("GL_EXT_multisampled_render_to_texture2"), astc = offers("GL_KHR_texture_compression_astc_ldr");
    fresh.share = offers("GL_EXT_fragment_shading_rate") ? (decltype(fresh.share))gwGL("glShadingRateEXT") : nullptr;
    if (last[0].id) return true;
    std::string rates;  // how many points may share a colour while there are four samples in each
    GLenum rate[16];
    GLsizei n = 0;
    if (const auto ask = (void(APIENTRY *)(GLsizei, GLsizei, GLsizei *, GLenum *))gwGL("glGetFragmentShadingRatesEXT"); fresh.share && ask) ask(4, 16, &n, rate);
    for (GLsizei i = 0; i < n; i++) rates += fmt("%s%x", i ? "+" : "", rate[i]);
    offer = fmt("inside=%d astc=%d etc2=%d rates=%s", inside, astc, etc2, rates.empty() ? "none" : rates.c_str());
    const std::string half = halves(false), read = "in vec2 q; out HALF vec4 o; uniform HALF sampler2D uTex; void main(){ HALF vec3 k=texture(uTex,q).rgb;\n",
                      up = "in vec2 q; out HALF vec4 o; uniform mat4 uIVP; uniform HALF sampler2D uAround;\nvoid main(){ vec4 p=uIVP*vec4(q*2.-1.,1.,1.); vec3 d=normalize(p.xyz/p.w-uCam); HALF float h=max(d.y,0.); "
                           "HALF vec3 zen=uPal[4].rgb,hor=uPal[7].rgb,cl=uPal[12].rgb,k=mix(mix(hor,zen,sqrt(h)),cl,texture(uAround,d.xz/(1.+abs(d.y))*.5+.5).a*.7*min(h*6.,1.));\n",
                      out = "o=vec4(k,1.); }\n";
    const std::string text[] = {read + out, frame() + read + tone("tone") + out, read + "k=sqrt(k);" + out, frame() + up + tone("tone") + out, frame() + up + out};
    return reword({}, [&] {
      for (int i = 0; i < 5; i++) (i < 3 ? last[i] : sky[i - 3]) = makeProg(i < 3 ? "look, last pass" : "look, sky", VS_FULL, text[i].c_str(), i == 2 ? halves(true) : half, false, false);
      for (Prog &p : sky) p.use(), p.i("uAround", ON_AROUND);
      around = surroundings();
    });
  }
  void swap(const std::string &w) {  // on, and the second time off
    auto &d = made[look(w).shader];
    for (int f = 0; f < FM_N; f++) std::swap(R.scene[f], (*d)[f]);
    const bool done = has(w, "tone");  // the colours are ready for the screen
    std::swap(R.post, last[done ? 0 : has(w, "flat") ? 2 : 1]), std::swap(R.sky, sky[done ? 0 : 1]);
  }
  bool set(const std::string &w) {  // false: this driver does not take its shaders, and the look before it stays
    if (w == now) return true;
    const Look a = look(now), b = look(w);
    if (!w.empty())
      if (auto &d = made[b.shader]; !d && !(d = dress(w))) return made.erase(b.shader), false;
    if (has(w, "still"))
      if (auto &q = swift[b.shader]; !q && !(q = swifts(w))) return swift.erase(b.shader), false;
    const bool keep = !now.empty() && !w.empty() && a.samples == b.samples && a.colour == b.colour;
    if (now.empty()) usual = R.unseen, lampsOn();
    if (!now.empty()) {
      swap(now);
      if (!keep) storeOff();
    }
    if (!w.empty()) {
      if (!keep) storeOn(b.samples, b.colour, GL_DEPTH_COMPONENT24);
      swap(w);
      const int form = has(w, "rgba") || !(astc || etc2) ? 2 : has(w, "etc") || !astc ? 1 : 0;
      if (!pattern[form]) pattern[form] = patterns(form);
      Renderer::tex(ON_SKIN, GL_TEXTURE_2D_ARRAY, pattern[form]);
      glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, has(w, "slant") ? 4.f : 1.f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, has(w, "bi") ? GL_LINEAR_MIPMAP_NEAREST : GL_LINEAR_MIPMAP_LINEAR);
      Renderer::tex(ON_AROUND, GL_TEXTURE_2D, around);
      glActiveTexture(GL_TEXTURE0 + TU_A);
      lamps.on = ON_ABOVE;
    }
    quicken(w);
    if (w.empty()) lampsOff();
    if (fresh.ready() && fresh.on == w.empty()) w.empty() ? freshOff() : freshOn();
    fresh.deep = !w.empty(), fresh.rate = fresh.share ? b.rate : 0;
    R.omit = b.omit, R.coarse = b.coarse, R.unseen = b.to > 0 ? Unseen{~0u, b.to, 1e9f} : usual;
    now = w;
    return true;
  }
  // What is worth knowing before such a renderer is made: every piece taken away from this look, put into it, or exchanged.
  struct Try {
    std::string name, say, words;
  };
  std::vector<Try> tries(const std::string &w) const {
    std::vector<Try> o = {{"nothing", "NOTHING IN THE MAIN PASS", w + "+nothing"}};
    static const std::pair<const char *, const char *> LESS[] = {{"tex", "NO PATTERN"}, {"sun", "NO SUN, NO SHADOWS"}, {"above", "NO LAMP LIGHT FROM ABOVE"}, {"haze", "NO HAZE"}},
                                                       MORE[] = {{"bi", "PATTERN FROM ONE SIZE, NOT TWO"},   {"slant", "PATTERN SHARP ON A SLANT"},    {"tex2", "A SECOND PATTERN"},           {"lamps2", "TWO LAMPS, ONE BY ONE"},
                                                                 {"lamps4", "FOUR LAMPS"},                   {"lamps8", "EIGHT LAMPS"},                {"lampsgrid", "LAMPS AS IN THE GAME NOW"}, {"still", "SHORT PROGRAM FOR CORNERS"}, {"gloss", "MIRROR IMAGE AND HIGHLIGHT"},
                                                                 {"full", "NUMBERS OF 32 BIT"},              {"one", "ONE SAMPLE, NOT FOUR"},          {"first", "DEPTH OF THE WALLS FIRST"},  {"x2", "DETAILS TWICE AS COARSE"},
                                                                 {"x4", "DETAILS FOUR TIMES AS COARSE"},     {"to500", "NOTHING BEYOND 500 M"},        {"to150", "NOTHING BEYOND 150 M"},      {"nosky", "NO SKY"},
                                                                 {"nomaps", "SHADOW MAPS NOT DRAWN ANEW"},   {"noleaves", "NO LEAVES, SIGNS, FENCES"}, {"pairs", "ONE COLOUR FOR TWO POINTS"}, {"fours", "ONE COLOUR FOR FOUR POINTS"}};
    for (auto &q : LESS)
      if (has(w, q.first)) o.push_back({std::string("less_") + q.first, q.second, without(w, q.first)});
    for (auto &q : MORE)
      if (!has(w, q.first) && (fresh.share || (strcmp(q.first, "pairs") && strcmp(q.first, "fours"))) && (inside || strcmp(q.first, "one"))) o.push_back({std::string("more_") + q.first, q.second, w + "+" + q.first});
    const std::string bare = without(w, "tex"), linear = without(w, "tone"), rich = RICH;
    o.push_back({"plain", "FLAT COLOURS", "tone"}), o.push_back({"plain_still", "FLAT COLOURS, SHORT CORNERS", "tone+still"});
    if (astc) o.push_back({"etc", "PATTERN IN ETC2, NOT ASTC", bare + "+etc"});
    o.push_back({"rgba", "PATTERN NOT PACKED", bare + "+rgba"});
    o.push_back({"sun0", "SUN WITHOUT SHADOWS", without(w, "sun") + "+sun0"}), o.push_back({"sun4", "SHADOW READ FOUR TIMES", without(w, "sun") + "+sun4"});
    o.push_back({"post", "A PASS FOR THE COLOURS, 32 BIT", linear + "+post"}), o.push_back({"wide", "A PASS FOR THE COLOURS, 64 BIT", linear + "+wide"});
    o.push_back({"corner", "LIGHT FROM THE CORNERS", w + "+corner"}), o.push_back({"corner4", "LIGHT FROM CORNERS, FOUR LAMPS", w + "+corner+lamps4"});
    if (w == rich) return o;
    o.push_back({"rich", "THE RICH LOOK", rich}), o.push_back({"rich_full", "THE RICH LOOK, 32 BIT", rich + "+full"}), o.push_back({"rich_rgba", "THE RICH LOOK, NOT PACKED", without(rich, "tex") + "+rgba"}), o.push_back({"rich_still", "THE RICH LOOK, SHORT CORNERS", rich + "+still"});
    if (fresh.share) o.push_back({"rich_fours", "THE RICH LOOK, FOUR POINTS", rich + "+fours"});
    return o;
  }
  void end() {  // nothing of it stays in the memory
    set("");
    for (auto &q : made) drop(*q.second);
    for (auto &q : swift)
      for (auto &k : *q.second)
        for (Prog &p : k) glDeleteProgram(p.id);
    made.clear(), swift.clear();
    for (Prog *p : {&last[0], &last[1], &last[2], &sky[0], &sky[1]}) glDeleteProgram(p->id), *p = Prog();
    for (GLuint *t : {&pattern[0], &pattern[1], &pattern[2], &around, &lamps.map}) glDeleteTextures(1, t), *t = 0;
  }
} looks;

// With little to do the chip runs at a low clock, and then times say nothing. Sums that need no memory keep it busy while two looks are compared.
static struct Load {
  Prog p;
  ::Target t;
  float n = 0;    // rounds, 0: none
  double ms = 0;  // what so many take if the chip has nothing else to do
  void draw() {
    if (n < 1) return;
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb), glViewport(0, 0, t.w, t.h), glDisable(GL_DEPTH_TEST), glBindVertexArray(R.emptyVao);
    if (fresh.ready()) {
      const GLenum c = GL_COLOR_ATTACHMENT0;
      fresh.drop(GL_FRAMEBUFFER, 1, &c);
    }
    p.use(), p.f("uN", n);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glEnable(GL_DEPTH_TEST);
  }
  void start(double ms) {  // so much of it that it takes so long
    if (!p.id) p = makeProg("load", VS_FULL, "in vec2 q; out vec4 o; uniform float uN; void main(){ vec4 v=vec4(q,q.yx+.3); int n=int(uN); for(int i=0;i<n;i++) v=fract(v*1.37+v.yzwx*.71); o=v; }", "", false, false);
    if (!t.fb) t = Renderer::makeTarget(512, 512, GL_RGBA8, false);
    n = 60;
    for (int k = 0; k < 14; k++) {
      const double a = gwNow();
      for (int i = 0; i < 3; i++) draw(), gw_glFlush();
      const double took = (Tap::finished(gwMark()) - a) * 1000 / 3;  // whoever does not wait here takes the chip for endlessly quick, and gives it work for minutes
      this->ms = took;
      if (k < 13) n = clampf(n * (float)std::min(3., std::max(.4, ms / std::max(took, .01))), 4, 200000);
    }
  }
  void end() {
    if (p.id) glDeleteProgram(p.id), p = Prog();
    Renderer::freeTarget(t), n = 0;
  }
} load;
