// Test-only clock and screenshot access, with optional button recording for cold replay.
// Headless integration audit. Buttons only, no RAM edits, savestates or BIOS image.
#include <mgba/core/core.h>
#include <mgba/core/log.h>
#include <assert.h>
#include <unistd.h>
#ifdef __APPLE__
#include <pthread/qos.h>
#endif
#ifndef OPENSP_TEST_REST_US
#define OPENSP_TEST_REST_US 2500
#endif
static void background(void){
#ifdef __APPLE__
    (void)pthread_set_qos_class_self_np(QOS_CLASS_UTILITY,0);
#endif
}
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "hw.h"
static struct mCore *g;
static color_t pixels[160*240];
static int frame;
static FILE *pcm,*film;
static unsigned changes;
static int16_t prev;
static void sampleAudio(struct mAVStream *s,int16_t left,int16_t right){
    (void)s;
    if(pcm){fwrite(&left,2,1,pcm);fwrite(&right,2,1,pcm);}
    if(left!=prev)changes++;
    prev=left;
}
static struct mAVStream monitor={.postAudioFrame=sampleAudio};
static void quiet(struct mLogger* l,int c,enum mLogLevel level,const char* f,va_list a){
    (void)l;(void)c;
    if(level&(mLOG_ERROR|mLOG_FATAL)){vfprintf(stderr,f,a);fputc(10,stderr);}
}
static struct mLogger logSink={.log=quiet};
static u32 probe(int i){return g->busRead32(g,0x02000000+i*4);}
static void run(int keys,int n){
#ifdef RECORD_INPUT
    recordInput(keys,n);
#endif
    g->setKeys(g,keys);
    for(int i=0;i<n;i++){
        g->runFrame(g);frame++;
        if(film&&!(frame%2))fwrite(pixels,sizeof pixels,1,film);
        if(!(frame%6))usleep(OPENSP_TEST_REST_US);
    }
}
#include <mgba-util/vfs.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/cart/gpio.h>
#include <fcntl.h>
static unsigned char ram[32768];
static unsigned rtc;
static int withoutFile;
static void boot(const char *path) {
    background();
    mLogSetDefaultLogger(&logSink);
    g=mCoreCreate(mPLATFORM_GBA);assert(g&&g->init(g));mCoreInitConfig(g,NULL);
    g->opts.useBios=false;g->opts.skipBios=true;
    g->setVideoBuffer(g,pixels,240);
    assert(g->loadROM(g,VFileOpen(path,O_RDONLY)));
    if(!withoutFile)assert(g->loadSave(g,VFileMemChunk(ram,sizeof ram)));
    g->reset(g);
    if(withoutFile==2)GBASavedataForceType(&((struct GBA *)g->board)->memory.savedata,SAVEDATA_FORCE_NONE);
    if(rtc){
        GBAHardwareInitRTC(&((struct GBA*)g->board)->memory.hw);
        g->rtc.override=RTC_FIXED;g->rtc.value=1000LL*rtc;
    }
    g->setAVStream(g,&monitor);
}
static void closeCore(void){
    void *mem=NULL;
    assert(g->savedataClone(g,&mem)==sizeof ram);
    memcpy(ram,mem,sizeof ram);free(mem);g->deinit(g);
}
static void snap(const char *name){
    char path[128];snprintf(path,sizeof(path),"build/%s.rgb",name);
    FILE *f=fopen(path,"wb");assert(f);
    for(int i=0;i<160*240;i++){
        unsigned int p=pixels[i];
        for(int j=0;j<3;j++)fputc((p>>(j*8))&255,f);
    }
    fclose(f);
}
