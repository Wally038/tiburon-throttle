#include "TrainAnimation.h"
#include <math.h>

namespace {
constexpr int SCREEN_W = 128;
constexpr int RAIL_Y = 60;            // top of the rail
constexpr float SPEED_PX_PER_S = 34;  // how fast the train crosses
constexpr int LOCO_LEN = 42;          // cab back to cowcatcher tip
constexpr int COACH_LEN = 28;
constexpr int GAP = 4;                // coupling between coach and loco
constexpr int TRAIN_LEN = COACH_LEN + GAP + LOCO_LEN;
constexpr int LOOP_PX = SCREEN_W + TRAIN_LEN + 24; // a short pause off-screen
constexpr unsigned long PUFF_EVERY_MS = 320;
constexpr unsigned long PUFF_LIFE_MS = 1500;
constexpr float DRIVER_R = 5;         // driving wheel radius

/// Distance travelled (px) at time ms; the train's left end is at
/// distance - TRAIN_LEN, wrapping round once it has left the screen.
float distanceAt(unsigned long ms) { return ms * SPEED_PX_PER_S / 1000.0f; }
int locoXAt(unsigned long ms) {
  int d = int(distanceAt(ms)) % LOOP_PX;
  return d - LOCO_LEN; // loco's left (cab) edge; the coach trails behind
}

void wheel(U8G2 &g, int cx, int cy, int r, float angle) {
  // Clear behind the wheel so it reads as a wheel in front of the body.
  g.setDrawColor(0);
  g.drawDisc(cx, cy, r);
  g.setDrawColor(1);
  g.drawCircle(cx, cy, r);
  if (r >= 4) {
    // Two spokes that turn as the train moves.
    for (int s = 0; s < 2; s++) {
      float a = angle + s * float(M_PI) / 2;
      int dx = lroundf(cosf(a) * (r - 1)), dy = lroundf(sinf(a) * (r - 1));
      g.drawLine(cx - dx, cy - dy, cx + dx, cy + dy);
    }
  } else {
    g.drawPixel(cx, cy);
  }
}

void track(U8G2 &g) {
  g.drawHLine(0, RAIL_Y, SCREEN_W);
  for (int x = 2; x < SCREEN_W; x += 8)
    g.drawBox(x, RAIL_Y + 2, 4, 2); // sleepers
}

void coach(U8G2 &g, int x, int bob, float angle) {
  int top = RAIL_Y - 19 + bob;
  g.drawRBox(x, top, COACH_LEN, 3, 1);       // roof
  g.drawFrame(x + 1, top + 3, COACH_LEN - 2, 11); // body
  for (int w = 0; w < 4; w++)                 // windows
    g.drawBox(x + 4 + w * 6, top + 5, 4, 4);
  g.drawHLine(x + 1, top + 11, COACH_LEN - 2); // waist line
  g.drawHLine(x + COACH_LEN - 1, RAIL_Y - 7, GAP + 1); // coupling
  wheel(g, x + 6, RAIL_Y - 3, 3, angle);
  wheel(g, x + COACH_LEN - 7, RAIL_Y - 3, 3, angle);
}

void loco(U8G2 &g, int x, int bob, float angle, unsigned long ms) {
  // Body sits on a footplate just above the big driving wheels.
  const int base = RAIL_Y - 12 + bob;

  // Cab, with a window and an overhanging roof.
  g.drawBox(x - 1, base - 14, 15, 2);
  g.drawBox(x, base - 12, 12, 12);
  g.setDrawColor(0);
  g.drawBox(x + 3, base - 10, 6, 5);
  g.setDrawColor(1);

  // Boiler with a dome, a chimney with a flared cap, and a headlamp.
  g.drawRBox(x + 12, base - 9, 25, 9, 3);
  g.drawDisc(x + 20, base - 9, 3, U8G2_DRAW_UPPER_LEFT | U8G2_DRAW_UPPER_RIGHT);
  g.drawBox(x + 30, base - 14, 4, 5);
  g.drawBox(x + 29, base - 16, 6, 2);
  g.drawBox(x + 37, base - 8, 2, 3);
  // The lamp twinkles with a little beam.
  if ((ms / 400) % 3)
    for (int i = 0; i < 3; i++)
      g.drawPixel(x + 41 + i * 2, base - 7);

  // Footplate and cowcatcher.
  g.drawHLine(x, base, 38);
  g.drawLine(x + 37, base, x + 41, RAIL_Y - 1);
  g.drawLine(x + 36, base, x + 38, RAIL_Y - 1);

  // Wheels stay on the rail (no bob): a small one under the cab, two big
  // drivers joined by a coupling rod, and a little one at the front.
  wheel(g, x + 6, RAIL_Y - 3, 3, angle * DRIVER_R / 3);
  const int d1 = x + 17, d2 = x + 29, dy = RAIL_Y - 1 - int(DRIVER_R);
  wheel(g, d1, dy, DRIVER_R, angle);
  wheel(g, d2, dy, DRIVER_R, angle);
  int px = lroundf(cosf(angle) * 3), py = lroundf(sinf(angle) * 3);
  g.drawLine(d1 + px, dy + py, d2 + px, dy + py);
  wheel(g, x + 36, RAIL_Y - 3, 2, 0);
}

void smoke(U8G2 &g, unsigned long ms, int top) {
  // Each puff leaves the chimney, then hangs in the air (the train moves on
  // under it), drifting up and back and growing as it fades.
  g.setClipWindow(0, top, SCREEN_W - 1, 63);
  unsigned long newest = ms - ms % PUFF_EVERY_MS;
  for (int k = 0; k * PUFF_EVERY_MS <= PUFF_LIFE_MS; k++) {
    if (newest < k * PUFF_EVERY_MS)
      break;
    unsigned long born = newest - k * PUFF_EVERY_MS;
    unsigned long age = ms - born;
    if (age >= PUFF_LIFE_MS)
      continue;
    int chimneyX = locoXAt(born) + 32;
    // Don't puff while the train is wrapping round off-screen.
    if (chimneyX < -10 || chimneyX > SCREEN_W + 10)
      continue;
    float f = float(age) / PUFF_LIFE_MS;
    int cx = chimneyX - int(f * 16) + ((born / PUFF_EVERY_MS) % 2 ? 1 : -1);
    int cy = RAIL_Y - 30 - int(f * 2);
    int r = 1 + int(f * 2.9f);
    if (f < 0.55f)
      g.drawDisc(cx, cy, r); // fresh, solid puff
    else
      g.drawCircle(cx, cy, r); // thinning out
  }
  g.setMaxClipWindow();
}
} // namespace

void drawTrainScene(U8G2 &g, unsigned long ms, int top) {
  track(g);
  float dist = distanceAt(ms);
  float angle = dist / DRIVER_R;          // wheels roll without slipping
  int bob = (int(angle / float(M_PI)) % 2); // a gentle chuff-chuff bounce
  int x = locoXAt(ms);
  g.setClipWindow(0, top, SCREEN_W - 1, 63);
  coach(g, x - GAP - COACH_LEN, bob, angle * DRIVER_R / 3);
  loco(g, x, bob, angle, ms);
  g.setMaxClipWindow();
  smoke(g, ms, top);
}
