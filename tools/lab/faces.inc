// Faces from close by, to be looked at: how everybody's own face comes out, in the light of any hour.
namespace lab {
// lab faces [hour] [first] [what]: people of the street, eight to a picture, from the front, from half-way round and from the side, then those with a part in the story, and one from ever farther off.
// first: from which roll of the dice on; what: only pictures with that in their name (front half side cast far talk)
static void facePictures(float hour, int first, const char *only) {
  quiet();
  alone = true;
  const vec3 at{796, 0, 640};
  W.stream(at, {0, 0, 0}, true);
  player.toFoot(at + vec3{0, W.ground(at.x, at.z, 5).y, 40}, -PI / 2);
  player.board = false;
  play(.5f);
  gEnv.hour = hour;
  const float y = W.ground(at.x, at.z, 5).y;
  static Mesh m;
  auto eight = [&](const std::string &name, const std::function<Look(int)> &who, float turn, bool says = false) {  // two rows of four, the back one a head higher; the sun stands behind the camera's left shoulder
    if (only && name.find(only) == std::string::npos) return;
    seen = from(at + vec3{0, y + 1.72f, 1.62f}, at + vec3{0, y + 1.72f, 0}, 40 * RAD);
    game.also = [&] {
      m.clear();
      MB b(&m);
      for (int i = 0; i < 8; i++) {
        const Look l = who(i);
        const bool back = i > 3;
        const vec3 p = at + vec3{(i % 4 - 1.5f) * .46f, y + (back ? .36f : 0) + 1.62f * (1 - l.scale), back ? -.55f : 0};
        drawPerson(b, walkSkel(p, PI / 2 + turn, 0, 0, 0, 0, false, l, i), l, 0, nullptr, says && i & 1);
      }
      R.moving.push_back(&m);
    };
    shot(name, 3), game.also = nullptr;
  };
  auto street = [&](int i) {
    Rng r(first + i * 7);
    Look l = citizenLook(r);
    l.fem = i % 3 == 1;  // his generator leaves that to whoever hires them
    if (l.fem) l.beard = 0, l.hairT = i % 2 ? 1 : 5;
    l.glasses = false;
    return l;
  };
  for (int k = 0; k < 3; k++) eight(fmt("faces_front%d", k), [&](int i) { return street(k * 8 + i); }, 0);
  eight("faces_half", street, .62f);
  eight("faces_side", street, 1.35f);
  static const int CAST[] = {C_MINA, C_MURRAY, C_LORRAINE, C_MO, C_VIC, C_CHIP, C_LOTT, C_SAL};
  eight("faces_cast", [&](int i) { return castLook(CAST[i]); }, .15f);
  eight("faces_talk", [&](int i) { return i ? street(i + 8) : skaterLook(); }, .25f, true);
  if (only && !strstr("faces_far", only)) return;
  for (float d : {3.f, 6.f, 11.f, 20.f}) {
    seen = from(at + vec3{0, y + 1.6f, d}, at + vec3{0, y + 1.25f, 0}, 40 * RAD);
    game.also = [&] {
      m.clear();
      MB b(&m);
      for (int i = 0; i < 8; i++) {
        const Look l = street(i);
        drawPerson(b, walkSkel(at + vec3{(i - 3.5f) * .62f, y, 0}, PI / 2, 0, 0, 0, 0, false, l, i), l, lodFor(d));
      }
      R.moving.push_back(&m);
    };
    shot(fmt("faces_far%.0f", d), 3), game.also = nullptr;
  }
}
}  // namespace lab
