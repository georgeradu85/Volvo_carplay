/* share.c - memory that the processor and the graphics both see. A picture of the decoder is copied into it once (video.c), beside the drawing, and the
 * graphics read it from there (screen.c). Without it each picture is copied a second time, by OpenGL, on the thread that draws the window.
 *
 * The memory comes from the unit's GraphicsLib.dll, as that of the live map does (plane.c). The unit's EGL makes an image of it: what it wants to be told
 * is width, height, format and address; format 2 is four bytes a dot, blue first. nis057489 found that out, and it runs in CarPlay Core in a car.
 *
 * On trial until it has shown some pictures. If two starts have ended badly meanwhile, or a test picture comes out wrong, it is not used again. */
#include "unit.h"

enum { PIXMAP = 0x30B0, PRESERVED = 0x30D2, END = 0x3038, FOUR_BYTES = 2, OBJECT = 0x400 };
#define GUARD 0x5AFE0B1Du
typedef struct { u32 body[OBJECT / 4], guard[4]; } object;

static struct {
  void *(*reserve)(int, int, u32 *); int (*release)(void *); u32 (*where)(void *);
  void (*view_make)(void *), (*view_end)(void *); int (*view)(void *, u32, u32, u32 *), (*view_close)(void *);
  void *display, *(*image)(void *, void *, unsigned, void *, const int *); unsigned (*image_end)(void *, void *);
} f;
static struct { void *piece, *image; u8 *mem; int made, open; object view __attribute__((aligned(64))); } part[SHARE_PICTURES];

/* ---- what earlier starts have found ---- */
static volatile int state = SHARE_NEW;
static int trying;
static void path(wchar_t *w, const wchar_t *name) { wsprintfW(w, L"%s%s", g_data, name); }
static void note(const wchar_t *name, char c)
{
  wchar_t w[320];
  DWORD put;
  path(w, name);
  if (!c) { DeleteFileW(w); return; }
  HANDLE h = CreateFileW(w, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL | 0x80000000u, 0);     /* FILE_FLAG_WRITE_THROUGH */
  if (h == INVALID_HANDLE_VALUE) return;
  WriteFile(h, &c, 1, &put, 0);
  FlushFileBuffers(h);
  CloseHandle(h);
}
static char noted(const wchar_t *name)
{
  wchar_t w[320];
  DWORD n = 0;
  path(w, name);
  if (!ihu_file_exists(w)) return 0;
  u8 *t = ihu_read_file(w, &n);
  char c = t && n ? (char)t[0] : '9';
  if (t) ihu_free(t);
  return c;
}
int share_state(void) { return state; }
void share_check(void)                                 /* at the start */
{
  char was = noted(L"share.txt"), bad = noted(L"share.try");
  state = was == 'g' ? SHARE_GOOD : was == 'b' ? SHARE_BAD : SHARE_NEW;
  if (bad && state == SHARE_NEW) {
    trying = bad - '0';
    LOGE("[share] a start ended while shared memory was new, for the %s time", trying > 1 ? "second" : "first");
    if (trying > 1) share_found(0);
  }
  LOG("[share] shared memory for pictures: %s", state == SHARE_GOOD ? "good, by an earlier start" : state == SHARE_BAD ? "not used, by an earlier start" : "to be tried");
}
void share_found(int good)
{
  state = good ? SHARE_GOOD : SHARE_BAD;
  note(L"share.txt", good ? 'g' : 'b');
  note(L"share.try", 0);
  if (!good && g_set.fps == 60) {                      /* copied twice, 60 a second are too much for the thread that draws. Who chooses them by hand after this gets them */
    LOG("[share] so 30 pictures a second are asked for");
    g_set.fps = 30;
    settings_save();
  }
}

/* ---- the memory ---- */
static int look_up(void)
{
  HANDLE g = dll_load("GraphicsLib.dll"), e = dll_load("libEGL.dll");
  if (!g || !e) return 0;
  f.reserve = dll_function(g, "NGFX_CreatePixmapSurface"); f.release = dll_function(g, "NGFX_DeletePixmapSurface");
  f.where = dll_function(g, "?GetCurrent3DRenderAddress@NSurface@@QAAKXZ");
  f.view_make = dll_function(g, "??0NUGMAccess@@QAA@XZ"); f.view_end = dll_function(g, "??1NUGMAccess@@UAA@XZ");
  f.view = dll_function(g, "?Open@NUGMAccess@@QAAHKKPAK@Z"); f.view_close = dll_function(g, "?Close@NUGMAccess@@QAAHXZ");
  void *(*display)(void) = dll_function(e, "eglGetCurrentDisplay"), *(*find)(const char *) = dll_function(e, "eglGetProcAddress");
  if (!f.reserve || !f.release || !f.where || !f.view_make || !f.view_end || !f.view || !f.view_close || !display || !find) return 0;
  f.image = (void *(*)(void *, void *, unsigned, void *, const int *))find("eglCreateImageKHR");
  f.image_end = (unsigned (*)(void *, void *))find("eglDestroyImageKHR");
  f.display = display();
  return f.image && f.image_end && f.display;
}

static int one(int i)
{
  static const int keep[] = { PRESERVED, 1, END };
  u32 about[8] = { 0 }, at = 0, phys;
  part[i].piece = f.reserve(SHARE_ROW / 4, SHARE_ALL, about);
  if (!part[i].piece) { LOGE("[share] no memory for picture %d", i); return 0; }
  phys = f.where(part[i].piece);
  if (about[0] != SHARE_ROW / 4 || about[1] != SHARE_ALL || !about[3] || about[3] & 15 || !phys || phys & 15) { LOGE("[share] the memory is not as expected: %u x %u at %x, %x", about[0], about[1], about[3], phys); return 0; }
  for (int k = 0; k < 4; k++) part[i].view.guard[k] = GUARD;
  f.view_make(part[i].view.body); part[i].made = 1;
  part[i].open = f.view(part[i].view.body, phys, SHARE_ROW * SHARE_ALL, &at) == 1;
  for (int k = 0; k < 4; k++) if (part[i].view.guard[k] != GUARD) { LOGE("[share] the memory object is larger than expected"); return 0; }
  if (!part[i].open || !at || at & 15) { LOGE("[share] the memory cannot be written"); return 0; }
  part[i].mem = (u8 *)(size_t)at;
  u32 pixmap[4] = { SHARE_ROW / 4, SHARE_ALL, FOUR_BYTES, about[3] };
  part[i].image = f.image(f.display, 0, PIXMAP, pixmap, keep);
  if (!part[i].image) part[i].image = f.image(f.display, 0, PIXMAP, pixmap, 0);
  if (!part[i].image) { LOGE("[share] EGL makes no image of the memory"); return 0; }
  return 1;
}

int share_open(void)                                   /* on the thread that draws, with its context */
{
  if (state == SHARE_BAD) return 0;
  if (state == SHARE_NEW) { note(L"share.try", (char)('1' + trying)); }
  int ok = look_up();
  for (int i = 0; ok && i < SHARE_PICTURES; i++) ok = one(i);
  if (!ok) share_close();
  return ok;
}
void share_close(void)                                 /* nobody may write there or draw from there any more */
{
  for (int i = 0; i < SHARE_PICTURES; i++) {
    if (part[i].image) f.image_end(f.display, part[i].image);
    if (part[i].open) f.view_close(part[i].view.body);
    if (part[i].made) f.view_end(part[i].view.body);
    if (part[i].piece) f.release(part[i].piece);
    memset(&part[i], 0, sizeof part[i]);
  }
  note(L"share.try", 0);
}
void *share_image(int i) { return part[i].image; }
u8 *share_memory(int i) { return part[i].mem; }
