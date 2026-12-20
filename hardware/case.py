"""Flight Radar case, plane and full 3D assembly (CadQuery).

Run:  pip install cadquery pillow
      python hardware/case.py

Writes hardware/stl (print these), hardware/step and the renders in docs/images.
Units are mm. The layout is written as you see it from the front: x = right,
y = up, z = depth (0 is the front face). That is a left-handed system, so
place() mirrors every part once before it is exported.
Sellers make these boards in slightly different sizes, so measure yours first.
"""
import math, os
import cadquery as cq

HERE = os.path.dirname(os.path.abspath(__file__))
IMAGES = os.path.join(HERE, "..", "docs", "images")

# ---------------- measurements you may need to change ----------------
W, H, D = 94.0, 72.0, 50.0           # outside of the closed case
WALL, RADIUS = 2.4, 9.0
LEAN = 15.0                          # how far the case leans back, in degrees
GLASS_D, GLASS_T = 35.6, 1.6         # round glass of the 1.28" screen
PICTURE_D = 32.4                     # the part of it that lights up
SCREEN_PCB_D, SCREEN_TAB = 37.5, 26.5  # its board, and how far the pins are below the middle
KNOB_HOLE = 7.4
KNOB_PCB = (19.0, 9.5, 16.5)         # KY-040: width, below the shaft, above the shaft
ESP = (51.5, 28.4, 1.6)              # 30-pin ESP32 dev board
LED_D, LED_PCB = 5.0, (18.5, 15.0)   # KY-016

# ---------------- layout ----------------
SCREEN = (32.0, 37.0)
KNOB = (74.0, 30.0)
LED = (47.0, 22.0)                   # x and z of the light in the top
LED_PCB_Y = H - WALL - 4.6           # underside of its board
POSTS = [(7.5, 19.5), (W - 7.5, 19.5), (7.5, H - 7.5), (W - 7.5, H - 7.5)]
LID_Z = D - WALL
ESP_X, ESP_Y, ESP_Z = WALL + 0.6, 41.0, 37.0
CUP_D, STAND_D, STAND_H = 7.9, 7.6, 11.0
SLOPE = math.tan(math.radians(LEAN))


def box(x0, x1, y0, y1, z0, z1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, z1 - z0, centered=False).translate((x0, y0, z0))


def cyl(p, r, z0, z1):
    return cq.Workplane("XY").circle(r).extrude(z1 - z0).translate((p[0], p[1], z0))


def up(x, z, r, y0, y1):
    """A cylinder that stands upright."""
    return cq.Workplane("XZ").circle(r).extrude(-(y1 - y0)).translate((x, y0, z))


def place(s):
    return s.mirror("YZ").translate((W, 0, 0))


def under(lift):
    """Everything below the table, or below a line parallel to it."""
    far = D + 30
    return (cq.Workplane("YZ").polyline([(-200, -10), (-10 * SLOPE + lift, -10), (far * SLOPE + lift, far), (-200, far)]).close()
            .extrude(W + 20).translate((-10, 0, 0)))


def front():
    s = box(0, W, 0, H, 0, LID_Z).edges("|Z").fillet(RADIUS).faces("<Z").edges().fillet(1.6).cut(under(0))
    hollow = box(WALL, W - WALL, WALL, H - WALL, WALL, D).edges("|Z").fillet(RADIUS - WALL)
    s = s.cut(hollow.cut(under(WALL / math.cos(math.radians(LEAN)))))
    for p in POSTS:
        s = s.union(cyl(p, 3.6, WALL - 0.5, LID_Z)).cut(cyl(p, 1.25, LID_Z - 12, D))
    # screen: sloped window, marks every 10 degrees, and a ring that holds the glass
    sx, sy = SCREEN
    s = s.cut(cq.Workplane("XY", origin=(sx, sy, -0.01)).circle(19.6).workplane(offset=WALL + 0.02).circle(PICTURE_D / 2 + 0.4).loft(combine=True))
    for i in range(36):
        long = 2.6 if i % 9 == 0 else 1.5
        mark = box(-0.35, 0.35, 23.6 - long, 23.6, -1, 0.6).rotate((0, 0, 0), (0, 0, 1), i * 10).translate((sx, sy, 0))
        s = s.cut(mark)
    r = GLASS_D / 2 + 0.3
    ring = cyl(SCREEN, r + 1.8, WALL - 0.3, WALL + GLASS_T - 0.2).cut(cyl(SCREEN, r, WALL - 1, D))
    s = s.union(ring.cut(box(sx - 13, sx + 13, sy - 30, sy, WALL, D)))   # open where the ribbon comes out
    s = s.cut(cyl(KNOB, KNOB_HOLE / 2, -1, WALL + 1))
    # a cup on top that holds the plane, with a hole for the light
    s = s.union(up(*LED, CUP_D / 2 + 1.6, H - 0.5, H + 3)).cut(up(*LED, CUP_D / 2, H, H + 4)).cut(up(*LED, LED_D / 2 + 0.25, H - 5, H + 1))
    # USB opening, lined up with the board
    return s.cut(box(-1, WALL + 1, ESP_Y - 6.5, ESP_Y + 6.5, ESP_Z - 1.2, ESP_Z + 7))


def back():
    s = box(0, W, 0, H, LID_Z, D).edges("|Z").fillet(RADIUS).faces(">Z").edges().fillet(1.2).cut(under(0))
    for p in POSTS:
        s = s.cut(cyl(p, 1.7, LID_Z - 1, D + 1)).cut(cyl(p, 3.2, D - 1.2, D + 1))
    # four snap clips that hold the ESP32 by its corners, clear of the pins
    for side in (-1, 1):
        for x0, x1 in ((3.4, 9.4), (48.8, 54.8)):
            y = ESP_Y + side * (ESP[1] / 2 + 0.55)
            s = s.union(box(x0, x1, y - 1.35, y + 1.35, ESP_Z - 1.4, LID_Z + 0.5))
    s = s.cut(box(0, 60, ESP_Y - ESP[1] / 2 - 0.2, ESP_Y + ESP[1] / 2 + 0.2, ESP_Z - 0.2, ESP_Z + ESP[2] + 0.2))
    for i in range(5):  # air slots
        s = s.cut(box(62 + i * 5, 64 + i * 5, 28, 56, LID_Z - 1, D + 1))
    return s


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
    k = cq.Workplane("XY").circle(10).extrude(14).faces(">Z").edges().fillet(1.5)
    for i in range(24):
        a = math.radians(i * 15)
        k = k.cut(cq.Workplane("XY").circle(0.8).extrude(11).translate((10.3 * math.cos(a), 10.3 * math.sin(a), 0)))
    k = k.cut(box(-1, 1, 2.5, 9.2, 13.2, 15))
    bore = cq.Workplane("XY").circle(3.1).extrude(11).cut(box(-5, 5, 1.6, 5, -1, 12))
    return k.cut(bore).cut(cq.Workplane("XY").circle(6.5).extrude(2.5))      # room for the nut


def lifted(s, y, yaw=0):
    """Turns a flat part so its top points up and puts it over the light."""
    # x (nose) goes to the front, z goes up
    return s.rotate((0, 0, 0), (0, 0, 1), yaw).rotate((0, 0, 0), (1, 0, 0), -90).rotate((0, 0, 0), (0, 1, 0), 90).translate((LED[0], y, LED[1]))


# ---------------- simplified electronics, typical sizes ----------------
def electronics():
    """(name, shape, colour) for every part, already in place."""
    parts = []
    add = lambda n, s, c: parts.append((n, s, c))
    dark, gold, plug = (0.1, 0.1, 0.11), (0.83, 0.68, 0.25), (0.17, 0.17, 0.19)
    sx, sy = SCREEN
    z = WALL + GLASS_T
    add("screen_glass", cyl(SCREEN, GLASS_D / 2, WALL + 0.05, z).union(box(sx - 11, sx + 11, sy - 19.9, sy - 10, WALL + 0.05, z)), (0.05, 0.06, 0.06))
    pcb = cyl(SCREEN, SCREEN_PCB_D / 2, z, z + 1.6).union(box(sx - 10.5, sx + 10.5, sy - SCREEN_TAB, sy, z, z + 1.6))
    add("screen_board", pcb, (0.1, 0.25, 0.6))
    py = sy - SCREEN_TAB + 2
    add("screen_header", box(sx - 8.9, sx + 8.9, py - 1.27, py + 1.27, z + 1.6, z + 4.1), dark)
    add("screen_plugs", box(sx - 8.9, sx + 8.9, py - 1.27, py + 1.27, z + 4.2, z + 18.2), plug)

    x0, y0 = ESP_X, ESP_Y - ESP[1] / 2
    add("esp32_board", box(x0, x0 + ESP[0], y0, y0 + ESP[1], ESP_Z, ESP_Z + ESP[2]), (0.12, 0.12, 0.15))
    top = ESP_Z + ESP[2]
    add("esp32_module", box(x0 + 25, x0 + 43, ESP_Y - 8, ESP_Y + 8, top + 0.8, top + 3.1), (0.78, 0.79, 0.8))
    add("esp32_antenna", box(x0 + 25, x0 + 50.5, ESP_Y - 9, ESP_Y + 9, top, top + 0.8), dark)
    add("esp32_usb", box(x0 - 0.5, x0 + 6.8, ESP_Y - 4.5, ESP_Y + 4.5, top, top + 3.2), (0.7, 0.7, 0.72))
    for i, yy in enumerate((y0 + 0.3, y0 + ESP[1] - 2.84)):
        add("esp32_header", box(x0 + 7, x0 + 45.1, yy, yy + 2.54, ESP_Z - 2.5, ESP_Z), dark)
        pins = None
        for k in range(15):
            p = box(x0 + 7.95 + k * 2.54, x0 + 8.59 + k * 2.54, yy + 0.95, yy + 1.59, ESP_Z - 8.5, ESP_Z - 2.5)
            pins = p if pins is None else pins.add(p)
        add("esp32_pins", pins, gold)

    kx, ky = KNOB
    add("encoder_body", box(kx - 6.2, kx + 6.2, ky - 6, ky + 6, WALL, WALL + 6.5), (0.6, 0.62, 0.65))
    add("encoder_thread", cyl(KNOB, 3.4, -4.6, WALL), (0.7, 0.7, 0.72))
    add("encoder_shaft", cyl(KNOB, 3, -14, -4.6).cut(box(kx - 5, kx + 5, ky + 1.5, ky + 5, -15, -4)), (0.75, 0.75, 0.77))
    b0, b1 = ky - KNOB_PCB[1], ky + KNOB_PCB[2]
    add("encoder_board", box(kx - KNOB_PCB[0] / 2, kx + KNOB_PCB[0] / 2, b0, b1, WALL + 6.5, WALL + 8.1), dark)
    add("encoder_plugs", box(kx - 6.4, kx + 6.4, b1 + 1, b1 + 15, WALL + 8.2, WALL + 10.8), plug)

    lx, lz = LED
    ly = LED_PCB_Y + 1.6
    add("led_board", box(lx - 5, lx - 5 + LED_PCB[0], LED_PCB_Y, ly, lz - LED_PCB[1] / 2, lz + LED_PCB[1] / 2), (0.12, 0.12, 0.14))
    bulb = up(lx, lz, LED_D / 2, ly + 1, ly + 7.2).union(cq.Workplane("XY").sphere(LED_D / 2).translate((lx, ly + 7.2, lz)))
    add("led_bulb", bulb, (1.0, 0.93, 0.75))
    add("led_plugs", box(lx + LED_PCB[0] - 4, lx + LED_PCB[0] + 10, ly - 2.4, ly + 0.14, lz - 5.1, lz + 5.1), plug)

    add("knob", knob().rotate((0, 0, 0), (1, 0, 0), 180).mirror("XZ").translate((kx, ky, -3)), (0.94, 0.54, 0.14))
    add("stand", lifted(stand(), H + 0.1), (0.96, 0.95, 0.91))
    add("plane", lifted(plane(), H + 0.1 + STAND_H, 30), (0.97, 0.96, 0.93))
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


# ---------------- renders ----------------
def render(parts, out, eye, offsets=None, size=(1500, 1000), zoom=1.0, screen="screen-radar.png", glow=None):
    import vtk
    ren = vtk.vtkRenderer()
    ren.SetBackground(0.85, 0.82, 0.76)
    for name, shape, colour in parts:
        off = (offsets or {}).get(name, (offsets or {}).get(name.split("_")[0], (0, 0, 0)))
        pts, polys = vtk.vtkPoints(), vtk.vtkCellArray()
        for s in shape.solids().vals():
            verts, tris = s.tessellate(0.06, 0.2)
            base = pts.GetNumberOfPoints()
            for v in verts:
                pts.InsertNextPoint(v.x + off[0], v.y + off[1], v.z + off[2])
            for t in tris:
                polys.InsertNextCell(3, [base + k for k in t])
        pd = vtk.vtkPolyData(); pd.SetPoints(pts); pd.SetPolys(polys)
        nm = vtk.vtkPolyDataNormals(); nm.SetInputData(pd); nm.SplittingOn(); nm.SetFeatureAngle(35); nm.ConsistencyOff()
        mp = vtk.vtkPolyDataMapper(); mp.SetInputConnection(nm.GetOutputPort())
        a = vtk.vtkActor(); a.SetMapper(mp)
        lit = glow and name in ("plane", "stand")
        a.GetProperty().SetColor(*(glow if lit else colour))
        a.GetProperty().SetAmbient(0.75 if lit else 0.4); a.GetProperty().SetDiffuse(0.35 if lit else 0.62); a.GetProperty().SetSpecular(0.1)
        ren.AddActor(a)
    off = (offsets or {}).get("screen", (0, 0, 0))     # the picture on the screen
    pl = vtk.vtkPlaneSource(); x, y, z, h = W - SCREEN[0] + off[0], SCREEN[1] + off[1], WALL - 0.15 + off[2], PICTURE_D / 2
    pl.SetOrigin(x + h, y - h, z); pl.SetPoint1(x - h, y - h, z); pl.SetPoint2(x + h, y + h, z)
    rd = vtk.vtkPNGReader(); rd.SetFileName(os.path.join(IMAGES, screen))
    tx = vtk.vtkTexture(); tx.SetInputConnection(rd.GetOutputPort()); tx.InterpolateOn()
    mp = vtk.vtkPolyDataMapper(); mp.SetInputConnection(pl.GetOutputPort())
    a = vtk.vtkActor(); a.SetMapper(mp); a.SetTexture(tx); a.GetProperty().LightingOff()
    ren.AddActor(a)
    t = math.radians(LEAN)                             # the table is level, the case leans back
    cam = ren.GetActiveCamera(); cam.SetFocalPoint(W / 2, H / 2, D / 2)
    cam.SetPosition(W / 2 + eye[0], H / 2 + eye[1] * math.cos(t) + eye[2] * math.sin(t), D / 2 + eye[2] * math.cos(t) - eye[1] * math.sin(t))
    cam.SetViewUp(0, math.cos(t), -math.sin(t)); cam.SetViewAngle(22)
    ren.ResetCamera(); cam.Zoom(1.2 * zoom); ren.ResetCameraClippingRange()
    win = vtk.vtkRenderWindow(); win.SetOffScreenRendering(1); win.SetMultiSamples(8); win.SetSize(*size); win.AddRenderer(ren); win.Render()
    grab = vtk.vtkWindowToImageFilter(); grab.SetInput(win); grab.ReadFrontBufferOff()
    wr = vtk.vtkPNGWriter(); wr.SetFileName(os.path.join(IMAGES, out)); wr.SetInputConnection(grab.GetOutputPort()); wr.Write()
    print("rendered", out)


if __name__ == "__main__":
    green, lid = (0.25, 0.31, 0.27), (0.2, 0.25, 0.22)
    parts = [(n, place(s), c) for n, s, c in [("front", front(), green), ("back", back(), lid)] + electronics()]
    print("overlaps:", check(parts) or "none")
    prints = {"case_front": parts[0][1], "case_back": parts[1][1].rotate((0, 0, 0), (1, 0, 0), 180), "plane": plane(), "stand": stand(), "knob": knob().rotate((0, 0, 0), (1, 0, 0), 180)}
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

    render(parts, "render-front.png", (-150, 110, -400))
    render(parts, "render-a380.png", (110, 90, -400), screen="screen-a380.png", glow=(1.0, 0.72, 0.2))
    render(parts, "render-back.png", (170, 130, 400))
    render(parts, "render-exploded.png", (430, 130, -250), {"knob": (0, 0, -190), "front": (0, 0, -160), "encoder": (0, 0, -42), "screen": (0, 0, -42),
           "plane": (0, 34, -160), "stand": (0, 15, -160), "led": (0, 10, -8), "esp32": (0, 0, 28), "back": (0, 0, 72)}, size=(1700, 800), zoom=1.45)
    render([p for p in parts if p[0] != "back"], "render-inside.png", (110, 130, 400))
