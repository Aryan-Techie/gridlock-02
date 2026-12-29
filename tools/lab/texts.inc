// lab shaders <folder> [game]: the text of every shader as the driver has got it, a file for each, named after what it draws. With LAB_ES=1 LAB_TIER=0 that is what a phone gets, and with
// GRIDLOCK_EXT=docs/reports/phone/gl-extensions-of-the-phone.txt this very phone. For a second compiler (tools/shaders/es_check.sh) and for the one that knows what a shader costs
// (tools/shaders/malioc.py). Folders: game, the game's own picture; looks, those of the speed test (bench_looks.inc), unless the second word is "game"; phone, those of the phone's renderer, and nothing else:
// with GRIDLOCK_PHONE=1.
#include <sys/stat.h>
namespace lab {
static int writeTexts(const std::string &dir, GLuint prog, const std::string &name) {
  static const auto attached = (void(APIENTRY *)(GLuint, GLsizei, GLsizei *, GLuint *))gwGL("glGetAttachedShaders");
  static const auto source = (void(APIENTRY *)(GLuint, GLsizei, GLsizei *, char *))gwGL("glGetShaderSource");
  GLuint s[4];
  GLsizei n = 0;
  attached(prog, 4, &n, s);  // the game has thrown them away, but as long as the program lives they do
  for (GLsizei i = 0; i < n; i++) {
    GLint kind = 0, len = 0;
    glGetShaderiv(s[i], 0x8B4F, &kind), glGetShaderiv(s[i], 0x8B88, &len);  // what it is, how long its text is
    std::string t((size_t)std::max(1, len), 0);
    source(s[i], len, nullptr, &t[0]);
    std::string file = name;
    std::replace(file.begin(), file.end(), ' ', '_');
    FILE *f = fopen((dir + "/" + file + (kind == GL_FRAGMENT_SHADER ? ".frag" : ".vert")).c_str(), "w");
    if (!f) gwFail(("cannot write to " + dir).c_str());
    fputs(t.c_str(), f), fclose(f);
  }
  return (int)n;
}
static void shaderTexts(const std::string &dir, bool looks) {
  const std::string game = dir + (R.phone ? "/phone" : "/game"), look = dir + "/looks";
  mkdir(dir.c_str(), 0755), mkdir(game.c_str(), 0755);
  std::map<GLuint, std::string> name;
  static const char *const FAMILY[FM_N] = {"base", "ground", "wall", "rich", "cut", "pane"};
  for (int f = 0; f < FM_N; f++) name[R.scene[f].id] = FAMILY[f], name[R.low[f].id] = std::string("mirror ") + FAMILY[f];
  const std::pair<const char *, const Prog *> OTHER[] = {{"depth", &R.depth}, {"depth cut", &R.depthCut}, {"sky", &R.sky}, {"particles", &R.part}, {"rain", &R.rainP}, {"depth resolve", &R.linz}, {"half", &R.half},
                                                         {"reflections", &R.ssr}, {"reflection mean", &R.ssrAvg}, {"reflection mix", &R.ssrMix}, {"air light", &R.air}, {"halos", &R.haloP}, {"resolve", &R.resolve},
                                                         {"exposure meter", &R.meter}, {"occlusion", &R.ao}, {"blur", &R.blur}, {"glow down", &R.down}, {"glow up", &R.up}, {"last pass", &R.post}, {"ui", &R.ui},
                                                         {"ink", &ink.prog}, {"plan", &chart.prog}};
  for (auto &q : OTHER) name[q.second->id] = q.first;
  if (R.phone) pocket.made("phone sitting", VS_SITTING, FS_SITTING, "");  // at the start it takes the portraits of the trees and is thrown away
  for (auto &q : pocket.names) name[q.second] = q.first.substr(6);  // each is called "phone ..."
  static const auto is = (GLboolean(APIENTRY *)(GLuint))gwGL("glIsProgram");
  int n = 0;
  for (GLuint id = 1; id < 4000; id++)  // all there are, so that a new one is not forgotten here
    if (is(id)) n += writeTexts(game, id, name.count(id) ? name[id] : fmt("program %u", id));
  printf("%d texts of the %s\n", n, R.phone ? "phone's renderer" : "game");
  if (!looks || R.phone) return;
  mkdir(look.c_str(), 0755);
  auto &L = trial::looks;
  if (!L.ready()) gwFail("the looks cannot be made");
  n = writeTexts(look, L.last[0].id, "last pass, copy") + writeTexts(look, L.last[1].id, "last pass, colours") + writeTexts(look, L.sky[0].id, "sky");
  trial::Order o;
  o.read("looks");
  auto all = L.tries(o.look);
  all.insert(all.begin(), {{"", "", "flat"}, {"", "", o.look}});
  std::map<std::string, int> seen_;
  for (auto &q : all) {
    const std::string w = L.look(q.words).shader;
    if (seen_[w]++) continue;
    const std::string at = look + "/" + w.substr(1);
    mkdir(at.c_str(), 0755);
    if (L.has(w, "still")) {  // all else of it is as without that word
      const auto q_ = L.swifts(q.words);
      if (!q_) gwFail(("this look cannot be made: " + q.words).c_str());
      static const char *const WHAT[] = {"solid", "glass", "depth"};
      for (int k = 0; k < 3; k++)
        for (int one = 0; one < 2; one++) n += writeTexts(at, (*q_)[k][one].id, std::string(WHAT[k]) + (one ? " thing" : " city")), glDeleteProgram((*q_)[k][one].id);
      continue;
    }
    const auto d = L.dress(q.words);
    if (!d) gwFail(("this look cannot be made: " + q.words).c_str());
    n += writeTexts(at, (*d)[FM_WALL].id, "solid") + writeTexts(at, (*d)[FM_CUT].id, "cut") + writeTexts(at, (*d)[FM_PANE].id, "glass");
    L.drop(*d);
  }
  L.end();
  printf("%d texts of %zu looks\n", n, seen_.size());
}
}  // namespace lab
