"""Draws docs/images/wiring.svg. The pins come from src/config.h, so the
drawing always matches the code.
Run:  python tools/gen_wiring.py
"""
import os, re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cfg = dict(re.findall(r"#define PIN_(\w+)\s+(\d+)", open(os.path.join(ROOT, "src", "config.h")).read()))
NAMES = {"16": "RX2 (16)", "17": "TX2 (17)"}
P = lambda n: NAMES.get(cfg[n], "D" + cfg[n])
INK, PAPER, CARD = "#22302a", "#ece6d8", "#fffaf0"
COLOURS = ["#1b7f5c", "#7758cf", "#1c74a8", "#c9771f", "#c92c68", "#5b6b2f"]

LEFT = [("Round screen (GC9A01)", [("VCC", "3V3"), ("GND", "GND"), ("SCL", P("TFT_SCLK")), ("SDA", P("TFT_MOSI")), ("DC", P("TFT_DC")), ("CS", P("TFT_CS")), ("RST", P("TFT_RST"))])]
RIGHT = [("Knob (KY-040)", [("GND", P("KNOB_GND")), ("+", P("KNOB_VCC")), ("SW", P("KNOB_SW")), ("DT", P("KNOB_DT")), ("CLK", P("KNOB_CLK"))]),
         ("Light (KY-016)", [("-", "GND"), ("R", P("LED_R")), ("G", P("LED_G")), ("B", P("LED_B"))])]
out = []


def block(x, y, title, rows, left):
    h = 46 + 30 * len(rows)
    out.append(f'<rect x="{x}" y="{y}" width="230" height="{h}" rx="8" fill="{CARD}" stroke="{INK}" stroke-width="2"/>'
               f'<text x="{x + 115}" y="{y + 27}" text-anchor="middle" font-weight="bold">{title}</text>')
    for i, (pin, to) in enumerate(rows):
        yy = y + 54 + i * 30
        colour = INK if to == "GND" else "#c9431f" if to == "3V3" else COLOURS[i % 6]
        x0, x1 = (x + 230, 420) if left else (x, 660)
        out.append(f'<text x="{x + 216 if left else x + 14}" y="{yy + 5}" text-anchor="{"end" if left else "start"}">{pin}</text>'
                   f'<path d="M{x0},{yy} H{x1}" stroke="{colour}" stroke-width="4"/>'
                   f'<text x="{x1 + (12 if left else -12)}" y="{yy + 5}" fill="{CARD}" text-anchor="{"start" if left else "end"}">{to}</text>')
    return y + h + 24


a = block(40, 70, *LEFT[0], True)
b = 70
for t, r in RIGHT:
    b = block(810, b, t, r, False)
bottom = max(a, b)
chip = (f'<rect x="420" y="58" width="240" height="{bottom - 66}" rx="12" fill="{INK}"/><text x="540" y="40" text-anchor="middle" font-size="18" font-weight="bold">ESP32 board (30 pins)</text>'
        f'<rect x="505" y="{bottom - 46}" width="70" height="38" rx="4" fill="#c3c8c4"/><text x="540" y="{bottom - 22}" text-anchor="middle" font-size="12">USB</text>')
note = (f'<text x="540" y="{bottom + 22}" text-anchor="middle">16 jumper wires, no soldering. The knob gets its power from two ordinary pins, so its GND and + don\'t go to GND and 3V3.</text>'
        f'<text x="540" y="{bottom + 44}" text-anchor="middle">Follow the names printed on your boards: sellers put the pins in different orders.</text>')
h = bottom + 64
with open(os.path.join(ROOT, "docs", "images", "wiring.svg"), "w", newline="\n") as f:
    f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1080 {h}" width="1080" height="{h}" font-family="Verdana, sans-serif" font-size="14" fill="{INK}">'
            f'<rect width="1080" height="{h}" fill="{PAPER}"/>{chip}{"".join(out)}{note}</svg>\n')
print("wiring.svg written")
