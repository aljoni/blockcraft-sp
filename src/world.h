#ifndef OPENSP_WORLD_H
#define OPENSP_WORLD_H
#include <stdint.h>

enum {
    AIR, GRASS, DIRT, STONE, SAND, WATER, WOOD, LEAVES, PLANK, BRICK,
    SNOW, LAMP, FLOWER, CLAY, PINE, COBBLE
};

/* Column cache, addressed by ((z & 127) << 7) | (x & 127).
   y even is the low nibble. top includes water and foliage. */
extern uint8_t vox[16384][12], top[16384];

/* OSHM payload only. The caller verifies the OSPK envelope and CRC.
   Bind NULL for the stock world, otherwise validated immutable ROM. */
int terrainValid(const uint8_t *payload,unsigned length);
void terrainSet(const uint8_t *payload);
void worldSpawn(unsigned seed,int *x,int *y,int *z);
void worldInit(unsigned seed,int x,int z);
int worldStream(int x,int z);
int worldGet(int x,int y,int z);
void worldPut(int x,int y,int z,int m);
int worldBase(int x,int y,int z);
void worldProgress(int chunks);
void worldOverlay(int x,int z);
#endif
