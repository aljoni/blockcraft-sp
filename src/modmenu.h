#pragma once
void discoverMods(void);
void worldFlip(int step,int phase);
const char *modsStatus(void);
int bindSavedLand(void);
int modMenu(void);
extern unsigned liveScripts, pendingPalette;
int scriptsStep(void);
void scriptsEdit(int placed,int material);
void scriptsReset(void);
void refreshEffects(void);
