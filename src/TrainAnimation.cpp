#include "TrainAnimation.h"
#include <math.h>

namespace {
constexpr int SCREEN_W = 128;
constexpr int RAIL_Y = 60;            // top of the rail
constexpr float SPEED_PX_PER_S = 36;  // how fast the train crosses
constexpr int LOCO_LEN = 42;          // cab back to cowcatcher tip
constexpr int GAP = 4;                // coupling between cars
constexpr int CABOOSE_LEN = 28;
// One flat car per word, each carrying its word as the load.
const char *const WORDS[] = {"TIBURON", "RAILROAD", "MUSEUM"};
constexpr int NUM_FLATS = sizeof(WORDS) / sizeof(WORDS[0]);
const uint8_t *const LOAD_FONT = u8g2_font_helvB08_tr;
constexpr int FLAT_PAD = 4;           // deck overhang each side of the word

// Where each word's load sits this frame (left end, unmirrored), so it can
// be written the right way round after the picture is mirrored.
int wordX[NUM_FLATS];
int wordBob[NUM_FLATS];
bool wordShown[NUM_FLATS];

// Worked out from the font on the first frame.
int flatLen[NUM_FLATS];
int loopPx = 0; // distance between one pass of the train and the next
constexpr unsigned long PUFF_EVERY_MS = 320;
constexpr unsigned long PUFF_LIFE_MS = 1500;
constexpr float DRIVER_R = 5;         // driving wheel radius

void measureTrain(U8G2 &g) {
  if (loopPx)
    return;
  g.setFont(LOAD_FONT);
  int len = LOCO_LEN;
  for (int i = 0; i < NUM_FLATS; i++) {
    flatLen[i] = g.getStrWidth(WORDS[i]) + 2 * FLAT_PAD;
    len += GAP + flatLen[i];
  }
  len += GAP + CABOOSE_LEN;
  loopPx = SCREEN_W + len + 30; // a short pause off-screen between passes
}

/// Distance travelled (px) at time ms. The loco's front reaches the left
/// edge of the screen at the start of each pass; the cars trail behind.
float distanceAt(unsigned long ms) { return ms * SPEED_PX_PER_S / 1000.0f; }
int locoXAt(unsigned long ms) {
  int d = int(distanceAt(ms)) % loopPx;
  return d - LOCO_LEN; // loco's left (cab) edge
}

// ---------------------------------------------------------------------------
// Drawing helpers that clip at the left and right screen edges themselves.
// U8g2 takes unsigned coordinates, so a shape that starts off the left edge
// (a negative x) wraps round and can draw stray lines right across the
// screen. Every shape in the train goes through these instead.
// ---------------------------------------------------------------------------
void cHLine(U8G2 &g, int x, int y, int w) {
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (x + w > SCREEN_W)
    w = SCREEN_W - x;
  if (w > 0 && y >= 0 && y < 64)
    g.drawHLine(x, y, w);
}
void cVLine(U8G2 &g, int x, int y, int h) {
  if (x >= 0 && x < SCREEN_W && h > 0)
    g.drawVLine(x, y, h);
}
void cPixel(U8G2 &g, int x, int y) {
  if (x >= 0 && x < SCREEN_W && y >= 0 && y < 64)
    g.drawPixel(x, y);
}
void cBox(U8G2 &g, int x, int y, int w, int h) {
  for (int i = 0; i < h; i++)
    cHLine(g, x, y + i, w);
}
void cFrame(U8G2 &g, int x, int y, int w, int h) {
  cHLine(g, x, y, w);
  cHLine(g, x, y + h - 1, w);
  cVLine(g, x, y, h);
  cVLine(g, x + w - 1, y, h);
}
void cLine(U8G2 &g, int x0, int y0, int x1, int y1) {
  // Bresenham, one pixel at a time.
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  for (;;) {
    cPixel(g, x0, y0);
    if (x0 == x1 && y0 == y1)
      break;
    int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}
/// Half-width of a circle of radius r at row dy from its centre.
int circleSpan(int r, int dy) { return int(sqrtf(float(r * r - dy * dy)) + 0.5f); }
void cDisc(U8G2 &g, int cx, int cy, int r, bool upperHalfOnly = false) {
  for (int dy = -r; dy <= (upperHalfOnly ? 0 : r); dy++) {
    int dx = circleSpan(r, dy);
    cHLine(g, cx - dx, cy + dy, 2 * dx + 1);
  }
}
void cCircle(U8G2 &g, int cx, int cy, int r) {
  // Midpoint circle.
  int x = r, y = 0, err = 1 - r;
  while (x >= y) {
    for (int sx : {-1, 1})
      for (int sy : {-1, 1}) {
        cPixel(g, cx + sx * x, cy + sy * y);
        cPixel(g, cx + sx * y, cy + sy * x);
      }
    y++;
    if (err < 0) {
      err += 2 * y + 1;
    } else {
      x--;
      err += 2 * (y - x) + 1;
    }
  }
}
void cRBox(U8G2 &g, int x, int y, int w, int h, int r) {
  for (int i = 0; i < h; i++) {
    int fromEdge = i < r ? i : (i >= h - r ? h - 1 - i : r);
    int inset = fromEdge < r ? r - circleSpan(r, r - fromEdge) : 0;
    cHLine(g, x + inset, y + i, w - 2 * inset);
  }
}

void wheel(U8G2 &g, int cx, int cy, int r, float angle) {
  // Clear behind the wheel so it reads as a wheel in front of the body.
  g.setDrawColor(0);
  cDisc(g, cx, cy, r);
  g.setDrawColor(1);
  cCircle(g, cx, cy, r);
  if (r >= 4) {
    // Two spokes that turn as the train moves.
    for (int s = 0; s < 2; s++) {
      float a = angle + s * float(M_PI) / 2;
      int dx = lroundf(cosf(a) * (r - 1)), dy = lroundf(sinf(a) * (r - 1));
      cLine(g, cx - dx, cy - dy, cx + dx, cy + dy);
    }
  } else {
    cPixel(g, cx, cy);
  }
}

void track(U8G2 &g) {
  cHLine(g, 0, RAIL_Y, SCREEN_W);
  for (int x = 2; x < SCREEN_W; x += 8)
    cBox(g, x, RAIL_Y + 2, 4, 2); // sleepers
}

/// A flat car carrying a word in big letters. x is its left end.
void flatCar(U8G2 &g, int x, int len, int bob, float angle) {
  const int deck = RAIL_Y - 8 + bob;
  cBox(g, x, deck, len, 2);                    // deck
  cHLine(g, x + 3, deck + 2, len - 6);         // underframe
  // The word itself is drawn later, after mirroring (see drawTrainScene).
  cHLine(g, x + len, RAIL_Y - 6, GAP);         // coupling to the car ahead
  wheel(g, x + 5, RAIL_Y - 3, 3, angle);
  wheel(g, x + len - 6, RAIL_Y - 3, 3, angle);
}

/// The caboose bringing up the rear: a cupola on the roof, end platforms
/// with railings, and a marker lamp that blinks at the back.
void caboose(U8G2 &g, int x, int bob, float angle, unsigned long ms) {
  const int floorY = RAIL_Y - 7 + bob;
  const int top = floorY - 11;
  cBox(g, x, floorY, CABOOSE_LEN, 2);               // floor and platforms
  cRBox(g, x + 3, top - 2, CABOOSE_LEN - 6, 3, 1);  // roof
  cFrame(g, x + 4, top, CABOOSE_LEN - 8, 11);       // body
  cBox(g, x + 11, top - 6, 7, 4);                   // cupola
  cBox(g, x + 10, top - 7, 9, 1);                   // cupola roof
  g.setDrawColor(0);
  cBox(g, x + 13, top - 5, 3, 2);                   // cupola window
  g.setDrawColor(1);
  cBox(g, x + 7, top + 3, 4, 4);                    // windows
  cBox(g, x + 17, top + 3, 4, 4);
  for (int side : {x, x + CABOOSE_LEN - 1}) {         // platform railings
    cVLine(g, side, floorY - 5, 5);
    cHLine(g, side < x + 2 ? side : side - 2, floorY - 5, 3);
  }
  if ((ms / 500) % 2)                                 // blinking marker lamp
    cBox(g, x - 2, top + 1, 2, 2);
  cHLine(g, x + CABOOSE_LEN, RAIL_Y - 6, GAP);      // coupling
  wheel(g, x + 6, RAIL_Y - 3, 3, angle);
  wheel(g, x + CABOOSE_LEN - 7, RAIL_Y - 3, 3, angle);
}

void loco(U8G2 &g, int x, int bob, float angle, unsigned long ms) {
  // Body sits on a footplate just above the big driving wheels.
  const int base = RAIL_Y - 12 + bob;

  // Cab, with a window and an overhanging roof.
  cBox(g, x - 1, base - 14, 15, 2);
  cBox(g, x, base - 12, 12, 12);
  g.setDrawColor(0);
  cBox(g, x + 3, base - 10, 6, 5);
  g.setDrawColor(1);

  // Boiler with a dome, a chimney with a flared cap, and a headlamp.
  cRBox(g, x + 12, base - 9, 25, 9, 3);
  cDisc(g, x + 20, base - 9, 3, true);
  cBox(g, x + 30, base - 14, 4, 5);
  cBox(g, x + 29, base - 16, 6, 2);
  cBox(g, x + 37, base - 8, 2, 3);
  // The lamp twinkles with a little beam.
  if ((ms / 400) % 3)
    for (int i = 0; i < 3; i++)
      cPixel(g, x + 41 + i * 2, base - 7);

  // Footplate and cowcatcher.
  cHLine(g, x, base, 38);
  cLine(g, x + 37, base, x + 41, RAIL_Y - 1);
  cLine(g, x + 36, base, x + 38, RAIL_Y - 1);

  // Wheels stay on the rail (no bob): a small one under the cab, two big
  // drivers joined by a coupling rod, and a little one at the front.
  wheel(g, x + 6, RAIL_Y - 3, 3, angle * DRIVER_R / 3);
  const int d1 = x + 17, d2 = x + 29, dy = RAIL_Y - 1 - int(DRIVER_R);
  wheel(g, d1, dy, DRIVER_R, angle);
  wheel(g, d2, dy, DRIVER_R, angle);
  int px = lroundf(cosf(angle) * 3), py = lroundf(sinf(angle) * 3);
  cLine(g, d1 + px, dy + py, d2 + px, dy + py);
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
      cDisc(g, cx, cy, r); // fresh, solid puff
    else
      cCircle(g, cx, cy, r); // thinning out
  }
  g.setMaxClipWindow();
}
/// Mirror rows top..63 of the frame buffer left to right. (SSD1306 buffer:
/// 8 pages of 128 bytes, each byte a column of 8 rows, bit 0 at the top.)
void mirrorBand(U8G2 &g, int top) {
  uint8_t *buf = g.getBufferPtr();
  for (int page = top / 8; page < 8; page++) {
    // In the first page only swap the rows at or below 'top'.
    uint8_t mask = (page == top / 8) ? uint8_t(0xFF << (top % 8)) : 0xFF;
    uint8_t *row = buf + page * SCREEN_W;
    for (int x = 0; x < SCREEN_W / 2; x++) {
      uint8_t &l = row[x], &r = row[SCREEN_W - 1 - x];
      uint8_t lb = l & mask, rb = r & mask;
      l = (l & ~mask) | rb;
      r = (r & ~mask) | lb;
    }
  }
}
} // namespace

void drawTrainScene(U8G2 &g, unsigned long ms, int top) {
  measureTrain(g);
  track(g);
  float dist = distanceAt(ms);
  float angle = dist / DRIVER_R;          // wheels roll without slipping
  int bob = (int(angle / float(M_PI)) % 2); // a gentle chuff-chuff bounce
  int x = locoXAt(ms);
  g.setClipWindow(0, top, SCREEN_W - 1, 63);
  loco(g, x, bob, angle, ms);
  // The cars follow, each bouncing out of step with the one in front.
  float carAngle = angle * DRIVER_R / 3; // small wheels turn faster
  int cx = x;
  for (int i = 0; i < NUM_FLATS; i++) {
    cx -= GAP + flatLen[i];
    wordShown[i] = cx < SCREEN_W && cx + flatLen[i] + GAP >= 0;
    wordX[i] = cx + FLAT_PAD;
    wordBob[i] = (bob + i + 1) % 2;
    if (wordShown[i])
      flatCar(g, cx, flatLen[i], wordBob[i], carAngle);
  }
  cx -= GAP + CABOOSE_LEN;
  if (cx < SCREEN_W && cx + CABOOSE_LEN + GAP >= 0)
    caboose(g, cx, (bob + NUM_FLATS + 1) % 2, carAngle, ms);
  g.setMaxClipWindow();
  smoke(g, ms, top);

  // Everything above is drawn heading right; flip it so the train runs
  // right to left and the words read "TIBURON RAILROAD MUSEUM" in order as the
  // cars roll in. Then write the words the right way round on their cars.
  mirrorBand(g, top);
  g.setFont(LOAD_FONT);
  for (int i = 0; i < NUM_FLATS; i++) {
    if (!wordShown[i])
      continue;
    int w = g.getStrWidth(WORDS[i]);
    g.drawStr(SCREEN_W - wordX[i] - w, RAIL_Y - 9 + wordBob[i], WORDS[i]);
  }
}
