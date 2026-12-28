/* inside.h - what inside.c, which runs in the unit's DiPO.exe, and map.c, which runs in Lysview, have in common */
#pragma once
#include "util.h"

enum { INSIDE_MAGIC = 0x50414D34, INSIDE_ROOM = 512 << 10, INSIDE_RING = 1 << 20, INSIDE_SETTINGS = 512 };      /* the magic is raised with every change of this file or of inside.c */
enum { HOOK_INFO, HOOK_SESSION, HOOK_SETUP, HOOKS };
enum { DO_THREAD, DO_WAIT, DO_CLOSE, DO_ACCEPT, DO_RECV, DO_CLOSESOCKET, DO_IOCTL, DO_SELECT, DOES };

typedef struct {
  /* written by Lysview before anything runs */
  u32 magic, bytes;                                    /* bytes: of all, the buffers too */
  u32 lib;                                             /* where DipoClient.dll is */
  u32 thunk[HOOKS][4];                                 /* ARM: ldr ip, [pc]; ldr pc, [pc]; this structure; the function */
  u32 does[DOES];                                      /* functions of coredll.dll and ws2.dll, which are at the same place in every program */
  u32 reader;                                          /* where inside_reader is there: a function's address in the code itself would be Lysview's */
  u32 width, height, wide_mm, high_mm, fps;
  u32 safe[4];                                         /* x, y, width, height of what can be seen between the gauges */
  u8 *room, *ring;
  char key_url[12], key_features[20], alt[12], id[40];
  char areas[12], key_first[16], key_x[16], key_y[16], key_safe[12], show[8];
  /* written by Lysview at any time */
  volatile u32 on, key_wanted;
  char url[96];
  /* written inside */
  volatile u32 infos, sessions, setups, asked, came, ended, bad, port, error, sealed;
  u32 session, thread, listener, conn;
  u32 aes[16], chacha[72];                             /* the library's: 0x2C and 0xEC bytes */
  u8 key[32], iv[16], nonce[8], head[128];
  volatile u32 settings_bytes;
  u8 settings[INSIDE_SETTINGS];                        /* the stream's last ones, for a Lysview that starts later */
  volatile u32 put;                                    /* counts all bytes ever put into the ring: { bytes, kind }, then the data, filled up to 4 */
  volatile u32 start;                                  /* what it was when this stream came */
} inside;

#ifdef __cplusplus
extern "C" {
#endif
void inside_begin(void), inside_end(void);
void inside_info(void), inside_session(void), inside_setup(void);
u32 inside_reader(inside *p);
#ifdef __cplusplus
}
#endif
