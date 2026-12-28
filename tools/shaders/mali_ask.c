// Hands pairs of shaders (name.vert, name.frag) to the OpenGL ES driver that is there and says the name of each first; what the driver has to say about them comes behind it. Belongs to mali.sh.
#include <EGL/egl.h>
#include <GLES3/gl31.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *text(const char *path) {
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  const long n = ftell(f);
  rewind(f);
  char *b = calloc((size_t)n + 1, 1);
  const size_t got = fread(b, 1, (size_t)n, f);
  fclose(f);
  return got == (size_t)n ? b : NULL;
}
static void ask(const char *vert, const char *frag, const char *name) {
  const char *t[2] = {text(vert), text(frag)};
  if (!t[0] || !t[1]) return;
  fprintf(stderr, "ASK %s\n", name);
  const GLuint p = glCreateProgram();
  GLint ok;
  char log[2000];
  for (int k = 0; k < 2; k++) {
    const GLuint s = glCreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
    glShaderSource(s, 1, &t[k], NULL), glCompileShader(s), glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) glGetShaderInfoLog(s, sizeof log, NULL, log), fprintf(stderr, "REFUSED %s\n", log);
    glAttachShader(p, s);
  }
  glLinkProgram(p), glGetProgramiv(p, GL_LINK_STATUS, &ok);
  if (!ok) glGetProgramInfoLog(p, sizeof log, NULL, log), fprintf(stderr, "REFUSED %s\n", log);
}
static void folder(const char *dir, size_t root) {
  struct dirent **e;
  const int n = scandir(dir, &e, NULL, alphasort);
  for (int i = 0; i < n; i++) {
    char p[4096], v[4096];
    if (e[i]->d_name[0] == '.') continue;
    const size_t l = (size_t)snprintf(p, sizeof p, "%s/%s", dir, e[i]->d_name);
    if (e[i]->d_type == DT_DIR) {
      folder(p, root);
    } else if (l > 5 && !strcmp(p + l - 5, ".frag")) {
      snprintf(v, sizeof v, "%.*s.vert", (int)(l - 5), p);
      char name[4096];
      snprintf(name, sizeof name, "%.*s", (int)(l - 5 - root), p + root);
      ask(v, p, name);
    }
  }
}
int main(int n, char **a) {
  const EGLDisplay d = eglGetPlatformDisplay(0x31DD, EGL_DEFAULT_DISPLAY, NULL);  // no window anywhere
  const EGLint version[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 1, EGL_NONE};
  if (n != 2 || !eglInitialize(d, NULL, NULL) || !eglBindAPI(EGL_OPENGL_ES_API)) return 1;
  const EGLContext c = eglCreateContext(d, NULL, EGL_NO_CONTEXT, version);
  if (!c || !eglMakeCurrent(d, NULL, NULL, c)) return 1;
  fprintf(stderr, "DRIVER %s\n", glGetString(GL_RENDERER));
  folder(a[1], strlen(a[1]) + 1);
  return 0;
}
