// The same city in the short shaders that a renderer made for phones could have. Included by bench.inc. A look is put together from pieces, so that the real chip can tell what each of them
// costs. How it looks is not the point: its textures hold patterns of the right size, number and format and nothing more. When phones have a renderer of their own, this can go.
//
// The pieces, words with + between them:
//   tex                         the colours of the corners times a pattern from a packed texture (ASTC with 6x6 points to a block). etc, rgba: from one in ETC2, from one that is not packed
//   slant                       which is read up to four times where a surface lies slanted
//   tex2                        and a second one that bends the light, as joints and grain do
//   sun                         light from all round and the sun, with one look at the shadow maps. sun0: without that look. sun4: with four
//   above                       one look at a map that shows the light of all lamps from above
//   lamps2, lamps4, lamps8      so many lamps one by one. lampsgrid: those of the game, found as the game finds them
//   gloss                       a mirror image of the surroundings from a small picture, and a highlight
//   haze, tone                  the haze. The colours as they go to the screen: the last pass only copies them
//   full                        32 bits for every number, not 16
//   corner                      light and haze from the corners of the triangles, not from every point
//   one                         one sample a point, not four that stay in the tile
//   post, wide                  a pass of its own makes the colours for the screen, from 32 or from 64 bits a point
//   first                       the depth of the walls goes first
//   pairs, fours                two points or two by two get one colour, while edges stay as sharp as they are
//   x2, x4                      only details that are so many times as large as usual
//   nosky, nomaps, noleaves     without them, and "nothing" without anything in the main pass
// None of these words: the colours of the corners under one light, the least there can be.
static struct Looks {
  std::string now;  // "": the game's own picture
  std::map<std::string, std::shared_ptr<Dress>> made;
  Prog last[2], sky;
  GLuint pattern[3] = {}, above = 0, around = 0;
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
            } else {  // a block of one colour. To the chip it is as large as any other
              int sum = 0;
              for (int i = 0; i < 36; i++) sum += at(i % 6, i / 6);
              static const uint8_t HEAD[8] = {0xfc, 0xfd, 255, 255, 255, 255, 255, 255};
              std::copy(HEAD, HEAD + 8, p);
              for (int i = 8; i < 16; i++) p[i] = i > 13 ? 255 : (uint8_t)(sum / 36);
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
  static GLuint soft(int w, int h, bool lamps) {  // pools of warm light on a dark ground; or what stands round: ground, houses, sky
    std::vector<uint8_t> o((size_t)w * h * 4);
    for (int i = 0; i < w * h; i++) {
      const float x = (float)(i % w) / (float)w, y = (float)(i / w) / (float)h, k = lamps ? powf(sat(.5f + .5f * sinf(x * 60) * sinf(y * 60)), 6) : y > .5f ? .55f + .4f * y : .25f + .1f * sinf(x * 40);
      const vec3 c = lamps ? vec3{1, .72f, .42f} * k : lerp(vec3{.5f, .42f, .36f}, vec3{.55f, .72f, 1}, sat(y * 2 - .6f)) * k;
      o[i * 4] = (uint8_t)(sat(c.x) * 255), o[i * 4 + 1] = (uint8_t)(sat(c.y) * 255), o[i * 4 + 2] = (uint8_t)(sat(c.z) * 255), o[i * 4 + 3] = 255;
    }
    GLuint t;
    glGenTextures(1, &t);
    Renderer::tex(TU_A, GL_TEXTURE_2D, t);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, o.data());
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    return t;
  }

  // ---- the shaders ----
  static std::string light(const std::string &w, bool corner) {  // n_: the normal, p_: the place
    const std::string at = corner ? "w.xyz" : "vP";
    std::string s = "H vec3 l_=mix(uPal[9].rgb,uPal[8].rgb,n_.y*.5+.5);\n";
    if (corner || has(w, "sun0"))
      s += "l_+=uSunCol*max(dot(n_,uSun),0.);\n";
    else if (has(w, "sun") || has(w, "sun4")) {
      s += "int c_=f_<11.?0:f_<44.?1:f_<160.?2:3; highp vec3 t_=(uSh[c_]*vec4(vP+n_*(.03+f_*.004),1.)).xyz*.5+.5; H float s_=0.;\n";
      s += has(w, "sun4") ? "for(int i=0;i<4;i++) s_+=.25*texture(uShadow,vec4(t_.xy+(vec2(i&1,i>>1)-.5)*.0015,float(c_),t_.z-.0003));\n" : "s_=texture(uShadow,vec4(t_.xy,float(c_),t_.z-.0003));\n";
      s += "l_+=uSunCol*(max(dot(n_,uSun),0.)*s_);\n";
    }
    if (has(w, "above") && !corner) s += "l_+=texture(uWords,(vP.xz+n_.xz*1.5)*.002).rgb*(.2+uGain);\n";
    for (const char *k : {"2", "4", "8"})
      if (has(w, (std::string("lamps") + k).c_str())) s += std::string("for(int i=0;i<") + k + ";i++){ H vec3 L_=uPud[i].xyz-" + at + "; H float d_=dot(L_,L_)+.01; l_+=uPud[i+8].rgb*(max(dot(n_,L_),0.)/(d_*(1.+d_*.02))); }\n";
    if (has(w, "lampsgrid") && !corner) s += "vec3 a_=vec3(0.),b_=a_,e_=a_; lampsOn(vP,n_,v_,.6,0.,0.,a_,b_,e_); l_+=a_+b_;\n";
    return s;
  }
  static std::string tone(const std::string &w) {
    return has(w, "tone") ? "k_*=uExp; k_=mix(vec3(dot(k_,vec3(.25,.66,.09))),k_,1.1); k_=clamp(k_*(2.51*k_+.03)/(k_*(2.43*k_+.59)+.14),0.,1.); oC=vec4(sqrt(k_),1.); return;\n" : "oC=vec4(k_,1.); return;\n";
  }
  static std::string points(const std::string &w) {
    const bool lit = has(w, "sun") || has(w, "sun0") || has(w, "sun4");
    std::string s = std::string("\n#define H ") + (has(w, "full") ? "highp" : "mediump") + "\n";
    s += R"GLSL(H vec3 n_=normalize(vN.xyz); highp vec3 w_=uCam-vP; highp float f_=length(w_); H vec3 v_=w_/f_; int i_=vId&255; if(dot(n_,v_)<0.) n_=-n_;
#ifdef P_CUT
  if(i_==12){ float p_=float((vId>>8)&255)/255.; vec2 X=dFdx(vUV),Y=dFdy(vUV); if(textureGrad(uLeaf,vec3(leafUV(vUV,p_,X,Y),leafLayer(p_,length(dFdx(vP))/max(length(X),1e-7))),X,Y).a<.5) discard; }
#endif
#if defined(P_GROUND)
  const float y_=0.;
#elif defined(P_WALL)
  const float y_=1.;
#elif defined(P_RICH)
  const float y_=2.;
#else
  const float y_=3.;
#endif
  H vec3 k_=vC.rgb; highp vec2 q_=(abs(n_.y)>.7?vP.xz:vec2(vP.x+vP.z,vP.y))*.25;
)GLSL";
    if (has(w, "tex") || has(w, "etc") || has(w, "rgba")) s += "k_*=texture(uAtlas,vec3(q_,y_)).rgb*1.65;\n";
    if (has(w, "tex2")) s += "H vec3 g_=texture(uAtlas,vec3(q_,y_+4.)).rgb-.6; n_=normalize(n_+(g_-n_*dot(g_,n_))*.5);\n";
    if (has(w, "corner"))
      s += "k_=mix(k_,uPal[7].rgb,vC.a);\n";
    else if (!lit && !has(w, "above"))
      s += "k_*=.45+.55*max(dot(n_,uSun),0.);\n";
    else {
      s += light(w, false) + "k_*=l_+float((vId>>16)&255)/255.*8.*uGain;\n";
      if (has(w, "gloss")) s += "H vec3 r_=reflect(-v_,n_); H float o_=1.-max(dot(n_,v_),0.); o_*=o_; k_+=texture(uWear,vec2(r_.x+r_.z,r_.y)*.5+.5).rgb*(.04+.5*o_*o_)+uSunCol*pow(max(dot(r_,uSun),0.),48.);\n";
    }
    if (has(w, "haze") && !has(w, "corner")) s += "H float z_=1.-exp(-f_*uFog.x); H float x_=max(-dot(v_,uSun),0.); k_=mix(k_,mix(uPal[7].rgb,uPal[6].rgb,x_*x_),z_);\n";
    return s + tone(w);
  }
  static std::shared_ptr<Dress> dress(const std::string &w) {
    static const char *const AT = "vec3 Ng=normalize(cross(dFdx(vP),dFdy(vP)));", *const FIRST = "layout(location=0) in vec3 aP;", *const OUT = "vC=vec4(c,aM.y);";
    static const std::string frame = std::string(GLSL_COMMON).substr(0, std::string(GLSL_COMMON).find("uniform vec3 uCam;"));
    const std::string fs = points(w) + AT, head = frame + "uniform highp vec3 uCam;\n#define H highp\n" + FIRST,
                      vs = "vec3 n_=normalize(vN.xyz); float f_=length(uCam-w.xyz); " + light(w, true) + "vC=vec4(c*(l_+aM.z*8.*uGain),1.-exp(-f_*uFog.x));";
    Words q = {{AT, fs.c_str()}};
    if (!has(w, "full"))
      for (auto &n : {std::make_pair("out vec4 vN; out vec4 vC;", "out mediump vec4 vN; out mediump vec4 vC;"),
                      std::make_pair("in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC;", "in vec3 vP; in mediump vec4 vN; in vec2 vUV; in mediump vec4 vC;")})
        q.push_back(n);
    if (has(w, "corner")) q.push_back({FIRST, head.c_str()}), q.push_back({OUT, vs.c_str()});
    auto p = std::make_shared<Dress>();
    if (!reword(q, [&] {
          for (int f = 0; f < FM_N; f++) (*p)[f] = Renderer::material(f, R.tier ? "" : "#define LOW\n");
        }))
      return {};
    return p;
  }

  // ---- putting one on ----
  struct Look {
    std::string shader;  // the words that matter to it
    Samples samples = FOUR;
    GLenum colour = 0;
    float coarse = 1;
    uint32_t omit = 0;
  };
  static Look look(const std::string &w) {
    Look l;
    if (w.empty()) return l;
    for (const char *k : {"tex", "etc", "rgba", "tex2", "sun", "sun0", "sun4", "above", "lamps2", "lamps4", "lamps8", "lampsgrid", "gloss", "haze", "tone", "full", "corner"})
      if (has(w, k)) l.shader += std::string("+") + (!strcmp(k, "etc") || !strcmp(k, "rgba") ? "tex" : k);
    l.samples = has(w, "one") || !store.attachMs || !offers("GL_EXT_multisampled_render_to_texture2") ? ONE : INSIDE;
    l.colour = has(w, "wide") ? GL_RGBA16F : has(w, "post") ? GL_R11F_G11F_B10F : GL_RGBA8;
    l.coarse = has(w, "x2") ? 2 : has(w, "x4") ? 4 : 1;
    l.omit = NO_BREAK | NO_HALF | NO_FLOATS | NO_OCCLUSION | NO_AIR | NO_REFLECTIONS | NO_METER | NO_GLOW | NO_RESOLVE;
    const bool shade = has(w, "sun") || has(w, "sun4");
    if (!has(w, "first")) l.omit |= NO_FIRST;
    if (!shade || has(w, "nomaps")) l.omit |= NO_MAPS;
    if (has(w, "nosky")) l.omit |= NO_SKY;
    if (has(w, "noleaves")) l.omit |= NO_FAMILY << FM_CUT;
    if (has(w, "nothing")) l.omit |= NO_SKY | NO_FIRST | (uint32_t)((1 << FM_N) - 1) * NO_FAMILY;
    return l;
  }
  static bool remakes(const std::string &a, const std::string &b) { return look(a).samples != look(b).samples || look(a).colour != look(b).colour; }
  bool ready() {
    store.attachMs = (decltype(store.attachMs))gwGL("glFramebufferTexture2DMultisampleEXT");
    if (offers("GL_EXT_fragment_shading_rate")) fresh.share = (decltype(fresh.share))gwGL("glShadingRateEXT");
    if (last[0].id) return true;
    static const char *const POST = "vec2 u=q; float t=uTime;";
    const std::string copy = std::string("o=vec4(texture(uTex,q).rgb,1.); return; ") + POST, curve = std::string("o=vec4(sqrt(aces(texture(uTex,q).rgb*uExp)),1.); return; ") + POST;
    if (!store.ready() || !reword({{POST, copy.c_str()}}, [&] { last[0] = makeProg("post", VS_FULL, FS_POST); }) || !reword({{POST, curve.c_str()}}, [&] { last[1] = makeProg("post", VS_FULL, FS_POST); })) return false;
    const std::string fs = "in vec2 q; out vec4 oC; uniform mat4 uIVP;\nvoid main(){ vec4 p=uIVP*vec4(q*2.-1.,1.,1.); mediump vec3 d=normalize(p.xyz/p.w-uCam),k_=mix(uPal[7].rgb,uPal[4].rgb,sqrt(max(d.y,0.)))+uPal[12].rgb*(texture(uWear,d.xz/(.3+abs(d.y))*.3).r*.1);\n" + tone("tone") + "}\n";
    sky = makeProg("sky", VS_FULL, fs.c_str());
    above = soft(512, 512, true), around = soft(256, 128, false);
    return true;
  }
  void swap(const std::string &w) {  // on, and the second time off
    auto &d = made[look(w).shader];
    if (!d) d = dress(w);
    for (int f = 0; f < FM_N; f++) std::swap(R.scene[f], (*d)[f]);
    const int form = has(w, "rgba") ? 2 : has(w, "etc") || !offers("GL_KHR_texture_compression_astc_ldr") ? 1 : 0;
    if (!pattern[form]) pattern[form] = patterns(form);
    std::swap(R.atlas, pattern[form]), std::swap(R.words, above), std::swap(R.wear, around);
    std::swap(R.post, last[has(w, "tone") ? 0 : 1]);
    if (has(w, "tone")) std::swap(R.sky, sky);
  }
  void set(const std::string &w) {
    if (w == now) return;
    const Look a = look(now), b = look(w);
    const bool keep = !now.empty() && !w.empty() && a.samples == b.samples && a.colour == b.colour;
    if (!now.empty()) {
      swap(now);
      if (!keep) storeOff();
    }
    if (!w.empty()) {
      if (!keep) storeOn(b.samples, b.colour, GL_DEPTH_COMPONENT24);
      swap(w);
      glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
      Renderer::tex(TU_A, GL_TEXTURE_2D_ARRAY, R.atlas);
      glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, has(w, "slant") ? 4.f : 1.f);
    }
    if (fresh.ready() && fresh.on == w.empty()) w.empty() ? freshOff() : freshOn();
    fresh.deep = !w.empty();
    fresh.rate = !fresh.share ? 0 : has(w, "fours") ? 0x96A9 : has(w, "pairs") ? 0x96A8 : 0;  // two by two; two by one
    R.omit = b.omit, R.coarse = b.coarse;
    now = w;
  }
  // What is worth knowing before such a renderer is made: every piece taken away from this look, put into it, or exchanged
  std::vector<std::pair<std::string, std::string>> tries(const std::string &w) const {
    std::vector<std::pair<std::string, std::string>> o = {{"nothing", w + "+nothing"}};
    for (const char *k : {"tex", "sun", "above", "haze"})
      if (has(w, k)) o.push_back({std::string("less_") + k, without(w, k)});
    const std::string bare = without(w, "tex");
    o.push_back({"flat", "tone"}), o.push_back({"etc", bare + "+etc"}), o.push_back({"rgba", bare + "+rgba"}), o.push_back({"sun0", without(w, "sun") + "+sun0"}), o.push_back({"sun4", without(w, "sun") + "+sun4"});
    for (const char *k : {"slant", "tex2", "lamps2", "lamps4", "lamps8", "lampsgrid", "gloss", "full", "one", "first", "x2", "x4", "nosky", "nomaps", "noleaves"})
      if (!has(w, k)) o.push_back({std::string("more_") + k, w + "+" + k});
    if (fresh.share) o.push_back({"more_pairs", w + "+pairs"}), o.push_back({"more_fours", w + "+fours"});
    const std::string linear = without(w, "tone");
    o.push_back({"post", linear + "+post"}), o.push_back({"wide", linear + "+wide"}), o.push_back({"corner", w + "+corner"}), o.push_back({"corner4", w + "+corner+lamps4"});
    const std::string rich = w + "+slant+tex2+lamps2+gloss";
    o.push_back({"rich", rich}), o.push_back({"rich_full", rich + "+full"}), o.push_back({"rich_rgba", without(rich, "tex") + "+rgba"});
    if (fresh.share) o.push_back({"rich_fours", rich + "+fours"});
    return o;
  }
  void end() {
    set("");
    for (auto &q : made)
      if (q.second)
        for (Prog &p : *q.second) glDeleteProgram(p.id);
    made.clear();
  }
} looks;

// With little to do the chip runs at a low clock, and then times say nothing. Sums that need no memory keep it busy while two looks are compared.
static struct Load {
  Prog p;
  ::Target t;
  float n = 0;  // rounds, 0: none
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
      double a = gwNow(), took = 0;
      for (int i = 0; i < 3; i++) draw(), gw_glFlush();
      took = (std::max(gwMarkTime(gwMark()), gwNow()) - a) * 1000 / 3;
      n = clampf(n * (float)std::min(3., std::max(.4, ms / std::max(took, .01))), 4, 200000);
    }
  }
} load;
