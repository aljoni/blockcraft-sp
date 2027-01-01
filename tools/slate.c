// macOS release slates only. No access to a scene, image or emulator.
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static CGContextRef ctx;
static unsigned char pixels[640][960][4];
static void ink(int rgb){
    CGContextSetRGBFillColor(ctx,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,1.);
}
static void line(int y,CFStringRef name,int size,int colour,CFStringRef text){
    CTFontRef font=CTFontCreateWithName(name,size,NULL);
    const void *k[]={kCTFontAttributeName,kCTForegroundColorFromContextAttributeName};
    const void *v[]={font,kCFBooleanTrue};
    CFDictionaryRef style=CFDictionaryCreate(NULL,k,v,2,NULL,NULL);
    CFAttributedStringRef attr=CFAttributedStringCreate(NULL,text,style);
    CTLineRef l=CTLineCreateWithAttributedString(attr);
    CGFloat x=(960-CTLineGetTypographicBounds(l,NULL,NULL,NULL))*.5;
    ink(colour);CGContextSetTextPosition(ctx,x,640-y);CTLineDraw(l,ctx);
    CFRelease(l);CFRelease(attr);CFRelease(style);CFRelease(font);
}
int main(int argc,char **argv){
    if(argc!=2)return 1;
    CGColorSpaceRef space=CGColorSpaceCreateDeviceRGB();
    ctx=CGBitmapContextCreate(pixels,960,640,8,960*4,space,kCGImageAlphaPremultipliedLast);
    ink(0x10151e);CGContextFillRect(ctx,CGRectMake(0,0,960,640));
    const int gold=0xffc47d,cream=0xffefd3,mist=0xadbacc;
    ink(gold);CGContextFillEllipseInRect(ctx,CGRectMake(465,478,30,30));
    ink(0x10151e);CGContextFillRect(ctx,CGRectMake(460,475,40,12));
    ink(gold);CGContextFillRect(ctx,CGRectMake(437,484,86,2));
    line(218,CFSTR("Menlo"),18,gold,CFSTR("O P E N S P   /   C I N E M A"));
    if(!strcmp(argv[1],"in")){
        line(340,CFSTR("Georgia"),76,cream,CFSTR("A World Awakens"));
        line(437,CFSTR("Menlo"),20,mist,CFSTR("Private study   /   240 × 160   /   7× timeline speed"));
        line(554,CFSTR("Menlo"),16,gold,CFSTR("GAME BOY ADVANCE     ·     SILENT     ·     0.4.0"));
    }else{
        line(301,CFSTR("Georgia"),32,cream,CFSTR("Every new block was placed in simulation."));
        line(364,CFSTR("Georgia"),28,cream,CFSTR("The Game Boy Advance ROM calculated every photograph."));
        line(431,CFSTR("Menlo"),20,mist,CFSTR("Rendered offline through emulation."));
        line(554,CFSTR("Menlo"),17,gold,CFSTR("OpenSP.    /    0.4.0"));
    }
    CGContextRelease(ctx);CGColorSpaceRelease(space);
    for(int y=0;y<640;y++)for(int x=0;x<960;x++)fwrite(pixels[y][x],3,1,stdout);
}
