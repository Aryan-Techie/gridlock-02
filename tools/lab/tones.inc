// lab tones [hour]: how light each material is in the mean, once its pattern has gone over the colour of its corners. The phone's renderer has no patterns yet and needs the colour that is left of them
// (Slimmer::TONE); its tiles will need it again, for theirs are to have a mean that changes nothing. Played twice, by LAB_TIER=0 and by GRIDLOCK_PHONE=1: tools/dev/tones.py puts the two together.
// A panel of sixteen metres hangs in the sun far from everything, in the colour the material has most in the city, flat if it mostly lies there, else upright.
namespace lab {
struct Patch {
  double area = 0, up = 0, c[3] = {}, rough = 0;
  std::map<int, double> par;
};
static std::array<Patch, 256> patches() {  // of every material all over the city, by its area
  std::array<Patch, 256> o;
  std::mutex mx;
  parallel((int)W.tile.size(), [&](int i) {
    const Tile &t = *W.tile[i];
    if (World::distant(t.kind) || t.kind == TK_HILL) return;
    Kit k;
    World::buildNear(t, k);
    const Mesh &m = k.mesh;
    std::array<Patch, 256> own;
    for (size_t j = 0; j + 2 < m.i.size(); j += 3) {
      const Vtx *v[3] = {&m.v[m.i[j]], &m.v[m.i[j + 1]], &m.v[m.i[j + 2]]};
      const vec3 n = cross(v[1]->p - v[0]->p, v[2]->p - v[0]->p);
      const double a = len(n) / 2;
      Patch &p = own[v[2]->m[0]];
      p.area += a, p.up += fabsf(n.y) > .7f * len(n) ? a : 0, p.rough += a * v[2]->m[1] / 255, p.par[v[2]->m[3]] += a;
      for (int c = 0; c < 3; c++) p.c[c] += a * pow(v[2]->c[c] / 255., 2.2);
    }
    std::lock_guard<std::mutex> l(mx);
    for (int j = 0; j < 256; j++) {
      Patch &p = o[j], &q = own[j];
      p.area += q.area, p.up += q.up, p.rough += q.rough;
      for (int c = 0; c < 3; c++) p.c[c] += q.c[c];
      for (auto &w : q.par) p.par[w.first] += w.second;
    }
  });
  return o;
}
static void showTones(float hour) {
  static const auto all = patches();
  quiet(), alone = true, clean();
  gEnv.hour = hour;
  const vec3 sun = Env::orb(hour, 15), to = norm(vec3{sun.x, 0, sun.z}), at{300, 140, 2600};
  W.stream({at.x, 0, 1000}, {0, 0, 0}, true);
  for (int k = 0; k < 256; k++) {
    const Patch &p = all[k];
    if (p.area < 1 || among(k, {M_SIGN, M_LEAF, M_FENCE, M_GLOW, M_PANE, M_TREE, M_LAND, M_FACADE, M_WINDOW, M_CURTAIN, M_SHOPWIN, M_SCREEN, M_SKIN, M_FUR})) continue;
    const bool flat_ = p.up > p.area / 2;
    int par = 0;
    for (auto &q : p.par)
      if (q.second > (p.par.count(par) ? p.par.at(par) : 0)) par = q.first;
    const vec3 n = flat_ ? vec3{0, 1, 0} : to, x = flat_ ? vec3{1, 0, 0} : norm(cross(vec3{0, 1, 0}, n)), y = cross(n, x);
    static Mesh m;
    m.clear();
    auto corner = [&](int i, int j) {
      Vtx v{};
      v.p = at + x * (i * 2.f - 8) + y * (j * 2.f - 8), v.n = n, v.uv = {i * 2.f, j * 2.f};
      for (int c = 0; c < 3; c++) v.c[c] = (uint8_t)lrint(pow(p.c[c] / p.area, 1 / 2.2) * 255);
      v.c[3] = 255, v.m[0] = (uint8_t)k, v.m[1] = (uint8_t)lrint(p.rough / p.area * 255), v.m[2] = 0, v.m[3] = (uint8_t)par;
      return v;
    };
    for (int j = 0; j <= 8; j++)
      for (int i = 0; i <= 8; i++) m.v.push_back(corner(i, j));
    for (uint32_t j = 0; j < 8; j++)
      for (uint32_t i = 0; i < 8; i++)
        for (uint32_t q : {0u, 1u, 10u, 0u, 10u, 9u}) m.i.push_back(j * 9 + i + q);
    double sum[3] = {}, open_ = 0;
    for (int side = 0; side < 2; side++) {  // once straight and once from the side, for some of them shine
      const vec3 eye = at + n * 9.f + x * (side ? 6.f : 0.f) + y * (flat_ ? -4.f : 0.f);
      View v = from(eye, at, .5f);
      if (flat_) v.up = norm(vec3{0, 1, 0} + to);
      game.also = [] { R.moving.push_back(&m); };
      game.plain = true;
      for (int k = 0; k < 3; k++) game.draw(v, 0, scr.fb, scr.w, scr.h, 1);
      game.plain = false, game.also = nullptr;
      float eye_[4] = {1, 0, 0, 0};  // today's picture opens and shuts its eye by what fills it, and here that is one colour
      if (!R.phone) glBindFramebuffer(GL_FRAMEBUFFER, R.eyeT.fb), scr.read(0, 0, 1, 1, GL_RGBA, GL_FLOAT, eye_);
      open_ += eye_[0] / 2;
      readPicture();
      for (int yy = scr.h / 4; yy < scr.h * 3 / 4; yy++)
        for (int xx = scr.w / 4; xx < scr.w * 3 / 4; xx++)
          for (int c = 0; c < 3; c++) sum[c] += drawn[(size_t)(yy * scr.w + xx) * 3 + c];
    }
    const double N = 2. * (scr.h * 3 / 4 - scr.h / 4) * (scr.w * 3 / 4 - scr.w / 4);
    printf("tone %d %.2f %.2f %.2f open %.3f    %s, parameter %d, roughness %.2f, colour %.0f %.0f %.0f, %.0f square metres\n", k, sum[0] / N, sum[1] / N, sum[2] / N, open_, flat_ ? "lies" : "stands", par, p.rough / p.area, pow(p.c[0] / p.area, 1 / 2.2) * 255,
           pow(p.c[1] / p.area, 1 / 2.2) * 255, pow(p.c[2] / p.area, 1 / 2.2) * 255, p.area);
    if (getenv("LAB_PICS")) grab(fmt("tone_%02d", k));
  }
}
}  // namespace lab
