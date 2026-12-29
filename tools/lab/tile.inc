// Two things that phones have and Mesa has not, made here out of what it has, so that what is written for phones can be tried and looked at:
//   GL_EXT_multisampled_render_to_texture2: four samples a point that live in the tile while one draws, and of which one point comes out. Here they lie in a picture of their own, which is merged
//     into the texture when one turns to another target. The depth may lie in a texture or in a renderbuffer, which no one can read afterwards.
//   GL_EXT_fragment_shading_rate: one colour for several points. Here only what is asked for is written down, and for which target.
// It also counts what costs a phone much and shows in no picture: depth that is stored though nobody reads it, a target one comes back to without clearing it, so that it is fetched again, and what
// android/es.cpp asks the driver by itself. And it writes down every pass: what was cleared or thrown away before the first thing was drawn, and what after the last one.
// LAB_MESA=1 leaves all this out.
namespace lab {
namespace tile {
typedef void *(*Get)(const char *);
static Get get_ = nullptr;
static const char *const MORE[] = {"GL_EXT_multisampled_render_to_texture", "GL_EXT_multisampled_render_to_texture2", "GL_EXT_fragment_shading_rate"};
struct Fb {
  GLuint tex[2] = {}, buf[2] = {};  // colour and depth: where they are to come out, and the four samples
  GLint w = 0, h = 0;
  bool inside = false, thrown[2] = {}, wiped = false, drawn = false;  // inside: its depth, and a stencil with it, is a renderbuffer whose samples live in the tile. The rest: since one has turned to it
};
static std::map<GLuint, Fb> all;
struct Turn {  // a pass: from the moment one turns to a target until one turns to another
  GLuint fb = 0;
  GLbitfield wiped = 0;          // what has been cleared, from edge to edge, before anything was drawn
  std::set<GLenum> fresh, gone;  // what has been thrown away before, and after the last thing that was drawn
  long draws = 0;
};
static std::vector<Turn> turns;
static std::set<GLuint> tiled;  // renderbuffers whose samples live in the tile
static struct Did {
  int merged = 0, stored = 0, fetched = 0;  // pictures that came out of the tile, depth that did too, and targets that were not cleared at the start
  int asked = 0, moved = 0;                 // questions to the driver, each of which may make it wait; and how often a buffer of corners was made to begin somewhere else
  std::map<GLuint, int> coarse;             // how often a target was drawn with less than a colour for every point
} did;
static GLuint now = 0, helper = 0;
static GLenum rate = 0x96A6;
template <class F>
static F real(const char *n) {
  return (F)get_(n);
}
#define REAL(T, n) static const auto n##_ = real<T>(#n)
static void leave() {
  const auto i = all.find(now);
  if (i == all.end() || !i->second.drawn) return;
  did.stored += i->second.inside && !i->second.thrown[1];
  REAL(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer);
  REAL(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D);
  REAL(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer);
  REAL(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers);
  Fb &f = i->second;
  if (!helper) glGenFramebuffers_(1, &helper);
  for (int k = 0; k < 2; k++) {
    if (!f.tex[k] || f.thrown[k]) continue;
    (k ? did.stored : did.merged)++;
    glBindFramebuffer_(GL_READ_FRAMEBUFFER, now), glBindFramebuffer_(GL_DRAW_FRAMEBUFFER, helper);
    for (int j = 0; j < 2; j++) glFramebufferTexture2D_(GL_DRAW_FRAMEBUFFER, j ? GL_DEPTH_ATTACHMENT : GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, j == k ? f.tex[k] : 0, 0);
    glBlitFramebuffer_(0, 0, f.w, f.h, 0, 0, f.w, f.h, k ? GL_DEPTH_BUFFER_BIT : GL_COLOR_BUFFER_BIT, GL_NEAREST);
  }
}
static void APIENTRY bind(GLenum t, GLuint f) {
  REAL(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer);
  if (t != GL_READ_FRAMEBUFFER && f != now) {
    leave(), now = f;
    turns.push_back({f});
    if (const auto i = all.find(f); i != all.end()) i->second.thrown[0] = i->second.thrown[1] = i->second.wiped = i->second.drawn = false;
  }
  glBindFramebuffer_(t, f);
}
static void APIENTRY attach(GLenum t, GLenum at, GLenum, GLuint tex, GLint, GLsizei n) {
  REAL(PFNGLGETINTEGERVPROC, glGetIntegerv);
  REAL(PFNGLBINDTEXTUREPROC, glBindTexture);
  REAL(PFNGLGETTEXLEVELPARAMETERIVPROC, glGetTexLevelParameteriv);
  REAL(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers);
  REAL(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer);
  REAL(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC, glRenderbufferStorageMultisample);
  REAL(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer);
  const int k = at == GL_DEPTH_ATTACHMENT;
  Fb &f = all[now];
  GLint was = 0, wasBuffer = 0, form = 0;
  glGetIntegerv_(0x8069, &was), glGetIntegerv_(0x8CA7, &wasBuffer), glBindTexture_(GL_TEXTURE_2D, tex);
  glGetTexLevelParameteriv_(GL_TEXTURE_2D, 0, 0x1000, &f.w), glGetTexLevelParameteriv_(GL_TEXTURE_2D, 0, 0x1001, &f.h), glGetTexLevelParameteriv_(GL_TEXTURE_2D, 0, 0x1003, &form);
  glBindTexture_(GL_TEXTURE_2D, (GLuint)was);
  if (!f.buf[k]) glGenRenderbuffers_(1, &f.buf[k]);
  glBindRenderbuffer_(GL_RENDERBUFFER, f.buf[k]), glRenderbufferStorageMultisample_(GL_RENDERBUFFER, n, (GLenum)form, f.w, f.h);
  glFramebufferRenderbuffer_(t, at, GL_RENDERBUFFER, f.buf[k]), glBindRenderbuffer_(GL_RENDERBUFFER, (GLuint)wasBuffer);
  f.tex[k] = tex;
}
static void APIENTRY room(GLenum t, GLsizei n, GLenum form, GLsizei w, GLsizei h) {
  REAL(PFNGLGETINTEGERVPROC, glGetIntegerv);
  REAL(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC, glRenderbufferStorageMultisample);
  GLint id = 0;
  glGetIntegerv_(0x8CA7, &id), tiled.insert((GLuint)id);  // GL_RENDERBUFFER_BINDING
  glRenderbufferStorageMultisample_(t, n, form, w, h);
}
static void APIENTRY attachBuffer(GLenum t, GLenum at, GLenum kind, GLuint id) {
  REAL(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer);
  if (tiled.count(id)) all[now].inside = true;
  glFramebufferRenderbuffer_(t, at, kind, id);
}
static void APIENTRY away(GLsizei n, const GLuint *id) {
  REAL(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers);
  REAL(PFNGLDELETERENDERBUFFERSPROC, glDeleteRenderbuffers);
  for (GLsizei i = 0; i < n; i++) {
    if (const auto f = all.find(id[i]); f != all.end()) glDeleteRenderbuffers_(2, f->second.buf), all.erase(f);
    if (id[i] == now) now = 0;
  }
  glDeleteFramebuffers_(n, id);
}
static void APIENTRY drop(GLenum t, GLsizei n, const GLenum *what) {
  REAL(PFNGLINVALIDATEFRAMEBUFFERPROC, glInvalidateFramebuffer);
  const auto f = all.find(now);
  for (GLsizei i = 0; i < n; i++) {
    const GLenum w = now && what[i] == 0x1800 ? GL_COLOR_ATTACHMENT0 : what[i];  // the window of the lab is a target like any other
    if (f != all.end() && w != GL_STENCIL_ATTACHMENT) f->second.thrown[w == GL_DEPTH_ATTACHMENT] = true;
    if (!turns.empty()) (turns.back().draws ? turns.back().gone : turns.back().fresh).insert(w);
    glInvalidateFramebuffer_(t, 1, &w);
  }
}
static void APIENTRY wipe(GLbitfield b) {
  REAL(PFNGLCLEARPROC, glClear);
  REAL(GLboolean(APIENTRY *)(GLenum), glIsEnabled);
  const auto f = all.find(now);
  const GLbitfield need = GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | (f != all.end() && f->second.inside ? GL_STENCIL_BUFFER_BIT : 0);  // some fetch all of it for the sake of a stencil that was forgotten
  if (f != all.end() && (b & need) == need) f->second.wiped = f->second.drawn = true;
  if (!turns.empty() && !turns.back().draws && !glIsEnabled_(GL_SCISSOR_TEST)) turns.back().wiped |= b;
  glClear_(b);
}
static void APIENTRY number(GLenum what, GLint *o) {
  REAL(PFNGLGETINTEGERVPROC, glGetIntegerv);
  did.asked++, glGetIntegerv_(what, o);
  if (what == GL_NUM_EXTENSIONS) *o += 3;
}
static void APIENTRY numberOf(GLenum what, GLuint i, GLint *o) {
  REAL(void(APIENTRY *)(GLenum, GLuint, GLint *), glGetIntegeri_v);
  did.asked++, glGetIntegeri_v_(what, i, o);
}
static void APIENTRY begins(GLuint place, GLuint buffer, GLintptr at, GLsizei step) {
  REAL(void(APIENTRY *)(GLuint, GLuint, GLintptr, GLsizei), glBindVertexBuffer);
  did.moved++, glBindVertexBuffer_(place, buffer, at, step);
}
static const GLubyte *APIENTRY word(GLenum what, GLuint i) {
  REAL(PFNGLGETSTRINGIPROC, glGetStringi);
  REAL(PFNGLGETINTEGERVPROC, glGetIntegerv);
  static GLint n = 0;
  if (!n) glGetIntegerv_(GL_NUM_EXTENSIONS, &n);
  return what == GL_EXTENSIONS && i >= (GLuint)n && i < (GLuint)n + 3 ? (const GLubyte *)MORE[i - (GLuint)n] : glGetStringi_(what, i);
}
static void APIENTRY share(GLenum r) { rate = r; }
// Whatever draws. The first time after one has turned to a target is when a phone fetches what was there, if it was not cleared
static void paint() {
  if (rate != 0x96A6) did.coarse[now]++;
  if (!turns.empty()) turns.back().draws++, turns.back().gone.clear();
  if (const auto f = all.find(now); f != all.end() && !f->second.drawn) f->second.drawn = true, did.fetched += !f->second.wiped;
}
static void APIENTRY arrays(GLenum m, GLint a, GLsizei n) {
  REAL(PFNGLDRAWARRAYSPROC, glDrawArrays);
  paint(), glDrawArrays_(m, a, n);
}
static void APIENTRY arraysOf(GLenum m, GLint a, GLsizei n, GLsizei k) {
  REAL(PFNGLDRAWARRAYSINSTANCEDPROC, glDrawArraysInstanced);
  paint(), glDrawArraysInstanced_(m, a, n, k);
}
static void APIENTRY elements(GLenum m, GLsizei n, GLenum t, const void *p) {
  REAL(PFNGLDRAWELEMENTSPROC, glDrawElements);
  paint(), glDrawElements_(m, n, t, p);
}
static void APIENTRY elementsFrom(GLenum m, GLsizei n, GLenum t, const void *p, GLint base) {
  REAL(PFNGLDRAWELEMENTSBASEVERTEXPROC, glDrawElementsBaseVertex);
  paint(), glDrawElementsBaseVertex_(m, n, t, p, base);
}
static void APIENTRY elementsOf(GLenum m, GLsizei n, GLenum t, const void *p, GLsizei k) {
  REAL(PFNGLDRAWELEMENTSINSTANCEDPROC, glDrawElementsInstanced);
  paint(), glDrawElementsInstanced_(m, n, t, p, k);
}
#undef REAL
static void *phone(const char *n) {
  static const std::pair<const char *, void *> MINE[] = {{"glBindFramebuffer", (void *)bind}, {"glDeleteFramebuffers", (void *)away}, {"glInvalidateFramebuffer", (void *)drop}, {"glClear", (void *)wipe},
                                                         {"glGetIntegerv", (void *)number}, {"glGetStringi", (void *)word}, {"glFramebufferTexture2DMultisampleEXT", (void *)attach}, {"glShadingRateEXT", (void *)share},
                                                         {"glDrawArrays", (void *)arrays}, {"glDrawArraysInstanced", (void *)arraysOf}, {"glDrawElements", (void *)elements}, {"glDrawElementsInstanced", (void *)elementsOf},
                                                         {"glDrawElementsBaseVertex", (void *)elementsFrom}, {"glGetIntegeri_v", (void *)numberOf}, {"glBindVertexBuffer", (void *)begins}, {"glRenderbufferStorageMultisampleEXT", (void *)room}, {"glFramebufferRenderbuffer", (void *)attachBuffer}};
  for (auto &q : MINE)
    if (!strcmp(n, q.first)) return q.second;
  return get_(n);
}
}  // namespace tile
}  // namespace lab
