/* screen.c - the phone's picture, two OpenGL ES 2 textures (brightness, and colour in pairs), drawn over Qt's own drawing.
 *
 * Once the unit has shown that it can (try_shared), the decoder's pictures lie in memory that the graphics read themselves (share.c), and nothing is handed
 * over any more. Such a picture is one texture, whose dots are four bytes of it side by side: four brightnesses, or two pairs of colours, which lie behind
 * the brightnesses. The graphics cannot mix neighbours in it by themselves, so the shader does, for both.
 *
 * It runs inside Qt's afterRendering signal, with Qt's context current, and leaves every setting as it was. The
 * functions are looked up in the library that the unit's Qt itself uses. None that takes a float is called: the
 * unit's libraries want those in other registers than this compiler puts them. */
#include "unit.h"

enum {
  TRIANGLE_STRIP = 5, UNSIGNED_BYTE = 0x1401, FLOAT = 0x1406, LUMINANCE = 0x1909, LUMINANCE_ALPHA = 0x190A, TEXTURE_2D = 0x0DE1, LINEAR = 0x2601, CLAMP = 0x812F,
  MAG = 0x2800, MIN = 0x2801, WRAP_S = 0x2802, WRAP_T = 0x2803, BLEND = 0x0BE2, DEPTH = 0x0B71, SCISSOR = 0x0C11, CULL = 0x0B44,
  STENCIL = 0x0B90, VIEWPORT = 0x0BA2, PROGRAM = 0x8B8D, ARRAY_BUFFER = 0x8892, ARRAY_BINDING = 0x8894, TEXTURE0 = 0x84C0,
  ACTIVE = 0x84E0, TEX_BINDING = 0x8069, ATTRIB_ENABLED = 0x8622, FRAGMENT = 0x8B30, VERTEX = 0x8B31, COMPILED = 0x8B81, LINKED = 0x8B82,
  RGBA = 0x1908, NEAREST = 0x2600, FRAMEBUFFER = 0x8D40, FRAMEBUFFER_BINDING = 0x8CA6, COLOUR_0 = 0x8CE0, COMPLETE = 0x8CD5,
  ALIGNMENT = 0x0CF5, BLEND_DST = 0x80C8, BLEND_SRC, BLEND_DST_ALPHA, BLEND_SRC_ALPHA, ONE = 1, ONE_MINUS_ALPHA = 0x0303
};

#define GL(X) \
  X(unsigned, CreateShader, (unsigned)) X(void, ShaderSource, (unsigned, int, const char *const *, const int *)) \
  X(void, CompileShader, (unsigned)) X(void, GetShaderiv, (unsigned, unsigned, int *)) X(void, GetShaderInfoLog, (unsigned, int, int *, char *)) \
  X(unsigned, CreateProgram, (void)) X(void, AttachShader, (unsigned, unsigned)) X(void, BindAttribLocation, (unsigned, unsigned, const char *)) \
  X(void, LinkProgram, (unsigned)) X(void, GetProgramiv, (unsigned, unsigned, int *)) X(void, UseProgram, (unsigned)) \
  X(int, GetUniformLocation, (unsigned, const char *)) X(void, Uniform1i, (int, int)) X(void, Uniform2fv, (int, int, const float *)) \
  X(void, GenTextures, (int, unsigned *)) X(void, BindTexture, (unsigned, unsigned)) X(void, ActiveTexture, (unsigned)) \
  X(void, TexParameteri, (unsigned, unsigned, int)) X(void, PixelStorei, (unsigned, int)) \
  X(void, TexImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void *)) \
  X(void, TexSubImage2D, (unsigned, int, int, int, int, int, unsigned, unsigned, const void *)) \
  X(void, Viewport, (int, int, int, int)) X(void, GetIntegerv, (unsigned, int *)) X(unsigned char, IsEnabled, (unsigned)) \
  X(void, BlendFuncSeparate, (unsigned, unsigned, unsigned, unsigned)) \
  X(void, Enable, (unsigned)) X(void, Disable, (unsigned)) X(void, BindBuffer, (unsigned, unsigned)) \
  X(void, GetVertexAttribiv, (unsigned, unsigned, int *)) X(void, EnableVertexAttribArray, (unsigned)) X(void, DisableVertexAttribArray, (unsigned)) \
  X(void, VertexAttribPointer, (unsigned, int, unsigned, unsigned char, int, const void *)) X(void, DrawArrays, (unsigned, int, int)) \
  X(unsigned, GetError, (void))
#define X(ret, name, args) static ret (*gl##name) args;
GL(X)
#undef X
/* only for shared memory: without them it goes on as before */
#define GL_SHARE(X) \
  X(void, EGLImageTargetTexture2DOES, (unsigned, void *)) X(void, GenFramebuffers, (int, unsigned *)) X(void, BindFramebuffer, (unsigned, unsigned)) \
  X(void, FramebufferTexture2D, (unsigned, unsigned, unsigned, unsigned, int)) X(unsigned, CheckFramebufferStatus, (unsigned)) \
  X(void, DeleteFramebuffers, (int, const unsigned *)) X(void, DeleteTextures, (int, const unsigned *)) X(void, Finish, (void)) \
  X(void, ReadPixels, (int, int, int, int, unsigned, unsigned, void *))
#define X(ret, name, args) static ret (*gl##name) args;
GL_SHARE(X)
#undef X

static volatile int px, py, pw, ph, shown = 10000, holes[5];       /* shown: how much of its height; holes: two centres and the radius */
static volatile u32 place_seq, holes_seq;
static int state;                                      /* 0 not set up, 1 ready, -1 it cannot be done */
static unsigned texture[2], shared_texture[SHARE_PICTURES];
typedef struct { unsigned id; int part, size, hole[3]; } drawer;
static drawer packed[2], shared[2];                    /* the second leaves the holes out */
enum { AFTER = 30, PROVEN = 100 };                     /* so many pictures the old way first; so many good ones, and it is kept */
static int way;                                        /* 0: handed over; 1: shared, on trial or known; -1: not in this run */
static struct { u32 n, sum; } took[2];                 /* ms of the drawing thread, by way */
static lock drawing;
static int begun, closed;
static int tex_w, tex_h;
volatile unsigned screen_drawn;

int screen_start(void)
{
  HANDLE dll = LoadLibraryW(L"libGLESv2.dll");
  if (!dll) { LOGE("[screen] libGLESv2.dll cannot be loaded, error %u", GetLastError()); return 0; }
#define X(ret, name, args) if (!(gl##name = GetProcAddressW(dll, L"gl" L## #name))) { LOGE("[screen] no gl%s", #name); return 0; }
  GL(X)
#undef X
  if (share_state() == SHARE_BAD) way = -1;
#define X(ret, name, args) if (!(gl##name = GetProcAddressW(dll, L"gl" L## #name))) { LOG("[screen] no gl%s: no shared memory", #name); way = -1; }
  GL_SHARE(X)
#undef X
  lock_init(&drawing);
  begun = 1;
  return 1;
}

void screen_place(int x, int y, int w, int h, int part)
{
  u32 s = __atomic_load_n(&place_seq, __ATOMIC_RELAXED);
  __atomic_store_n(&place_seq, s + 1, __ATOMIC_RELEASE);
  __sync_synchronize();
  px = x; py = y; pw = w; ph = h; shown = part;
  __atomic_store_n(&place_seq, s + 2, __ATOMIC_RELEASE);
}
void screen_holes(int x1, int y1, int x2, int y2, int r)
{
  u32 s = __atomic_load_n(&holes_seq, __ATOMIC_RELAXED);
  __atomic_store_n(&holes_seq, s + 1, __ATOMIC_RELEASE);
  __sync_synchronize();
  holes[0] = x1; holes[1] = y1; holes[2] = x2; holes[3] = y2; holes[4] = r;
  __atomic_store_n(&holes_seq, s + 2, __ATOMIC_RELEASE);
}

static const char vertex_text[] =
  "attribute highp vec2 p; uniform highp vec2 part; varying highp vec2 v;"
  "void main() { v = vec2(p.x * 0.5 + 0.5, 0.5 - p.y * 0.5) * part; gl_Position = vec4(p, 0.0, 1.0); }";
static const char fragment_text[] =                    /* BT.601, 16 to 235 */
  "uniform sampler2D y; uniform sampler2D c; varying highp vec2 v;"
  "void main() {"
  "  mediump float l = (texture2D(y, v).r - 0.0627) * 1.1644; mediump vec2 d = texture2D(c, v).ra - 0.502;"
  "  gl_FragColor = vec4(l + 1.596 * d.y, l - 0.3918 * d.x - 0.813 * d.y, l + 2.0172 * d.x, 1.0);"
  "}";

static const char holes_text[] =                       /* the same, with a soft edge to the holes */
  "precision mediump float; uniform sampler2D y; uniform sampler2D c; uniform highp vec2 a; uniform highp vec2 b; uniform highp vec2 r; varying highp vec2 v;"
  "void main() {"
  "  mediump float l = (texture2D(y, v).r - 0.0627) * 1.1644; mediump vec2 d = texture2D(c, v).ra - 0.502;"
  "  highp float far = min(distance(gl_FragCoord.xy, a), distance(gl_FragCoord.xy, b)); mediump float k = clamp(far - r.x + 0.5, 0.0, 1.0);"
  "  gl_FragColor = vec4(clamp(vec3(l + 1.596 * d.y, l - 0.3918 * d.x - 0.813 * d.y, l + 2.0172 * d.x), 0.0, 1.0) * k, k);"
  "}";

/* 192 x 1344 dots of four bytes: SHARE_ROW / 4 and SHARE_ALL; the colours begin in row 896, SHARE_ROWS. BYTES: how the four come out, in the order of the
 * memory. at: in dots of the picture, counted from the middle of the first one */
#define SHARE_HEAD "precision mediump float; uniform sampler2D y; uniform highp vec2 size; varying highp vec2 v;" \
  "vec4 four(highp float column, highp float row) { return texture2D(y, vec2((column + 0.5) / 192.0, (row + 0.5) / 1344.0)).BYTES; }" \
  "float bright(highp vec2 p) {" \
  "  p = clamp(p, vec2(0.0), size - 1.0);" \
  "  highp float c = floor((p.x + 0.5) / 4.0), k = p.x - c * 4.0; vec4 t = four(c, p.y);" \
  "  return k < 1.5 ? (k < 0.5 ? t.x : t.y) : (k < 2.5 ? t.z : t.w);" \
  "}" \
  "vec2 tint(highp vec2 p) {" \
  "  p = clamp(p, vec2(0.0), size * 0.5 - 1.0);" \
  "  highp float c = floor((p.x + 0.5) / 2.0); vec4 t = four(c, 896.0 + p.y);" \
  "  return p.x - c * 2.0 < 0.5 ? t.xy : t.zw;" \
  "}" \
  "vec3 dot_of_it() {" \
  "  highp vec2 at = v * size - 0.5, b = floor(at), f = at - b;" \
  "  float l = mix(mix(bright(b), bright(b + vec2(1.0, 0.0)), f.x), mix(bright(b + vec2(0.0, 1.0)), bright(b + vec2(1.0, 1.0)), f.x), f.y);" \
  "  at = v * size * 0.5 - 0.5; b = floor(at); f = at - b;" \
  "  vec2 d = mix(mix(tint(b), tint(b + vec2(1.0, 0.0)), f.x), mix(tint(b + vec2(0.0, 1.0)), tint(b + vec2(1.0, 1.0)), f.x), f.y) - 0.502;" \
  "  l = (l - 0.0627) * 1.1644;" \
  "  return clamp(vec3(l + 1.596 * d.y, l - 0.3918 * d.x - 0.813 * d.y, l + 2.0172 * d.x), 0.0, 1.0);" \
  "}"
#define SHARE_WHOLE "void main() { gl_FragColor = vec4(dot_of_it(), 1.0); }"
#define SHARE_HOLES "uniform highp vec2 a; uniform highp vec2 b; uniform highp vec2 r;" \
  "void main() {" \
  "  highp float far = min(distance(gl_FragCoord.xy, a), distance(gl_FragCoord.xy, b)); float k = clamp(far - r.x + 0.5, 0.0, 1.0);" \
  "  gl_FragColor = vec4(dot_of_it() * k, k);" \
  "}"
#define SHARE_TEXTS(bytes) { "#define BYTES " bytes "\n" SHARE_HEAD SHARE_WHOLE, "#define BYTES " bytes "\n" SHARE_HEAD SHARE_HOLES }
static const char *const share_text[2][2] = { SHARE_TEXTS("bgra"), SHARE_TEXTS("rgba") };

static unsigned shader(unsigned kind, const char *text)
{
  static char why[256];
  int ok = 0;
  unsigned s = glCreateShader(kind);
  glShaderSource(s, 1, &text, 0);
  glCompileShader(s);
  glGetShaderiv(s, COMPILED, &ok);
  if (!ok) { glGetShaderInfoLog(s, sizeof why, 0, why); LOGE("[screen] shader: %s", why); }
  return ok ? s : 0;
}

static int make(drawer *d, const char *text)
{
  int ok = 0;
  unsigned v = shader(VERTEX, vertex_text), f = shader(FRAGMENT, text), p;
  d->id = 0;
  if (v && f) {
    p = glCreateProgram();
    glAttachShader(p, v);
    glAttachShader(p, f);
    glBindAttribLocation(p, 0, "p");
    glLinkProgram(p);
    glGetProgramiv(p, LINKED, &ok);
  }
  if (!ok) return 0;
  glUseProgram(p);
  glUniform1i(glGetUniformLocation(p, "y"), 0);
  int c = glGetUniformLocation(p, "c");
  if (c >= 0) glUniform1i(c, 1);
  d->id = p; d->part = glGetUniformLocation(p, "part"); d->size = glGetUniformLocation(p, "size");
  d->hole[0] = glGetUniformLocation(p, "a"); d->hole[1] = glGetUniformLocation(p, "b"); d->hole[2] = glGetUniformLocation(p, "r");
  return 1;
}

static void new_texture(unsigned *t, int filter)
{
  glGenTextures(1, t);
  glBindTexture(TEXTURE_2D, *t);
  glTexParameteri(TEXTURE_2D, MIN, filter);
  glTexParameteri(TEXTURE_2D, MAG, filter);
  glTexParameteri(TEXTURE_2D, WRAP_S, CLAMP);
  glTexParameteri(TEXTURE_2D, WRAP_T, CLAMP);
}

static int set_up(void)
{
  if (!make(&packed[0], fragment_text)) { LOGE("[screen] the shaders do not compile or link"); return -1; }
  if (!make(&packed[1], holes_text)) LOGE("[screen] the shaders with the holes do not compile or link");      /* then the buttons lie under the picture, and still work */
  new_texture(&texture[0], LINEAR); new_texture(&texture[1], LINEAR);
  LOG("[screen] set up, OpenGL error %u", glGetError());
  return 1;
}

static const float corners[] = { -1, -1, 1, -1, -1, 1, 1, 1 };
static void whole_viewport(void)
{
  glBindBuffer(ARRAY_BUFFER, 0);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 2, FLOAT, 0, 0, corners);
  glDrawArrays(TRIANGLE_STRIP, 0, 4);
}

/* ---- shared memory is tried out first: pictures of our own, drawn where nobody sees them, by the program that is to be used, and looked at dot by dot ---- */
enum { TEST_W = 256, TEST_H = 32, BLOCK = 32 };        /* the colours change every BLOCK dots only; next to such a change they are mixed, and not looked at */
static int test_l(int x, int y, int n) { return 20 + (x * 13 + y * 29 + n * 57) % 210; }
static int test_c(int x, int second, int n) { return 70 + (x / BLOCK * 37 + second * 50 + n * 23) % 120; }
static int limited(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
static int off(int a, int b) { return a > b ? a - b : b - a; }
static int test_right(int which, int n, u8 *got)
{
  static u8 row[TEST_W];
  static const float whole[2] = { 1, 1 }, size[2] = { TEST_W, TEST_H };
  u8 *to = share_memory(which);
  int wrong = 0, most = 0;
  for (int y = 0; y < TEST_H; y++) { for (int x = 0; x < TEST_W; x++) row[x] = (u8)test_l(x, y, n); copy_fast(to + y * SHARE_ROW, row, TEST_W); }
  for (int x = 0; x < TEST_W; x++) row[x] = (u8)test_c(x, x & 1, n);
  for (int y = 0; y < TEST_H / 2; y++) copy_fast(to + (SHARE_ROWS + y) * SHARE_ROW, row, TEST_W);
  __sync_synchronize();
  (void)*(volatile u8 *)(to + (SHARE_ROWS + TEST_H / 2 - 1) * SHARE_ROW);
  glUseProgram(shared[0].id);
  glUniform2fv(shared[0].part, 1, whole);
  glUniform2fv(shared[0].size, 1, size);
  glBindTexture(TEXTURE_2D, shared_texture[which]);
  glViewport(0, 0, TEST_W, TEST_H);
  whole_viewport();
  memset(got, 0, TEST_W * TEST_H * 4);
  glReadPixels(0, 0, TEST_W, TEST_H, RGBA, UNSIGNED_BYTE, got);
  for (int y = 0; y < TEST_H; y++) for (int x = 0; x < TEST_W; x++) {
    if (x % BLOCK < 2 || x % BLOCK >= BLOCK - 2) continue;
    const u8 *g = got + ((TEST_H - 1 - y) * TEST_W + x) * 4;      /* OpenGL counts from the bottom */
    int l = (test_l(x, y, n) - 16) * 298, u = test_c(x, 0, n) - 128, v = test_c(x, 1, n) - 128;
    int d = off(g[0], limited((l + 409 * v) / 256)), e = off(g[1], limited((l - 100 * u - 208 * v) / 256)), h = off(g[2], limited((l + 516 * u) / 256));
    if (e > d) d = e;
    if (h > d) d = h;
    if (d > 8) wrong++;
    if (d > most) most = d;
  }
  if (wrong) LOG("[share] test picture %d: %d dots are wrong, by %d at most", n, wrong, most);
  return !wrong;
}

static unsigned errors(void) { unsigned e = 0; for (int i = 0; i < 10; i++) { unsigned k = glGetError(); if (!k) break; e = k; } return e; }

static void try_shared(void)                           /* on the drawing thread, between two pictures */
{
  u32 t = GetTickCount();
  int good = 0, was = 0;
  unsigned frame = 0, into = 0, e;
  u8 *got = ihu_alloc(TEST_W * TEST_H * 4);
  way = -1;
  if (!got) return;
  errors();
  if (!share_open()) { ihu_free(got); LOG("[share] not used"); share_found(0); return; }
  glActiveTexture(TEXTURE0);
  for (int i = 0; i < SHARE_PICTURES; i++) { new_texture(&shared_texture[i], NEAREST); glEGLImageTargetTexture2DOES(TEXTURE_2D, share_image(i)); }
  e = errors();
  glGetIntegerv(FRAMEBUFFER_BINDING, &was);
  new_texture(&into, NEAREST);
  glTexImage2D(TEXTURE_2D, 0, RGBA, TEST_W, TEST_H, 0, RGBA, UNSIGNED_BYTE, 0);
  glGenFramebuffers(1, &frame);
  glBindFramebuffer(FRAMEBUFFER, frame);
  glFramebufferTexture2D(FRAMEBUFFER, COLOUR_0, TEXTURE_2D, into, 0);
  if (e) LOG("[share] OpenGL does not take the images: error %x", e);
  else if (glCheckFramebufferStatus(FRAMEBUFFER) != COMPLETE) LOG("[share] it cannot be tried out");
  else for (int order = 0; order < 2 && !good; order++) {
    if (!make(&shared[0], share_text[order][0]) || !test_right(0, 0, got)) continue;
    good = 1;                                          /* the others too, and the first with something else in it: is it read anew each time? */
    for (int i = 1; i <= SHARE_PICTURES && good; i++) good = test_right(i % SHARE_PICTURES, i, got);
    if (good && packed[1].id) good = make(&shared[1], share_text[order][1]);
    if (good) LOG("[share] the graphics read it as they should, order %d", order);
    break;
  }
  glBindFramebuffer(FRAMEBUFFER, (unsigned)was);
  glDeleteFramebuffers(1, &frame);
  glDeleteTextures(1, &into);
  ihu_free(got);
  if ((e = errors())) { LOG("[share] OpenGL error %x", e); good = 0; }
  if (good) { way = 1; video_share(1); }
  else { glDeleteTextures(SHARE_PICTURES, shared_texture); glFinish(); share_close(); share_found(0); }
  LOG("[share] %s, after %u ms", good ? "in use from now on" : "not used", GetTickCount() - t);
}

/* after each new picture: is it proven, and is it worth it? */
static void judge(int by, u32 ms)
{
  took[by].n++; took[by].sum += ms;
  if (!by) { if (!way && took[0].n >= AFTER && !old_unit()) try_shared(); return; }
  if (took[1].n != PROVEN || !took[0].n) return;
  LOG("[share] ms of the drawing thread for 100 pictures: %u, handed over %u", took[1].sum * 100 / took[1].n, took[0].sum * 100 / took[0].n);
  int worse = took[1].sum * took[0].n > (took[0].sum + 2 * took[0].n) * took[1].n;      /* by more than 2 ms a picture */
  if (share_state() == SHARE_NEW || worse) share_found(!worse);      /* worse: not from the next start on */
}

static void draw(void)
{
  static const unsigned switches[] = { BLEND, DEPTH, SCISSOR, CULL, STENCIL };
  static u32 told, slow;
  int fresh = 0, x = 0, y = 0, w = 0, h = 0, sh = 10000, r = 0, h0 = 0, h1 = 0, h2 = 0, h3 = 0;
  int which = -1, cw = 0, ch = 0, view[4], prog, buffer, unit, bound, bound1, attrib, align, mix[4], ok = 0;
  for (int tries = 0; tries < 4; tries++) {
    u32 s1 = __atomic_load_n(&place_seq, __ATOMIC_ACQUIRE);
    if (s1 & 1) continue;
    x = px; y = py; w = pw; h = ph; sh = shown;
    __sync_synchronize();
    if (__atomic_load_n(&place_seq, __ATOMIC_ACQUIRE) == s1) { ok = 1; break; }
  }
  if (!ok) return;
  ok = 0;
  for (int tries = 0; tries < 4; tries++) {
    u32 s1 = __atomic_load_n(&holes_seq, __ATOMIC_ACQUIRE);
    if (s1 & 1) continue;
    h0 = holes[0]; h1 = holes[1]; h2 = holes[2]; h3 = holes[3]; r = holes[4];
    __sync_synchronize();
    if (__atomic_load_n(&holes_seq, __ATOMIC_ACQUIRE) == s1) { ok = 1; break; }
  }
  if (!ok) r = 0;
  unsigned char on[5];
  const u8 *uv = 0;
  if (state < 0 || w <= 0 || h <= 0) return;
  const u8 *luma = video_take(&uv, &cw, &ch, &fresh, &which);
  if (!luma) return;
  u32 t = GetTickCount();

  glGetIntegerv(VIEWPORT, view);
  glGetIntegerv(PROGRAM, &prog);
  glGetIntegerv(ARRAY_BINDING, &buffer);
  glGetIntegerv(ACTIVE, &unit);
  glGetIntegerv(ALIGNMENT, &align);
  glActiveTexture(TEXTURE0 + 1);
  glGetIntegerv(TEX_BINDING, &bound1);
  glActiveTexture(TEXTURE0);
  glGetIntegerv(TEX_BINDING, &bound);
  glGetVertexAttribiv(0, ATTRIB_ENABLED, &attrib);
  for (int i = 0; i < 5; i++) if ((on[i] = glIsEnabled(switches[i]))) glDisable(switches[i]);

  int first = !state;
  if (first) state = set_up();
  if (state > 0) {
    int with = r > 0 && (which >= 0 ? shared : packed)[1].id;
    const drawer *d = &(which >= 0 ? shared : packed)[with];
    float part[2] = { 1.0f, (float)sh / 10000.0f };
    glUseProgram(d->id);
    glUniform2fv(d->part, 1, part);
    if (which >= 0) { const float size[2] = { (float)cw, (float)ch }; glUniform2fv(d->size, 1, size); }
    if (with) {
      float a[2] = { (float)h0, (float)(view[3] - h1) }, b[2] = { (float)h2, (float)(view[3] - h3) }, c[2] = { (float)r, 0 };
      glUniform2fv(d->hole[0], 1, a); glUniform2fv(d->hole[1], 1, b); glUniform2fv(d->hole[2], 1, c);
      for (int i = 0; i < 4; i++) glGetIntegerv((unsigned)(BLEND_DST + i), &mix[i]);
      glBlendFuncSeparate(ONE, ONE_MINUS_ALPHA, ONE, ONE_MINUS_ALPHA);
      glEnable(BLEND);
    }
    glPixelStorei(ALIGNMENT, 4);
    if (which >= 0) { glActiveTexture(TEXTURE0); glBindTexture(TEXTURE_2D, shared_texture[which]); }
    else {
      int news = cw != tex_w || ch != tex_h;
      glActiveTexture(TEXTURE0 + 1);
      glBindTexture(TEXTURE_2D, texture[1]);
      if (news) glTexImage2D(TEXTURE_2D, 0, LUMINANCE_ALPHA, cw / 2, ch / 2, 0, LUMINANCE_ALPHA, UNSIGNED_BYTE, uv);
      else if (fresh) glTexSubImage2D(TEXTURE_2D, 0, 0, 0, cw / 2, ch / 2, LUMINANCE_ALPHA, UNSIGNED_BYTE, uv);
      glActiveTexture(TEXTURE0);
      glBindTexture(TEXTURE_2D, texture[0]);
      if (news) glTexImage2D(TEXTURE_2D, 0, LUMINANCE, cw, ch, 0, LUMINANCE, UNSIGNED_BYTE, luma);
      else if (fresh) glTexSubImage2D(TEXTURE_2D, 0, 0, 0, cw, ch, LUMINANCE, UNSIGNED_BYTE, luma);
      if (news) { tex_w = cw; tex_h = ch; LOG("[screen] textures of %dx%d, OpenGL error %u", cw, ch, glGetError()); }
    }
    glViewport(x, view[3] - y - h, w, h);            /* OpenGL counts from the bottom */
    whole_viewport();
    if (with) { glDisable(BLEND); glBlendFuncSeparate((unsigned)mix[1], (unsigned)mix[0], (unsigned)mix[3], (unsigned)mix[2]); }
    if (fresh) { screen_drawn++; video_drawn(); }
    if (first) LOG("[screen] first picture drawn at %d,%d %dx%d, window %dx%d, OpenGL error %u", x, y, w, h, view[2], view[3], glGetError());
    if (fresh && !first) judge(which >= 0, GetTickCount() - t);      /* it may change the program, the viewport and the textures: all of these are put back below */
  }

  if (!attrib) glDisableVertexAttribArray(0);
  for (int i = 0; i < 5; i++) if (on[i]) glEnable(switches[i]);
  glPixelStorei(ALIGNMENT, align);
  glActiveTexture(TEXTURE0 + 1);
  glBindTexture(TEXTURE_2D, (unsigned)bound1);
  glActiveTexture(TEXTURE0);
  glBindTexture(TEXTURE_2D, (unsigned)bound);
  glActiveTexture((unsigned)unit);
  glBindBuffer(ARRAY_BUFFER, (unsigned)buffer);
  glUseProgram((unsigned)prog);
  glViewport(view[0], view[1], view[2], view[3]);
  t = GetTickCount() - t;
  if (t > 25) slow++;
  if (++told == 600) { LOGD("[screen] of 600 pictures %u took more than 25 ms to hand to OpenGL", slow); told = slow = 0; }
}

void screen_draw(void)
{
  if (!begun) return;
  lock_in(&drawing);
  if (!closed) draw();
  lock_out(&drawing);
}

void screen_end(void)
{
  if (!begun) return;
  lock_in(&drawing); closed = 1; lock_out(&drawing);
  if (way <= 0) return;
  video_share(0);
  Sleep(50);                                           /* the graphics may be reading the last one still */
  share_close();
}
