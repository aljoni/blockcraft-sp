#pragma once
#include "paint.h"

/* An immutable exposure. Focal length in display pixels, focus distance in
   forward blocks, aperture 0..4, exposure -3..3, quality 0..4. */
typedef struct { Camera cam; int fov,focus,aperture,exposure,quality; } Optics;
void lensSetup(Optics o);
u16 tracePixel(int x,int y,int sample);
