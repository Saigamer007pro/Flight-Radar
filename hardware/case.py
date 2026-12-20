"""Flight Radar: a jet engine for your desk, with a little A380 on top (CadQuery).

Run:  pip install cadquery pillow
      python hardware/case.py

Writes hardware/stl (print these), hardware/step and the renders in docs/images.
Units are mm. x = right and y = up as you look into the engine, z = depth (0 is
the front edge). The middle of the engine is x = 0, y = 0. That is a left-handed
system, so place() mirrors every part once before it is exported.
Sellers make these boards in slightly different sizes, so measure yours first.
"""
import math, os
import cadquery as cq

HERE = os.path.dirname(os.path.abspath(__file__))
IMAGES = os.path.join(HERE, "..", "docs", "images")

# ---------------- measurements you may need to change ----------------
GLASS_D, GLASS_T = 35.6, 1.6         # round glass of the 1.28" screen
PICTURE_D = 32.4                     # the part of it that lights up
SCREEN_PCB_D, SCREEN_TAB = 37.5, 26.5  # its board, and how far the pin end is from the middle
KNOB_HOLE = 7.4
KNOB_PCB = (19.0, 9.5, 16.5)         # KY-040: width, then from the shaft to each end
ESP = (51.5, 28.4, 1.6)              # 30-pin ESP32 dev board
LED_D, LED_PCB = 5.0, (18.5, 15.0)   # KY-016, with the light pointing away from the pins

# ---------------- layout ----------------
WALL, LEAN = 2.4, 12.0               # the engine points up a little
LIP_Z, END_Z = 9.0, 80.0             # where the silver lip ends and where the back starts
OUTER = [(46.6, LIP_Z), (48.0, 27.0), (47.4, 52.0), (45.6, END_Z)]   # radius and depth
FAN_Z, DISC_Z, DISC_T = 16.0, 17.4, 2.0
KNOB_Z, PAD_X = 37.0, 41.0
LED_Z, LED_Y = 44.0, 43.4            # LED_Y is the top edge of its board, which stands upright
ESP_Y, ESP_Z = -27.0, 27.5           # pin side and front end of the ESP32 board
POST_R, POSTS = 36.0, [45, 135, 225, 315]
TOP = 47.9                           # top of the engine where the plane stands
CUP_D, STAND_D, STAND_H = 7.9, 7.6, 12.0
GROUND = -74.0                       # height of the table, measured in the room
BLADES = 22
SCREWS = (25, 37)                    # depth of the two screws in the stand

# the lines on the runway: two edges, the stripes where planes land, and dashes
LINES = ([(m * 39 - 0.9, m * 39 + 0.9, 2, 78) for m in (-1, 1)] + [(x * 8 - 2, x * 8 + 2, -3.5, 8) for x in (-4, -3, -2, -1, 1, 2, 3, 4)]
         + [(-1.6, 1.6, 65, 75)])


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(p, r, z0, z1):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((p[0], p[1], z0))


def up(x, z, r, y0, y1):
    """A cylinder that stands upright."""
    return cq.Workplane("XZ").circle(r).extrude(-(y1 - y0)).translate((x, y0, z))


def side(y, z, r, x0, x1):
    """A cylinder that points to the right."""
    return cq.Workplane("YZ").circle(r).extrude(x1 - x0).translate((x0, y, z))


def polar(r, deg):
    return (r * math.cos(math.radians(deg)), r * math.sin(math.radians(deg)))


def spin(w):
    """Turns a drawing of (radius, depth) into a round part."""
    return w.close().revolve(360, (0, 0, 0), (0, 1, 0)).rotate((0, 0, 0), (1, 0, 0), 90)


def place(s):
    return s.mirror("YZ")


def tilt(s):
    """From the room (table is level) to the engine (leans back)."""
    return s.rotate((0, 0, 0), (1, 0, 0), LEAN)


def hull():
    """The engine from outside, without anything cut away."""
    return spin(cq.Workplane("XY").moveTo(0, LIP_Z).lineTo(*OUTER[0]).spline(OUTER[1:], includeCurrent=True).lineTo(0, END_Z))


# ---------------- printed parts ----------------
def lip():
    """The shiny front edge. A groove in the back fits over the engine."""
    s = spin(cq.Workplane("XY").moveTo(40.2, LIP_Z).spline([(40.8, 3.0), (42.8, 0.0), (45.2, 2.6), (46.6, LIP_Z)], includeCurrent=True))
    return s.cut(cyl((0, 0), 44.3, LIP_Z - 3.2, LIP_Z + 1).cut(cyl((0, 0), 42.3, 0, 20)))


def nacelle():
    inner = (cq.Workplane("XY").moveTo(0, 0).lineTo(40.2, 0).lineTo(40.2, LIP_Z).lineTo(40.8, 15).lineTo(45.2, 19.4)
             .spline([(45.6, 27.0), (45.0, 52.0), (43.2, END_Z)], includeCurrent=True).lineTo(43.2, END_Z + 5).lineTo(0, END_Z + 5))
    s = hull().cut(spin(inner))
    s = s.union(cyl((0, 0), 44.1, LIP_Z - 3, LIP_Z + 0.5).cut(cyl((0, 0), 42.5, 0, 20)))
    # knob on the side: flat inside for the nut to pull against, and a pocket outside
    s = s.union(box(PAD_X, 60, -9, 9, KNOB_Z - 9, KNOB_Z + 9).intersect(hull()))
    s = s.cut(side(0, KNOB_Z, 11.5, PAD_X + WALL, 70)).cut(side(0, KNOB_Z, KNOB_HOLE / 2, 30, 70))
    # a cup on top that holds the plane, with a hole for the light
    s = s.union(up(0, LED_Z, CUP_D / 2 + 1.6, TOP - 1.5, TOP + 3)).cut(up(0, LED_Z, CUP_D / 2, TOP, TOP + 5)).cut(up(0, LED_Z, LED_D / 2 + 0.25, TOP - 6, TOP + 1))
    for z in SCREWS:                                    # the stand is screwed on from below
        s = s.union(up(0, z, 4.5, -46.5, -41.5)).cut(up(0, z, 1.25, -55, -42.3))
    return s


def slots(s):
    """Room to slide past the knob's flat spot and the screw posts on the way in."""
    return s.cut(box(PAD_X - 0.4, 60, -20, 20, 0, 30)).cut(box(-5.2, 5.2, -60, -41.1, 0, 30))


def fan():
    """The fan. Every blade is a little ramp, so it catches the light."""
    s = spin(cq.Workplane("XY").moveTo(PICTURE_D / 2 + 0.4, DISC_Z).lineTo(42.7, DISC_Z).lineTo(41.3, FAN_Z).lineTo(22, FAN_Z)
             .lineTo(22, 11.2).lineTo(20.8, 11.2).lineTo(PICTURE_D / 2 + 0.4, FAN_Z))
    step = 360 / BLADES

    def slice_(r, turn, lead, trail):
        a = math.radians(turn)
        w = 2 * r * math.tan(math.radians(step * 0.46))
        pl = cq.Plane(origin=(r * math.cos(a), r * math.sin(a), FAN_Z + 0.4), xDir=(-math.sin(a), math.cos(a), 0), normal=(math.cos(a), math.sin(a), 0))
        # on this plane: first number along the fan, second towards the front
        k = 1 if pl.yDir.z < 0 else -1
        return cq.Workplane(pl).polyline([(-w / 2, 0), (w / 2, 0), (w / 2, trail * k), (-w / 2, lead * k)]).close().wires().val()

    blade = cq.Workplane(obj=cq.Solid.makeLoft([slice_(21.4, 0, 4.6, 1.0), slice_(30, 4, 6.0, 0.9), slice_(39.3, 13, 6.6, 0.8)], True))
    for i in range(BLADES):
        s = s.union(blade.rotate((0, 0, 0), (0, 0, 1), i * step))
    return slots(s.clean())


def disc():
    """Holds the screen behind the fan. Its four posts reach the back."""
    s = slots(cyl((0, 0), 42.7, DISC_Z, DISC_Z + DISC_T))
    s = s.cut(cyl((0, 0), GLASS_D / 2 + 0.3, 0, 40)).cut(box(-11.5, 11.5, 0, 20.5, 0, 40))
    for a in POSTS:
        p = polar(POST_R, a)
        s = s.union(cyl(p, 4, DISC_Z + 0.5, END_Z - 0.2)).cut(cyl(p, 1.25, END_Z - 12, END_Z + 1))
    return s


def back():
    s = cyl((0, 0), 45.6, END_Z, END_Z + WALL).faces(">Z").edges().chamfer(1.2)
    s = s.union(cyl((0, 0), 42.8, END_Z - 1.6, END_Z + 0.2).cut(cyl((0, 0), 41, 0, 100)))
    for a in POSTS:
        p = polar(POST_R, a)
        s = s.cut(cyl(p, 4.3, 0, END_Z)).cut(cyl(p, 1.7, 0, 100)).cut(cyl(p, 3.2, END_Z + 1.2, 100))
    for a in range(0, 360, 15):                          # air slots, like the back of a turbine
        if abs(a - 270) > 38 and all(abs(a - b) > 10 for b in POSTS):
            s = s.cut(box(15, 34, -1.1, 1.1, 0, 100).rotate((0, 0, 0), (0, 0, 1), a))
    s = s.cut(cyl((0, 0), 11, END_Z + 1.6, 100).cut(cyl((0, 0), 9, 0, 100)))
    # two arms that hold the ESP32 by its edges, clear of the pins
    y0, y1, z1 = ESP_Y - ESP[2] - 2.2, ESP_Y + 1.8, ESP_Z + ESP[0]
    for m in (1, -1):
        arm = box(ESP[1] / 2 - 1.2, ESP[1] / 2 + 2.2, y0, y1, ESP_Z - 1.6, END_Z + 0.2)
        arm = arm.cut(box(0, ESP[1] / 2 + 0.2, ESP_Y - ESP[2] - 0.1, ESP_Y + 0.1, ESP_Z - 0.2, END_Z))
        arm = arm.cut(box(0, ESP[1] / 2 + 0.2, ESP_Y - 0.2, y1 + 1, z1 - 45.6, z1 - 6.6))
        s = s.union(arm if m == 1 else arm.mirror("YZ"))
    return s.cut(box(-6.5, 6.5, ESP_Y - ESP[2] - 5.2, ESP_Y + 0.4, END_Z - 3, 100))


def paint():
    """The white lines on the runway. Colour them in with a paint pen."""
    g, s = GROUND, None
    for x0, x1, z0, z1 in LINES:
        b = box(x0, x1, g + 4.25, g + 4.8, z0, z1)
        s = b if s is None else s.add(b)
    return tilt(s)


def runway():
    """The foot: a piece of runway and a pylon that fits under the engine."""
    g = GROUND
    s = cq.Workplane("XZ").rect(88, 96).extrude(-5).edges("|Y").fillet(10).faces(">Y").edges().chamfer(0.8).translate((0, g, 40))
    for x0, x1, z0, z1 in LINES:
        s = s.cut(box(x0, x1, g + 4.2, g + 9, z0, z1))
    s = s.union(cq.Workplane("XZ").ellipse(9, 24).extrude(-50).translate((0, g + 4, 38)))
    s = tilt(s).cut(hull()).cut(cyl((0, 0), 47.2, -20, LIP_Z + 0.1))
    for z in SCREWS:                                     # holes for the screwdriver
        s = s.cut(up(0, z, 1.7, -60, -40)).cut(up(0, z, 3.4, -120, -51))
    # only the part under the engine stays
    return cq.Workplane(obj=max(s.solids().vals(), key=lambda v: v.Volume()))


# ---------------- the plane: nose along x, flat side on the printer ----------------
def plane():
    """A little A380: 48 mm long, 46 mm wide, four engines."""
    body = (cq.Workplane("XZ").moveTo(26, 0).spline([(24, 2.6), (19, 4.3), (12, 4.8)], includeCurrent=True).lineTo(-8, 4.8)
            .spline([(-16, 3.6), (-22, 1.2)], includeCurrent=True).lineTo(-22, 0).close().revolve(360, (0, 0, 0), (1, 0, 0)).translate((0, 0, 3.4)))
    s = body
    for m in (1, -1):
        s = s.union(cq.Workplane("XY").polyline([(9, 0), (9, 3 * m), (-5, 23 * m), (-8.5, 23 * m), (-4, 3 * m), (-4, 0)]).close().extrude(1.8))
        s = s.union(cq.Workplane("XY").polyline([(-14, 0), (-14.5, 2 * m), (-19.5, 9 * m), (-22, 9 * m), (-21, 0)]).close().extrude(1.5))
        for x, y in ((6.5, 8.5), (2.5, 14.5)):
            s = s.union(cq.Workplane("YZ").circle(1.7).extrude(7).translate((x - 6, y * m, 1.4)))
    s = s.union(cq.Workplane("XZ").polyline([(-12, 5), (-19.5, 15), (-23, 15), (-21, 4)]).close().extrude(0.8, both=True))
    s = s.cut(cq.Workplane("XY").box(90, 90, 20).translate((0, 0, -10)))
    return s.cut(cq.Workplane("XY").circle(STAND_D / 2 - 1 + 0.15).extrude(5)).clean()



def stand():
    """A tube from the cup to the plane. The light shines up through it."""
    tube = cq.Workplane("XY").circle(STAND_D / 2).extrude(STAND_H).union(cq.Workplane("XY").circle(STAND_D / 2 - 1).extrude(STAND_H + 4))
    return tube.cut(cq.Workplane("XY").circle(LED_D / 2 + 0.3).extrude(30))


def knob():
    """Fits a 6 mm shaft with one flat side."""
    k = cq.Workplane("XY").circle(10).extrude(17).faces(">Z").edges().fillet(1.5)
    for i in range(24):
        a = math.radians(i * 15)
        k = k.cut(cq.Workplane("XY").circle(0.8).extrude(14).translate((10.3 * math.cos(a), 10.3 * math.sin(a), 0)))
    k = k.cut(box(-1, 1, 2.5, 9.2, 16.2, 18))
    bore = cq.Workplane("XY").circle(3.1).extrude(14.5).cut(box(-5, 5, 1.6, 5, -1, 16))
    return k.cut(bore).cut(cq.Workplane("XY").circle(6.5).extrude(2.5))      # room for the nut



def lifted(s, y, yaw=0):
    """Turns a flat part so its top points up and puts it over the light."""
    return s.rotate((0, 0, 0), (0, 0, 1), yaw).rotate((0, 0, 0), (1, 0, 0), -90).rotate((0, 0, 0), (0, 1, 0), 90).translate((0, y, LED_Z))


# ---------------- simplified electronics, typical sizes ----------------
def electronics():
    """(name, shape, colour) for every part, already in place."""
    parts = []
    add = lambda n, s, c: parts.append((n, s, c))
    dark, gold, plug = (0.1, 0.1, 0.11), (0.83, 0.68, 0.25), (0.17, 0.17, 0.19)
    z = DISC_Z + DISC_T + 0.05
    add("screen_glass", cyl((0, 0), GLASS_D / 2, z - GLASS_T, z).union(box(-11, 11, 10, 19.9, z - GLASS_T, z)), (0.05, 0.06, 0.06))
    add("screen_board", cyl((0, 0), SCREEN_PCB_D / 2, z, z + 1.6).union(box(-10.5, 10.5, 0, SCREEN_TAB, z, z + 1.6)), (0.1, 0.25, 0.6))
    py = SCREEN_TAB - 2
    add("screen_header", box(-8.9, 8.9, py - 1.27, py + 1.27, z + 1.6, z + 4.1), dark)
    add("screen_plugs", box(-8.9, 8.9, py - 1.27, py + 1.27, z + 4.2, z + 18.2), plug)

    w, low, z1 = ESP[1] / 2, ESP_Y - ESP[2], ESP_Z + ESP[0]
    add("esp32_board", box(-w, w, low, ESP_Y, ESP_Z, z1), (0.12, 0.12, 0.15))
    add("esp32_antenna", box(-9, 9, low - 0.8, low, z1 - 50.5, z1 - 25), dark)
    add("esp32_module", box(-8, 8, low - 3.1, low - 0.8, z1 - 43, z1 - 25), (0.78, 0.79, 0.8))
    add("esp32_usb", box(-4.5, 4.5, low - 3.2, low, z1 - 6.8, z1 + 0.5), (0.7, 0.7, 0.72))
    for xx in (-w + 0.3, w - 2.84):
        add("esp32_header", box(xx, xx + 2.54, ESP_Y, ESP_Y + 2.5, z1 - 45.1, z1 - 7), dark)
        pins = None
        for k in range(15):
            p = box(xx + 0.95, xx + 1.59, ESP_Y + 2.5, ESP_Y + 8.5, z1 - 8.59 - k * 2.54, z1 - 7.95 - k * 2.54)
            pins = p if pins is None else pins.add(p)
        add("esp32_pins", pins, gold)

    x, kz = PAD_X, KNOB_Z
    add("encoder_body", box(x - 6.5, x, -6, 6, kz - 6.2, kz + 6.2), (0.6, 0.62, 0.65))
    add("encoder_thread", side(0, kz, 3.4, x, x + 7), (0.7, 0.7, 0.72))
    add("encoder_shaft", side(0, kz, 3, x + 7, x + 20).cut(box(x, x + 30, 1.5, 5, kz - 5, kz + 5)), (0.75, 0.75, 0.77))
    add("encoder_board", box(x - 8.1, x - 6.5, -KNOB_PCB[1], KNOB_PCB[2], kz - KNOB_PCB[0] / 2, kz + KNOB_PCB[0] / 2), dark)
    add("encoder_plugs", box(x - 10.8, x - 8.2, KNOB_PCB[2] + 1, KNOB_PCB[2] + 14.5, kz - 6.4, kz + 6.4), plug)

    low, zb = LED_Y - LED_PCB[0], LED_Z + 2.6
    add("led_board", box(-LED_PCB[1] / 2, LED_PCB[1] / 2, low, LED_Y, zb, zb + 1.6), (0.12, 0.12, 0.14))
    add("led_bulb", up(0, LED_Z, 2.9, LED_Y + 0.4, LED_Y + 1.4).union(up(0, LED_Z, LED_D / 2, LED_Y + 1.4, LED_Y + 6.5))
        .union(cq.Workplane("XY").sphere(LED_D / 2).translate((0, LED_Y + 6.5, LED_Z))), (1.0, 0.93, 0.75))
    add("led_plugs", box(-5.1, 5.1, low - 14.5, low - 0.5, zb - 2.6, zb - 0.06), plug)

    add("knob", knob().rotate((0, 0, 0), (0, 1, 0), 90).translate((PAD_X + 5.6, 0, KNOB_Z)), (0.96, 0.5, 0.12))
    add("paint", paint(), (0.97, 0.97, 0.95))
    add("stand", lifted(stand(), TOP + 0.1), (0.96, 0.95, 0.91))
    add("plane", lifted(plane(), TOP + 0.1 + STAND_H, 25), (0.97, 0.96, 0.93))
    return parts


def check(parts):
    """Make sure nothing overlaps. Returns the list of problems."""
    vals = [(n, s.val() if s.solids().size() == 1 else cq.Compound.makeCompound(s.solids().vals())) for n, s, _ in parts]
    bad = []
    for i in range(len(vals)):
        for j in range(i + 1, len(vals)):
            a, b = vals[i][1].BoundingBox(), vals[j][1].BoundingBox()
            if a.xmin >= b.xmax or b.xmin >= a.xmax or a.ymin >= b.ymax or b.ymin >= a.ymax or a.zmin >= b.zmax or b.zmin >= a.zmax:
                continue
            v = vals[i][1].intersect(vals[j][1]).Volume()
            if v > 0.5:
                bad.append(f"{vals[i][0]} / {vals[j][0]}: {v:.1f} mm3")
    return bad


def check_way_in(P):
    """Slide the inside parts out through the back, step by step, to see if they get stuck."""
    bad = []
    for n in ("fan", "disc"):
        for step in range(2, 72, 5):
            v = P[n].translate((0, 0, step)).val().intersect(P["nacelle"].val()).Volume()
            if v > 0.5:
                bad.append(f"{n} gets stuck after {step} mm: {v:.1f} mm3")
    return bad


# ---------------- renders ----------------
def render(parts, out, eye, offsets=None, size=(1500, 1100), zoom=1.0, screen="screen-radar.png", glow=None, look=(0, 2, 38)):
    import vtk
    ren = vtk.vtkRenderer()
    ren.SetBackground(0.80, 0.86, 0.90); ren.SetBackground2(0.93, 0.90, 0.85); ren.GradientBackgroundOn()
    t = math.radians(LEAN)
    room = lambda x, h, d: (x, h * math.cos(t) - d * math.sin(t), h * math.sin(t) + d * math.cos(t))   # the table is level
    for name, shape, colour in parts:
        off = (offsets or {}).get(name, (offsets or {}).get(name.split("_")[0], (0, 0, 0)))
        pts, polys = vtk.vtkPoints(), vtk.vtkCellArray()
        for s in shape.solids().vals():
            verts, tris = s.tessellate(0.05, 0.15)
            base = pts.GetNumberOfPoints()
            for v in verts:
                pts.InsertNextPoint(v.x + off[0], v.y + off[1], v.z + off[2])
            for k in tris:
                polys.InsertNextCell(3, [base + j for j in k])
        pd = vtk.vtkPolyData(); pd.SetPoints(pts); pd.SetPolys(polys)
        nm = vtk.vtkPolyDataNormals(); nm.SetInputData(pd); nm.SplittingOn(); nm.SetFeatureAngle(30); nm.ConsistencyOff()
        mp = vtk.vtkPolyDataMapper(); mp.SetInputConnection(nm.GetOutputPort())
        a = vtk.vtkActor(); a.SetMapper(mp); p = a.GetProperty()
        lit, metal = glow and name in ("plane", "stand"), name in ("lip", "fan")
        p.SetColor(*(glow if lit else colour)); p.SetAmbient(0.75 if lit else 0.45 if name in ("plane", "stand", "paint") else 0.25); p.SetDiffuse(0.35 if lit else 0.7)
        p.SetSpecular(0.45 if metal else 0.15); p.SetSpecularPower(25)
        ren.AddActor(a)
    off = (offsets or {}).get("screen", (0, 0, 0))     # the picture on the screen
    pl = vtk.vtkPlaneSource(); z, h = DISC_Z + DISC_T - GLASS_T - 0.05 + off[2], PICTURE_D / 2
    pl.SetOrigin(h + off[0], -h + off[1], z); pl.SetPoint1(-h + off[0], -h + off[1], z); pl.SetPoint2(h + off[0], h + off[1], z)
    rd = vtk.vtkPNGReader(); rd.SetFileName(os.path.join(IMAGES, screen))
    tx = vtk.vtkTexture(); tx.SetInputConnection(rd.GetOutputPort()); tx.InterpolateOn()
    mp = vtk.vtkPolyDataMapper(); mp.SetInputConnection(pl.GetOutputPort())
    a = vtk.vtkActor(); a.SetMapper(mp); a.SetTexture(tx); a.GetProperty().LightingOff()
    ren.AddActor(a)
    for spot, power in (((-260, 380, -420), 0.75), ((320, 160, -260), 0.35), ((120, 260, 420), 0.45)):
        l = vtk.vtkLight(); l.SetPosition(*room(*spot)); l.SetFocalPoint(0, 0, 40); l.SetIntensity(power); ren.AddLight(l)
    cam = ren.GetActiveCamera(); at = room(*look); e = room(*eye)
    cam.SetFocalPoint(*at); cam.SetPosition(at[0] + e[0], at[1] + e[1], at[2] + e[2]); cam.SetViewUp(*room(0, 1, 0)); cam.SetViewAngle(22)
    ren.ResetCamera(); cam.Zoom(1.16 * zoom); ren.ResetCameraClippingRange()
    win = vtk.vtkRenderWindow(); win.SetOffScreenRendering(1); win.SetMultiSamples(8); win.SetSize(*size); win.AddRenderer(ren); win.Render()
    grab = vtk.vtkWindowToImageFilter(); grab.SetInput(win); grab.ReadFrontBufferOff()
    wr = vtk.vtkPNGWriter(); wr.SetFileName(os.path.join(IMAGES, out)); wr.SetInputConnection(grab.GetOutputPort()); wr.Write()
    print("rendered", out)


if __name__ == "__main__":
    navy, silver, steel, black, tar = (0.13, 0.24, 0.42), (0.80, 0.82, 0.85), (0.56, 0.60, 0.66), (0.09, 0.09, 0.1), (0.2, 0.21, 0.23)
    case = [("lip", lip(), silver), ("nacelle", nacelle(), navy), ("fan", fan(), steel), ("disc", disc(), black), ("back", back(), navy), ("runway", runway(), tar)]
    parts = [(n, place(s), c) for n, s, c in case + electronics()]
    print("overlaps:", check(parts) or "none")
    flip = lambda s: s.rotate((0, 0, 0), (1, 0, 0), 180)
    P = {n: s for n, s, _ in parts}
    print("stuck on the way in:", check_way_in(P) or "none")
    prints = {"engine": flip(P["nacelle"]), "lip": flip(P["lip"]), "fan": flip(P["fan"]), "screen_holder": P["disc"], "back": flip(P["back"]),
              "runway": P["runway"].rotate((0, 0, 0), (1, 0, 0), 90 - LEAN), "plane": plane(), "stand": stand(), "knob": flip(knob())}
    for n, s in prints.items():
        b = s.val().BoundingBox()
        prints[n] = s.translate((0, 0, -b.zmin))
        print(f"  {n}: {b.xlen:.0f} x {b.ylen:.0f} x {b.zlen:.0f} mm, {s.val().Volume() * 0.00124:.0f} g")
    print("pieces to print are single, valid solids:", all(s.solids().size() == 1 and s.val().isValid() for s in prints.values()))
    print("filament if solid: %.0f g" % sum(s.val().Volume() * 0.00124 for s in prints.values()))

    for d in ("stl", "step"):
        os.makedirs(os.path.join(HERE, d), exist_ok=True)
    for n, s in prints.items():
        cq.exporters.export(s, os.path.join(HERE, "stl", n + ".stl"), tolerance=0.05)
        cq.exporters.export(s, os.path.join(HERE, "step", n + ".step"))
    asm = cq.Assembly(name="flight_radar")
    for i, (n, s, c) in enumerate(parts):
        asm.add(s, name=f"{n}_{i}", color=cq.Color(*c))
    asm.export(os.path.join(HERE, "step", "flight_radar_assembly.step"))

    render(parts, "render-front.png", (-170, 70, -400))
    render(parts, "render-a380.png", (190, 60, -400), screen="screen-a380.png", glow=(1.0, 0.72, 0.2))
    render(parts, "render-back.png", (230, 150, 360))
    render(parts, "render-exploded.png", (-470, 150, -190), {"lip": (0, 0, -150), "nacelle": (0, 0, -95), "plane": (0, 30, -95), "stand": (0, 14, -95), "knob": (-34, 0, -95),
           "fan": (0, 0, -20), "screen": (0, 0, 26), "disc": (0, 0, 14), "encoder": (0, 0, 82), "led": (0, 8, 76), "esp32": (0, 0, 108), "back": (0, 0, 140), "runway": (0, -26, -95), "paint": (0, -26, -95)}, size=(1800, 1000), zoom=1.45)
    render([p for p in parts if p[0] not in ("back",)], "render-inside.png", (150, 110, 400))
