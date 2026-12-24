"""Machines, benches and furniture. Runs inside build_gym.py and uses its helpers.

A machine is saved as up to four meshes, one for each material: SM_<name>_F frame, _P pads, _S steel, _B black.
Local x points to where its user looks. The floor is at -1.6 cm. Muscles are named in build_level.py.
"""


class Kit:
    def __init__(self):
        self.F, self.P, self.S, self.B = new(), new(), new(), new()

    def rails(self, long, wide, x=0):
        for y in (-1, 1):
            box(self.F, (long, 8, 6), at(x, y * wide / 2, 1.4), 1)
        for e in (-1, 1):
            box(self.F, (8, wide, 6), at(x + e * (long / 2 - 4), 0, 1.4), 1)
        return self

    def seat(self, x, z=46, long=42, wide=38, tilt=0):
        box(self.P, (long, wide, 8), at(x, 0, z, tilt), 2.6); pipe(self.F, 3.4, (x, 0, 0), (x, 0, z - 4))
        return self

    def back(self, x, z, high=72, lean=8, wide=30):
        box(self.P, (8, wide, high), at(x, 0, z, lean), 2.6); box(self.F, (4, 8, high * .8), at(x - 6, 0, z, lean), .8); pipe(self.F, 3.4, (x - 8, 0, 0), (x - 8, 0, z))
        return self

    def stack(self, x, y=0, high=168, plates=15):
        """A stack of weight plates on two guide rods, inside a slim frame."""
        for e in (-1, 1):
            box(self.F, (8, 6, high), at(x, y + e * 21, high / 2), 1.2); rod(self.S, 1.2, high - 12, at(x, y + e * 11, high / 2), 14)
        box(self.F, (10, 48, 7), at(x, y, high), 1.6); box(self.F, (30, 48, 5), at(x, y, 1), 1)
        for i in range(plates):
            box(self.B, (12, 32, 4.3), at(x, y, 7 + i * 4.7), .5)
        pipe(self.S, .4, (x, y, 8 + plates * 4.7), (x, y, high), 8)
        return self

    def roller(self, x, z, wide=46, r=5.5):
        rod(self.P, r, wide, at(x, 0, z, 0, 0, 90), 24); rod(self.S, 1.4, wide + 8, at(x, 0, z, 0, 0, 90), 14)
        return self

    def grip(self, a, b, r=1.7):
        pipe(self.B, r, a, b, 16)
        return self

    def arm(self, *points, r=2.6):
        for a, b in zip(points, points[1:]):
            pipe(self.F, r, a, b); ball(self.F, r, at(*b))
        return self

    def save(self, name):
        for tail, mesh_, paint_ in (("F", self.F, FRAME), ("P", self.P, UPHOLSTERY), ("S", self.S, STEEL), ("B", self.B, PAD)):
            if mesh_.get_triangle_count() if hasattr(mesh_, "get_triangle_count") else unreal.GeometryScript_MeshQueries.get_num_triangle_i_ds(mesh_):
                asset(mesh_, f"SM_{name}_{tail}", paint_)


BOTH = (-1, 1)

# ---------- chest: the same press at three angles, and two machines ----------
k = Kit().rails(150, 44, 6)
box(k.P, (44, 30, 8), at(44, 0, 45, 10), 2.4); box(k.P, (92, 30, 8), at(-13, 0, 71, -35), 2.4)
pipe(k.F, 3.4, (40, 0, 0), (40, 0, 42)); pipe(k.F, 3.4, (-40, 0, 0), (-40, 0, 84))
for y in BOTH:
    box(k.F, (7, 7, 158), at(-74, y * 60, 78), 1); box(k.F, (90, 7, 6), at(-50, y * 60, 1.4), 1); box(k.F, (13, 5, 5), at(-65, y * 60, 128), .8); box(k.F, (1.8, 5, 11), at(-59, y * 60, 132), .4)
box(k.F, (6, 120, 6), at(-76, 0, 22), 1); k.save("Incline")
k = Kit().rails(150, 44, 0)
box(k.P, (112, 30, 8), at(-6, 0, 48, 15), 2.4); pipe(k.F, 3.4, (-46, 0, 0), (-46, 0, 33)); pipe(k.F, 3.4, (42, 0, 0), (42, 0, 56)); pipe(k.F, 3, (46, 0, 58), (78, 0, 84))
k.roller(66, 80); k.roller(84, 58); pipe(k.F, 2.4, (78, 0, 84), (84, 0, 58))
for y in BOTH:
    box(k.F, (7, 7, 112), at(-78, y * 60, 55), 1); box(k.F, (90, 7, 6), at(-54, y * 60, 1.4), 1); box(k.F, (13, 5, 5), at(-69, y * 60, 82), .8); box(k.F, (1.8, 5, 11), at(-63, y * 60, 86), .4)
box(k.F, (6, 120, 6), at(-80, 0, 22), 1); k.save("Decline")
k = Kit().rails(118, 40, 0)
box(k.P, (34, 30, 8), at(34, 0, 45, 6), 2.4); box(k.P, (82, 28, 8), at(-14, 0, 75, -52), 2.4); pipe(k.F, 3, (30, 0, 0), (18, 0, 42)); pipe(k.F, 3, (-40, 0, 2), (-22, 0, 74)); k.save("Adjustable")
k = Kit().rails(150, 70, -10).stack(-72).seat(4, 48).back(-20, 92)
for y in BOTH:
    k.arm((-40, y * 32, 168), (-6, y * 36, 150), (22, y * 34, 98)); k.grip((22, y * 34, 98), (22, y * 14, 98)); k.grip((22, y * 34, 98), (22, y * 34, 80))
box(k.F, (8, 74, 7), at(-42, 0, 168), 1.4); box(k.F, (34, 8, 7), at(-57, 0, 168), 1.4); k.save("ChestPress")
k = Kit().rails(140, 66, -10).stack(-66, 0, 190).seat(6, 48).back(-18, 94)
for y in BOTH:
    k.arm((-22, y * 16, 184), (-10, y * 62, 180), (-6, y * 66, 128)); box(k.P, (9, 14, 34), at(-2, y * 64, 112), 3); k.grip((6, y * 62, 100), (6, y * 62, 130))
box(k.F, (50, 34, 7), at(-42, 0, 186), 1.4); k.save("PecDeck")

# ---------- back ----------
k = Kit().rails(150, 60, 10).stack(70, 0, 222).seat(-6, 48)
k.roller(22, 66, 52); pipe(k.F, 2.6, (34, 0, 30), (22, 0, 66)); box(k.F, (92, 8, 8), at(26, 0, 224), 1.6); pipe(k.S, .4, (-10, 0, 220), (-10, 0, 190), 8)
rod(k.S, 1.6, 84, at(-10, 0, 188, 0, 0, 90), 18)
for y in BOTH:
    k.grip((-10, y * 40, 188), (-10, y * 60, 178))
k.save("Pulldown")
k = Kit().rails(210, 46, 6).stack(96, 0, 150)
box(k.P, (96, 32, 8), at(-36, 0, 42), 2.6); pipe(k.F, 3.2, (-70, 0, 0), (-70, 0, 38)); pipe(k.F, 3.2, (-6, 0, 0), (-6, 0, 38))
for y in BOTH:
    box(k.B, (3, 16, 32), at(58, y * 19, 34, 20), .8)
pipe(k.S, .4, (88, 0, 48), (28, 0, 58), 8); k.grip((28, -9, 58), (22, -9, 70)); k.grip((28, 9, 58), (22, 9, 70)); k.grip((28, -9, 58), (28, 9, 58)); k.save("SeatedRow")
k = Kit().rails(130, 54, 0)
box(k.P, (12, 44, 30), at(8, 0, 88, -42), 3); pipe(k.F, 3.4, (-30, 0, 2), (4, 0, 84)); box(k.B, (34, 44, 3), at(-44, 0, 20, 22), .8); k.roller(-34, 40); pipe(k.F, 2.6, (-34, 0, 2), (-34, 0, 40))
for y in BOTH:
    k.grip((14, y * 26, 78), (34, y * 26, 92)); pipe(k.F, 2, (4, y * 6, 74), (14, y * 26, 78))
k.save("BackExtension")

# ---------- shoulders and arms ----------
k = Kit().rails(150, 70, -10).stack(-72).seat(4, 48).back(-20, 94, 78, 5)
for y in BOTH:
    k.arm((-44, y * 34, 122), (0, y * 38, 128), (6, y * 36, 118)); k.grip((6, y * 36, 118), (6, y * 18, 118)); k.grip((0, y * 38, 128), (24, y * 38, 128))
box(k.F, (8, 76, 7), at(-46, 0, 122), 1.4); k.save("ShoulderPress")
k = Kit().rails(110, 60, 0).seat(-26, 44)
box(k.P, (52, 62, 7), at(20, 0, 76, -48), 2.4); pipe(k.F, 3.4, (22, 0, 0), (20, 0, 70))
for y in BOTH:
    box(k.F, (12, 4, 5), at(44, y * 34, 80), .8); pipe(k.F, 2.4, (22, 0, 50), (44, y * 34, 79))
rod(k.S, 1.4, 120, at(44, 0, 84, 0, 0, 90), 18); k.save("Preacher")
k = Kit().rails(130, 62, 0).stack(58, 0, 150).seat(-26, 46)
box(k.P, (44, 56, 7), at(8, 0, 80, -40), 2.4); pipe(k.F, 3.2, (10, 0, 0), (8, 0, 76))
for y in BOTH:
    k.arm((26, y * 32, 72), (32, y * 24, 100)); k.grip((32, y * 24, 100), (32, y * 6, 100))
k.save("CurlMachine")
k = Kit().rails(140, 66, -8).stack(-66).seat(0, 48).back(-22, 92)
for y in BOTH:
    k.arm((-40, y * 34, 110), (-6, y * 34, 88), (16, y * 32, 78)); k.grip((4, y * 32, 82), (26, y * 32, 73))
box(k.F, (8, 74, 7), at(-42, 0, 110), 1.4); k.save("DipMachine")

# ---------- legs and hips ----------
k = Kit().rails(230, 90, 6)
for y in BOTH:
    pipe(k.S, 2.6, (-16, y * 30, 14), (106, y * 30, 136), 20); pipe(k.F, 3.4, (106, y * 30, 136), (112, y * 40, 0)); pipe(k.F, 2, (62, y * 34, 86), (62, y * 62, 86))
    rod(k.B, 20, 5, at(62, y * 52, 86, 0, 0, 90), 32)
box(k.B, (4, 62, 50), at(58, 0, 94, 45), 1); box(k.F, (30, 70, 8), at(66, 0, 92, 45), 1.4)
box(k.P, (40, 42, 9), at(-56, 0, 34, 22), 3); box(k.P, (76, 42, 9), at(-100, 0, 60, -42), 3); pipe(k.F, 3.4, (-60, 0, 0), (-60, 0, 30)); pipe(k.F, 3.4, (-102, 0, 0), (-102, 0, 54)); k.save("LegPress")
k = Kit().rails(190, 80, 0)
for y in BOTH:
    pipe(k.S, 2.6, (44, y * 28, 14), (-76, y * 28, 158), 20); pipe(k.F, 3.4, (-76, y * 28, 158), (-82, y * 34, 0)); box(k.P, (28, 12, 9), at(-34, y * 17, 140), 3); rod(k.B, 20, 5, at(-20, y * 50, 88, 0, 0, 90), 32); pipe(k.F, 2, (-20, y * 30, 88), (-20, y * 56, 88))
box(k.P, (9, 36, 86), at(-24, 0, 96, 40), 3); box(k.B, (52, 66, 4), at(64, 0, 22, 22), 1); k.save("HackSquat")
k = Kit().rails(130, 60, 0).stack(-54, 38, 150).seat(0, 54, 46).back(-26, 98)
k.roller(42, 26); k.arm((24, 24, 54), (42, 24, 26)); k.roller(24, 47, 40, 5)
for y in BOTH:
    k.grip((-10, y * 25, 48), (10, y * 25, 48))
k.save("LegExtension")
k = Kit().rails(180, 56, 0).stack(66, 40, 150)
box(k.P, (68, 38, 8), at(-2, 0, 62, 8), 3); box(k.P, (56, 38, 8), at(58, 0, 62, -10), 3); pipe(k.F, 3.4, (0, 0, 0), (0, 0, 58)); pipe(k.F, 3.4, (56, 0, 0), (56, 0, 58)); k.roller(-58, 74); k.arm((-32, 24, 58), (-58, 24, 74))
for y in BOTH:
    k.grip((84, y * 16, 44), (84, y * 16, 62))
k.save("LegCurl")
k = Kit().rails(130, 64, -4).stack(62, 0, 140).seat(-14, 48).back(-40, 92, 70, 14)
for y in BOTH:
    k.arm((6, y * 12, 44), (30, y * 36, 52), (44, y * 40, 34)); box(k.P, (26, 6, 14), at(24, y * 24, 58, 0, y * 32), 2.6); box(k.B, (20, 10, 3), at(46, y * 40, 26), .8)
k.save("HipMachine")
k = Kit().rails(110, 60, 0).stack(46, 0, 200)
box(k.B, (26, 50, 14), at(-18, 0, 7), 2)
for y in BOTH:
    k.arm((40, y * 17, 150), (-8, y * 17, 148)); box(k.P, (30, 12, 9), at(-18, y * 17, 146), 3); k.grip((4, y * 26, 128), (4, y * 14, 128))
k.save("CalfRaise")
k = Kit().rails(110, 100, 0)
box(k.P, (34, 104, 12), at(-30, 0, 38), 4); box(k.B, (44, 70, 4), at(40, 0, 6, 10), 1)
for y in BOTH:
    pipe(k.F, 3.2, (-30, y * 40, 0), (-30, y * 40, 34))
k.save("HipThrust")
k = Kit()
for y in BOTH:
    for x in (-40, 40):
        box(k.F, (7, 7, 224), at(x, y * 86, 110), 1)
    box(k.F, (87, 7, 7), at(0, y * 86, 222), 1); box(k.F, (120, 7, 6), at(0, y * 86, 1.4), 1); rod(k.S, 2, 212, at(-12, y * 74, 110), 20)
    for i in range(12):
        rod(k.S, 1, 8, at(-22, y * 80, 34 + i * 14, 90), 10)
    box(k.F, (12, 10, 10), at(-12, y * 74, 130), 1.6); rod(k.B, 22, 5, at(-12, y * 98, 130, 0, 0, 90), 36)
box(k.F, (7, 172, 7), at(-40, 0, 222), 1); box(k.F, (7, 172, 7), at(40, 0, 222), 1); rod(k.S, 1.5, 214, at(-12, 0, 130, 0, 0, 90), 24); k.save("Smith")

# ---------- running and conditioning ----------
k = Kit().rails(150, 50, 0)
rod(k.B, 34, 12, at(-48, 0, 42, 0, 0, 90), 48); pipe(k.F, 3.6, (46, 0, 2), (34, 0, 142)); box(k.B, (4, 34, 20), at(36, 0, 146, -20), 1.4)
for y in BOTH:
    pipe(k.F, 2.6, (-48, y * 9, 42 + y * 18), (34, y * 17, 26), 16); box(k.B, (44, 14, 4), at(4, y * 17, 34 + y * 8, y * 6), 1.4); pipe(k.S, 1.8, (34, y * 19, 28), (32, y * 25, 100)); pipe(k.S, 1.8, (32, y * 25, 100), (18, y * 26, 158)); k.grip((24, y * 25.6, 134), (18, y * 26, 158), 2.2)
k.save("Elliptical")
k = Kit()
box(k.F, (90, 74, 34), at(10, 0, 16), 3)
for i in range(5):
    box(k.B, (24, 54, 4), at(-34 + i * 17, 0, 38 + i * 19), .8); box(k.F, (3, 54, 17), at(-24 + i * 17, 0, 30 + i * 19), .4)
for y in BOTH:
    box(k.F, (92, 6, 40), at(8, y * 32, 62, 48), 2); pipe(k.S, 2, (-34, y * 34, 96), (36, y * 34, 168)); pipe(k.F, 3, (44, y * 32, 30), (44, y * 32, 170))
box(k.B, (5, 40, 24), at(46, 0, 172, -18), 1.6); box(k.F, (7, 70, 7), at(46, 0, 156), 1.4); k.save("StairClimber")
k = Kit()
for y in BOTH:
    box(k.F, (120, 9, 10), at(0, y * 14, 24), 2); pipe(k.S, 1.9, (0, y * 14, 26), (0, y * 14, 34))
    for e in BOTH:
        box(k.B, (9, 11, 20), at(e * 48, y * 14, 9), 1.5)
k.save("FarmerHandles")
k = Kit()
for y in BOTH:
    box(k.F, (8, 8, 330), at(0, y * 62, 164), 1.2)
box(k.F, (6, 128, 6), at(0, 0, 322), 1); rod(k.P, 28, 3, at(-4, 0, 292, 90), 40); rod(k.S, 24, 3.6, at(-4, 0, 292, 90), 40); rod(k.P, 9, 4.2, at(-4, 0, 292, 90), 32); k.save("WallTarget")
m = new(); box(m, (1300, 160, 1.8), at(0, 0, -.9), .2); asset(m, "SM_Turf", TURF)
m = new()
for y in (-77, 77):
    box(m, (1300, 4, .3), at(0, y, .05), 0)
for i in range(6):
    box(m, (4, 150, .3), at(-640 + i * 256, 0, .05), 0)
asset(m, "SM_TurfLines", LINE)
m = new(); box(m, (5400, 508, 2), at(0, 0, -1.6), .2); asset(m, "SM_Track", TRACK)
m = new()
for i in range(5):
    box(m, (5400, 5, .3), at(0, -244 + i * 122, -.55), 0)
for x in (-2500, 2500):
    box(m, (8, 488, .3), at(x, 0, -.5), 0)
asset(m, "SM_TrackLines", LINE)

# ---------- bodyweight ----------
k = Kit()
for y in BOTH:
    pipe(k.B, 1.9, (-26, y * 26, 32), (26, y * 26, 32), 20)
    for x in (-18, 18):
        pipe(k.F, 1.8, (x, y * 26, 0), (x, y * 26, 32)); box(k.F, (5, 26, 3), at(x, y * 26, 0), .6)
k.save("Parallettes")
m = new()
for y in BOTH:
    box(m, (12, 5, 250), at(0, y * 45, 124), .8)
for i in range(14):
    rod(m, 2, 90, at(4, 0, 20 + i * 17, 0, 0, 90), 16)
asset(m, "SM_StallBars", PLANK)
m = new(); rod(m, 2.2, 690, at(0, 0, 345), 14); ball(m, 6, at(0, 0, 6)); asset(m, "SM_ClimbRope", CANVAS)

# ---------- boxing ----------
k = Kit()
box(k.F, (640, 640, 84), at(0, 0, 40), 2); box(k.B, (610, 610, 5), at(0, 0, 84.5), 1)
for x in BOTH:
    for y in BOTH:
        rod(k.S, 5, 140, at(x * 286, y * 286, 152), 24); box(k.P, (14, 14, 122), at(x * 274, y * 274, 152, 0, 45), 4)
box(k.F, (90, 100, 22), at(-372, 0, 10), 1.4); box(k.F, (50, 100, 48), at(-346, 0, 23), 1.4); k.save("Ring")
m, r = new(), new()
for i, z in enumerate((124, 152, 180, 208)):
    for e in BOTH:
        rod(m if i % 2 else r, 1.9, 556, at(e * 274, 0, z, 0, 0, 90), 16); rod(m if i % 2 else r, 1.9, 556, at(0, e * 274, z, 90), 16)
asset(m, "SM_RopesRed", CANVAS); asset(r, "SM_RopesWhite", CHALK)
m = new(); box(m, (580, 580, 1.4), at(0, 0, 87.4), .2); asset(m, "SM_RingCanvas", paint("RingCanvas", "#8fa3ad", .88, 0, .1, .04, (.1, .1, .1)))
k = Kit()
box(k.F, (9, 9, 226), at(-34, 0, 112), 1.4); box(k.F, (70, 70, 6), at(-10, 0, 1.4), 1.4); rod(k.F, 32, 4, at(8, 0, 204), 48); pipe(k.F, 3, (-34, 0, 200), (8, 0, 208)); ball(k.P, 11, at(8, 0, 184)); rod(k.P, 4, 14, at(8, 0, 195), 16); k.save("SpeedBag")

# ---------- arm wrestling and floor work ----------
k = Kit()
box(k.F, (60, 80, 6), at(0, 0, 1.4), 1); box(k.F, (9, 9, 150), at(22, 0, 74), 1.4); box(k.P, (40, 46, 7), at(-12, 0, 100), 2.4); pipe(k.F, 3.2, (18, 0, 70), (-12, 0, 96)); pipe(k.S, .4, (20, 0, 142), (-10, 0, 122), 8); k.grip((-10, -7, 122), (-10, 7, 122), 2.4)
for i in range(8):
    box(k.B, (11, 26, 4), at(33, 0, 8 + i * 4.4), .5)
k.save("GripTrainer")
m = new(); ball(m, 32, at(0, 0, 31)); asset(m, "SM_FitBall", paint("FitBall", "#7f97a0", .45), 80)
m = new()
for y in (0, 18):
    box(m, (23, 15, 9), at(0, y, 4), 1.4)
asset(m, "SM_YogaBlocks", ORANGE)

# ---------- the building itself: mirrors, lamps, plants, places to sit ----------
m = new(); box(m, (196, 1.6, 230), at(0, 0, 137), .3); asset(m, "SM_Mirror", MIRROR)
m = new(); box(m, (400, 16, 5), at(), .8); asset(m, "SM_Tube", GLOW)
m = new(); box(m, (408, 22, 6), at(0, 0, 5), .8); asset(m, "SM_TubeFrame", FRAME)
for y in (-190, 190):
    pass
m, r = new(), new()
turned(m, [(0.05, 0), (20, 0), (27, 6), (31, 46), (31, 50), (28, 50), (27, 44), (0.05, 44)], at(0, 0, -2.6)); asset(m, "SM_Pot", POT, 50)
for i in range(22):
    leaf, long, lean = new(), 62 + 34 * random.random(), 24 + 46 * random.random()
    PRIM.append_simple_extrude_polygon(leaf, options(), at(), [unreal.Vector2D(a, b) for a, b in ((0, -1.2), (long * .3, -7), (long * .62, -8), (long * .9, -3.6), (long, 0), (long * .9, 3.6), (long * .62, 8), (long * .3, 7), (0, 1.2))], .5, 0, True, MIDDLE)
    EDIT.append_mesh(r, leaf, unreal.MathLibrary.compose_transforms(at(pitch=lean), at(0, 0, 42 + 26 * random.random(), 0, i * 137.5)))
asset(r, "SM_Leaves", LEAF)
k = Kit(); box(k.B, (46, 150, 6), at(0, 0, 44), 2)
for y in (-56, 56):
    box(k.F, (36, 6, 42), at(0, y, 20), 1)
k.save("Seat")
m = new()
for i in range(6):
    box(m, (48, 39, 188), at(0, -100 + i * 40, 93), 1); box(m, (3, 2, 14), at(25, -88 + i * 40, 104), .4)
asset(m, "SM_Lockers", paint("Lockers", "#7f938f", .45))
k = Kit(); box(k.P, (70, 320, 104), at(0, 0, 50), 2); box(k.F, (86, 340, 6), at(0, 0, 105), 1.6); box(k.B, (4, 50, 32), at(-8, 40, 126, 12), 1.4); pipe(k.B, 2, (-6, 40, 108), (-8, 40, 118)); k.save("Desk")
