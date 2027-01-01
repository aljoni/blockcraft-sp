#pragma once
#include "hw.h"
// Position and eye in Q8 blocks, yaw in turns/1024. Pitch is horizon offset at native size.
typedef struct {int x,eye,z,yaw,pitch,phase,step,range,clock;} Camera;
typedef struct {int x,y,z,dx,dy,dz,m;} Hit;
extern const int16_t sine[1024];
#define SIN(a) sine[(a)&1023]
#define COS(a) SIN((a)+256)
void setup(Camera c);
void render(int first,int last,int method);
Hit pick(Camera c);
Hit scoop(Camera c);
void texture(int material,int x,int y,int w);
