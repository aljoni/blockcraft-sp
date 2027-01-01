#ifndef BVLAB_H
#define BVLAB_H
#include <stdint.h>
typedef struct {int x,y,z;} V;
#ifdef __arm__
#define HOT __attribute__((section(".iwram.lab"),noinline))
#else
#define HOT
#endif
int sphere(V o,V d,int limit,V *normal,V centre,int radius);
int torus(V o,V d,int limit,V *normal,V centre,V axis,int major,int minor);
int klein(V o,V d,int limit,V *normal);
extern volatile uint32_t meter[32];
#endif
