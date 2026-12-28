// Two things that phones have and Mesa has not, made here out of what it has, so that what is written for phones can be tried and looked at:
//   GL_EXT_multisampled_render_to_texture2: four samples a point that live in the tile while one draws, and of which one point comes out. Here they lie in a picture of their own, which is merged
//     into the texture when one turns to another target.
//   GL_EXT_fragment_shading_rate: one colour for several points. Here only what is asked for is written down, and for which target.
// It also counts what costs a phone much and shows in no picture: depth that is stored though nobody reads it, and a target one comes back to without clearing it, so that it is fetched again.
// LAB_MESA=1 leaves all this out.
namespace lab {
namespace tile {
typedef void *(*Get)(const char *);
static Get get_ = nullptr;
static const char *const MORE[] = {"GL_EXT_multisampled_render_to_texture", "GL_EXT_multisampled_render_to_texture2", "GL_EXT_fragment_shading_rate"};
struct Fb {
  GLuint tex[2] = {}, buf[2] = {};  // colour and depth: where they are to come out, and the four samples
  GLint w = 0, h = 0;
  bool thrown[2] = {}, wiped = false, drawn = false;  // since one has turned to it
};
static std::map<GLuint, Fb> all;
static struct Did {
  int merged = 0, stored = 0, fetched = 0;  // pictures that came out of the tile, depth that did too, and targets that were not cleared at the start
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
  GLint was = 0, form = 0;
  glGetIntegerv_(0x8069, &was), glBindTexture_(GL_TEXTURE_2D, tex);
  glGetTexLevelParameteriv_(GL_TEXTURE_2D, 0, 0x1000, &f.w), glGetTexLevelParameteriv_(GL_TEXTURE_2D, 0, 0x1001, &f.h), glGetTexLevelParameteriv_(GL_TEXTURE_2D, 0, 0x1003, &form);
  glBindTexture_(GL_TEXTURE_2D, (GLuint)was);
  if (!f.buf[k]) glGenRenderbuffers_(1, &f.buf[k]);
  glBindRenderbuffer_(GL_RENDERBUFFER, f.buf[k]), glRenderbufferStorageMultisample_(GL_RENDERBUFFER, n, (GLenum)form, f.w, f.h);
  glFramebufferRenderbuffer_(t, at, GL_RENDERBUFFER, f.buf[k]);
  f.tex[k] = tex;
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
    if (f != all.end()) f->second.thrown[w == GL_DEPTH_ATTACHMENT] = true;
    glInvalidateFramebuffer_(t, 1, &w);
  }
}
static void APIENTRY wipe(GLbitfield b) {
  REAL(PFNGLCLEARPROC, glClear);
  if (const auto f = all.find(now); f != all.end() && b & GL_COLOR_BUFFER_BIT && b & GL_DEPTH_BUFFER_BIT) f->second.wiped = f->second.drawn = true;
  glClear_(b);
}
static void APIENTRY number(GLenum what, GLint *o) {
  REAL(PFNGLGETINTEGERVPROC, glGetIntegerv);
  glGetIntegerv_(what, o);
  if (what == GL_NUM_EXTENSIONS) *o += 3;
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
static void APIENTRY elementsOf(GLenum m, GLsizei n, GLenum t, const void *p, GLsizei k) {
  REAL(PFNGLDRAWELEMENTSINSTANCEDPROC, glDrawElementsInstanced);
  paint(), glDrawElementsInstanced_(m, n, t, p, k);
}
#undef REAL
static void *phone(const char *n) {
  static const std::pair<const char *, void *> MINE[] = {{"glBindFramebuffer", (void *)bind}, {"glDeleteFramebuffers", (void *)away}, {"glInvalidateFramebuffer", (void *)drop}, {"glClear", (void *)wipe},
                                                         {"glGetIntegerv", (void *)number}, {"glGetStringi", (void *)word}, {"glFramebufferTexture2DMultisampleEXT", (void *)attach}, {"glShadingRateEXT", (void *)share},
                                                         {"glDrawArrays", (void *)arrays}, {"glDrawArraysInstanced", (void *)arraysOf}, {"glDrawElements", (void *)elements}, {"glDrawElementsInstanced", (void *)elementsOf}};
  for (auto &q : MINE)
    if (!strcmp(n, q.first)) return q.second;
  return get_(n);
}
}  // namespace tile
}  // namespace lab
