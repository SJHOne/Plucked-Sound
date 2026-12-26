"""The bench: a folded plate, a tea chest with its broomstick, or a box with a rubber band, above aluminium panels. Original work, of no maker's design.
The strings are not here: the plugin draws them, since they move. blender -b --factory-startup -P art/bench.py -- output_folder [quick]"""
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from tools import *
import random
# The window's own measure: 1100 x 790, y downwards. A unit here is 100 of those.
W, H, MID, A, B = 1100, 790, 181, 150, 950
X = lambda x: (x - W / 2) / 100
Y = lambda y: (H / 2 - y) / 100
at = lambda x, y, z=0: (X(x), Y(y), z)
def box(x, y, w, h, r=2): return rounded(X(x), Y(y + h), X(x + w), Y(y), r / 100)
def ring(x, y, r, n=96): return [(X(x) + a, Y(y) + b) for a, b in circle(r / 100, n)]
PANELS = [(14, 404, 732, 122), (754, 404, 332, 122), (14, 534, 416, 122), (438, 534, 368, 122), (814, 534, 272, 122), (14, 664, 286, 118), (308, 664, 498, 118), (814, 664, 272, 118)]

def wood(name, dark, light, scale, coat=0, rough=.4):
    m = material(name, light, rough, coat=coat); t = m.node_tree; b = next(n for n in t.nodes if n.type == "BSDF_PRINCIPLED"); c = t.nodes.new("ShaderNodeTexCoord")
    q = t.nodes.new("ShaderNodeMapping"); q.inputs["Scale"].default_value = (*scale, 1); t.links.new(c.outputs["Object"], q.inputs["Vector"])
    v = t.nodes.new("ShaderNodeTexNoise"); v.inputs["Scale"].default_value = 2.2; v.inputs["Detail"].default_value = 8; v.inputs["Distortion"].default_value = .8; t.links.new(q.outputs[0], v.inputs["Vector"])
    r = t.nodes.new("ShaderNodeValToRGB"); e = r.color_ramp.elements; e[0].position = .32; e[0].color = (*dark, 1); e[1].position = .7; e[1].color = (*light, 1); t.links.new(v.outputs[0], r.inputs[0]); t.links.new(r.outputs[0], b.inputs["Base Color"]); b.inputs["Specular IOR Level"].default_value = .25; return m

def scene(kind, samples):
    reset(W / 100, H / 100, W * 2, samples); rnd = random.Random(1963)
    table = worn(wood("table", (.10, .048, .018), (.21, .108, .042), (.22, 5), 0, .5), .2, .9, .55); case = wood("case", (.022, .0055, .002), (.095, .024, .008), (.3, 4.5), .12)
    alu = worn(material("alu", (.60, .61, .615), .36, 1, grain=(.35, 60)), .10, .8, .86); steel = material("steel", (.46, .47, .48), .28, 1); slot = material("slot", (.012, .011, .01), .9); brass = worn(material("brass", (.62, .42, .16), .3, 1), .2, 3, .6); ivory = worn(material("ivory", (.72, .64, .47), .3, coat=.4), .1, 1.2, .88)
    def screw(x, y, z, r=.062, mat=None):
        lathe("cup", [(r * 1.25, z - .002, 0), (r * 1.2, z + .012, 0), (r, z + .02, 0), (r * .8, z + .034, 0), (.004, z + .04, 0)], mat or steel, at(x, y), 48); o = block((r * 1.7, r * .24, .016), at(x, y, z + .036), slot, .002); o.rotation_euler.z = rnd.uniform(0, 3)
    # The case: a strip above, the table, the wood behind the cards and panels.
    block((11.4, .43, .5), at(550, 21, .05), case, .04); block((11.4, 2.76, .2), at(550, 181, -.12), table, .01); block((11.4, 4.74, .5), at(550, 556.5, .0), case, .04)
    for y in (90, 144.5, 199, 253.5, 299): block((11.4, .012, .012), at(550, y + rnd.uniform(-2, 2), -.022), slot, .001)          # between the boards
    Z = -.02
    if kind == 0:
        paint = worn(material("paint", (.235, .265, .255), .42, .15), .25, 1.7, .72); bare = worn(material("bare", (.5, .51, .52), .3, 1), .2, 4, .6)
        x0, x1, h = 122, 978, 68; holes = [(170, MID - 40, 7), (170, MID + 40, 7), (930, MID - 40, 7), (930, MID + 40, 7)]
        flat("bottom", [box(x0, MID - h, x1 - x0, 2 * h, 2)] + [ring(*q) for q in holes], Z + .04, .05, .008, paint)
        for s in (-1, 1): block(((x1 - x0) / 100, .055, .52), at(550, MID + s * (h - 2), Z + .27), paint, .022); block(((x1 - x0) / 100 - .1, .014, .004), at(550, MID + s * (h - 2), Z + .531), bare, .001)      # worn along the fold
        for x in (x0 + 3, x1 - 3): block((.055, 2 * h / 100 - .08, .46), at(x, MID, Z + .24), paint, .022); block((.014, 2 * h / 100 - .3, .004), at(x, MID, Z + .471), bare, .001)
        for x, s in ((x0 + 3, -1), (x1 - 3, 1)):       # the wire goes through the turned-up end, to a nut and a screw that pulls it tight
            n = lathe("nut", [(.10, 0, 0), (.10, .07, 0), (.085, .08, 0), (.03, .08, 0)], bare, at(x + s * 3, MID, Z + .36), 6); n.rotation_euler.y = math.radians(90 * s)
            for k in range(3): bpy.ops.mesh.primitive_torus_add(location=at(x + s * 15, MID, Z + .20 + .03 * k), major_radius=.075, minor_radius=.013, major_segments=48, minor_segments=8); C.object.data.materials.append(steel)
            pin(.06, .36, bare, at(x + s * 15, MID, Z), .1); o = block((.11, .02, .02), at(x + s * 15, MID, Z + .36), slot, .002); o.rotation_euler.z = .7 * s
    elif kind == 1:
        ply = worn(wood("ply", (.30, .17, .075), (.50, .32, .16), (1.1, 6), 0, .6), .2, 1.1, .72); tin = worn(material("tin", (.55, .55, .53), .38, 1), .25, 3, .55); pole = worn(wood("pole", (.34, .19, .08), (.55, .35, .17), (7, .35), .15, .4), .15, 1.5, .8); print_ = material("print", (.035, .03, .028), .85); twine = material("twine", (.52, .40, .22), .9)
        cx, cy, w = 158, MID, 236; x0, y0 = cx - w / 2, cy - w / 2; block((w / 100, w / 100, .62), at(cx, cy, Z + .31), ply, .02); T = Z + .62
        for q in range(4):          # tinned strips over the edges, with their nails
            u, v = ((0, -1), (0, 1), (-1, 0), (1, 0))[q]; block(((w if u == 0 else 15) / 100, (w if v == 0 else 15) / 100, .02), at(cx + u * (w / 2 - 7), cy + v * (w / 2 - 7), T + .008 + .003 * q), tin, .006)
            for k in range(9): d = (k - 4) * 26; pin(.022, .02, steel, at(cx + (d if u == 0 else u * (w / 2 - 7)), cy + (d if v == 0 else v * (w / 2 - 7)), T + .018), .5)
        for t, y, s in (("TEA", cy - 48, .5), ("FINEST  BLEND", cy + 56, .17), ("No. 1963", cy + 80, .17)):
            c = bpy.data.curves.new("t", "FONT"); c.body = t; c.size = s; c.align_x = "CENTER"; c.align_y = "CENTER"; c.space_character = 1.25; c.extrude = .0008; c.materials.append(print_); o = bpy.data.objects.new("t", c); C.collection.objects.link(o); o.location = at(cx, y, T + .001)
        lathe("washer", [(.13, 0, 0), (.13, .012, 0), (.12, .02, 0), (.045, .02, 0)], tin, at(A, MID, T), 48, lid=False); pin(.05, .05, twine, at(A, MID, T), .5)
        o = lathe("pole", [(.145, 0, 0), (.145, 2.9, 0), (.12, 2.93, 0), (.004, 2.94, 0)], pole, at(B + 4, 330, Z + .17), 96); o.rotation_euler.x = math.radians(-90)
        for k in range(5): bpy.ops.mesh.primitive_torus_add(location=at(B + 4, MID - 11 + 5.4 * k, Z + .17), major_radius=.158, minor_radius=.027, major_segments=64, minor_segments=10, rotation=(math.radians(90 + 3), 0, 0)); C.object.data.materials.append(twine)
    else:
        cedar = worn(wood("cedar", (.17, .058, .022), (.33, .125, .05), (.5, 6), .1, .4), .15, 1.0, .75); edge = wood("edge", (.055, .017, .007), (.12, .04, .016), (.5, 5), .15, .35); dark = material("dark", (.008, .006, .005), .95)
        x0, x1, h = 232, 868, 84; block(((x1 - x0) / 100, 2 * h / 100, .34), at(550, MID, Z + .17), edge, .03); lid = flat("lid", [box(x0 + 7, MID - h + 7, x1 - x0 - 14, 2 * h - 14, 3), ring(550, MID, 46)], Z + .37, .06, .012, cedar)
        lathe("hole", [(.46, Z + .345, 0), (.004, Z + .345, 0)], dark, at(550, MID)); lathe("rim", [(.53, Z + .398, 0), (.52, Z + .412, 0), (.47, Z + .412, 0), (.46, Z + .39, 0)], edge, at(550, MID), lid=False)
        for x in (270, 830): block((.09, 1.1, .16), at(x, MID, Z + .47), edge, .03)          # a bridge at each end of the lid
        for x in (A, B): lathe("peg", [(.115, 0, 0), (.115, .015, 0), (.055, .03, 0), (.055, .47, 0), (.085, .49, 0), (.085, .52, 0), (.06, .54, 0), (.004, .545, 0)], brass, at(x, MID, Z), 64)
        for x, y in ((x0 + 20, MID - h + 20), (x1 - 20, MID - h + 20), (x0 + 20, MID + h - 20), (x1 - 20, MID + h - 20)): pin(.03, .025, brass, at(x, y, Z + .395), .5)
    # Panels, with a screw in each corner.
    F = .25
    for x, y, w, h in PANELS:
        flat("panel", [box(x, y, w, h, 3)], F + .03, .06, .012, alu)
        for u in (x + 9, x + w - 9):
            for v in (y + 9, y + h - 9): screw(u, v, F + .06, .045)
    def frame(x, y, w, h, z, r=3, m=2): flat("frame", [box(x - m, y - m, w + 2 * m, h + 2 * m, r + m), box(x, y, w, h, r)], z + .012, .03, .008, brass); flat("dark", [box(x, y, w, h, r)], z + .002, .006, .001, slot)
    frame(190, 9, 230, 24, .30); frame(920, 17, 140, 9, .30)
    for x, y, w in ((706, 330, 116), (706, 366, 116), (836, 366, 240)): flat("key", [box(x, y, w, 28, 3)], F + .045, .09, .018, ivory)
    for x, y in ((14, 21), (1086, 21)): screw(x, y, .30, .055, brass)

def lever(on):
    reset(.6, .6, 192, 128); brass = material("nutmetal", (.55, .56, .565), .28, 1); steel = material("steel", (.6, .61, .62), .2, 1); floor()
    lathe("nut", [(.125, 0, 0), (.125, .02, 0), (.09, .03, 0), (.085, .07, 0), (.05, .075, 0)], brass, (0, 0, 0), 96); o = lathe("lever", [(.024, 0, 0), (.042, .25, 0), (.034, .28, 0), (.004, .29, 0)], steel, (0, 0, .04), 32); o.rotation_euler = (math.radians(-28 if on else 28), 0, 0)

if __name__ == "__main__":
    quick = "quick" in sys.argv
    for k, n in enumerate(("plate", "chest", "band")): scene(k, 24 if quick else 160); shoot(n, True)
    for on in (True, False): lever(on); shoot("on" if on else "off", True)
