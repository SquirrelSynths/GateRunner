#!/usr/bin/env python3
"""Render copies of panels WITH knobs/jacks/switches/lights drawn at the
exact widget coordinates from src/*.cpp. res/*.svg stay artwork+labels only
(Rack overlays real widgets there); renders/ is for scene preview, website
and GitHub. Run: PYTHONPATH=/tmp/pylibs python3 tools/make_renders.py
"""
import math, os, re
ROOT = os.path.join(os.path.dirname(__file__), "..")
RES, OUT = os.path.join(ROOT, "res"), os.path.join(ROOT, "renders")
os.makedirs(OUT, exist_ok=True)
ORANGE, GOLD = "#ff8c1a", "#ffba08"
_ang = [0]
def nxt(a=-40):
    _ang[0] = (_ang[0] + 53) % 260 - 130
    return _ang[0]

def knob(x, y, r=17):
    a = math.radians(nxt() - 90)
    ticks = "".join(
        f'<line x1="{x+(r+4)*math.cos(math.radians(t-90)):.1f}" y1="{y+(r+4)*math.sin(math.radians(t-90)):.1f}" '
        f'x2="{x+(r+7)*math.cos(math.radians(t-90)):.1f}" y2="{y+(r+7)*math.sin(math.radians(t-90)):.1f}" '
        f'stroke="{GOLD}" stroke-width="1.2" opacity="0.8"/>'
        for t in range(-135, 136, 27))
    return (ticks +
        f'<circle cx="{x}" cy="{y}" r="{r}" fill="#1a1a1e" stroke="#8a8a92" stroke-width="2"/>'
        f'<circle cx="{x}" cy="{y}" r="{r*0.78:.1f}" fill="#26262c" stroke="#000" stroke-width="1"/>'
        f'<line x1="{x}" y1="{y}" x2="{x+(r-3)*math.cos(a):.1f}" y2="{y+(r-3)*math.sin(a):.1f}" '
        f'stroke="{ORANGE}" stroke-width="3" stroke-linecap="round"/>'
        f'<circle cx="{x}" cy="{y}" r="2.4" fill="#c9c9d1"/>')

def jack(x, y, out=False):
    ring = ORANGE if out else "#c9c9d1"
    pts = " ".join(f"{x+11*math.cos(math.radians(60*i+30)):.1f},{y+11*math.sin(math.radians(60*i+30)):.1f}" for i in range(6))
    return (f'<polygon points="{pts}" fill="#9a9aa4" stroke="#55555e" stroke-width="1"/>'
            f'<circle cx="{x}" cy="{y}" r="8.6" fill="#d7d7de" stroke="{ring}" stroke-width="1.6"/>'
            f'<circle cx="{x}" cy="{y}" r="4.6" fill="#0a0a0c" stroke="#333" stroke-width="1"/>')

def switch(x, y, three=False):
    return (f'<rect x="{x-6}" y="{y-11}" width="12" height="22" rx="3" fill="#2a2a30" stroke="#8a8a92"/>'
            f'<rect x="{x-3}" y="{y-9 if not three else y-3}" width="6" height="10" rx="3" fill="#d7d7de"/>'
            f'<circle cx="{x}" cy="{y-9 if not three else y+2}" r="3.4" fill="{ORANGE}"/>')

def button(x, y):
    return (f'<circle cx="{x}" cy="{y}" r="9" fill="#2a2a30" stroke="#8a8a92" stroke-width="1.6"/>'
            f'<circle cx="{x}" cy="{y}" r="5.5" fill="{ORANGE}"/>')

def light(x, y, c="#39d353", r=4.5):
    return (f'<circle cx="{x}" cy="{y}" r="{r+2}" fill="{c}" opacity="0.25"/>'
            f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" stroke="#111" stroke-width="0.8"/>')

def screw(x, y):
    return (f'<circle cx="{x}" cy="{y}" r="6" fill="#b9b9c2" stroke="#666"/>'
            f'<line x1="{x-4}" y1="{y}" x2="{x+4}" y2="{y}" stroke="#555" stroke-width="1.6"/>')

def slider(x, y, i):
    v = math.sin(i * 1.7) * 0.55 + math.sin(i * 0.43) * 0.3  # -1..1
    hy = y - v * 68
    return (f'<rect x="{x-2.2}" y="{y-80}" width="4.4" height="160" rx="2" fill="#0d0d10" stroke="#55555e" stroke-width="0.7"/>'
            f'<line x1="{x-5}" y1="{y}" x2="{x+5}" y2="{y}" stroke="{GOLD}" stroke-width="1"/>'
            f'<rect x="{x-6}" y="{hy-4.5:.1f}" width="12" height="9" rx="2" fill="#26262c" stroke="#c9c9d1" stroke-width="1"/>'
            f'<line x1="{x-6}" y1="{hy:.1f}" x2="{x+6}" y2="{hy:.1f}" stroke="{ORANGE}" stroke-width="2"/>')

K, L, S, H = 17, 22, 13, 30  # knob radii: normal/large/small/huge
C = {}  # name -> svg fragment
def add(name, *parts): C[name] = "".join(parts)

# ClockRunner
add("ClockRunner", jack(45,115), light(45,142), jack(105,115), knob(165,115,K),
    *[jack(x,y,True) for y in (205,265) for x in (45,105,165)],
    *[jack(x,332,True) for x in (45,105,165)])
# GateRunner
add("GateRunner",
    *[light(25+i*23,160, "#39d353" if i%3 else "#3a4a3a") for i in range(8)],
    *[switch(25+i*23,183) for i in range(8)],
    *[knob(x,252,K) for x in (35,80,125,170)],
    jack(30,318), jack(75,318), jack(120,318,True), jack(165,318,True))
# ChanceRunner
add("ChanceRunner", jack(45,125), light(45,155), knob(125,125,L),
    jack(45,215), switch(125,215),
    jack(38,330,True), jack(90,330,True), jack(142,330,True))
# QuantRunner
add("QuantRunner", jack(45,125), jack(125,125), knob(45,205,K), knob(125,205,K),
    *[light(24+i*12,262, "#ffba08" if i in (0,4,7) else "#4a4230", 3.4) for i in range(12)],
    jack(45,330,True), jack(125,330,True))
# ToneRunner (+ LED display)
tone_disp = (f'<rect x="28" y="58" width="214" height="62" rx="6" fill="#0d0d12" stroke="{ORANGE}" stroke-opacity="0.6"/>'
    f'<text x="135" y="104" fill="{ORANGE}" font-family="monospace" font-weight="bold" font-size="40" text-anchor="middle">440.0</text>'
    f'<text x="228" y="104" fill="{GOLD}" font-family="monospace" font-size="13">Hz</text>')
add("ToneRunner", tone_disp, knob(135,196,H), knob(45,272,K),
    switch(105,272,True), switch(165,272,True), knob(225,272,K),
    jack(45,330), jack(105,330), knob(165,330,S), jack(225,330,True))
# Sample / Stutter / Mix rows
rows = [118,168,218,268]
add("SampleRunner",
    *[p for y in rows for p in (jack(62,y), light(62,y-20), knob(118,y,S), knob(168,y,S), jack(222,y,True))],
    jack(90,332,True), knob(180,332,K))
add("StutterRunner",
    *[p for y in rows for p in (jack(62,y), switch(102,y), light(102,y-20), knob(150,y,S), knob(198,y,S), jack(240,y,True))],
    jack(70,332), switch(140,332), knob(210,332,K))
add("MixRunner",
    *[p for y in rows for p in (jack(62,y), knob(125,y,K), switch(182,y), light(212,y,r=3.4))],
    jack(62,332,True), jack(125,332,True), knob(195,332,K))
# LoopRunner
add("LoopRunner", switch(40,178), switch(95,178), switch(150,178), button(205,178),
    light(40,205,"#e33"), light(95,205), light(150,205,"#ffba08"),
    *[knob(x,258,K) for x in (35,85,135,185)],
    jack(25,322), jack(65,322), jack(105,322), jack(145,322),
    jack(185,322,True), jack(220,322,True))
# TalkRunner
add("TalkRunner", jack(60,135), jack(150,135), jack(240,135,True),
    light(60,168), light(150,168,"#e33"),
    *[knob(x,245,L) for x in (45,115,185,255)],
    jack(60,330,True), jack(150,330,True))
# EQRunner
add("EQRunner", *[slider(30+i*13.7,168,i) for i in range(40)],
    jack(60,330), jack(115,330), switch(230,330), knob(330,330,K),
    jack(470,330,True), jack(525,330,True))
# SpectralRunner (+ spectrum in display)
# Display window is x14 y56 w332 h205 (bottom y261); spectrum baseline y196.
# Bar heights MUST be clamped so tops stay inside the window (low-freq bars
# previously reached y~40, overflowing the top). Clip as a second guard.
DISP_TOP, BASELINE = 56, 196
MAX_BAR_H = BASELINE - (DISP_TOP + 8)  # 8px headroom inside window = 132
bars = ('<defs><clipPath id="specdisp">'
        '<rect x="15" y="57" width="330" height="203" rx="6"/></clipPath></defs>'
        '<g clip-path="url(#specdisp)">')
for i in range(56):
    # 0.84 scale keeps the natural contour under the cap; clamp is the guard.
    h = 0.84 * (26 + 130*abs(math.sin(i*0.32))*math.exp(-i/46) + 18*abs(math.sin(i*1.3)))
    h = min(h, MAX_BAR_H)
    x = 24 + i*5.6
    bars += f'<rect x="{x:.1f}" y="{BASELINE-h:.1f}" width="3.6" height="{h:.1f}" fill="{ORANGE}" opacity="0.9"/>'
    bars += f'<rect x="{x:.1f}" y="{202+ (i%5)*10}" width="3.6" height="7" fill="{GOLD}" opacity="{0.75-(i%5)*0.14:.2f}"/>'
bars += '</g>'
add("SpectralRunner", bars, jack(38,318), knob(92,318,K), switch(140,318),
    knob(268,318,S), jack(322,318,True))
# Wild five
add("ChaosRunner", *[knob(x,150,L) for x in (45,120,195)],
    jack(70,240), jack(170,240),
    jack(35,330,True), jack(90,330,True), jack(150,330,True), jack(205,330,True))
add("AcornRunner", *[knob(x,150,L) for x in (50,135,220)],
    knob(50,240,K), knob(135,240,K), switch(220,240), light(135,195,"#ffba08"),
    jack(45,330), jack(115,330), jack(185,330,True), jack(240,330,True))
add("FenceRunner", *[knob(x,150,L) for x in (45,120,195)],
    knob(70,240,K), light(170,240),
    jack(35,330), jack(85,330), jack(135,330), jack(185,330,True), jack(220,330,True))
add("PurrRunner", *[knob(x,150,L) for x in (45,120,195)],
    knob(70,240,K), knob(170,240,K), light(120,200,"#ffba08"),
    jack(45,330), jack(105,330), jack(165,330,True), jack(215,330,True))
add("BurrowRunner", *[knob(x,150,L) for x in (50,135,220)], knob(135,240,L),
    jack(50,330), jack(115,330), jack(185,330,True), jack(240,330,True))

ORDER = ["ClockRunner","GateRunner","ChanceRunner","QuantRunner","ToneRunner",
 "SampleRunner","StutterRunner","LoopRunner","TalkRunner","MixRunner","EQRunner",
 "SpectralRunner","ChaosRunner","AcornRunner","FenceRunner","PurrRunner","BurrowRunner"]
HP = dict(ClockRunner=14,GateRunner=14,ChanceRunner=12,QuantRunner=12,ToneRunner=18,
 SampleRunner=18,StutterRunner=18,LoopRunner=16,TalkRunner=20,MixRunner=16,EQRunner=40,
 SpectralRunner=24,ChaosRunner=16,AcornRunner=18,FenceRunner=16,PurrRunner=16,BurrowRunner=18)

render_svgs = {}
for name in ORDER:
    svg = open(os.path.join(RES, name + ".svg")).read()
    w = HP[name] * 15
    screws = screw(15,15) + screw(w-15,15) + screw(15,365) + screw(w-15,365)
    frag = screws + C[name]
    svg = svg.replace("</svg>", frag + "</svg>")
    render_svgs[name] = svg
    open(os.path.join(OUT, name + ".svg"), "w").write(svg)
    print(name, "render", w, "x380")

# Scene preview: all renders side by side
total = sum(HP[n] for n in ORDER) * 15
parts, x = [], 0
for n in ORDER:
    inner = re.sub(r'^<svg[^>]*>', '', render_svgs[n]).replace("</svg>", "")
    # namespace gradient ids per panel to avoid collisions
    inner = inner.replace('id="sky"', f'id="sky{n}"').replace("url(#sky)", f"url(#sky{n})")
    inner = inner.replace('id="shade"', f'id="shade{n}"').replace("url(#shade)", f"url(#shade{n})")
    inner = inner.replace('id="sunglow"', f'id="sunglow{n}"').replace("url(#sunglow)", f"url(#sunglow{n})")
    parts.append(f'<g transform="translate({x},0)">{inner}</g>')
    x += HP[n] * 15
scene = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{total}" height="380" '
         f'viewBox="0 0 {total} 380">' + "".join(parts) + "</svg>")
open(os.path.join(OUT, "scene.svg"), "w").write(scene)
print("scene", total, "px =", total // 15, "HP")

try:
    import cairosvg
    for n in ORDER:
        cairosvg.svg2png(bytestring=render_svgs[n].encode(),
                         write_to=os.path.join(OUT, n + ".png"), scale=2)
    cairosvg.svg2png(bytestring=scene.encode(),
                     write_to=os.path.join(ROOT, "scene-preview.png"), scale=1)
    print("PNGs written (renders/*.png x2, scene-preview.png)")
except ImportError:
    print("cairosvg missing: SVG renders only")
