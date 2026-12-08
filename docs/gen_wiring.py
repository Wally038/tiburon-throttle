"""Generate docs/wiring.svg for the Tiburon throttle.

Usage: python3 docs/gen_wiring.py docs/wiring.svg

Logical wiring diagram: Feather ESP32-S3 in the middle with both headers in
silkscreen order, power key / NeoKey / battery on the right, slider/OLED/encoder on the left.
If you change pins in include/config.h, update the power key section here too.
"""
import sys


out = sys.argv[1]
W, H = 1300, 1050
FONT = "font-family='Helvetica, Arial, sans-serif'"
svg = []
a = svg.append

def text(x, y, s, size=13, anchor="start", weight="normal", fill="#222", extra=""):
    s = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
    a(f"<text x='{x}' y='{y}' font-size='{size}' text-anchor='{anchor}' font-weight='{weight}' fill='{fill}' {FONT} {extra}>{s}</text>")

def rect(x, y, w, h, fill="#fff", stroke="#333", rx=6, sw=1.5, extra=""):
    a(f"<rect x='{x}' y='{y}' width='{w}' height='{h}' rx='{rx}' fill='{fill}' stroke='{stroke}' stroke-width='{sw}' {extra}/>")

def wire(points, color, width=2.6):
    d = " ".join(f"{x},{y}" for x, y in points)
    a(f"<polyline points='{d}' fill='none' stroke='{color}' stroke-width='{width}' stroke-linejoin='round' stroke-linecap='round'/>")

def dot(x, y, r=4, fill="#333"):
    a(f"<circle cx='{x}' cy='{y}' r='{r}' fill='{fill}'/>")

def ground(x, y, direction="right"):
    """Ground symbol: short stub to the right (or down), then three bars."""
    if direction == "right":
        wire([(x, y), (x + 18, y), (x + 18, y + 6)], "#111", 2)
        gx, gy = x + 18, y + 6
    else:
        wire([(x, y), (x, y + 14)], "#111", 2)
        gx, gy = x, y + 14
    a(f"<line x1='{gx-8}' y1='{gy}' x2='{gx+8}' y2='{gy}' stroke='#111' stroke-width='2'/>")
    a(f"<line x1='{gx-5}' y1='{gy+4}' x2='{gx+5}' y2='{gy+4}' stroke='#111' stroke-width='2'/>")
    a(f"<line x1='{gx-2}' y1='{gy+8}' x2='{gx+2}' y2='{gy+8}' stroke='#111' stroke-width='2'/>")

a(f"<svg xmlns='http://www.w3.org/2000/svg' width='{W}' height='{H}' viewBox='0 0 {W} {H}'>")
rect(0, 0, W, H, fill="#fafaf7", stroke="none", rx=0)
text(W / 2, 34, "Tiburon Railroad Museum DCC-EX Throttle: Wiring", 22, "middle", "bold")
text(W / 2, 56, "Adafruit ESP32-S3 Feather (#5477). Pins are shown in silkscreen order; check the labels on your board.", 13, "middle", fill="#555")

# ---------------------------------------------------------------- Feather
FX, FY, FW, FH = 520, 200, 200, 560
rect(FX, FY, FW, FH, fill="#1f3b73", stroke="#0f1f40", rx=14, sw=2)
text(FX + FW / 2, FY + FH / 2 - 10, "ESP32-S3", 18, "middle", "bold", "#fff")
text(FX + FW / 2, FY + FH / 2 + 12, "Feather", 18, "middle", "bold", "#fff")
text(FX + FW / 2, FY + FH / 2 + 32, "#5477", 13, "middle", fill="#c9d6f2")

# USB-C and JST battery connector on the top edge (same end as RST).
rect(FX + 80, FY - 16, 44, 22, fill="#9aa3ad", stroke="#555", rx=4)
text(FX + 102, FY + 22, "USB-C", 11, "middle", fill="#fff")
rect(FX + 140, FY - 14, 34, 20, fill="#f2f2f2", stroke="#555", rx=2)
text(FX + 157, FY + 22, "BATT", 11, "middle", fill="#fff")
text(FX + 147, FY - 2, "-", 13, "middle", "bold")
text(FX + 167, FY - 2, "+", 13, "middle", "bold")
# STEMMA QT on the bottom edge.
rect(FX + 26, FY + FH - 6, 40, 18, fill="#f2f2f2", stroke="#555", rx=2)
text(FX + 46, FY + FH - 14, "STEMMA QT", 10, "middle", fill="#fff")

left_pins = ["RST", "3V", "NC", "GND", "A0", "A1", "A2", "A3", "A4", "A5", "SCK", "MO", "MI", "RX", "TX", "DB"]
right_pins = ["BAT", "EN", "USB", "13", "12", "11", "10", "9", "6", "5", "SCL", "SDA"]
PIN_STEP = 30
LY0 = FY + 45
RY0 = LY0 + 3 * PIN_STEP
pin = {}
used = {"3V", "GND", "A0", "A5", "12", "5"}
for i, p in enumerate(left_pins):
    y = LY0 + i * PIN_STEP
    pin[p] = (FX, y)
    dot(FX, y, 5, "#f5c542" if p in used else "#8892a6")
    text(FX + 12, y + 4, p, 12, "start", "bold" if p in used else "normal", "#fff" if p in used else "#aab4c8")
for i, p in enumerate(right_pins):
    y = RY0 + i * PIN_STEP
    pin["R" + p] = (FX + FW, y)
    dot(FX + FW, y, 5, "#f5c542" if p in used else "#8892a6")
    text(FX + FW - 12, y + 4, p, 12, "end", "bold" if p in used else "normal", "#fff" if p in used else "#aab4c8")

# ---------------------------------------------------------------- Battery (top right)
BX, BW = 960, 300
bx, by, bw, bh = BX, 110, BW, 112
rect(bx, by, bw, bh, fill="#fff", stroke="#444")
text(bx + 14, by + 22, "3 x AA NiMH HOLDER", 15, "start", "bold")
text(bx + 14, by + 39, "#4779 / #3287, on/off switch, JST-PH", 11, "start", fill="#555")
text(bx + 14, by + 58, "Switch OFF before plugging in USB!", 12, "start", "bold", "#c0262d")
text(bx + 14, by + 76, "Third-party holder? Check polarity.", 11, "start", fill="#c0262d")
jx_neg, jx_pos, jy = FX + 147, FX + 167, FY - 14
wire([(jx_pos, jy), (jx_pos, 88), (946, 88), (946, by + 34), (bx, by + 34)], "#d22", 3)
wire([(jx_neg, jy), (jx_neg, 76), (952, 76), (952, by + 54), (bx, by + 54)], "#111", 3)
text(bx + 14, by + 98, "Red (+) and black (-) plug into BATT.", 11, "start", fill="#333")

# ---------------------------------------------------------------- Power key (right)
SW_COLOR = "#2266cc"
LED_COLOR = "#e07b00"
DATA_COLOR = "#8e3cc7"
px0, py0, pw, ph = BX, 250, BW, 220
rect(px0, py0, pw, ph, fill="#fff", stroke="#444")
text(px0 + 14, py0 + 22, "POWER KEY", 15, "start", "bold")
text(px0 + 14, py0 + 39, "NeoKey socket breakout #4978 + MX switch", 11, "start", fill="#555")
text(px0 + 14, py0 + 54, "Pads on the back: A C + - I O", 11, "start", fill="#555")
a(f"<rect x='{px0 + pw - 74}' y='{py0 + 70}' width='56' height='56' rx='6' fill='#3aa655' stroke='#333' stroke-width='2'/>")
a(f"<rect x='{px0 + pw - 64}' y='{py0 + 80}' width='36' height='36' rx='4' fill='none' stroke='#fff' stroke-width='2' opacity='0.7'/>")
t_a, t_i, t_v = py0 + 80, py0 + 120, py0 + 160
for ty, lbl, col in [(t_a, "A (switch): pin 5", SW_COLOR), (t_i, "I (pixel data): pin 12", DATA_COLOR),
                     (t_v, "+ (pixel power): pin A0", LED_COLOR)]:
    dot(BX, ty, 4.5)
    text(BX + 10, ty + 4, lbl, 11, "start", "bold", col)
text(px0 + 14, py0 + 192, "C (switch) and - (GND): to GND", 11, "start", fill="#555")
ground(px0 + 200, py0 + 188, "right")
text(px0 + 14, py0 + 208, "O: not used", 11, "start", "bold", "#c0262d")

px, pyv = pin["R5"]
wire([(px, pyv), (760, pyv), (760, t_a), (BX, t_a)], SW_COLOR)
px, pyv = pin["R12"]
wire([(px, pyv), (780, pyv), (780, t_i), (BX, t_i)], DATA_COLOR)
px, pyv = pin["A0"]
wire([(px, pyv), (500, pyv), (500, 132), (920, 132), (920, t_v), (BX, t_v)], LED_COLOR)

# ---------------------------------------------------------------- NeoKey 1x4 (right)
kx, ky, kw, kh = BX, 500, BW, 200
rect(kx, ky, kw, kh, fill="#fff", stroke="#444")
text(kx + 14, ky + 22, "GUEST KEYS: NeoKey 1x4 QT", 15, "start", "bold")
text(kx + 14, ky + 39, "#4980, I2C address 0x30, 4 x MX switches", 11, "start", fill="#555")
keys = [("DIR", "#3aa655"), ("HORN", "#3b7dd8"), ("LIGHT", "#f2c12e"), ("STOP", "#d93b30")]
for i, (lbl, col) in enumerate(keys):
    x = kx + 22 + i * 68
    a(f"<rect x='{x}' y='{ky + 56}' width='54' height='54' rx='6' fill='{col}' stroke='#333' stroke-width='2'/>")
    text(x + 27, ky + 128, f"{i}: {lbl}", 11, "middle", "bold")
text(kx + 14, ky + 152, "Key order left to right is set in config.h", 11, "start", fill="#555")
text(kx + 14, ky + 168, "(NEOKEY_KEY_...). No other wiring needed.", 11, "start", fill="#555")
rect(kx - 6, ky + kh - 30, 14, 26, fill="#f2f2f2", stroke="#555", rx=2)

# ---------------------------------------------------------------- Slider (left)
sx, sy0, sw_, sh = 60, 330, 300, 150
rect(sx, sy0, sw_, sh, fill="#fff", stroke="#444")
text(sx + 14, sy0 + 22, "SPEED SLIDER", 15, "start", "bold")
text(sx + 14, sy0 + 39, "#4219, 75 mm, 10 kOhm linear", 11, "start", fill="#555")
rect(sx + 20, sy0 + 92, 170, 10, fill="#ddd", stroke="#888", rx=5)
rect(sx + 120, sy0 + 82, 22, 30, fill="#333", stroke="#111", rx=3)
t_end1, t_wiper, t_end2 = sy0 + 60, sy0 + 95, sy0 + 130
for ty, lbl in [(t_end1, "end 1"), (t_wiper, "wiper (middle)"), (t_end2, "end 2")]:
    dot(sx + sw_, ty, 4.5)
    text(sx + sw_ - 10, ty + 4, lbl, 11, "end")
x3v, y3v = pin["3V"]
wire([(x3v, y3v), (430, y3v), (430, t_end1), (sx + sw_, t_end1)], "#d22")
xa5, ya5 = pin["A5"]
wire([(xa5, ya5), (410, ya5), (410, t_wiper), (sx + sw_, t_wiper)], "#1a9a50")
ground(sx + sw_, t_end2, "right")
text(sx + 14, sy0 + sh + 18, "Speed goes the wrong way? Swap end 1 and end 2,", 11, fill="#555")
text(sx + 14, sy0 + sh + 32, "or set SLIDER_INVERT true.", 11, fill="#555")
text(425, y3v - 6, "3V", 11, "end", "bold", "#d22")
text(405, ya5 - 6, "A5", 11, "end", "bold", "#1a9a50")

# ---------------------------------------------------------------- I2C devices (bottom left)
qx, qy = FX + 46, FY + FH + 12
ox, oy, ow, oh = 60, 640, 300, 96
rect(ox, oy, ow, oh, fill="#fff", stroke="#444")
text(ox + 14, oy + 22, "1.3\" OLED 128x64", 15, "start", "bold")
text(ox + 14, oy + 39, "#938, I2C address 0x3D (or 0x3C)", 11, "start", fill="#555")
rect(ox + 14, oy + 50, 110, 36, fill="#111", stroke="#444", rx=3)
text(ox + 69, oy + 73, "CAB 1234", 12, "middle", "bold", "#e8f4ff")
rect(ox + ow - 34, oy + oh - 24, 26, 14, fill="#f2f2f2", stroke="#555", rx=2)
rect(ox + ow - 34, oy + 10, 26, 14, fill="#f2f2f2", stroke="#555", rx=2)

nx, ny, nw, nh = 60, 800, 300, 120
rect(nx, ny, nw, nh, fill="#fff", stroke="#444")
text(nx + 14, ny + 22, "ANO NAVIGATION WHEEL", 15, "start", "bold")
text(nx + 14, ny + 39, "#6310, I2C address 0x49", 11, "start", fill="#555")
text(nx + 14, ny + 56, "STAFF ONLY: mount under a cover", 11, "start", "bold", "#c0262d")
a(f"<circle cx='{nx + 230}' cy='{ny + 76}' r='30' fill='#333' stroke='#111' stroke-width='2'/>")
a(f"<circle cx='{nx + 230}' cy='{ny + 76}' r='12' fill='#777' stroke='#111' stroke-width='1.5'/>")
text(nx + 14, ny + 80, "Hold centre 3 s", 11, fill="#555")
text(nx + 14, ny + 95, "to set the loco address", 11, fill="#555")
rect(nx + nw - 34, ny + 10, 26, 14, fill="#f2f2f2", stroke="#555", rx=2)
rect(nx + nw - 34, ny + nh - 24, 26, 14, fill="#f2f2f2", stroke="#555", rx=2)

QT = "#555"
# Feather STEMMA QT -> OLED (right-hand port), OLED (lower port) -> ANO
wire([(qx, qy + 6), (qx, 796), (410, 796), (410, oy + 17), (ox + ow - 8, oy + 17)], QT, 5)
wire([(ox + ow - 21, oy + oh - 10), (ox + ow - 21, ny + 10)], QT, 5)
text(418, 814, "STEMMA QT cable (I2C: SDA 3, SCL 4, 3V, GND)", 11, "start", fill="#555")
text(ox + ow - 30, 772, "STEMMA QT cable", 11, "end", fill="#555")
# ANO (second port) -> NeoKey 1x4
wire([(nx + nw - 21, ny + nh - 10), (nx + nw - 21, 1020), (940, 1020), (940, ky + kh - 17), (kx - 6, ky + kh - 17)], QT, 5)
text(600, 1038, "STEMMA QT cable to the NeoKey 1x4 (any order on the chain is fine)", 11, "middle", fill="#555")

# ---------------------------------------------------------------- Legend / notes
lx, ly = 430, 830
rect(lx, ly, 500, 175, fill="#fff", stroke="#bbb")
text(lx + 14, ly + 22, "Key and notes", 14, "start", "bold")
items = [(SW_COLOR, "power switch to Feather pin"), (LED_COLOR, "power key NeoPixel + (switched)"),
         (DATA_COLOR, "power key NeoPixel data"),
         ("#d22", "3V / battery +"), ("#1a9a50", "slider wiper (analog)"), ("#555", "STEMMA QT (I2C) cable")]
for i, (c, lbl) in enumerate(items):
    yy = ly + 42 + i * 18
    wire([(lx + 16, yy - 4), (lx + 50, yy - 4)], c, 4 if c == "#555" else 3)
    text(lx + 58, yy, lbl, 11)
ground(lx + 250, ly + 34, "right")
text(lx + 282, ly + 42, "= GND (any Feather GND pin;", 11)
text(lx + 282, ly + 56, "grounds can be daisy-chained)", 11)
notes = ["Wires that cross without a dot are not connected.",
         "No resistors needed (internal pull-up).",
         "Panel: 14 mm square cutouts, 1.5 mm plate.",
         "Free: A1-A4, 6, 9-11, 13, SCK, MO, MI, RX, TX."]
for i, n in enumerate(notes):
    text(lx + 250, ly + 82 + i * 18, n, 11, fill="#333")

a("</svg>")
open(out, "w").write("\n".join(svg))
print("wrote", out)
