#pragma once
#include <U8g2lib.h>

/// A little steam train chuffing across the bottom of the screen, pulling a
/// coach and puffing smoke. Drawn into the current U8g2 buffer between
/// y = top and the bottom of the screen; everything is worked out from ms,
/// so it runs at the same speed whatever the frame rate.
void drawTrainScene(U8G2 &g, unsigned long ms, int top);
