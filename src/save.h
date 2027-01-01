#ifndef OPENSP_SAVE_H
#define OPENSP_SAVE_H
#include <stdint.h>

/* v1: layout is pinned by static assertions in save.c. Coordinates use Q8. */
enum { SAVE_MAX_EDITS = 4080 };
typedef struct GameSave {
    uint32_t seed;
    int32_t x, y, z, yaw, pitch;
    uint32_t day, selected, music, sfx;
    uint32_t count;
    uint32_t edits[SAVE_MAX_EDITS];
} GameSave;
extern GameSave game;
extern uint8_t landKey[36]; // dotted ID and OSPK CRC, all zero for stock
int saveBind(const uint8_t *id,const uint8_t *crc);
int saveMatches(const uint8_t *id,const uint8_t *crc);

enum { SAVE_LOCKED = -1, SAVE_EMPTY, SAVE_OK, SAVE_RECOVERED };
int saveLoad(void);    /* Only OK or RECOVERED supply a playable game. */
int saveWrite(void);   /* 1 after read-back, 0 on failure. Never retry blindly. */
void saveLock(void);   /* Force demo. Remains locked until another saveLoad. */
#endif
