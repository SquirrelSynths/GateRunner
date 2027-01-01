#!/usr/bin/env python3
"""Generate SquirrelSynths panels. 1HP = 15px, height 380px (Rack grid).
Theme B: charcoal + orange, squirrel running along a fence.

CONTINUOUS SCENE (v2.3.0): mount the modules in SCENE_ORDER, left to right,
with no gaps, and the panels form one continuous picture: a sunset sky whose
hue travels from dusk-purple (left) through ember orange (centre) to night
blue (right, stars + moon), a low sun sinking behind StutterRunner, a hill
ridge at a shared Y, and one fence running the whole width at the bottom
(rails y=356/366, posts every 60px on a global grid) with the squirrel
leaping across the seams on its journey from the left-hand tree to its home
tree at the far right, acorns dropped along the way.

Each panel is a slice of that scene: scene elements are placed in global
coordinates and translated by the panel's offset in SCENE_ORDER, so edges
line up exactly. SpectralRunner is resizable (12-40HP); its panel is drawn
in code (src/SpectralRunner.cpp) to match, and the SVG generated here is
the 24HP default-width reference slice.

Labels here MUST match widget coordinates in src/*.cpp.
"""
import math
import os

RES = os.path.join(os.path.dirname(__file__), "..", "res")
ORANGE, GOLD, CREAM = "#ff8c1a", "#ffba08", "#fff3e0"

# Documented mounting order for the continuous scene: (slug, HP width).
# SpectralRunner width is its 24HP default; resizing it shifts the scene
# end, which is fine -- it is last, so nothing after it can misalign.
SCENE_ORDER = [
    ("ClockRunner", 14), ("GateRunner", 14), ("ChanceRunner", 12),
    ("QuantRunner", 12), ("ToneRunner", 18), ("SampleRunner", 18),
    ("StutterRunner", 18), ("LoopRunner", 16), ("TalkRunner", 20),
    ("MixRunner", 16), ("EQRunner", 40), ("SpectralRunner", 24),
    ("ChaosRunner", 16), ("AcornRunner", 18), ("FenceRunner", 16),
    ("PurrRunner", 16), ("BurrowRunner", 18),
]
OFFSETS = {}
_x = 0
for _slug, _hp in SCENE_ORDER:
    OFFSETS[_slug] = _x
    _x += _hp * 15
TOTAL_W = _x  # 3330px = 222HP at default widths

# Sky palette across the whole scene: dusk -> sunset -> night.
SKY = [(0.0, (58, 43, 79)), (0.35, (122, 59, 46)), (0.55, (179, 84, 30)),
       (0.75, (74, 44, 63)), (1.0, (20, 26, 46))]

def sky_color(t):
    for (t0, c0), (t1, c1) in zip(SKY, SKY[1:]):
        if t <= t1:
            f = (t - t0) / (t1 - t0) if t1 > t0 else 0
            return tuple(round(a + (b - a) * f) for a, b in zip(c0, c1))
    return SKY[-1][1]

def rgb(c):
    return "#%02x%02x%02x" % c

SUN_X, SUN_Y, SUN_R = 1450, 352, 118      # low sun, behind StutterRunner
MOON_X, MOON_Y = 2900, 62                 # moon over EQRunner's right end
FENCE_TOP, RAIL1, RAIL2 = 348, 356, 366   # shared fence geometry
# Squirrel leaps centred on these seams (global x), plus start/end poses.
SQUIRRELS = [150, 420, 780, 1320, 1830, 2370, 3150, 3600, 4050, 4450]
ACORNS = [300, 700, 1150, 1650, 2050, 2600, 3000, 3450, 3900, 4300, 4550]

def squirrel_shape():
    """Theme-B squirrel: ONE merged silhouette (ears + all legs overlap body,
    unioned) in a 100x95 box, feet near y=83. No floating parts."""
    return f'''<g fill="#140d08" stroke="{ORANGE}" stroke-width="2.2" stroke-linejoin="round">
<path fill-rule="evenodd" d="M38.0 62.0 L41.7 61.5 L44.4 60.5 L46.9 62.3 L42.0 80.0 L46.0 82.0 L54.5 70.1 L54.0 82.0 L58.0 83.0 L64.0 67.0 L69.5 67.1 L74.4 66.6 L82.0 80.0 L86.0 77.0 L81.9 64.1 L83.0 62.8 L83.8 61.4 L84.0 59.8 L83.7 57.8 L85.6 57.1 L87.2 56.1 L88.5 54.6 L89.5 52.9 L89.9 51.2 L90.0 49.4 L89.7 47.7 L89.0 46.1 L91.0 40.0 L86.0 31.0 L84.4 42.4 L81.8 42.0 L83.0 39.0 L76.0 32.0 L75.1 46.0 L74.2 48.1 L74.0 50.1 L71.4 49.4 L67.7 48.8 L63.9 48.6 L61.0 48.9 L57.1 49.6 L54.2 50.4 L51.4 51.6 L48.5 53.0 L48.1 50.4 L47.5 48.3 L46.5 46.3 L45.2 44.5 L43.7 42.9 L41.8 41.6 L39.7 40.5 L38.0 40.0 L41.2 37.6 L43.8 35.2 L46.0 32.4 L47.5 29.8 L48.4 27.0 L48.7 23.9 L48.4 21.3 L47.3 18.3 L46.0 16.1 L44.3 14.2 L42.4 12.8 L39.5 11.6 L37.1 11.1 L33.8 11.1 L31.3 11.6 L28.8 12.4 L25.6 14.2 L22.6 16.8 L20.0 20.0 L18.1 23.7 L16.7 27.5 L15.9 31.4 L15.7 35.4 L15.9 38.0 L16.3 40.5 L16.9 43.1 L17.8 45.5 L19.5 49.0 L21.7 52.2 L24.3 55.1 L27.5 57.6 L31.1 59.7 L35.1 61.3 L38.0 62.0 Z"/></g>
<circle cx="85" cy="48" r="1.8" fill="{GOLD}"/>'''

def scene(slug, w):
    """SVG for this panel's slice of the continuous scene."""
    gx0 = OFFSETS[slug]
    out = []
    stops = []
    for i in range(5):
        t = (gx0 + w * i / 4) / TOTAL_W
        stops.append(f'<stop offset="{i/4}" stop-color="{rgb(sky_color(t))}"/>')
    out.append(f'<defs><linearGradient id="sky" x1="0" y1="0" x2="1" y2="0">'
               + "".join(stops) + '</linearGradient>'
               '<linearGradient id="shade" x1="0" y1="0" x2="0" y2="1">'
               '<stop offset="0" stop-color="#101013" stop-opacity="0.52"/>'
               '<stop offset="0.55" stop-color="#101013" stop-opacity="0.68"/>'
               '<stop offset="1" stop-color="#101013" stop-opacity="0.86"/>'
               '</linearGradient>'
               f'<radialGradient id="sunglow"><stop offset="0" stop-color="{ORANGE}" stop-opacity="0.55"/>'
               f'<stop offset="1" stop-color="{ORANGE}" stop-opacity="0"/></radialGradient></defs>')
    out.append(f'<rect width="{w}" height="380" fill="url(#sky)"/>')
    for gx in range((gx0 // 37) * 37, gx0 + w + 37, 37):
        for gy in range(18, 150, 29):
            h = (gx * 73856093 ^ gy * 19349663) % 1000 / 1000.0
            if h < 0.55 * max(0.0, (gx / TOTAL_W - 0.45)) * 1.8:
                out.append(f'<circle cx="{gx-gx0 + (h*23 % 17):.0f}" cy="{gy + (h*31 % 13):.0f}" '
                           f'r="1.2" fill="{CREAM}" opacity="0.75"/>')
    if gx0 - 260 < SUN_X < gx0 + w + 260:
        out.append(f'<circle cx="{SUN_X-gx0}" cy="{SUN_Y}" r="260" fill="url(#sunglow)"/>')
        out.append(f'<circle cx="{SUN_X-gx0}" cy="{SUN_Y}" r="{SUN_R}" fill="{GOLD}" opacity="0.5"/>')
        out.append(f'<circle cx="{SUN_X-gx0}" cy="{SUN_Y}" r="{SUN_R-16}" fill="{ORANGE}" opacity="0.45"/>')
    if gx0 - 60 < MOON_X < gx0 + w + 60:
        out.append(f'<circle cx="{MOON_X-gx0}" cy="{MOON_Y}" r="21" fill="{CREAM}" opacity="0.9"/>')
        out.append(f'<circle cx="{MOON_X-gx0+10}" cy="{MOON_Y-5}" r="18" fill="#232038" opacity="0.92"/>')
    pts = []
    for gx in range(gx0 - 30, gx0 + w + 31, 30):
        y = 92 + 11 * math.sin(gx / 310.0) + 5 * math.sin(gx / 97.0)
        pts.append(f"{gx-gx0},{y:.1f}")
    out.append(f'<polygon points="{" ".join(pts)} {w+30},380 -30,380" fill="#141017" opacity="0.30"/>')
    out.append(f'<rect width="{w}" height="380" fill="url(#shade)"/>')
    for tx, big in [(16, 1.0), (TOTAL_W - 46, 1.25)]:
        if gx0 - 90 < tx < gx0 + w + 90:
            x = tx - gx0
            out.append(f'<g fill="#100c09"><rect x="{x-5}" y="150" width="11" height="202" rx="4"/>'
                       f'<circle cx="{x}" cy="105" r="{46*big:.0f}"/>'
                       f'<circle cx="{x-34*big:.0f}" cy="132" r="{32*big:.0f}"/>'
                       f'<circle cx="{x+34*big:.0f}" cy="132" r="{32*big:.0f}"/></g>')
            out.append(f'<g fill="none" stroke="{ORANGE}" stroke-width="1.4" opacity="0.35">'
                       f'<circle cx="{x}" cy="105" r="{46*big:.0f}"/></g>')
    out.append(f'<rect x="0" y="{FENCE_TOP+4}" width="{w}" height="{380-FENCE_TOP-4}" fill="#17120e" opacity="0.94"/>')
    for ry in (RAIL1, RAIL2):
        out.append(f'<line x1="0" y1="{ry}" x2="{w}" y2="{ry}" stroke="{GOLD}" '
                   f'stroke-width="2" opacity="0.7"/>')
    gx = (gx0 // 60) * 60 + 30
    while gx < gx0 + w + 60:
        out.append(f'<rect x="{gx-gx0-2.5}" y="{FENCE_TOP}" width="5" height="30" rx="2" '
                   f'fill="{GOLD}" opacity="0.7"/>')
        gx += 60
    gx = (gx0 // 47) * 47 + 12
    while gx < gx0 + w + 47:
        x = gx - gx0
        out.append(f'<path d="M{x} 380 l-3 -9 M{x+3} 380 l0 -11 M{x+6} 380 l3 -8" '
                   f'stroke="{ORANGE}" stroke-width="1.3" opacity="0.5" fill="none"/>')
        gx += 47
    for ax in ACORNS:
        if gx0 - 12 < ax < gx0 + w + 12:
            x = ax - gx0
            out.append(f'<g><ellipse cx="{x}" cy="346" rx="4.5" ry="5.5" fill="{ORANGE}"/>'
                       f'<path d="M{x-5} 343 a5 4 0 0 1 10 0 Z" fill="{GOLD}"/></g>')
    for sx in SQUIRRELS:
        if gx0 - 60 < sx < gx0 + w + 60:
            s = 0.34
            out.append(f'<g transform="translate({sx-gx0-50*s:.1f},{RAIL1-86*s:.1f}) scale({s})">'
                       + squirrel_shape() + '</g>')
    out.append(f'<line x1="0" y1="1.5" x2="{w}" y2="1.5" stroke="{GOLD}" stroke-width="1.6" opacity="0.55"/>')
    out.append(f'<line x1="0" y1="378.5" x2="{w}" y2="378.5" stroke="{GOLD}" stroke-width="1.6" opacity="0.55"/>')
    return out

def panel(name, hp, title, subtitle, labels, sections=(), extra=()):
    w = hp * 15
    assert dict(SCENE_ORDER)[name] == hp, name
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="380" viewBox="0 0 {w} 380">']
    out.extend(scene(name, w))
    halo = ''  # no text halo: nanosvg lacks paint-order, stroke eats fill
    out.append(f'<text x="{w/2}" y="26" fill="{GOLD}" font-family="sans-serif" font-weight="bold" font-size="15" text-anchor="middle" {halo}>{title}</text>')
    out.append(f'<text x="{w/2}" y="42" fill="{CREAM}" font-family="sans-serif" font-size="8" text-anchor="middle" {halo}>{subtitle}</text>')
    for (x, y, txt) in sections:
        out.append(f'<text x="{x}" y="{y}" fill="{ORANGE}" font-family="sans-serif" font-weight="bold" font-size="9" text-anchor="middle" {halo}>{txt}</text>')
        out.append(f'<line x1="12" y1="{y+5}" x2="{w-12}" y2="{y+5}" stroke="{ORANGE}" stroke-width="0.7" opacity="0.55"/>')
    for (x, y, txt, size) in labels:
        out.append(f'<text x="{x}" y="{y}" fill="{GOLD}" font-family="sans-serif" font-weight="bold" font-size="{size}" text-anchor="middle" {halo}>{txt}</text>')
    out.extend(extra)
    out.append(f'<text x="{w/2}" y="374" fill="{GOLD}" font-family="sans-serif" font-weight="bold" font-size="10" text-anchor="middle" {halo}>SquirrelSynths</text>')
    out.append('</svg>')
    path = os.path.join(RES, name + ".svg")
    open(path, "w").write("\n".join(out) + "\n")
    print(path, w, "x 380 =", hp, "HP  scene offset", OFFSETS[name])

def L(x, y, t, s=8): return (x, y, t, s)

# ClockRunner 14HP: in/rst/width y=115; div rows y=205,265; mult y=332
labels = [L(45,88,"CLK IN",9), L(105,88,"RST IN",9), L(165,88,"WIDTH",9)]
for x,t in [(45,"/2"),(105,"/3"),(165,"/4")]: labels.append(L(x,183,t,11))
for x,t in [(45,"/6"),(105,"/8"),(165,"/16")]: labels.append(L(x,243,t,11))
for x,t in [(45,"x2"),(105,"x3"),(165,"x4")]: labels.append(L(x,310,t,11))
panel("ClockRunner", 14, "CLOCKRUNNER", "CLOCK DIVIDER / MULTIPLIER", labels,
      sections=[(105,162,"DIVIDE"), (105,288,"MULTIPLY")])

# GateRunner 14HP: steps x=25+i*23 switch 183 light 160 num 202;
# knobs x=35,80,125,170 y=252 label 222; ports x=30,75,120,165 y=318 label 292
labels = []
for i in range(8):
    labels.append(L(25 + i*23, 202, str(i+1), 9))
for x, t in [(35,"LENGTH"),(80,"WIDTH"),(125,"SWING"),(170,"PROB")]:
    labels.append(L(x, 222, t, 9))
for x, t in [(30,"CLK IN"),(75,"RST IN"),(120,"GATE OUT"),(165,"STEP CV")]:
    labels.append(L(x, 292, t, 8))
panel("GateRunner", 14, "GATERUNNER", "8-STEP GATE SEQUENCER", labels,
      sections=[(105, 140, "STEPS")])

# ChanceRunner 12HP: clk 45,125 prob knob 125,125; cv 45,215 range 125,215; outs y=330
labels = [L(45,92,"CLK IN",9), L(125,84,"PROBABILITY",9),
          L(45,182,"PROB CV",9), L(125,182,"RAND RANGE",9),
          L(125,242,"0-10V / +/-5V",7),
          L(38,302,"GATE",9), L(90,302,"NOT",9), L(142,302,"RAND CV",9)]
panel("ChanceRunner", 12, "CHANCERUNNER", "PROBABILISTIC GATE + RANDOM CV", labels)

# QuantRunner 12HP: cv/trig in y=125, scale/root knobs y=205,
# note lights x=24+i*12 y=262, outs y=330
labels = [L(45,92,"CV IN",9), L(125,92,"TRIG IN",9),
          L(45,172,"SCALE",9), L(125,172,"ROOT",9),
          L(45,302,"CV OUT",9), L(125,302,"TRIG OUT",9)]
extra = []
for i, n in enumerate(["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]):
    extra.append(f'<text x="{24+i*12}" y="280" fill="{CREAM}" font-family="sans-serif" '
                 f'font-size="6" text-anchor="middle">{n}</text>')
panel("QuantRunner", 12, "QUANTRUNNER", "SCALE QUANTIZER", labels, extra=extra)

# ToneRunner 18HP: display 28..242 x 58..120; BIG knob 135,196 label 142;
# row y=272 labels 246; ports y=330 labels 306
labels = [L(135,142,"FREQUENCY",11),
          L(45,246,"FINE",9),L(105,246,"RANGE",9),L(165,246,"WAVE",9),L(225,246,"LEVEL",9),
          L(105,258,"LFO/AUD/HI",6.5),L(165,258,"SIN/TRI/SQR",6.5),
          L(45,306,"V/OCT",8),L(105,306,"FM IN",8),L(165,306,"FM AMT",8),L(225,306,"OUT",8)]
panel("ToneRunner", 18, "TONERUNNER", "SINE / TONE GENERATOR", labels)

# SampleRunner 18HP: rows y=118,168,218,268 cols CH 28, TRIG 62, PITCH 118,
# LEVEL 168, OUT 222; headers 92; MIX OUT 90, MASTER 180 y=332 labels 306
labels = [L(62,92,"TRIG IN",9),L(118,92,"PITCH",9),L(168,92,"LEVEL",9),L(222,92,"OUT",9)]
for i,y in enumerate([118,168,218,268]):
    labels.append(L(28, y+3, f"CH{i+1}", 10))
labels += [L(90,306,"MIX OUT",8),L(180,306,"MASTER LEVEL",8),
           L(135,58,"Right-click: load sample per channel",7.5)]
panel("SampleRunner", 18, "SAMPLERUNNER", "4-CHANNEL SAMPLE PLAYER", labels)

# StutterRunner 18HP: rows y=118,168,218,268 cols CH 28, IN 62, ON 102,
# RATE 150, MIX 198, OUT 240; headers 92; CLOCK 70 FREEZE 140 MASTER 210 y=332
labels = [L(62,92,"IN",9),L(102,92,"ON",9),L(150,92,"RATE / DIV",9),L(198,92,"MIX",9),L(240,92,"OUT",9)]
for i,y in enumerate([118,168,218,268]):
    labels.append(L(28, y+3, f"CH{i+1}", 10))
labels += [L(70,306,"CLOCK IN",8),L(140,306,"FREEZE",8),L(210,306,"MASTER MIX",8)]
panel("StutterRunner", 18, "STUTTERRUNNER", "4-CHANNEL STUTTER EFFECT", labels)

# LoopRunner 16HP: switches x=40,95,150 y=178 label 152, CLEAR 205;
# knobs x=35,85,135,185 y=258 label 228; ports y=322 label 296
labels = [L(40,152,"REC",9),L(95,152,"PLAY",9),L(150,152,"OVERDUB",9),L(205,152,"CLEAR",9)]
for x,t in [(35,"LENGTH"),(85,"MIX"),(135,"FEEDBACK"),(185,"LEVEL")]:
    labels.append(L(x,228,t,9))
for x,t in [(25,"IN"),(65,"CLOCK"),(105,"REC TRIG"),(145,"CLR TRIG"),(185,"OUT"),(220,"EOC")]:
    labels.append(L(x,296,t,7.5))
panel("LoopRunner", 16, "LOOPRUNNER", "VARIABLE-LENGTH LOOPER", labels,
      sections=[(120,140,"TRANSPORT")])

# TalkRunner 20HP: carrier/mic/out y=135, lights y=168,
# big knobs x=45,115,185,255 y=245 label 202; thru/env y=330 label 304
labels = [L(60,102,"CARRIER IN",10), L(150,102,"MIC IN",10), L(240,102,"TALK OUT",10),
          L(45,202,"SENSITIVITY",9), L(115,202,"FORMANT",9),
          L(185,202,"MIX",9), L(255,202,"LEVEL",9),
          L(185,288,"DRY / TALK",7.5),
          L(60,304,"CARRIER THRU",8), L(150,304,"ENV CV OUT",8),
          L(240,324,"the carrier talks,",8), L(240,336,"the mic shapes it",8)]
panel("TalkRunner", 20, "TALKRUNNER", "TALKBOX / VOCODER", labels,
      sections=[(150,68,"10-BAND FORMANT FILTER BANK")])

# MixRunner 16HP: rows y=118,168,218,268 cols CH 28, IN 62, atten 125,
# ON 182, light 212; bottom SUM 62 INV 125 MASTER 195 y=332 labels 306
labels = [L(62,92,"IN",9), L(125,92,"LEVEL / ATTEN",9), L(182,92,"ON",9)]
for i,y in enumerate([118,168,218,268]):
    labels.append(L(28, y+3, f"CH{i+1}", 10))
labels += [L(62,306,"SUM OUT",8), L(125,306,"INV OUT",8), L(195,306,"MASTER",8)]
panel("MixRunner", 16, "MIXRUNNER", "4-CHANNEL UTILITY MIXER", labels)

# EQRunner 40HP: 40 sliders x=30+i*13.7 centre y=168; bottom row y=330 labels 304
labels = [L(60,304,"IN L",9),L(115,304,"IN R",9),L(230,304,"BYPASS",9),
          L(330,304,"MASTER GAIN",9),L(470,304,"OUT L",9),L(525,304,"OUT R",9),
          L(14,86,"+12",7),L(14,172,"0",7),L(14,258,"-12 dB",7)]
extra = []
for i in range(40):
    f = 20 * (1000 ** (i/39))
    t = f"{f:.0f}" if f < 1000 else f"{f/1000:.1f}k"
    x = 30 + i*13.7
    extra.append(f'<text x="{x}" y="266" fill="{CREAM}" font-family="sans-serif" font-size="7" text-anchor="end" transform="rotate(-55 {x} 266)">{t}</text>')
panel("EQRunner", 40, "EQRUNNER", "40-BAND STEREO GRAPHIC EQ  -  20 Hz TO 20 kHz", labels, extra=extra)

# SpectralRunner 24HP default: display 14..346 x 56..261; controls y=318 labels 292.
# Panel drawn in code for resizing; this SVG is the default-width scene slice.
labels = [L(38,292,"IN",9), L(92,292,"GAIN",9), L(140,292,"FREEZE",9),
          L(268,292,"WIDTH",9), L(322,292,"THRU",9)]
extra = [f'<rect x="14" y="56" width="332" height="205" rx="6" fill="#0d0d12" '
         f'stroke="{ORANGE}" stroke-opacity="0.6"/>',
         f'<text x="180" y="164" fill="{CREAM}" font-family="sans-serif" font-size="10" '
         f'text-anchor="middle">FFT SPECTRUM + WATERFALL</text>']
panel("SpectralRunner", 24, "SPECTRALRUNNER",
      "FFT SPECTRUM + WATERFALL  -  DRAG RIGHT EDGE TO RESIZE", labels, extra=extra)


# --- Wild batch v2.4.0, appended after SpectralRunner (set it to 24HP
# for exact scene continuity). Scene continues into deep night.
labels=[L(45,116,"RATE",9),L(120,116,"CHAOS",9),L(195,116,"SCALE",9),
 L(70,206,"RESET",9),L(170,206,"RATE CV",9),
 L(35,302,"X CV",9),L(90,302,"Y CV",9),L(150,302,"Z CV",9),L(205,302,"GATE",9)]
panel("ChaosRunner",16,"CHAOSRUNNER","LORENZ ATTRACTOR CHAOS CV",labels)

labels=[L(50,116,"SIZE",9),L(135,116,"DENSITY",9),L(220,116,"PITCH",9),
 L(50,206,"SCATTER",9),L(135,206,"MIX",9),L(220,206,"FREEZE",9),
 L(45,302,"IN",9),L(115,302,"CLOCK",9),L(185,302,"OUT",9),L(240,302,"GRAIN GT",8)]
panel("AcornRunner",18,"ACORNRUNNER","GRANULATOR - STASH OF GRAINS",labels)

labels=[L(45,116,"PATTERN",9),L(120,116,"OCTAVES",9),L(195,116,"SCALE",9),
 L(70,206,"GATE LEN",9),L(45,262,"UP/DN/UD/SCAMPER",7),
 L(35,302,"CLOCK",8),L(85,302,"ROOT",8),L(135,302,"RESET",8),L(185,302,"CV OUT",8),L(220,302,"GATE",8)]
panel("FenceRunner",16,"FENCERUNNER","ARPEGGIATOR ALONG THE FENCE",labels)

labels=[L(45,116,"PITCH",9),L(120,116,"PURR RATE",9),L(195,116,"DEPTH",9),
 L(70,206,"TONE",9),L(170,206,"LEVEL",9),
 L(45,302,"V/OCT",9),L(105,302,"GATE",9),L(165,302,"PURR OUT",9),L(215,302,"SUB",9)]
panel("PurrRunner",16,"PURRRUNNER","CAT PURR OSCILLATOR",labels)

labels=[L(50,116,"DEPTH/TIME",9),L(135,116,"FEEDBACK",9),L(220,116,"EARTH DAMP",9),
 L(135,206,"MIX",9),L(50,302,"IN",9),L(115,302,"TIME CV",9),L(185,302,"OUT L",9),L(240,302,"OUT R",9)]
panel("BurrowRunner",18,"BURROWRUNNER","ECHO BURROW DELAY + REVERB",labels)

print("scene total", TOTAL_W, "px =", TOTAL_W // 15, "HP")
