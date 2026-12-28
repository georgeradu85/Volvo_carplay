/* car30.c - how DiPO.exe of an IHU 3.0 differs from that of a 3.2, where it is more than a place or a number (those are in BUILDS, carplay.c).
 * What is told to iPhones, and that the car has to let go of the screen once, was found by kaamo5 (Lysview, https://github.com/kaamo5/lysviewv2.0). */
#include "car.h"

enum { TERMS = 8 };                                    /* offset in what `screen` leads to: how the car has the screen now, see let_go() */
enum { LIBRARY = 0xB810C, LIST = 0x1E8E8 };            /* DiPO.exe's pointer into DipoClient.dll, and how far behind that the list in told_first() is */

/* A 3.0's DipoClient.dll makes a new object for each connection and adds it to a list, but tells every iPhone what is in the first one. The client
 * only has the newest, and none while no iPhone is there. The list: 0x56, 1, ...; +0x1C: how many; +0x20 -> they. */
static u32 told_first(u32 client)
{
  enum { KIND = 0x156, COUNT = 7, ITEMS = 8, WORDS };
  static int said_so;
  u32 list, head[WORDS], code = word(LIBRARY);
  if (code && peek(code + LIST, &list, 4)) {
    if (!list) return 0;
    if (peek(list, head, sizeof head) && (head[0] & 0xFFFF) == KIND) return head[COUNT] ? word(head[ITEMS]) : 0;
  }
  if (!said_so) { said_so = 1; LOGE("[car] the list of what iPhones are told cannot be read (%x, error %u): the size may be wrong after the iPhone was unplugged", code, GetLastError()); }
  return client ? word(client + build->told) : 0;
}

/* What the menu says right before we do is noted down first, and ours then wipes it out. If it was the camera, nobody would know any more that it is on:
 * so the menu's word is put back once ours has been taken in. */
static void menu_was_first(u32 ours, u32 menu)
{
  enum { LATE_MS = 1000 };
  for (u32 t = GetTickCount(); GetTickCount() - t < LATE_MS; Sleep(5)) {
    if (word(build->status) != ours) continue;
    LOG("[car] the menu's %u is put back", menu);
    poke_word(build->status, menu);
    return;
  }
}

/* A 3.0 tells each new iPhone that the car has the screen and that it may never take it. Only when the car takes the screen back from the unit's
 * own CarPlay does it say "you may, if the user wants it". Until then the phone answers our question with "the car has the screen". So the car is
 * made to take the screen back once before we ask. */
static int let_go(void)                                /* 0: it failed, and the phone would refuse */
{
  enum { TAKE = 1, NEVER = 1000, ANSWER_MS = 500 };
  u32 t[5];                                            /* what the car did last, how urgent, and who may do when: take, borrow, end a loan */
  if (is.owner != OWNER_CAR) return 1;
  if (!peek(is.screen + TERMS, t, sizeof t)) return 0;
  LOG("[car] the car has the screen: %u, %u, taking %u, borrowing %u, ending %u", t[0], t[1], t[2], t[3], t[4]);
  if (t[0] == TAKE && t[2] != NEVER) return 1;         /* after a refusal it is not TAKE */
  if (!poke_word(is.screen + 0x1C, OWNER_PHONE)) return 0;
  if (!car_takes()) {                                  /* all as it was, so that nothing happens when it is taken in late */
    if (word(is.screen + 0x1C) == OWNER_PHONE) poke_word(is.screen + 0x1C, OWNER_CAR);
    if (word(build->status) == SAID_CARPLAY) poke_word(build->status, said);
    return 0;
  }
  Sleep(ANSWER_MS);                                    /* the phone's answer to that must not come after our question. Nothing in DiPO.exe is known that tells when it has come */
  if (!peek(is.screen + TERMS, t, sizeof t)) return 0;
  LOG("[car] the phone may take it now: %u, %u, taking %u; owner %u", t[0], t[1], t[2], word(is.screen + 0x1C));
  if (t[2] != NEVER) return 1;                         /* 500 in a car, six times of six */
  LOGE("[car] it still may not: something came in between, the camera for one, and is not noted any more. Not asked again without a tap");
  return 0;
}
static int allow(void)
{
  if (word(build->status) != said) return TAKE_AGAIN;  /* what look() saw is older. let_go() writes there, and the camera's word must not be lost */
  int may = let_go();
  if (ending || word(build->status) != said) return TAKE_AGAIN;
  return may ? TAKE_DONE : TAKE_FAILED;
}

static int taken(u32 in)
{
  if (in == SAID_CARPLAY && word(is.screen + 0x1C) == OWNER_LENT) in = SAID_CAMERA;      /* both came at once. A call lends it too, and is waited for in the same way */
  if (in == NOT_TAKEN_IN) return TAKE_FAILED;
  if (in != SAID_CARPLAY) { menu_was_first(SAID_CARPLAY, in); turn_to(WAITING); return TAKE_AGAIN; }      /* the car has the screen */
  poke_word(build->status, said);
  is.status = said;
  return TAKE_DONE;
}

const car car_30 = { "IHU 3.0", &plane_way, 0, 0, 1, told_first, allow, taken, menu_was_first };
