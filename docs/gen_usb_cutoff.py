"""Generate docs/usb-cutoff.svg: the USB battery cut-off relay circuit.

Usage: python3 docs/gen_usb_cutoff.py docs/usb-cutoff.svg

A 5 V relay, powered from the Feather's USB pin, opens the AA pack's + lead
whenever USB is plugged in, so the Feather's LiPo charger can never try to
charge the AA cells. Both normally-closed contacts of the DPDT relay are wired
in series, so one stuck contact can't defeat the cut-off.
"""
import sys

out = sys.argv[1]
W, H = 1100, 760
FONT = "font-family='Helvetica, Arial, sans-serif'"
svg = []
a = svg.append

RED, BLACK, PURPLE, GREY = "#d22", "#111", "#7a3db8", "#555"


def esc(s):
    return s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def text(x, y, s, size=13, anchor="start", weight="normal", fill="#222"):
    a(f"<text x='{x}' y='{y}' font-size='{size}' text-anchor='{anchor}' font-weight='{weight}' fill='{fill}' {FONT}>{esc(s)}</text>")


def rect(x, y, w, h, fill="#fff", stroke="#333", rx=6, sw=1.5, dash=None):
    d = f" stroke-dasharray='{dash}'" if dash else ""
    a(f"<rect x='{x}' y='{y}' width='{w}' height='{h}' rx='{rx}' fill='{fill}' stroke='{stroke}' stroke-width='{sw}'{d}/>")


def wire(points, color, width=3):
    d = " ".join(f"{x},{y}" for x, y in points)
    a(f"<polyline points='{d}' fill='none' stroke='{color}' stroke-width='{width}' stroke-linejoin='round' stroke-linecap='round'/>")


def dot(x, y, r=4.5, fill="#333"):
    a(f"<circle cx='{x}' cy='{y}' r='{r}' fill='{fill}'/>")


def ring(x, y, r=5):
    a(f"<circle cx='{x}' cy='{y}' r='{r}' fill='#fff' stroke='#333' stroke-width='2'/>")


def nc_contact(x, y, label):
    """Normally-closed changeover pole: COM at x, NC at x+90 (closed), NO above (open)."""
    ring(x, y)
    ring(x + 90, y)
    ring(x + 90, y - 34)
    # Blade resting on NC.
    a(f"<line x1='{x}' y1='{y}' x2='{x + 86}' y2='{y - 4}' stroke='#333' stroke-width='3'/>")
    text(x, y + 22, "COM", 11, "middle", "bold")
    text(x + 90, y + 22, "NC", 11, "middle", "bold")
    text(x + 104, y - 30, "NO (not used)", 10, "start", fill="#888")
    text(x + 45, y - 50, label, 11, "middle", fill="#555")


a(f"<svg xmlns='http://www.w3.org/2000/svg' width='{W}' height='{H}' viewBox='0 0 {W} {H}'>")
rect(0, 0, W, H, fill="#fafaf7", stroke="none", rx=0)
text(W / 2, 34, "USB Battery Cut-off (one per throttle)", 22, "middle", "bold")
text(W / 2, 56, "Disconnects the AA pack whenever USB is plugged in, so the Feather's LiPo charger can't charge the AAs.",
     13, "middle", fill="#555")

# ---------------------------------------------------------------- AA holder
hx, hy, hw, hh = 40, 170, 210, 150
rect(hx, hy, hw, hh)
text(hx + 14, hy + 24, "3 x AA NiMH HOLDER", 14, "start", "bold")
text(hx + 14, hy + 42, "#4779 / #3287", 11, "start", fill="#555")
for i in range(3):
    rect(hx + 16, hy + 58 + i * 26, 120, 18, fill="#e9e3c9", stroke="#777", rx=8)
dot(hx + hw, hy + 70, fill=RED)
text(hx + hw - 10, hy + 74, "+ (red)", 11, "end", "bold", RED)
dot(hx + hw, hy + 130, fill=BLACK)
text(hx + hw - 10, hy + 134, "- (black)", 11, "end", "bold")
AA_POS = (hx + hw, hy + 70)
AA_NEG = (hx + hw, hy + 130)

# ---------------------------------------------------------------- Relay
rx_, ry_, rw_, rh_ = 330, 120, 420, 330
rect(rx_, ry_, rw_, rh_, fill="#fff", stroke="#666", rx=10, dash="8,6")
text(rx_ + 14, ry_ + 24, "RELAY: Panasonic TQ2-5V (DPDT, 5 V coil, non-latching)", 13, "start", "bold")
text(rx_ + 14, ry_ + 42, "Pin numbers vary by relay: match COM / NC / coil to its datasheet.", 11, "start", fill="#555")

cy = AA_POS[1]  # contact row lines up with the AA + lead
p1x, p2x = rx_ + 40, rx_ + 220
nc_contact(p1x, cy, "Pole 1")
nc_contact(p2x, cy, "Pole 2")
wire([AA_POS, (p1x - 5, cy)], RED)
wire([(p1x + 95, cy), (p2x - 5, cy)], RED)  # NC1 -> COM2 (contacts in series)
text((p1x + 95 + p2x - 5) / 2, cy - 8, "link", 10, "middle", fill=RED)

# Coil with flyback diode.
coil_y = 340
cxl, cxr = rx_ + 150, rx_ + 270
rect(cxl, coil_y - 18, cxr - cxl, 36, fill="#f3eee0", stroke="#333", rx=4)
for i in range(5):
    a(f"<path d='M {cxl + 12 + i * 20} {coil_y} a 10 10 0 0 1 20 0' fill='none' stroke='#333' stroke-width='2'/>")
text((cxl + cxr) / 2, coil_y + 34, "COIL ~28 mA", 11, "middle", fill="#555")
dot(cxl, coil_y)
dot(cxr, coil_y)
text(cxl - 8, coil_y - 22, "coil -", 11, "end", "bold")
text(cxr + 8, coil_y - 22, "coil +", 11, "start", "bold", PURPLE)
# Mechanical link from coil to blades.
a(f"<line x1='{(cxl + cxr) / 2}' y1='{coil_y - 18}' x2='{(cxl + cxr) / 2}' y2='{cy + 30}' stroke='#888' stroke-width='1.5' stroke-dasharray='5,4'/>")

# Diode across the coil: anode to coil -, cathode (bar) to coil +.
dy = coil_y + 62
wire([(cxl, coil_y), (cxl, dy), ((cxl + cxr) / 2 - 12, dy)], BLACK, 2)
wire([((cxl + cxr) / 2 + 12, dy), (cxr, dy), (cxr, coil_y)], PURPLE, 2)
mx = (cxl + cxr) / 2
a(f"<polygon points='{mx - 12},{dy - 10} {mx - 12},{dy + 10} {mx + 8},{dy}' fill='#333'/>")
a(f"<line x1='{mx + 10}' y1='{dy - 11}' x2='{mx + 10}' y2='{dy + 11}' stroke='#333' stroke-width='3'/>")
text(mx, dy + 26, "Diode: stripe to coil +", 11, "middle", fill="#555")

# ---------------------------------------------------------------- Feather (partial)
fx, fy, fw, fh = 830, 120, 230, 400
rect(fx, fy, fw, fh, fill="#1f3b73", stroke="#0f1f40", rx=14, sw=2)
text(fx + fw / 2, fy + 28, "ESP32-S3 Feather", 15, "middle", "bold", "#fff")
text(fx + fw / 2, fy + 46, "(only the pins used here)", 11, "middle", fill="#c9d6f2")
BAT_POS = (fx, cy)
BAT_NEG = (fx, AA_NEG[1])
USB_PIN = (fx, coil_y)
GND_PIN = (fx, 470)
for (x, y), lbl in [(BAT_POS, "BATT +  (JST)"), (BAT_NEG, "BATT -  (JST)"), (USB_PIN, "USB pin (5 V when plugged in)"),
                    (GND_PIN, "GND pin")]:
    dot(x, y, 5, "#f5c542")
    text(x + 12, y + 4, lbl, 12, "start", "bold", "#fff")

# NC2 -> Feather BATT +
wire([(p2x + 95, cy), BAT_POS], RED)
# AA - -> Feather BATT - (straight across, between the contacts and the coil)
wire([AA_NEG, BAT_NEG], BLACK)
# Coil + -> USB pin
wire([(cxr, coil_y), USB_PIN], PURPLE)
# Coil - -> GND pin
wire([(cxl, coil_y), (cxl - 40, coil_y), (cxl - 40, 470), GND_PIN], BLACK)


# ---------------------------------------------------------------- Notes
ny = 540
rect(40, ny, 1020, 200, fill="#fff", stroke="#bbb")
text(56, ny + 26, "How it works", 14, "start", "bold")
notes = [
    "No USB: the relay is off, both NC contacts are closed, and the AAs power the throttle normally.",
    "USB plugged in: 5 V on the USB pin energizes the coil, both NC contacts open, and the AAs are disconnected.",
    "The throttle then runs from USB alone. The two contacts are in series, so one stuck contact can't defeat it.",
]
for i, n in enumerate(notes):
    text(56, ny + 50 + i * 18, n, 12)
text(56, ny + 118, "Parts (through-hole)", 14, "start", "bold")
parts = [
    "Relay: Panasonic TQ2-5V (DPDT, 5 V non-latching). Do NOT use TQ2-L-5V / TQ2-L2-5V: those are latching relays.",
    "Diode: 1N4148 or 1N4001.   Small perfboard, JST-PH 2-pin extension lead to splice into, heat-shrink.",
    "Test before use: with a meter in series with the AA + lead, plug in USB. The current must drop to zero.",
]
for i, n in enumerate(parts):
    text(56, ny + 140 + i * 18, n, 12)

a("</svg>")
open(out, "w").write("\n".join(svg))
print("wrote", out)
