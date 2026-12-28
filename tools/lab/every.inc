// lab every [hour] [rain] [names]: whatever the renderer can be asked for, one picture of each: streets, the river, hills, the city from the air, a chase, the stands, fire and holes, somebody at a
// wall who gets thin, tiles that melt into one another, a telescope, the end of him, a replay with its tape look and soft background, menus and map, the flights of the title. For a change that
// must not be seen: this with the program before and after it, then tools/dev/same.py. So nothing in here may hang on how quick the machine is: every piece of ground is waited for (World::whole), and
// the title comes only by day, for it brings its own hours. The same program twice gives the same pictures. If it does not, the prints of the world in the two logs say where to look: LAB_SAY=1 writes
// one for every sixtieth of a second, and the first line that differs names the part of the world that went another way.
namespace lab {
struct Print {  // many numbers in one, bit for bit
  uint32_t h = 2166136261u;
  template <class T>
  Print &operator<<(const T &v) {
    const uint8_t *p = (const uint8_t *)&v;
    for (size_t i = 0; i < sizeof v; i++) h = (h ^ p[i]) * 16777619u;
    return *this;
  }
};
static std::string worldPrint() {
  Print c, n, l, w, b;
  for (auto &q : cars.v)
    if (q.on) c << q.id << q.kind << q.p << q.q << q.v << q.w;
  for (auto &q : life.npc)
    if (q.on) n << q.id << q.p << q.v << q.yaw;
  for (auto &q : police.a)
    if (q.on) l << q.p << q.v << q.yaw;
  for (auto &t : W.tile)
    if (t->state == Tile::LIVE) w << t->id << t->sol0 << t->prop0 << t->rail0 << t->lot0 << t->swap << t->going;
  for (auto &q : game.cur.beast) b << q.p << q.yaw;
  for (auto &q : game.cur.bird) b << q.p << q.yaw;
  return fmt("t %.3f chance %08x he %08x cars %08x people %08x police %08x tiles %08x animals %08x", gTime, gRng.s, (Print() << hero.p << hero.v).h, c.h, n.h, l.h, w.h, b.h);
}
static void steady(float sec) {
  static const bool say = getenv("LAB_SAY");
  for (int n = (int)lroundf(sec * 60); n-- > 0;) {
    play(1 / 60.f);
    if (say) printf("%s\n", worldPrint().c_str());
  }
}
static void taken(const std::string &name, int warm = 3) { printf("%s\n", worldPrint().c_str()), shot(name, warm); }
static void every(float hour, float rain, int n, char **only) {
  W.whole = true;
  auto wanted = [&](const char *name) { return !n || std::any_of(only, only + n, [&](const char *w) { return strstr(name, w); }); };
  auto sky = [&] { gEnv.hour = hour, gEnv.rain = gEnv.rate = rain, gEnv.wet = rain; };
  auto stand = [&](vec3 at, float yaw, float sec) {  // on foot, in a street that lives
    quiet();
    alone = false, traffic.level = 1;
    sky();
    W.stream(at, {0, 0, 0}, true);
    player.toFoot({at.x, W.ground(at.x, at.z, at.y + 5).y, at.z}, yaw * RAD);
    player.board = false;
    mcam.init = false, mcam.yaw = yaw * RAD;
    steady(sec);
    sky();
  };
  static const struct { const char *name; vec3 at; float yaw; } FOOT[] = {{"street", {-66, 0, 1}, 0}, {"times", {497, 0, 352}, -96}, {"park", {505, 0, -1040}, -70}, {"shop", {-58, 0, 1}, 70}, {"river", {-474, 0, 330}, 180},
                                                                         {"lake", {-2262, 0, 262}, 190}, {"rim", {-2596, 0, -34}, 25}, {"jersey", {-1484, 40, 489}, 0}};
  for (auto &p : FOOT)
    if (wanted(p.name)) stand(p.at, p.yaw, 1.5f), taken(fmt("every_%s", p.name));
  static const struct { const char *name; vec3 eye; float yaw, pitch; } AIR[] = {{"south", {616, 250, 1000}, 90, -18}, {"bridge", {-452, 60, -694}, 190, -2}, {"hills", {-1900, 300, 200}, 185, -12}, {"water", {-600, -1, 240}, -40, 2}};
  for (auto &p : AIR) {
    if (!wanted(p.name)) continue;
    stand({p.eye.x < -520 && p.eye.x > -1200 ? -262 : p.eye.x, 0, p.eye.z}, p.yaw, .5f);
    W.stream({p.eye.x, 0, p.eye.z}, {0, 0, 0}, true);
    const float a = p.yaw * RAD, b = p.pitch * RAD;
    seen = from(p.eye, p.eye + vec3{cosf(a) * cosf(b), sinf(b), sinf(a) * cosf(b)} * 20.f, 1.1f);
    taken(fmt("every_%s", p.name));
  }
  if (wanted("wall")) {  // the camera has no room behind him
    stand({-79, 0, 28}, 180, .5f);
    mcam.yaw = 0, mcam.pitch = .5f, mcam.freeT = 1;
    steady(1);
    taken("every_wall");
  }
  if (wanted("melt")) {  // half the city is just changing from its far look into its near one, the other half back
    stand({796, 0, 640}, -90, .5f);
    int k = 0;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE) t->swap = gTime - World::SWAP * (.2f + .2f * (k % 4)), t->going = k++ % 3 == 0;
    game.draw(seen, 0, scr.fb, scr.w, scr.h, 1), grab("every_melt");
  }
  if (wanted("stands")) {
    const fair::Stand &S = fair::stand(0);
    people_();
    stand({S.at(S.deep * 3 + .25f), S.floor(3), fair::AZ - 6}, 0, 1);
    taken("every_stands");
  }
  if (wanted("fire")) {  // flames, smoke, a blast, bullets in a wall and in the road
    stand({-80, 0, 40}, 0, .3f);
    const vec3 at = hero.p + yawDir(0) * 9.f + vec3{0, 0, 2};
    const int c = cars.spawn(VK_SEDAN, at, .5f, VM_PARKED, rgb(0x1c2a48));
    own(c);
    for (int i = 0; i < 9; i++) player.bullet(hero.p + vec3{0, 1.5f, 0}, norm(vec3{1, -.05f + .02f * i, -.4f + .07f * i}), 60, 35, 0, -1);
    fires.pour(hero.p + vec3{5, 0, -3}, 1, 0), fires.light(hero.p + vec3{5, 0, -3}, 1, 0);
    steady(1.5f);
    taken("every_fire");
    cars.explode(c, DR_PLAYER);
    steady(.25f);
    taken("every_blast");
    steady(1);
    taken("every_smoke");
  }
  if (wanted("scope")) {
    stand({796, 0, 640}, -90, .3f);
    arm(WP_SNIPER);
    key(K_AIM, true), steady(1.2f);
    taken("every_scope");
    key(K_AIM, false);
  }
  if (wanted("chase") || wanted("tape") || wanted("menus")) {  // a chase that ends at a wall, and all of it once more from the tape
    quiet();
    alone = false, dummy = -2, traffic.level = 1;
    sky();
    const vec3 at{796, 0, 900};
    W.stream(at, {0, 0, 0}, true);
    const int c = seat(VK_SEDAN, at, -PI / 2, 14);
    mcam.init = false, mcam.yaw = -PI / 2;
    police.raise(3, 3);
    key(K_UP, true), steady(3);
    sky(), taken("every_chase");
    const int wall = block(cars.v[c].p + yawDir(cars.v[c].yaw()) * 16.f, 0, 9, .5f, 4);
    steady(2.5f);
    unblock(wall);
    key(K_UP, false), hands(0, 0), steady(1);
    sky(), taken("every_dent");
    game.startReplay();
    for (int k = 0; k < 6 && game.mode == Game::REPLAY; k++) steady(k ? 1.3f : .5f), taken(fmt("every_tape%d", k), 1);
    if (game.mode == Game::REPLAY) game.endReplay();
    game.mode = Game::PAUSE, front.openPause();
    play(.3f), taken("every_pause");
    front.go(Front::OPTIONS), play(.3f), taken("every_options");
    front.openMap(false), play(.3f), taken("every_map");
    game.mode = Game::PLAY, dummy = -1;
  }
  if (wanted("end")) {  // the last picture of him: everything but him is soft
    stand({796, 0, 640}, -90, .5f);
    hero.hurt(9), steady(1.2f);
    taken("every_end");
    steady(8);
  }
  if (hour > 6 && hour < 18 && !rain && wanted("title")) {
    quiet();
    front.title = true, game.mode = Game::TITLE, front.go(Front::HOME);
    for (int k = 0; k < (int)Front::legs().size(); k++) {
      front.leg = k - 1, front.legT = 1e9f, front.fly(0);
      front.legT = 4, front.t = 9;
      play(.1f), taken(fmt("every_title%d", k));
    }
    front.title = false, front.leg = -1, game.mode = Game::PLAY;
  }
  W.whole = false;
}
}  // namespace lab
