/* tests/graph30_test.c - core/graph30.c on the PC, against stand-ins for the unit's filters, its COM and its display library.
 * The stand-ins do what was read out of the unit's files, and are strict about the order. So this shows that graph30.c does what it
 * should with them, not that the unit behaves like them. Built and run by tests/test_graph30.py.
 *
 * By Salru13 and KxP, for Android Auto+ (https://github.com/aaayd/SensusAndroidAutoPlus), changed for CarPlay. */
#include "../core/graph30.c"
#include <stdio.h>
#include <stdarg.h>

static int fails, checks;
static char said[1 << 16], calls[1 << 14];
static void check(const char *what, int ok) { checks++; printf("%s %s\n", ok ? "ok   " : "FAIL ", what); if (!ok) fails++; }
static void called(const char *f, ...) { va_list a; va_start(a, f); vsnprintf(calls + strlen(calls), sizeof calls - strlen(calls) - 1, f, a); va_end(a); }

/* ---- what internal.h promises ---- */
const wchar_t *g_data = L"";
void log_line(int level, const char *f, ...)
{
  char t[600]; va_list a; (void)level;
#ifdef _WIN32
  for (char *p = (char *)f; (p = strstr(p, "%S")); ) p[1] = 'l', memmove(p + 3, p + 2, strlen(p + 2) + 1), p[2] = 's';
#endif
  va_start(a, f); vsnprintf(t, sizeof t, f, a); va_end(a);
  if (strlen(said) + strlen(t) + 2 < sizeof said) { strcat(said, t); strcat(said, "\n"); }
}
static size_t synced;                                 /* how much of `said` was on the disk */
void log_sync(void) { synced = strlen(said); }
int fmt(char *out, int cap, const char *f, ...) { va_list a; va_start(a, f); int n = vsnprintf(out, (size_t)cap, f, a); va_end(a); return n; }
static int blocks;
void *ihu_alloc(size_t n) { InterlockedIncrement((LONG *)&blocks); return calloc(1, n); }
void ihu_free(void *p) { InterlockedDecrement((LONG *)&blocks); free(p); }
static DWORD WINAPI thread_door(void *p) { return ((DWORD (*)(void *))p)(0); }
HANDLE thread_start(const char *name, DWORD (*fn)(void *), void *arg, DWORD stack, int priority) { DWORD id; (void)name; (void)arg; (void)priority; return CreateThread(0, stack, thread_door, (void *)fn, 0, &id); }

/* the one file: LEFT_OPEN */
static int file_there, file_word;
#define FILE_H ((HANDLE)0x7777)
HANDLE fake_create(const wchar_t *name, DWORD a, DWORD b, void *c, DWORD d, DWORD e, HANDLE f) { (void)name; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; file_there = 1; file_word = 0x55555555; return FILE_H; }
BOOL fake_write(HANDLE h, const void *p, DWORD n, DWORD *put, void *o) { (void)h; (void)o; memcpy(&file_word, p, n < 4 ? n : 4); *put = n; return 1; }
BOOL fake_delete(const wchar_t *name) { (void)name; file_there = 0; return 1; }
#undef CloseHandle
BOOL fake_close(HANDLE h) { return h == FILE_H ? 1 : CloseHandle(h); }
BOOL ihu_file_exists(LPCWSTR path) { (void)path; return file_there; }
void *ihu_read_file(LPCWSTR path, DWORD *size) { int *v = ihu_alloc(4); (void)path; *v = file_word; *size = 4; return v; }

/* ---- the display ---- */
static volatile int the_mode = 2, surfaces;
static void *d_make(void *o) { return o; }
static void d_end(void *o) { (void)o; }
/* the camera comes in the worst moments: right before our picture goes up, and right after the old mode has been put back */
static int before_up(void);
static volatile int comes_at_up, comes_at_back;
static int d_get(void *o) { (void)o; if (comes_at_up && before_up()) { comes_at_up = 0; the_mode = 7; } return the_mode; }
static int d_set(void *o, int m) { (void)o; called("set %d;", m); the_mode = m; if (comes_at_back && m == 2) { comes_at_back = 0; the_mode = 7; } return 1; }
static void *d_surface(void *o) { surfaces++; return o; }
static void d_surface_end(void *o) { (void)o; surfaces--; }
static void d_show(void *o, int x, int y, int w, int h, int a, int b, int c, int d) { (void)o; called("show %d,%d,%d,%d,%d%d%d%d;", x, y, w, h, a, b, c, d); }
static void d_hide(void *o, int how) { (void)o; called("hide %d;", how); }
static void d_disp(void *o, int n) { (void)o; called("disp %d;", n); }
static void d_init(void *o) { (void)o; called("init;"); }

/* ---- COM and the filters: every object is one of these, and every method goes through method() ---- */
enum { GRAPH = 1, DEC, REN, BAG, ENUM, DEC_IN, DEC_OUT, REN_IN, REN_MEM, DEC_MEM, BASIC, WINDOW, OUT_SAMPLE, KINDS };
typedef struct thing { void **vt; int kind, refs, at; } thing;
static thing things[KINDS];
static struct {
  int com, made, offer_w, join, only_true, silent, stubborn, second, stops, stop_hangs, slow, unsynced, leak_events, hang, runs[2], style, dest[4], shape[2], told_w, got, in_w, in_h, bad_stream, order_bad;
  u32 address, last;
  void *relay, *relay_mem;
  HANDLE events, player;                               /* player: the unit's own one, which has the decoder and the renderer while this is there */
} W;
static void *p_make(void *o, u32 n) { (void)n; return o; }
static void p_end(void *o) { (void)o; }
static u32 p_stop(void *o)
{
  (void)o; called("player stop;");
  if (!W.stops && synced != strlen(said)) W.unsynced++;
  if (W.stop_hangs) Sleep(INFINITE);
  if (W.stops++) return (u32)W.second;
  if (!W.stubborn && W.player) { CloseHandle(W.player); W.player = 0; }
  return 0;
}
static u32 picture_address = 0x40000000;
static thing *of(int kind) { things[kind].kind = kind; return &things[kind]; }
static hr query(thing *o, const guid *g, void **out)
{
  thing *t = 0;
  if (is(g, &IUNK) || (o->kind == GRAPH && is(g, &IGRAPH)) || ((o->kind == DEC || o->kind == REN) && is(g, &IFILTER)) || (o->kind >= DEC_IN && o->kind <= REN_IN && is(g, &IPIN))) t = o;
  else if (o->kind == DEC && is(g, &IBAG)) t = of(BAG);
  else if (o->kind == REN && is(g, &IBASICV)) t = of(BASIC);
  else if (o->kind == REN && is(g, &IWINDOW)) t = of(WINDOW);
  else if (o->kind == REN_IN && is(g, &IMEMIN)) t = of(REN_MEM);
  else if (o->kind == DEC_IN && is(g, &IMEMIN)) t = of(DEC_MEM);
  *out = t;
  if (!t) return E_NOIF;
  t->refs++;
  return 0;
}
static hr decode(void *sample)
{
  u8 *d = 0; int n = M(sample, 11)(sample), key = !M(sample, 7)(sample);
  static u32 word;
  M(sample, 3, u8 **)(sample, &d);
  for (int at = 0; at < n; ) { u32 k = (u32)d[at] << 24 | d[at + 1] << 16 | d[at + 2] << 8 | d[at + 3]; if (!k || at + 4 + (int)k > n) { W.bad_stream++; return 0; } at += 4 + (int)k; }
  if (!W.got && (!key || (d[4] & 31) != 7)) W.order_bad++;     /* the first one must be whole, with the stream's settings in front */
  W.got++;
  if (W.runs[0] != 2 || W.runs[1] != 2) { W.order_bad++; return 0; }
  if (W.silent) return 0;
  if (W.slow) Sleep((DWORD)W.slow);
  word = picture_address;
  of(OUT_SAMPLE)->at = (int)&word;
  hr r = M(W.relay_mem, 6, void *)(W.relay_mem, of(OUT_SAMPLE));
  if (word != picture_address) W.order_bad++;                   /* the address must be as it was afterwards */
  return r;
}
static int method(thing *o, int i, int a, int b, int c, int d)
{
  if (i == 0) return query(o, (const guid *)a, (void **)b);
  if (i == 1) return ++o->refs;
  if (i == 2) return --o->refs;
  if ((o->kind == DEC || o->kind == REN) && (i == 5 || i == 6) && synced != strlen(said)) W.unsynced++;     /* a step is on the disk before it is taken */
  if (W.player && (o->kind == DEC || o->kind == REN) && (i == 5 || i == 6)) W.order_bad++;     /* never run beside the unit's own player */
  switch (o->kind * 100 + i) {
  case GRAPH * 100 + 3: called("add %d;", ((thing *)a)->kind); ((thing *)a)->refs++; return 0;
  case GRAPH * 100 + 4: ((thing *)a)->refs--; return 0;
  case GRAPH * 100 + 9: return 0;
  case DEC * 100 + 4: case REN * 100 + 4: W.runs[o->kind - DEC] = 0; called("stop %d;", o->kind); return 0;
  case DEC * 100 + 5: case REN * 100 + 5: if (W.hang == o->kind) Sleep(INFINITE); W.runs[o->kind - DEC] = 1; called("pause %d;", o->kind); return 0;
  case DEC * 100 + 6: case REN * 100 + 6: W.runs[o->kind - DEC] = 2; called("run %d;", o->kind); return 0;
  case DEC * 100 + 10: case REN * 100 + 10: of(ENUM)->at = o->kind == DEC ? DEC_IN : REN_IN; of(ENUM)->refs++; *(void **)a = of(ENUM); return 0;
  case BAG * 100 + 4: called("mode %d;", **(int **)(b + 8)); return 0;
  case ENUM * 100 + 3: { int k = o->at; if (k != DEC_IN && k != DEC_OUT && k != REN_IN) return 1; o->at = k == DEC_IN ? DEC_OUT : 0; of(k)->refs++; *(void **)b = of(k); *(u32 *)c = 1; return 0; }
  case DEC_IN * 100 + 9: case REN_IN * 100 + 9: *(u32 *)a = 0; return 0;
  case DEC_OUT * 100 + 9: *(u32 *)a = 1; return 0;
  case DEC_IN * 100 + 4: {                               /* our pin connects to the decoder's way in */
    const media_type *t = (const media_type *)b; const video_info *v = t->p;
    if (!is(&t->sub, &H264) || v->four != 0x31637661 || (W.only_true && v->w == 960)) return (int)0x8004022A;
    W.in_w = v->w; W.in_h = v->h;
    if (W.leak_events && !W.events) W.events = CreateEventW(0, 0, 0, L"AVCDECResEvent");
    return 0; }
  case DEC_OUT * 100 + 3: {                              /* the decoder offers its picture to what it believes is the renderer */
    static media_type t; static video_info v;
    if (b && ((const video_info *)((const media_type *)b)->p)->w != W.in_w) return (int)0x8004022A;     /* its own width, or it is not its type */
    memset(&t, 0, sizeof t); memset(&v, 0, sizeof v);
    t.major = VIDS; t.sub = b ? ((const media_type *)b)->sub : NV2X; t.format = VIDEO2; t.n = sizeof v; t.p = &v; v.w = W.offer_w ? W.offer_w : W.in_w; v.h = W.in_h; v.image = (u32)(v.w * 736 * 3 / 2);
    W.relay = (void *)a;
    hr r = M(W.relay, 4, void *, const media_type *)(W.relay, o, &t);
    if (r < 0) return b || r != (hr)0x80004005 ? r : (int)0x80040207;     /* without a type E_FAIL becomes "no acceptable types" */
    r = ask(W.relay, &IMEMIN, &W.relay_mem);
    return r < 0 ? r : M(W.relay_mem, 4, void *, u32)(W.relay_mem, 0, 0); }
  case REN_MEM * 100 + 4: return 0;
  case REN_IN * 100 + 4: { const media_type *t = (const media_type *)b; const video_info *v = t->p; W.told_w = v->w; W.shape[0] = (int)v->ax; W.shape[1] = (int)v->ay;
    if (W.player) return (int)0x80004005;
    if (W.join) return W.join;
    return is(&t->sub, &NV2X) && v->four == 0x3158324E ? 0 : (int)0x8004022A; }
  case REN_IN * 100 + 5: case DEC_IN * 100 + 5: case DEC_OUT * 100 + 5: return 0;
  case BASIC * 100 + 31: if ((a | b | c | d) & 3) return (int)0x80070057; W.dest[0] = a; W.dest[1] = b; W.dest[2] = c; W.dest[3] = d; called("place %d,%d,%d,%d;", a, b, c, d); return 0;
  case WINDOW * 100 + 9: W.style = a; called("style %d;", a); return 0;
  case WINDOW * 100 + 10: *(int *)a = W.style; return 0;
  case DEC_MEM * 100 + 6: return decode((void *)a);
  case REN_MEM * 100 + 6: {
    u8 *p = 0; M((void *)a, 3, u8 **)((void *)a, &p);
    if (the_mode != 12 || W.runs[1] != 2) W.order_bad++;         /* never a picture while the plane is not ours */
    W.address = *(u32 *)p; W.last++; return 0; }
  case OUT_SAMPLE * 100 + 3: *(void **)a = (void *)o->at; return 0;
  case OUT_SAMPLE * 100 + 11: return 4;
  }
  printf("FAIL  a method nobody is known to use: kind %d, number %d\n", o->kind, i); fails++;
  return E_NOTIMP;
}
#define F(i) static int f##i(thing *o, int a, int b, int c, int d) { return method(o, i, a, b, c, d); }
F(0) F(1) F(2) F(3) F(4) F(5) F(6) F(7) F(8) F(9) F(10) F(11) F(12) F(13) F(14) F(15) F(16) F(17) F(18) F(19) F(20) F(21) F(22) F(23) F(24) F(25) F(26) F(27) F(28) F(29) F(30) F(31)
static void *table[32] = { f0, f1, f2, f3, f4, f5, f6, f7, f8, f9, f10, f11, f12, f13, f14, f15, f16, f17, f18, f19, f20, f21, f22, f23, f24, f25, f26, f27, f28, f29, f30, f31 };
static hr c_init(void *a, u32 b) { (void)a; (void)b; W.com++; return 0; }
static void c_end(void) { W.com--; }
static hr c_make(const guid *c, void *a, u32 b, const guid *i, void **out)
{
  thing *t = of(is(c, &C_GRAPH) ? GRAPH : is(c, &C_DEC) ? DEC : REN);
  (void)a; (void)b; (void)i;
  if (W.com != 1) fails++;
  W.made++; t->refs++; *out = t;
  return 0;
}
static void *c_alloc(u32 n) { return malloc(n); }
static void late_error(DWORD e) { SetLastError(e); }
static BOOL late_free(HANDLE dll) { (void)dll; return 1; }
void *dll_function(HANDLE dll, const char *name) { (void)dll; return !strcmp(name, "SetLastError") ? (void *)late_error : !strcmp(name, "FreeLibrary") ? (void *)late_free : 0; }
HANDLE fake_load(const wchar_t *name) { (void)name; return (HANDLE)1; }
void *fake_function(HANDLE dll, const wchar_t *name)
{
  static const struct { const wchar_t *name; void *f; } all[] = {
    { L"CoInitializeEx", c_init }, { L"CoUninitialize", c_end }, { L"CoCreateInstance", c_make }, { L"CoTaskMemAlloc", c_alloc },
    { L"??0NDeviceLibInitializer@@QAA@XZ", d_make }, { L"?Initialize@NDeviceLibInitializer@@QAAXXZ", d_init },
    { L"??0NVideoPlayerSystem@@QAA@K@Z", p_make }, { L"??1NVideoPlayerSystem@@UAA@XZ", p_end }, { L"?Stop@NVideoPlayerSystem@@QAAKXZ", p_stop },
    { L"??0NMonitorSystem@@QAA@XZ", d_make }, { L"??1NMonitorSystem@@UAA@XZ", d_end }, { L"?GetMonitorMode@NMonitorSystem@@QAAHXZ", d_get }, { L"?SetMonitorMode@NMonitorSystem@@QAAHH@Z", d_set },
    { L"??0NVideoSurface@@QAA@XZ", d_surface }, { L"??1NVideoSurface@@UAA@XZ", d_surface_end }, { L"?Show@NVideoSurface@@QAAXHHHHHHHH@Z", d_show },
    { L"?Hide@NVideoSurface@@QAAXH@Z", d_hide }, { L"?RequestDisp@NVideoSurface@@AAAXH@Z", d_disp } };
  (void)dll;
  for (unsigned i = 0; i < sizeof all / sizeof *all; i++) if (!wcscmp(all[i].name, name)) return all[i].f;
  return 0;
}

/* ---- a phone's stream ---- */
static u8 stream[4096]; static int bit_at;
static void put(u32 v, int n) { while (n--) { if (v >> n & 1) stream[bit_at >> 3] |= (u8)(0x80 >> (bit_at & 7)); bit_at++; } }
static void put_ue(u32 v) { int n = 0; v++; while (v >> (n + 1)) n++; put(0, n); put(v, n + 1); }
static int settings_of(int w, int h)                   /* start code, the settings for w x h, start code, the second settings */
{
  memset(stream, 0, sizeof stream); stream[3] = 1; bit_at = 32;
  put(0x67, 8); put(66, 8); put(0, 8); put(31, 8); put_ue(0); put_ue(0); put_ue(0); put_ue(0); put_ue(1); put(0, 1); put_ue((u32)(w + 15) / 16 - 1); put_ue((u32)(h + 15) / 16 - 1); put(1, 1); put(1, 1); put(0, 1); put(0, 1); put(1, 1);
  int n = (bit_at + 7) / 8;
  memcpy(stream + n, "\0\0\0\1\x68\xCE\x38\x80", 8);
  return n + 8;
}
static void picture(int whole) { u8 p[300] = { 0, 0, 0, 1, (u8)(whole ? 0x65 : 0x41), 0x88 }; memset(p + 6, 0x5A, sizeof p - 6); graph30_give(p, sizeof p); }
static int until(volatile int *what, int is_, int ms) { for (int t = 0; t < ms && *what != is_; t += 5) Sleep(5); return *what == is_; }
static int until_state(int s, int ms) { for (int t = 0; t < ms && graph30_state() != s; t += 5) Sleep(5); return graph30_state() == s; }
static int refs(void) { int n = 0; for (int i = 1; i < KINDS; i++) if (i != OUT_SAMPLE) n += things[i].refs; return n; }
static int before_up(void) { return gate && display == OFF; }
static int untouched(void) { return !strstr(calls, "show") && !strstr(calls, "disp") && !strstr(calls, "hide"); }
static void up(void) { graph30_open(1280, 720, 320, 640, 748, 856); graph30_give(stream, (u32)settings_of(1280, 720)); graph30_place(10, 56, 748, 856); picture(1); until_state(G30_PICTURE, 3000); }
static void fresh(void) { for (int i = 0; i < KINDS; i++) things[i].vt = table, things[i].refs = 0; HANDLE e = W.events; memset(&W, 0, sizeof W); W.events = e; calls[0] = said[0] = 0; }

static HANDLE pm_held, pm_release;
static DWORD WINAPI hold_renderer_lock(void *unused)
{
  (void)unused;
  WaitForSingleObject(pm, INFINITE);
  SetEvent(pm_held);
  WaitForSingleObject(pm_release, INFINITE);
  ReleaseMutex(pm);
  return 0;
}

/* core/plane.c on the real graph30.c, from the program's start on, in the order in which carplay.c's read_ring() uses the two: a picture is only taken
 * out of the ring if there is room for it, and only then is it known that a stream comes. */
#define shown plane_shown
#define let_go plane_let_go
#define show plane_show_
#define stop plane_stop_
#define start plane_start_
#define join plane_join
#undef lock_init
#undef lock_in
#undef lock_out
#define lock_init(l) ((l)->cs[0] = (int)CreateMutexW(0, 0, 0))
#define lock_in(l) WaitForSingleObject((HANDLE)(l)->cs[0], INFINITE)
#define lock_out(l) ReleaseMutex((HANDLE)(l)->cs[0])
#include "../core/plane.c"
#undef shown
#undef let_go
#undef show
#undef stop
#undef start
#undef join
volatile unsigned video_pictures;
volatile int video_failed;
void touch_stack(int pages) { (void)pages; }
static int from_ring(const u8 *p, u32 n, int begins)   /* 1: it could be taken */
{
  if (plane_way.room() <= 1) return 0;
  if (begins) { plane_way.start(748, 856, 0, 0, 748, 856); plane_way.place(10, 56, 748, 856); }
  plane_way.push(p, n, 0, begins);
  return 1;
}
static int first_picture(void)
{
  u8 p[300] = { 0, 0, 0, 1, 0x65, 0x88 };
  memset(p + 6, 0x5A, sizeof p - 6);
  fresh();
  plane_way.found(); plane_way.round(1); plane_way.anew();
  for (int again = 0; again < 2; again++) {
    unsigned before = video_pictures;
    p[4] = 0x65;
    check(again ? "a second stream: there is room" : "the very first picture: there is room for it, though nothing has been made yet", from_ring(stream, (u32)settings_of(748, 856), 1) && from_ring(p, sizeof p, 0));
    p[4] = 0x41;
    for (int i = 0; i < 200 && video_pictures < before + 5; i++) { Sleep(20); if (i < 10) from_ring(p, sizeof p, 0); plane_way.round(1); }
    check("and it is shown", video_pictures >= before + 5 && !video_failed && the_mode == 12);
    plane_way.stop(); plane_way.place(0, 0, 0, 0);
    for (int i = 0; i < 100 && shut_for != asked; i++) Sleep(20);
    check("then the display is as it was", the_mode == 2 && !refs());
  }
  plane_way.closed(); check("the end", the_mode == 2 && !blocks && !file_there);
  printf("%d checks, %d failed\n", checks, fails);
  if (fails) printf("%s\n%s\n", calls, said);
  return fails != 0;
}

int main(int argc, char **argv)
{
  (void)argv;
  setvbuf(stdout, 0, _IONBF, 0);                       /* what was checked is seen even if the rest hangs */
  if (argc > 1) return first_picture();                /* a run of its own: nothing may have been made before */
  int n;

  /* 0: the run before died with its picture up */
  fresh(); file_there = 1; file_word = 2; the_mode = 12; graph30_check();
  check("a run that died with its picture up: the display gets its old mode back, and nothing is left up", the_mode == 2 && !graph30_covered() && file_word == -1);
  file_there = 1; file_word = 2; the_mode = 12; comes_at_back = 1; CloseHandle(pm); pm = 0; been_up = mode = 0; graph30_check();
  check("the camera comes just then: its surface is left alone", !comes_at_back && the_mode == 7 && graph30_covered());
  the_mode = 2; graph30_tidy(); check("and when it has gone CarPlay can be asked for again", !graph30_covered());
  file_there = 0; plane_state = been_up = mode = 0;

  /* 1: a good day */
  fresh();
  check("opens: joined", graph30_open(1280, 720, 320, 640, 748, 856) == 1 && graph30_state() == G30_READY);
  check("the display's library was started once, and nothing else was done to the display", !strcmp(calls, "init;add 2;mode 1;add 3;") || !strcmp(calls, "init;mode 1;add 2;add 3;"));
  check("the decoder was promised the whole stream, the renderer the middle of it in the shape of the place", W.in_w == 1280 && W.in_h == 720 && W.told_w == 640 && W.shape[0] == 561 && W.shape[1] == 560 && graph30_rows() == 840);
  check("the file that says the decoder is open is there", file_there && file_word == -1);
  n = settings_of(1280, 720); graph30_give(stream, (u32)n); picture(1);
  Sleep(300);
  check("nothing runs and nothing is shown before the picture has a place", !W.got && !W.runs[0] && the_mode == 2 && !strstr(calls, "show"));
  calls[0] = 0;
  graph30_place(10, 56, 748, 856);
  check("with a place the picture comes up", until_state(G30_PICTURE, 3000));
  check("in the order of the unit's own players: Show, RequestDisp(3), the mode; then the place, the way of drawing, and the start",
        !strcmp(calls, "show 10,56,748,856,0000;disp 3;set 12;place 0,0,748,840;style 0;style 5;pause 2;pause 3;run 2;run 3;"));
  check("the renderer gets the address of column 320, and the decoder's own stays as it was", W.address == picture_address + 320 && !W.order_bad && !W.bad_stream);
  check("while it is up the file holds the display's old mode", file_there && file_word == 2);
  for (int i = 0; i < 5; i++) { picture(0); Sleep(20); }
  Sleep(100);
  check("every picture reaches the renderer", W.last == 6 && graph30_shown() == 6);

  calls[0] = 0; the_mode = 7;                           /* the camera, say, takes the display */
  check("another mode on the display: the picture steps aside", until_state(G30_READY, 1000) && until(&file_there, 0, 1000));
  check("neither that mode nor the one video surface is touched: the camera has it. The filters are let go", !strcmp(calls, "stop 3;stop 2;") && the_mode == 7 && !refs() && graph30_covered());
  n = (int)W.last; picture(0); picture(0); graph30_tidy(); Sleep(400);
  check("nothing is drawn meanwhile, no whole picture is asked for, and the surface still is the camera's", (int)W.last == n && !graph30_wants_key() && the_mode == 7 && untouched());
  calls[0] = 0; the_mode = 2; Sleep(300); picture(1); Sleep(200);
  check("when the old mode is back nothing goes to filters that are gone", !calls[0] && the_mode == 2 && graph30_covered());
  graph30_tidy();
  check("what was left of the picture is taken away now", !strcmp(calls, "set 2;disp 0;hide 1;") && !surfaces && !graph30_covered());
  for (n = 0; n < 400 && !graph30_wants_key(); n++) Sleep(10);
  check("and it says that it has to begin anew", n < 400);
  check("closes, and all is given back", graph30_close() && !refs() && !W.com && !blocks && !file_there);
  up(); check("with new filters the picture is back", graph30_state() == G30_PICTURE && the_mode == 12 && !W.order_bad);
  calls[0] = 0; the_mode = 7;
  check("ended while the camera is up: its surface is left alone", graph30_close() && untouched() && the_mode == 7 && !file_there);
  graph30_tidy(); check("for as long as it is", untouched() && surfaces);
  the_mode = 2; graph30_tidy(); check("and is hidden afterwards", !strcmp(calls, "stop 3;stop 2;set 2;disp 0;hide 1;") && !surfaces);
  calls[0] = 0; comes_at_up = 1; up();
  check("the camera comes right before the picture goes up: it does not go up", !comes_at_up && untouched() && the_mode == 7);
  the_mode = 2; up(); graph30_place(0, 0, 0, 0); until((volatile int *)&file_word, -1, 1000); graph30_close(); up(); calls[0] = 0; comes_at_back = 1; graph30_close();
  check("the camera comes just as the picture goes away: its surface is left alone", !comes_at_back && untouched() && the_mode == 7);
  the_mode = 2; graph30_tidy(); check("and hidden afterwards", strstr(calls, "hide 1;") && !surfaces);
  up(); check("and up again", graph30_state() == G30_PICTURE);

  the_mode = 7; until_state(G30_READY, 1000); until(&file_there, 0, 1000); calls[0] = 0; the_mode = 12; Sleep(150); graph30_tidy();
  check("the camera gives our own mode back: the display gets its old one all the same", !strcmp(calls, "set 2;disp 0;hide 1;") && the_mode == 2 && !graph30_covered());
  for (n = 0; n < 400 && !graph30_wants_key(); n++) Sleep(10);
  check("and the picture can begin anew", n < 400); graph30_close(); up(); check("which it does", graph30_state() == G30_PICTURE);
  the_mode = 7; until_state(G30_READY, 1000); until(&file_there, 0, 1000); graph30_close(); calls[0] = 0; W.made = 0;
  for (n = 0; n < 3; n++) { if (graph30_open(1280, 720, 320, 640, 748, 856) != -1) break; graph30_tidy(); graph30_anew(); Sleep(300); }
  check("asked to open while the camera is up: it waits however long that takes, and the camera's mode is not taken for the car's own", n == 3 && !W.made && untouched() && the_mode == 7 && graph30_covered());
  the_mode = 2; graph30_tidy(); up(); check("and opens after it", graph30_state() == G30_PICTURE && !graph30_covered());
  the_mode = 7; until_state(G30_READY, 1000); until(&file_there, 0, 1000); graph30_give(stream, (u32)settings_of(800, 480));
  check("a stream that does not fit comes meanwhile: failed", graph30_state() == G30_FAILED && graph30_covered());
  the_mode = 2; graph30_tidy(); check("and that is seen once the display is given back", !graph30_covered());
  graph30_close(); up(); graph30_close(); the_mode = 7; calls[0] = 0;
  check("closed in time, before the camera came: opening waits as well", graph30_open(1280, 720, 320, 640, 748, 856) == -1 && untouched());
  Sleep(1500); check("asked again much later it still does: it may be the camera for all that time", graph30_open(1280, 720, 320, 640, 748, 856) == -1 && untouched());
  graph30_anew(); check("CarPlay is asked for from the beginning: a mode that is there then is the car's own", graph30_open(1280, 720, 320, 640, 748, 856) == 1 && graph30_state() == G30_READY);
  graph30_close(); the_mode = 2; Sleep(50); graph30_anew(); up();
  check("and all is as before", graph30_state() == G30_PICTURE && the_mode == 12);

  calls[0] = 0; graph30_place(0, 0, 0, 0);
  until((volatile int *)&file_word, -1, 1000);         /* the graph thread takes it away, so that Qt's is not held up; the file is its last step */
  check("no place: away, the old mode first", !strcmp(calls, "set 2;disp 0;hide 1;") && the_mode == 2 && file_word == -1);
  graph30_place(10, 56, 748, 856); picture(1);
  check("and back", until_state(G30_PICTURE, 2000));
  /* seen in a car: the phone was faster than the window, its first whole picture was thrown away, and the next one was refused */
  graph30_place(0, 0, 0, 0); until(&surfaces, 0, 1000); Sleep(100);     /* hide() empties the queue last */
  picture(1); picture(0); graph30_place(10, 56, 0, 0); Sleep(150);
  graph30_place(10, 56, 748, 856);
  check("a whole picture that came before the place is kept, and shown without asking for another", until_state(G30_PICTURE, 2000) && !graph30_wants_key());
  pm_held = CreateEventW(0, 0, 0, 0); pm_release = CreateEventW(0, 1, 0, 0);
  HANDLE holder = CreateThread(0, 0, hold_renderer_lock, 0, 0, 0);
  check("a second thread holds the renderer lock", holder && WaitForSingleObject(pm_held, 1000) == 0);
  calls[0] = 0;
  check("a busy renderer lock is not touched", !hide() && !strstr(calls, "hide 1;") && !strstr(calls, "disp 0;") && ours());
  SetEvent(pm_release);
  if (holder) WaitForSingleObject(holder, INFINITE);
  CloseHandle(holder); CloseHandle(pm_held); CloseHandle(pm_release);
  check("hide retries after the renderer lock is released", hide() && the_mode == 2 && !ours());
  calls[0] = 0;
  check("closes", graph30_close() && graph30_state() == G30_NONE);
  check("the display is as it was (hidden just before), the renderer was stopped before the decoder", the_mode == 2 && !strcmp(calls, "stop 3;stop 2;"));
  check("everything is given back: references, COM, memory, the file", !refs() && !W.com && !blocks && !file_there && !surfaces);

  /* 2: the car itself */
  fresh(); the_mode = 12;
  check("the car's own picture is up: nothing is made", graph30_open(1280, 720, 320, 640, 748, 856) == -1 && !W.made && the_mode == 12 && !calls[0]);
  the_mode = 2; file_there = 1;
  check("a program died with the decoder open: nothing is made", graph30_open(1280, 720, 320, 640, 748, 856) == -1 && !W.made);
  file_there = 0;
  fresh();

  /* 3: the decoder as it was after another program had been ended with its picture up */
  fresh(); W.offer_w = 640; W.join = (int)0x80004005;
  graph30_open(1280, 720, 320, 640, 748, 856);
  check("half the width and no joining: it fails", graph30_state() == G30_FAILED);
  graph30_close();
  check("and lets everything go in order, the display untouched", !refs() && !W.com && !blocks && !file_there && !strstr(calls, "show") && !strstr(calls, "set") && !strstr(calls, "run") && the_mode == 2);
  fresh(); W.offer_w = 640;
  check("another size alone is refused as well", graph30_open(1280, 720, 320, 640, 748, 856) == 0 && strstr(graph30_error(), "another size") && graph30_close() && !refs());

  /* 4: a phone that sends another size; a decoder that keeps its events */
  fresh(); W.leak_events = 1;
  check("opens again", graph30_open(1280, 720, 320, 640, 748, 856) == 1);
  n = settings_of(800, 480); graph30_give(stream, (u32)n);
  check("another size than agreed: failed, and said", graph30_state() == G30_FAILED && strstr(said, "the stream itself says 800x480"));
  graph30_close();
  check("events that our own filters left behind do not keep us out", graph30_open(1280, 720, 320, 640, 748, 856) == 1 && strstr(said, "stay behind"));
  graph30_close(); CloseHandle(W.events); W.events = 0;

  fresh(); up(); inside = 1;
  check("a picture is still on its way through the filters: they are not given back under it, and that is said", graph30_state() == G30_PICTURE && (graph30_close(), strstr(said, "still on its way")) && !strstr(calls, "drop"));
  inside = 0; state = G30_NONE; blocks = 0; file_there = 0; the_mode = 2;

  /* 6: CarPlay, 748 wide, with the unit's own player loaded, as DiPO.exe does before each stream */
#define PLAYER() (W.player = CreateEventW(0, 0, 0, L"AVCDECResEvent"))
#define CARPLAY() graph30_open(748, 856, 0, 748, 748, 856)
  fresh(); PLAYER();
  check("held is seen", graph30_held());
  check("the unit's own player is ended, then all of the picture joins", CARPLAY() == 1 && !W.player && W.stops == 2 && strstr(calls, "player stop;player stop;mode"));
  check("the decoder is told 960, the renderer 748", W.in_w == 960 && W.in_h == 856 && W.told_w == 748 && P.wide == 748 && P.from == 0);
  check("nobody else takes anything from the stream then", graph30_alone());
  check("nothing has run, the display is untouched", !strstr(calls, "run") && !strstr(calls, "show") && the_mode == 2);
  graph30_place(10, 56, 748, 856); n = settings_of(748, 856); graph30_give(stream, (u32)n); picture(1);
  check("the picture is on the plane", until_state(G30_PICTURE, 3000) && the_mode == 12 && W.address == picture_address && !W.order_bad && W.dest[2] == 748 && W.dest[3] == 856);
  check("each step was on the disk before it was taken", !W.unsynced && strstr(said, "[step] ending the unit's own player") && strstr(said, "[step] the first picture goes into the decoder"));
  check("closes, and all is given back", graph30_close() && !refs() && !W.com && the_mode == 2 && !file_there && !graph30_alone());
  fresh(); PLAYER();
  check("the next stream loads that player again: it is ended again", CARPLAY() == 1 && !W.player && graph30_close());
  fresh(); PLAYER(); W.second = 7;
  check("what the second Stop says is in the log", CARPLAY() == 1 && strstr(said, "a second Stop says 7") && graph30_close());

  own_events = 0; fresh(); PLAYER(); W.stubborn = 1;
  check("the player does not go: the join fails, and nothing ever runs", CARPLAY() == 0 && strstr(graph30_error(), "another player") && !strstr(calls, "run") && !strstr(calls, "pause") && !strstr(calls, "show") && !W.order_bad);
  graph30_close(); check("and all is given back", !refs() && !W.com && the_mode == 2);
  CloseHandle(W.player); W.player = 0;

  fresh(); PLAYER(); W.stubborn = 1;
  CARPLAY(); graph30_close(); CloseHandle(W.player); W.player = 0;
  check("events that were another's are not taken for our own later", !own_events);
  own_events = 1; fresh(); PLAYER(); W.stubborn = 1;
  check("the player does not go, after our own filters left events too: still nothing runs", CARPLAY() == 0 && !strstr(calls, "run") && !strstr(calls, "pause") && !W.order_bad);
  graph30_close(); CloseHandle(W.player); W.player = 0; own_events = 0;

  fresh(); PLAYER(); W.join = (int)0x80004005;
  check("the renderer does not join: failed, and nothing runs", CARPLAY() == 0 && graph30_state() == G30_FAILED && !strstr(calls, "run") && !strstr(calls, "show"));
  graph30_close(); check("all is given back", !refs() && !W.com && the_mode == 2);

  fresh(); W.only_true = 1;
  check("a decoder that does not take 960 is told 748", CARPLAY() == 1 && W.in_w == 748 && W.told_w == 748 && graph30_close());

  fresh(); W.leak_events = 1;
  check("our own filters leave their events behind", CARPLAY() == 1 && graph30_close() && own_events);
  W.join = (int)0x80004005; W.stops = 0;
  check("they cannot be told from another player's: without the renderer the decoder does not run", CARPLAY() == 0 && !strstr(calls, "run") && !strstr(calls, "pause"));
  graph30_close(); W.join = 0;
  check("but the renderer may still be joined", CARPLAY() == 1 && graph30_close());
  CloseHandle(W.events); W.events = 0; own_events = 0;

  fresh(); W.silent = 1;
  CARPLAY(); graph30_place(10, 56, 748, 856); n = settings_of(748, 856); graph30_give(stream, (u32)n); picture(1);
  check("one picture went in and the stream ends: that says nothing about the width", until(&W.got, 1, 3000) && graph30_close() && !tell_true);
  fresh(); W.silent = 1;
  CARPLAY(); graph30_place(10, 56, 748, 856); graph30_give(stream, (u32)n); picture(1);
  for (int i = 0; i < SILENT_FED + 2; i++) { Sleep(20); picture(0); }
  check("a decoder that is fed and stays silent: given up, and said", until_state(G30_FAILED, SILENT_MS + 2000) && strstr(graph30_error(), "none comes out"));
  graph30_close(); fresh();
  check("the next try tells the true width", CARPLAY() == 1 && W.in_w == 748 && graph30_close());

  /* a slow opening leaves seconds of pictures waiting */
  fresh(); W.slow = 35;
  CARPLAY(); n = settings_of(748, 856); graph30_give(stream, (u32)n); picture(1);
  for (int i = 0; i < 200; i++) picture(0);
  graph30_place(10, 56, 748, 856);
  check("far behind: the first picture is drawn at once", until_state(G30_PICTURE, 1000) && whole > 100 && !I.overflow);
  Sleep(1200);
  check("and some of those that follow, while it catches up", I.drawn >= 3 && I.drawn < I.decoded / 4 && whole > BEHIND && graph30_state() == G30_PICTURE);
  check("letting go is on the disk before it is done", graph30_close() && !W.unsynced && strstr(said, "[step] letting the filters go"));

  /* the queue takes pictures before the filters are there, and while those of the last stream are still in use */
  fresh(); graph30_expect(748, 856); n = settings_of(748, 856); graph30_give(stream, (u32)n); picture(1); picture(0); picture(0);
  check("what comes before the filters are joined is kept", graph30_waiting() == 3);
  graph30_place(10, 56, 748, 856);
  check("and shown from its beginning", CARPLAY() == 1 && until_state(G30_PICTURE, 3000) && until(&W.got, 3, 1000) && !W.order_bad && !graph30_wants_key());
  graph30_expect(748, 480); graph30_give(stream, (u32)settings_of(748, 480)); picture(1); picture(0); Sleep(300);
  check("the next stream comes while the old filters run: they get nothing of it", W.got == 3 && graph30_waiting() == 2 && graph30_state() == G30_PICTURE);
  check("and letting them go loses nothing of it", graph30_close() && graph30_waiting() == 2 && graph30_open(748, 480, 0, 748, 748, 856) == 1 && until_state(G30_PICTURE, 3000) && until(&W.got, 5, 1000) && W.in_h == 480 && !W.order_bad);
  graph30_expect(0, 0); picture(1); check("none is expected: nothing is taken", !graph30_waiting() && graph30_close() && !refs() && !blocks);

  /* 5: a filter that never answers */
  fresh(); W.hang = REN;
  graph30_open(1280, 720, 320, 640, 748, 856); graph30_place(10, 56, 748, 856); n = settings_of(1280, 720); graph30_give(stream, (u32)n); picture(1);
  check("the plane comes up, the renderer hangs", until((volatile int *)&the_mode, 12, 2000));
  graph30_place(0, 0, 0, 0);                           /* the graph thread would take it away, and hangs: so closing does it */
  check("closing gives up after a while, and the file stays: the decoder may still be open", !graph30_close() && file_there && graph30_open(1280, 720, 320, 640, 748, 856) != 1);
  check("but the picture is away", the_mode == 2);

  graph30_place(0, 0, 0, 0); state = G30_NONE; thread = 0; display = OFF; file_there = 0; the_mode = 2;     /* that thread hangs for good; the rest of this goes on without it */
  fresh(); PLAYER(); W.stop_hangs = 1;
  DWORD t = GetTickCount();
  check("a Stop that does not come back: given up in time, and nothing is made", CARPLAY() == 0 && GetTickCount() - t < STOP_MS + 1000 && !W.made && strstr(graph30_error(), "does not end"));
  t = GetTickCount();
  check("and it is not called again", CARPLAY() == 0 && GetTickCount() - t < 1000 && !W.made && W.stops == 0);

  printf("%d checks, %d failed\n", checks, fails);
  if (fails) printf("%s\n%s\n", calls, said);
  return fails != 0;
}
