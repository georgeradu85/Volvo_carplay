/* inside.c - a second screen for CarPlay: the iPhone's map for the driver display. This file's code does not run in Lysview: map.c copies it
 * into the unit's DiPO.exe.
 *
 * An iPhone draws a map of its own for a car's instrument cluster, whatever is open on the middle screen, if the car names a second screen in
 * its answer to /info. It then asks (SETUP) for a stream of type 111 beside the main one, 110. The unit's DipoClient.dll knows 110 only, and
 * leaves 111 unanswered. It keeps two pointers to functions in its server, and one in each session, which it calls on the way:
 *
 *   inside_info:     while it puts the answer to /info together, for its last entry: the second screen is added
 *   inside_session:  a phone has connected: the session's pointer is set
 *   inside_setup:    just before it answers a SETUP: the answer for 111 is added, with a port, at which reader() waits for the stream
 *
 * No code of the unit is changed. The stream's key and its decryption are the library's own functions. What was read goes into a ring in this
 * memory, from where map.c takes it.
 *
 * Rules here: no variable, no text and no function from outside this file, as nothing of Lysview is there. All that is needed is in `inside`.
 * Offsets are those of the DipoClient.dll of an IHU 3.2, which map.c checks. */
#include "inside.h"

#define HERE __attribute__((section(".text$in_m"), used))
#define LIB(at) (p->lib + (at))
#define FN(type, at) ((type)(at))
#define MEM(at) (*(volatile u32 *)(at))
typedef u32 (*f1)(u32); typedef u32 (*f2)(u32, u32); typedef u32 (*f3)(u32, u32, u32); typedef u32 (*f4)(u32, u32, u32, u32);
typedef u64 (*g3)(u32, u32, u32); typedef u32 (*f5)(u32, u32, u32, u32, u32); typedef u32 (*f6)(u32, u32, u32, u32, u32, u32); typedef u32 (*f7)(u32, u32, u32, u32, u32, u32, u32);

/* the library's words, as it keeps them, and its functions */
enum { K_DISPLAYS = 0x7E460, K_TYPE = 0x7E14C, K_UUID = 0x7E39C, K_FPS = 0x82050, K_WIDE = 0x82038, K_HIGH = 0x82020, K_WIDTH = 0x8200C, K_HEIGHT = 0x81FF4,
  K_FEATURES = 0x7EC34, K_STREAMS = 0x7E8F8, K_ID = 0x7FC48, K_PORT = 0x81A98, K_EXTENDED = 0x7F5CC, K_VEHICLE = 0x7F410, K_FORCE_KEY = 0x811AC, K_PARAMS = 0x7F38C, K_URL = 0x80BFC };
enum { DICT_NEW = 0x1CA60, DICT_KEYS = 0x82E90, DICT_VALUES = 0x82EA8, DICT_GET = 0x1CAD4, DICT_SET = 0x1CAF8, DICT_TYPE = 0x1CA5C, DICT_TYPED = 0x26160, DICT_NUMBER = 0x26118, DICT_SET_NUMBER = 0x2762C,
  LIST_NEW = 0x1C6D0, LIST_VALUES = 0x82E68, LIST_ADD = 0x1C768, LIST_COUNT = 0x1C720, LIST_TYPE = 0x1C614, LIST_TYPED = 0x25D54, TEXT_NEW = 0x1CCA4, RELEASE = 0x1C5E4,
  ADD_STREAM = 0xBEF0, LISTEN = 0x543E4, KEY_OLD = 0x18580, KEY_NEW = 0xC248, AES_BEGIN = 0x2ADD0, AES_RUN = 0x2A864, AES_END = 0x2AA70,
  CHACHA_BEGIN = 0x2C264, CHACHA_ALSO = 0x2C878, CHACHA_RUN = 0x2C920, CHACHA_END = 0x2CAF0, SEND_COMMAND = 0xE470 };
enum { S_SETUP = 0x48, S_FAMILY = 0x94, S_KEY = 0x11C, S_PAIRED = 0x310 };      /* of a session: the function called before the answer; the network's kind; its keys */
enum { NO_SOCKET = -1, MAP_STREAM = 111, OP_PICTURE = 0, OP_SETTINGS = 1, UTF8 = 0x08000100 };
#define FIONBIO 0x8004667Eu

/* Where the library calls: r0 to r11 and lr are kept, the C function gets them and says where to go on. 0: back, with r0 as it has set it. */
#define HOOK(name, does) \
  __attribute__((naked, section(".text$in_m"), used)) void name(void) { \
    __asm__("push {r0-r11, lr}\n mov r4, sp\n bic r5, r4, #7\n mov sp, r5\n mov r1, r4\n mov r0, r12\n bl " #does "\n mov sp, r4\n mov r12, r0\n cbz r0, 1f\n pop {r0-r11, lr}\n bx r12\n 1: pop {r0-r11, pc}\n"); }

__attribute__((naked, section(".text$in_a"), used)) void inside_begin(void) { __asm__("bx lr\n"); }      /* the linker sorts by what is behind the $ */
__attribute__((naked, section(".text$in_z"), used)) void inside_end(void) { __asm__("bx lr\n"); }

HERE static u32 dictionary(inside *p) { return FN(f4, LIB(DICT_NEW))(0, 0, LIB(DICT_KEYS), LIB(DICT_VALUES)); }
HERE static u32 text(inside *p, const char *s) { return FN(f3, LIB(TEXT_NEW))(0, (u32)s, UTF8); }
HERE static void drop(inside *p, u32 thing) { if (thing) FN(f1, LIB(RELEASE))(thing); }
HERE static void number(inside *p, u32 dict, u32 key, u32 v) { FN(f4, LIB(DICT_SET_NUMBER))(dict, LIB(key), v, 0); }
HERE static void word(inside *p, u32 dict, u32 key, const char *s)
{
  u32 t = text(p, s);
  if (t) FN(f3, LIB(DICT_SET))(dict, key, t);
  drop(p, t);
}
HERE static void number_as(inside *p, u32 dict, const char *name, u32 v)      /* under a word that the library does not have */
{
  u32 key = text(p, name);
  if (key) FN(f4, LIB(DICT_SET_NUMBER))(dict, key, v, 0);
  drop(p, key);
}
HERE static u32 area(inside *p, u32 x, u32 y, u32 w, u32 h)
{
  u32 d = dictionary(p);
  if (d) { number_as(p, d, p->key_x, x); number_as(p, d, p->key_y, y); number(p, d, K_WIDTH, w); number(p, d, K_HEIGHT, h); }
  return d;
}
/* The iPhone puts the turn card and the middle of the map into the safe area; the map itself fills the whole picture. One that is as wide as the
 * picture has room for a column at the side, and the map's middle moves away from it. */
HERE static int areas(inside *p, u32 screen)
{
  u32 whole = area(p, 0, 0, p->width, p->height), safe = area(p, p->safe[0], p->safe[1], p->safe[2], p->safe[3]);
  u32 list = FN(f3, LIB(LIST_NEW))(0, 0, LIB(LIST_VALUES)), key = text(p, p->areas), key_safe = text(p, p->key_safe);
  int ok = whole && safe && list && key && key_safe;
  if (ok) {                                            /* all or nothing: with half of it an iPhone does not stay */
    FN(f3, LIB(DICT_SET))(whole, key_safe, safe); FN(f2, LIB(LIST_ADD))(list, whole); FN(f3, LIB(DICT_SET))(screen, key, list);
    number_as(p, screen, p->key_first, 0);
  }
  drop(p, key_safe); drop(p, key); drop(p, list); drop(p, safe); drop(p, whole);
  return ok;
}
HERE static void features(inside *p, u32 dict, u32 key)      /* the list ["altScreen", "viewAreas"] under that key, unless there is something already */
{
  if (!key || FN(f2, LIB(DICT_GET))(dict, key)) return;
  u32 list = FN(f3, LIB(LIST_NEW))(0, 0, LIB(LIST_VALUES)), t = text(p, p->alt), t2 = text(p, p->areas);
  if (list && t && t2) { FN(f2, LIB(LIST_ADD))(list, t); FN(f2, LIB(LIST_ADD))(list, t2); FN(f3, LIB(DICT_SET))(dict, key, list); }
  drop(p, t2); drop(p, t); drop(p, list);
}
HERE static u32 a_list(inside *p, u32 dict, u32 key)
{
  int e = 0;
  u32 list = dict ? FN(f4, LIB(DICT_TYPED))(dict, LIB(key), FN(u32 (*)(void), LIB(LIST_TYPE))(), (u32)&e) : 0;
  return e ? 0 : list;
}

/* copyProperty(server, name, qualifier, error, ours): asked for "vehicleInformation", the last thing for /info. The answer so far is in the
 * caller's caller's r5, which the function between has kept at its stack's start. */
HERE u32 inside_on_info(inside *p, u32 *r)
{
  u32 go_on = LIB(0x74540), *kept = r + 13 + 0x58 / 4;
  if (!p->on || r[1] != LIB(K_VEHICLE) || kept[8] != LIB(0x7594)) return go_on;
  u32 answer = kept[1], screens = a_list(p, answer, K_DISPLAYS), d = screens ? dictionary(p) : 0;
  if (!d) { p->error = 1; return go_on; }
  number(p, d, K_FEATURES, 0); number(p, d, K_FPS, p->fps);
  number(p, d, K_WIDTH, p->width); number(p, d, K_HEIGHT, p->height); number(p, d, K_WIDE, p->wide_mm); number(p, d, K_HIGH, p->high_mm);
  word(p, d, LIB(K_UUID), p->id);
  u32 key = text(p, p->key_url);
  if (key) word(p, d, key, p->url);
  drop(p, key);
  if (areas(p, d)) FN(f2, LIB(LIST_ADD))(screens, d); else p->error = 1;
  drop(p, d);
  features(p, answer, LIB(K_EXTENDED));
  p->infos++;
  return go_on;
}

HERE u32 inside_on_session(inside *p, u32 *r)           /* sessionCreated(server, session, ours): the library's client fills in the session's functions */
{
  FN(f4, LIB(0x7956C))(r[0], r[1], r[2], r[3]);
  if (MEM(r[1] + S_SETUP) == LIB(0x74E2C)) MEM(r[1] + S_SETUP) = (u32)p->thunk[HOOK_SETUP]; else p->error = 2;
  p->sessions++;
  return 0;
}

HERE static int all(inside *p, u8 *to, u32 n)
{
  while (n) {
    int k = (int)FN(f4, p->does[DO_RECV])(p->conn, (u32)to, n, 0);
    if (k <= 0) return 0;
    to += k; n -= (u32)k;
  }
  return 1;
}
HERE static void into_ring(inside *p, u32 at, const u8 *from, u32 n)      /* n: a multiple of 4 */
{
  for (u32 i = 0; i < n; i += 4) *(volatile u32 *)(p->ring + ((at + i) & (INSIDE_RING - 1))) = *(const u32 *)(const void *)(from + i);
}

HERE static int more(inside *p)                         /* waits for the next one, and asks for a whole picture meanwhile when that is wanted, as dipo_command_force_keyframe does */
{
  for (;;) {
    u32 set[2] = { 1, p->conn }, time[2] = { 0, 200000 };
    if (p->key_wanted) {
      u32 d = dictionary(p), params = dictionary(p);   /* which screen is meant is said in "params": beside the type it is not read, and the iPhone sends one of the middle screen */
      p->key_wanted = 0;
      if (d && params) {
        FN(f3, LIB(DICT_SET))(d, LIB(K_TYPE), LIB(K_FORCE_KEY)); word(p, params, LIB(K_UUID), p->id);
        FN(f3, LIB(DICT_SET))(d, LIB(K_PARAMS), params);
        FN(f4, LIB(SEND_COMMAND))(p->session, d, 0, 0);
      }
      drop(p, params); drop(p, d);
    }
    if (FN(f5, p->does[DO_SELECT])(0, (u32)set, 0, 0, (u32)time)) return all(p, p->head, 128);
  }
}

/* what the map is to look like, once more now that it is there: an iPhone may leave out the layout in the first address (mib2q-carplay-rgi does the same) */
HERE static void show(inside *p)
{
  u32 d = dictionary(p), params = dictionary(p);
  if (d && params) {
    word(p, d, LIB(K_TYPE), p->show); word(p, params, LIB(K_UUID), p->id); word(p, params, LIB(K_URL), p->url);
    FN(f3, LIB(DICT_SET))(d, LIB(K_PARAMS), params);
    FN(f4, LIB(SEND_COMMAND))(p->session, d, 0, 0);
  }
  drop(p, params); drop(p, d);
}

/* the stream: 128 bytes with the length, the kind at 4, then the data. Only pictures are encrypted. */
HERE u32 inside_reader(inside *p)
{
  u32 no = 0, shown = 0;
  FN(f3, p->does[DO_IOCTL])(p->listener, FIONBIO, (u32)&no);      /* the library makes it one that does not wait */
  p->conn = FN(f3, p->does[DO_ACCEPT])(p->listener, 0, 0);
  FN(f1, p->does[DO_CLOSESOCKET])(p->listener);
  p->listener = (u32)NO_SOCKET;
  if (p->conn == (u32)NO_SOCKET) return 0;             /* it never came, so it has not ended either */
  FN(f3, p->does[DO_IOCTL])(p->conn, FIONBIO, (u32)&no);
  p->start = p->put;
  p->came++;
  while (more(p)) {
    u32 n = *(u32 *)(void *)p->head, kind = p->head[4], head[2];
    if (n > INSIDE_ROOM - 4 || !all(p, p->room, n)) break;
    if (kind == OP_PICTURE && p->sealed == 2) {        /* ChaCha20-Poly1305: a number for each picture, the 128 bytes are signed too, 16 bytes of signature behind */
      int e = 0;
      if (n < 16) break;
      n -= 16;
      FN(f3, LIB(CHACHA_BEGIN))((u32)p->chacha, (u32)p->key, (u32)p->nonce);
      FN(f3, LIB(CHACHA_ALSO))((u32)p->chacha, (u32)p->head, 128);
      u32 done = FN(f4, LIB(CHACHA_RUN))((u32)p->chacha, (u32)p->room, n, (u32)p->room);
      done += FN(f4, LIB(CHACHA_END))((u32)p->chacha, (u32)p->room + done, (u32)p->room + n, (u32)&e);
      if (e || done != n) { p->bad++; p->error = 0x100; break; }
      for (int i = 0; i < 8 && !++p->nonce[i]; i++) ;
    } else if (kind == OP_PICTURE && p->sealed == 1 && FN(f4, LIB(AES_RUN))((u32)p->aes, (u32)p->room, n, (u32)p->room)) { p->bad++; break; }
    if (kind == OP_SETTINGS && n <= INSIDE_SETTINGS) {
      p->settings_bytes = 0;
      for (u32 i = 0; i < n; i++) p->settings[i] = p->room[i];
      __sync_synchronize();
      p->settings_bytes = n;
    }
    if (kind == OP_PICTURE && !shown++) show(p);
    if (kind == OP_PICTURE || kind == OP_SETTINGS) {
      u32 at = p->put, whole = (n + 3) & ~3u;
      head[0] = n; head[1] = kind;
      into_ring(p, at, (const u8 *)head, 8); into_ring(p, at + 8, p->room, whole);
      __sync_synchronize();
      p->put = at + 8 + whole;
    }
  }
  FN(f1, p->does[DO_CLOSESOCKET])(p->conn);
  p->conn = (u32)NO_SOCKET;
  p->ended++;
  return 0;
}

HERE static int still_reading(inside *p)               /* the reader before this one: its sockets are closed, so it ends */
{
  if (!p->thread) return 0;
  if (p->listener != (u32)NO_SOCKET) FN(f1, p->does[DO_CLOSESOCKET])(p->listener);
  if (p->conn != (u32)NO_SOCKET) FN(f1, p->does[DO_CLOSESOCKET])(p->conn);
  if (FN(f2, p->does[DO_WAIT])(p->thread, 2000)) return 1;
  FN(f1, p->does[DO_CLOSE])(p->thread);
  p->thread = 0;
  return 0;
}

HERE static u32 open_stream(inside *p, u32 session, u32 stream)      /* gives 0, or where it failed */
{
  int e = 0;
  u32 port = 0;
  u64 id = FN(g3, LIB(DICT_NUMBER))(stream, LIB(K_ID), (u32)&e);
  if (e || !id) return 3;
  if (still_reading(p)) return 4;
  if (p->sealed == 1) FN(f1, LIB(AES_END))((u32)p->aes);
  p->sealed = 0;
  if (MEM(session + S_PAIRED)) {
    for (int i = 0; i < 8; i++) p->nonce[i] = 0;
    if (FN(f7, LIB(KEY_NEW))(session, (u32)id, (u32)(id >> 32), 0, 0, 32, (u32)p->key)) return 5;
    p->sealed = 2;
  } else {
    FN(f6, LIB(KEY_OLD))(session + S_KEY, 16, (u32)id, (u32)(id >> 32), (u32)p->key, (u32)p->iv);
    if (FN(f3, LIB(AES_BEGIN))((u32)p->aes, (u32)p->key, (u32)p->iv)) return 6;
    p->sealed = 1;
  }
  p->conn = p->listener = (u32)NO_SOCKET;
  p->session = session;
  if (FN(f7, LIB(LISTEN))(*(volatile u16 *)(session + S_FAMILY), 1, 6, 0, (u32)&port, (u32)(-176 * 1024), (u32)&p->listener)) return 7;
  p->thread = FN(f6, p->does[DO_THREAD])(0, 32768, p->reader, (u32)p, 0, 0);
  if (!p->thread) { FN(f1, p->does[DO_CLOSESOCKET])(p->listener); p->listener = (u32)NO_SOCKET; return 8; }
  p->port = port;
  return 0;
}

/* The function called before a SETUP is answered: the request is in the caller's r9. The answer is where its own caller wants it: a pointer to
 * that place was its third argument, sp + 0x10 there. */
HERE u32 inside_on_setup(inside *p, u32 *r)
{
  u32 go_on = LIB(0x74E2C), *kept = r + 13 + 0x8C / 4, *above = kept + 9;
  if (r[12] != LIB(0x1622C) || kept[8] != LIB(0x8080)) { p->error = 9; return go_on; }
  u32 request = r[9], answer = above[0x10 / 4], streams = a_list(p, request, K_STREAMS);
  p->setups++;
  if (!p->on || !answer) return go_on;
  if (!streams) {
    u32 key = text(p, p->key_features);
    features(p, answer, key);
    drop(p, key);
    return go_on;
  }
  u32 n = FN(f1, LIB(LIST_COUNT))(streams);
  for (u32 i = 0; i < n; i++) {
    int e = 0;
    u32 stream = FN(f4, LIB(LIST_TYPED))(streams, i, FN(u32 (*)(void), LIB(DICT_TYPE))(), (u32)&e);
    if (e || !stream || (u32)FN(g3, LIB(DICT_NUMBER))(stream, LIB(K_TYPE), (u32)&e) != MAP_STREAM) continue;
    p->asked++;
    u32 bad = open_stream(p, r[0], stream);
    if (bad) { p->error = bad; continue; }
    u32 d = dictionary(p);
    if (!d) continue;
    number(p, d, K_TYPE, MAP_STREAM); number(p, d, K_PORT, p->port);
    FN(f2, LIB(ADD_STREAM))(answer, d);
    drop(p, d);
  }
  return go_on;
}

HOOK(inside_info, inside_on_info)
HOOK(inside_session, inside_on_session)
HOOK(inside_setup, inside_on_setup)
