#pragma once
void discoverMods(void);
void worldFlip(int step,int phase);
const char *modsStatus(void);
void modMenu(void);
extern unsigned liveScripts, pendingPalette;
void scriptsStep(void);
void scriptsEdit(int placed,int material);
void scriptsReset(void);
void refreshEffects(void);
