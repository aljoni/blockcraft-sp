#pragma once
#include "paint.h"

/* Geometry plates report the pinhole centre ray, independent of aperture,
   exposure, quality and elapsed rendering time. */
enum Plate {
    PLATE_COLOUR, PLATE_GREY, PLATE_RANGE, PLATE_INVERSE, PLATE_FALSE,
    PLATE_NORMAL, PLATE_ID, PLATE_AO, PLATE_LIGHT, PLATE_Z, PLATE_COUNT
};
enum Finish { FINISH_CLEAN, FINISH_SMOOTH, FINISH_GLOW, FINISH_BOTH };
/* Camera origin Q8, focal length pixels, focus forward blocks,
   aperture 0..4, exposure -3..3, quality 0..5. */
typedef struct { Camera cam; int fov,focus,aperture,exposure,quality,output,finish; } Optics;
void lensSetup(Optics o);
u16 tracePixel(int x,int y,int sample);
unsigned lensDepth(int x,int y);  /* first interface range Q12, zero for a miss */
