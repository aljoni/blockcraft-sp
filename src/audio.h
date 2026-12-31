#ifndef OPENSP_AUDIO_H
#define OPENSP_AUDIO_H

/* Call audioInit once before enabling IRQ, audioFrame once per VBlank.
   The foreground owns these switches and the two fx mailboxes. */
extern volatile int musicOn,sfxOn,byWater,isNight,inCave;
enum {STEP=1, BREAK, PLACE, SWAP, JUMP, SAVE, SPLASH};
void audioInit(void);
void audioFrame(void);
void fx(int event,int material);

#endif
