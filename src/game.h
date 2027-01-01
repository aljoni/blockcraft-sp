#pragma once
#include "world.h"
#include "paint.h"
#include "save.h"
#include "audio.h"
extern int lastMaterial,vy, grounded, wet, notice;
void fresh(unsigned seed);
void home(void);
int stepPlayer(unsigned held,unsigned edge);
int change(int x,int y,int z,int m);
int interact(int build);
Camera view(int step);
void locate(void);
