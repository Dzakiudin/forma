"""Places the assets of build_gym.py in the level Maps/Gym and adds the light.

Run it with the project closed:
  UnrealEditor-Cmd.exe game/Forma.uproject -AllowCommandletRendering -run=pythonscript -script=game/tools/build_level.py
Centimetres; the lifter stands at the origin and faces +X.
"""
import json
import math
import os
import sys
import unreal

sys.path.insert(0, os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "tools"))
from plan import *

LIB = unreal.EditorAssetLibrary
if LIB.does_directory_exist("/Game/Maps"):
    LIB.delete_directory("/Game/Maps")


def mesh(name):
    found = unreal.load_asset(f"/Game/Gym/{name}.{name}") if LIB.does_asset_exist(f"/Game/Gym/{name}") else unreal.load_asset(f"/Game/Art/{name}.{name}")
    if not found:
        raise RuntimeError("run build_gym.py first; missing " + name)
    return found


DISC = {kg: mesh(f"SM_Plate_{int(kg * 100)}") for kg in (25, 20, 15, 10, 5)}
RADIUS, WX = 22.5, X0
fan_y, fan_z = BLOCK_Y - (FAN_COL + .5) * BLOCK, BLOCK_Z + (FAN_ROW + .5) * BLOCK

unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
ACTOR = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def has(name):
    return LIB.does_asset_exist(f"/Game/Gym/SM_{name}")


def kit(name, x=0, y=0, z=0, yaw=0, tags=(), **more):
    """A machine from build_machines.py: up to four meshes in the same place."""
    for n, part in enumerate(p for p in "FPSB" if has(f"{name}_{p}")):
        put(f"{name}_{part}", x, y, z, yaw, tags=tags if n == 0 else (), **more)


def put(thing, x=0, y=0, z=0, yaw=0, pitch=0, roll=0, name=None, tags=(), scale=None):
    thing = mesh("SM_" + thing) if isinstance(thing, str) else thing
    a = ACTOR.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, z), unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll))
    a.static_mesh_component.set_static_mesh(thing)
    a.set_actor_label(name or thing.get_name()[3:])
    a.set_folder_path("Gym")
    a.tags = list(tags)
    if scale:
        a.set_actor_scale3d(unreal.Vector(*scale))
    return a


put("Floor", tags=["Room"])
for thing in ("Walls", "WindowBars", "Ceiling", "RoofBars"):
    put(thing)
for i in range(10):
    put("Truss", 0 + 600 * i, 0)
for shift in WINDOWS:
    put("BlockWall", 0, shift); put("FanFrame", WX - 5, fan_y + shift, fan_z)
    put("Fan", WX - 2, fan_y + shift, fan_z, tags=["Fan"]).static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)


def ground(thing, x0, x1, y0, y1):
    """Covers a rectangle with 2 x 2 m tiles, all drawn together."""
    a = ACTOR.spawn_actor_from_class(unreal.Actor, unreal.Vector(0, 0, 0))
    a.set_actor_label(f"{thing} {x0} {y0}"); a.set_folder_path("Gym")
    store = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
    root = store.k2_gather_subobject_data_for_instance(a)[0]
    made, why = store.add_new_subobject(unreal.AddNewSubobjectParams(parent_handle=root, new_class=unreal.InstancedStaticMeshComponent))
    c = unreal.SubobjectDataBlueprintFunctionLibrary.get_object(unreal.SubobjectDataBlueprintFunctionLibrary.get_data(made))
    c.set_static_mesh(mesh("SM_" + thing))
    for x in range(x0 + 100, x1, 200):
        for y in range(y0 + 100, y1, 200):
            c.add_instance(unreal.Transform(location=(x, y, 0), rotation=unreal.Rotator(0, 0, 0), scale=(1, 1, 1)))


ground("Tile", -300, 700, -2200, 1600)        # platforms
ground("Tile", 700, 5700, -2200, -1400)       # barbell row
ground("Tile", 700, 3300, -1400, -200)        # machines
ground("Tile", 700, 2700, 400, 1600)          # conditioning
ground("Tile", 2900, 4100, 200, 1600)         # bodyweight
ground("Tile", 3500, 5500, -1400, -200)       # fighting
ground("Planks", 4300, 5700, 400, 1600)       # yoga
put("Track", 2700, 1920); put("TrackLines", 2700, 1920)


# ---------- stations. The game reads the actors tagged Station and Board; nothing about places is repeated in its code. ----------
class Station:
    """Places things relative to one lifter, who stands at the station and faces its local +X."""

    count = 0

    def __init__(self, move, x, y, yaw):
        Station.count += 1
        self.id = f"S{Station.count}"
        self.move, self.x, self.y, self.yaw = move, x, y, yaw
        a = ACTOR.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(x, y, 0), unreal.Rotator(0, 0, 0))
        a.set_actor_rotation(unreal.Rotator(pitch=0, yaw=yaw, roll=0), False)
        a.set_actor_label(f"Station {move} {self.id}"); a.set_folder_path("Stations"); a.tags = ["Station", self.id, move]

    def world(self, x, y):
        a = math.radians(self.yaw)
        return self.x + x * math.cos(a) - y * math.sin(a), self.y + x * math.sin(a) + y * math.cos(a)

    def put(self, thing, x=0, y=0, z=0, yaw=0, **more):
        wx, wy = self.world(x, y)
        return put(thing, wx, wy, z, yaw + self.yaw, **more)

    def rest(self, thing, *place, **more):
        """Shown only while nobody trains here; the game draws its own while someone does."""
        a = self.put(thing, *place, tags=["Rest", self.id], **more)
        a.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
        return a

    def bar(self, x, z, plates):
        self.rest("Bar", x, 0, z)
        out = 67.4
        for kg, thick in plates:
            for side in (-1, 1):
                self.rest(DISC[kg], x, side * (out + thick / 2), z, roll=90)
            out += thick + .15

    def board(self, far, look, wall=False, back=165):
        """A chalkboard in the left part of this station's camera picture, turned to the camera."""
        if wall:
            self.put("Board", WX + 2, -2, 176, tags=["Board", self.id, self.move]); self.put("BoardFrame", WX + 2, -2, 176); self.put("ChalkSticks", WX + 2, -2, 176)
            return
        a, side = math.radians(look), math.radians(13.5)
        ex, ey = far * math.cos(a), far * math.sin(a)
        out = min(far + 205, (ex + back) / math.cos(a - side))      # stays in front of the wall
        x, y = ex - out * math.cos(a - side), ey - out * math.sin(a - side)
        turn = math.degrees(math.atan2(ey - y, ex - x))
        self.put("Board", x, y, 142, turn, tags=["Board", self.id, self.move, "Easel"]); self.put("BoardFrame", x, y, 142, turn, tags=["Solid", self.id, "Easel"])
        self.put("ChalkSticks", x, y, 142, turn, tags=["", self.id, "Easel"]); self.put("BoardLegs", x, y, 0, turn, tags=["", self.id, "Easel"])


for shift in WINDOWS[:-1]:
    s_ = Station("squat", 0, shift, 0)
    s_.put("Deck"); s_.put("DeckFrame"); s_.put("Rack", -62, tags=["Solid"]); s_.put("RackHoles", -62); s_.put("PullBar", -62)
    s_.bar(-52, 140, ((25, 5.6), (15, 4.0)))
    s_.board(480, 41, wall=True)

ROW, GAP = -1960.0, 390.0       # the barbell row along the south wall
place = iter(600 + GAP * i for i in range(13))
for i in range(4):
    s_ = Station("deadlift", next(place), ROW, 90)
    s_.put("Deck"); s_.put("DeckFrame"); s_.bar(4, RADIUS, ((25, 5.6), (25, 5.6))); s_.board(490, 41)
for i in range(3):
    s_ = Station("row", next(place), ROW, 90)
    s_.put("Deck"); s_.put("DeckFrame"); s_.bar(4, RADIUS, ((20, 4.8),)); s_.board(470, 50)
for i in range(4):
    s_ = Station("bench_press", next(place), ROW, 90)
    s_.put("Pad"); s_.put("BenchRack", -62, tags=["Solid"])
    s_.put("BenchPad", 18, scale=(1, 1, .917)); s_.put("BenchLegs", 18, scale=(1, 1, .917), tags=["Solid"])      # 44 cm high, as in the model
    s_.bar(-52, 99.9, ((20, 4.8), (10, 3.2))); s_.board(450, 50)
for i in range(2):
    s_ = Station("overhead_press", next(place), ROW, 90)
    s_.put("Deck"); s_.put("DeckFrame"); s_.put("Stands", -62, tags=["Solid"])
    s_.bar(-52, 131.9, ((10, 3.2), (5, 2.5))); s_.board(590, 41)

for x in (3110, 3500, 3890):
    s_ = Station("pull_up", x, 1330, -90)
    for thing in ("Pad", "Rig", "RigBars", "RingStraps", "Rings"):
        s_.put(thing)
    for y in (-189, -63, 63, 189):
        for back in (-26, -166):
            s_.put("BoardLegs", back, y, -400, tags=["Post"])      # below the floor; the game only reads where the posts are
    s_.board(620, 41, back=205)
for x in (3060, 3390, 3720):
    s_ = Station("dip", x, 760, -90)
    s_.put("Pad"); s_.put("DipBars", tags=["Solid"]); s_.board(560, 48)
for x in (3000, 3330, 3660, 3990):
    s_ = Station("push_up", x, 330, -90)
    s_.put("FloorMat", scale=(1.1, 1.1, 1)); s_.board(400, 58)


# ---------- equipment for later branches ----------
# The game names it, says which muscles it trains, and says that it does not work yet. The muscles are common textbook
# anatomy for the exercise (docs/07-MOVEMENTS.md), not a result of the model.
def later(name, trains, x, y, yaw=0, parts=None, machine=None):
    tags = ["Solid", "Later", name + ("|" + trains if trains else "")]
    if machine:
        kit(machine, x, y, 0, yaw, tags=tags)
    for n, thing in enumerate(parts or ()):
        put(thing, x, y, 0, yaw, tags=tags if n == 0 else ())


def machine_row(y, yaw, machines, x=850.0, gap=225.0):
    """Every machine twice, next to each other, so nobody has to wait."""
    for name, trains, build in machines:
        for twin in range(2):
            if isinstance(build, str):
                later(name, trains, x, y, yaw, machine=build)
            else:
                later(name, trains, x, y, yaw, parts=build)
            x += gap


machine_row(-1240, 90, (("Incline bench press", "upper chest, front shoulder, triceps", "Incline"), ("Decline bench press", "lower chest, triceps", "Decline"),
                        ("Adjustable bench", "chest, shoulder or arms, by its angle", "Adjustable"), ("Chest press machine", "chest, front shoulder, triceps", "ChestPress"), ("Chest fly machine", "chest", "PecDeck")))
machine_row(-930, 90, (("Lat pulldown", "lats, biceps", "Pulldown"), ("Seated cable row", "middle back, lats, biceps", "SeatedRow"), ("Back extension", "lower back, glutes, hamstrings", "BackExtension"),
                       ("Shoulder press machine", "front and side shoulder, triceps", "ShoulderPress"), ("Cable machine", "almost any muscle, by its height", ("Cables", "CablesSteel"))))
machine_row(-620, 90, (("Preacher curl bench", "biceps", "Preacher"), ("Curl machine", "biceps, forearm", "CurlMachine"), ("Seated dip machine", "triceps, lower chest", "DipMachine"),
                       ("Leg extension", "front of the thigh", "LegExtension"), ("Leg curl", "back of the thigh", "LegCurl")))
machine_row(-300, 90, (("Leg press", "front of the thigh, glutes", "LegPress"), ("Hack squat", "front of the thigh, glutes", "HackSquat"), ("Calf raise machine", "calves", "CalfRaise"),
                       ("Hip thrust bench", "glutes, back of the thigh", "HipThrust"), ("Smith machine", "by the exercise", "Smith")), gap=245.0)
later("Hip machine", "inner and outer hip", 3190, -620, 180, machine="HipMachine"); later("Hip machine", "inner and outer hip", 3190, -930, 180, machine="HipMachine")

# Running and conditioning
RUN, WHOLE = "heart and lungs, legs", "heart and lungs, whole body"
for i in range(8):
    later("Treadmill", RUN, 780 + 125 * i, 1490, 90, parts=("Treadmill", "TreadmillBelt"))
for i in range(4):
    later("Cross trainer", WHOLE, 1810 + 105 * i, 1490, 90, machine="Elliptical")
for i in range(3):
    later("Stair climber", RUN + ", glutes", 2270 + 130 * i, 1490, 90, machine="StairClimber")
for y in (700, 890):
    put("Turf", 1950, y); put("TurfLines", 1950, y)
    later("Sled", "legs, glutes, heart and lungs", 1390, y, 0, parts=("Sled",))
    put(DISC[20], 1398, y, 13); put(DISC[20], 1398, y, 18)
for i in range(4):
    later("Ski machine", "lats, triceps, belly, heart and lungs", 760, 480 + 120 * i, 0, parts=("SkiMachine", "SkiSteel"))
    later("Rowing machine", "legs, back, heart and lungs", 1010, 480 + 120 * i, 180, parts=("Rower", "RowerSteel"))
    later("Air bike", WHOLE, 1330 + 130 * i, 1130, -90, parts=("AirBike", "AirBikeSteel"))
for i in range(3):
    later("Jump box", "legs, glutes, calves", 1420 + 150 * i, 480, 0, parts=("BoxJump",))
for x in (1920, 2080):
    later("Farmer's carry handles", "grip, upper back, trunk", x, 480, 90, machine="FarmerHandles")
later("Sandbags", "legs, trunk", 2260, 480, 0, parts=("Sandbags",))
for y in (620, 780, 940):
    later("Wall ball target", "legs, shoulders, heart and lungs", 2690, y, 180, machine="WallTarget")
later("Wall balls", "legs, shoulders, heart and lungs", 2480, 480, 0, parts=("WallBalls",))

# Models by other people, with credits in game/art/CREDITS.md
for i in range(6):
    later("Spin bike", RUN, 1860 + 92 * i, 1130, 0, parts=("SpinBike",))
later("Multi-gym", "by the exercise", 3150, -1240, 90, parts=("MultiGym",)); later("Multi-gym", "by the exercise", 3400, -1240, 90, parts=("MultiGym",))
RIG = 2545, 60
put("TrainingRig", *RIG, tags=["Later", "Training rig|by the exercise"])
ART = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "art")
for x, y in json.load(open(os.path.join(ART, "TrainingRig_posts.json"))):
    a = ACTOR.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(RIG[0] + x, RIG[1] + y, 0))
    a.set_folder_path("Posts"); a.tags = ["Post"]

# Bodyweight extras
for x in (4070, 4170):
    put("StallBars", x, 1560, 0, -90, tags=["Solid", "Later", "Wall bars|trunk, shoulder, flexibility"])
for x in (4010, 4110):
    put("ClimbRope", x, 1000, 0, 0, tags=["Later", "Climbing rope|grip, lats, biceps"])
for y in (560, 700):
    later("Parallettes", "trunk, triceps, shoulder", 4080, y, 0, machine="Parallettes")

# Boxing
kit("Ring", 4900, -820); put("RopesRed", 4900, -820); put("RopesWhite", 4900, -820)
put("RingCanvas", 4900, -820, tags=["Solid", "Later", "Boxing ring|heart and lungs, footwork"])
for x in (3620, 3880, 4140, 4400):
    for y in (-1240, -960):
        later("Heavy bag", "shoulders, trunk, hips, heart and lungs", x, y, 0, parts=("HeavyBag", "BagChain"))
for x in (3620, 3780):
    later("Speed bag", "shoulders, rhythm", x, -700, 180, machine="SpeedBag")
# Arm wrestling
for x in (3640, 3920, 4200):
    later("Arm-wrestling table", "forearm, biceps, inner shoulder rotators", x, -380, 0, parts=("ArmTableTop", "ArmTableFrame"))
for x in (4060, 4240):
    later("Grip and wrist trainer", "forearm, grip", x, -660, 90, machine="GripTrainer")

# Yoga
for x in (4620, 4860, 5100, 5340):
    for y in (560, 860, 1160):
        put("YogaMat", x, y, 0, 90, tags=["Later", "Yoga mat|balance, flexibility, trunk"]); put("YogaBlocks", x - 55, y + 70)
for x, y in ((4420, 1450), (4500, 1500), (4590, 1450)):
    put("FitBall", x, y, 0, tags=["Solid"])
put("RolledMats", 5500, 1560)

# Free weights: dumbbells face the machine rows
for i in range(6):
    later("Dumbbells", "any muscle, one side at a time", 860 + 225 * i, 40, 90, parts=("BellRack", "Bells", "BellGrips"))
for i in range(4):
    later("Adjustable bench", "chest, shoulder or arms, by its angle", 1000 + 330 * i, 200, 0, machine="Adjustable")

# Mirrors, places to sit, plants
for x in range(700, 5600, 200):
    put("Mirror", x, -SIDE + 1.6, 0, 0)
for y in range(500, 1600, 200):
    put("Mirror", X1 - 1.6, y, 0, 90)
kit("Desk", 5330, -330, 0, 0, tags=["Solid"])
for y in (160, 330):
    kit("Seat", 5560, y, 0, 0, tags=["Solid"])
for y in (-560, -800, -1040):
    put("Lockers", 5674, y, 0, 180, tags=["Solid"])
for x, y in ((5640, -230), (5640, 420), (4250, 300), (2810, 1540), (2810, 370), (3400, -260), (690, 60), (3560, -160), (5640, 1640), (-240, 1640), (-240, -2130), (5640, -2130)):
    put("Pot", x, y, tags=["Solid"]); put("Leaves", x, y, 0, (x + y) % 360)

# Loose things
for tx, ty in [(-215, 118 + shift) for shift in WINDOWS[:-1]] + [(795 + 780 * i, -2090) for i in range(6)]:
    put("PlateTree", tx, ty, tags=["Solid"])
    for z, kg, y in ((32, 25, 1), (32, 20, -1), (78, 10, 1), (78, 15, -1)):
        for step in (14, 20):
            put(DISC[kg], tx, ty + y * step, z, roll=90)
for shift in WINDOWS[:-1]:
    put("Bucket", -118, -112 + shift, 0); put("Powder", -118, -112 + shift, 0)
for i in range(10):
    put("Kettlebell", 2070 + 34 * (i % 5), -60 + 40 * (i // 5), -1.6, 37 * i)
put("Door", X1 - 3, 0, 0, 0)


# ---------- light. Daylight does most of the work: sun and sky through the roof lights and the window band. ----------
# Every light casts shadows. Lights without shadows use another path in Unreal 5.9, where the graphics driver stopped three times at the first picture.
TUBES = [(x, y) for x in range(-550, 5000, 900) for y in (-1750, -1000, -350, 420, 1050, 1650)]
for x, y in TUBES:
    put("Tube", x + 550, y, 600); put("TubeFrame", x + 550, y, 600)


def sign(text, x, y, z, yaw, size=38):
    a = ACTOR.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z), unreal.Rotator(pitch=0, yaw=yaw, roll=0))
    a.set_actor_label("Sign " + text); a.set_folder_path("Gym")
    c = a.text_render
    c.set_text(text); c.set_world_size(size); c.set_text_render_color(unreal.Color(r=52, g=60, b=64))
    c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)


# Areas. The number keys take a walking player there; the arrow of the point is where they look.
def zone(number, name, x, y, yaw):
    a = ACTOR.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(x, y, 0), unreal.Rotator(0, 0, 0))
    a.set_actor_rotation(unreal.Rotator(pitch=0, yaw=yaw, roll=0), False)
    a.set_actor_label("Zone " + name); a.set_folder_path("Zones"); a.tags = ["Zone", f"{number} {name}"]


zone(1, "Powerlifting", 650, -300, 180); zone(2, "Barbell and bench", 2700, -1480, -90); zone(3, "Machines", 640, -60, -40)
zone(4, "Running", 560, 1330, 20); zone(5, "Fitness racing", 2560, 330, 155); zone(6, "Bodyweight", 3500, 60, 90)
zone(7, "Boxing", 3480, -560, -32); zone(8, "Arm wrestling", 3920, -90, -90); zone(9, "Yoga", 4400, 380, 32)
sign("FORMA", WX + 1.5, 17, 420, 0, 60); sign("Powerlifting", WX + 1.5, -1000, 420, 0, 44)
sign("Barbell and bench", 2700, -SIDE + 1.5, 330, 90, 70); sign("Running", 1700, SIDE - 1.5, 300, -90, 70); sign("Bodyweight", 3500, SIDE - 1.5, 300, -90, 70); sign("Yoga", X1 - 1.5, 1000, 330, 180, 70); sign("Boxing", X1 - 1.5, -800, 330, 180, 70)


def light(kind, x, y, z, pitch=0, yaw=0, name="", **values):
    a = ACTOR.spawn_actor_from_class(kind, unreal.Vector(x, y, z), unreal.Rotator(pitch=pitch, yaw=yaw, roll=0))
    a.set_actor_label(name); a.set_folder_path("Light")
    c = a.get_component_by_class(unreal.LightComponentBase)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    for key, value in values.items():
        c.set_editor_property(key, value)
    return a, c


light(unreal.DirectionalLight, 2700, 0, 900, -52, 62, "Sun", intensity=9.0, light_color=unreal.Color(r=255, g=236, b=212), atmosphere_sun_light=True, volumetric_scattering_intensity=1.6, light_source_angle=.6)
light(unreal.SkyLight, 0, 0, 500, name="Sky", real_time_capture=True, intensity=1.0)
ACTOR.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_folder_path("Light")
UNIT = unreal.LightUnits.CANDELAS
for n, (x, y) in enumerate(TUBES):
    light(unreal.RectLight, x + 550, y, 596, -90, 0, f"Tube{n}", intensity_units=UNIT, intensity=46.0, light_color=unreal.Color(r=255, g=246, b=236), source_width=16.0, source_height=400.0, attenuation_radius=1100.0, volumetric_scattering_intensity=0.0)
# These two follow the player from station to station.
key, _ = light(unreal.RectLight, 330, 330, 250, -26, -136, "Key", intensity_units=UNIT, intensity=26.0, light_color=unreal.Color(r=255, g=240, b=224), source_width=160.0, source_height=110.0, attenuation_radius=1100.0, volumetric_scattering_intensity=0.0)
rim, _ = light(unreal.RectLight, -205, 190, 230, -24, -42, "Rim", intensity_units=UNIT, intensity=22.0, light_color=unreal.Color(r=190, g=214, b=255), source_width=70.0, source_height=150.0, attenuation_radius=800.0, volumetric_scattering_intensity=0.0)
key.tags = rim.tags = ["Follow"]
fog = ACTOR.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
f = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
for key, value in (("fog_density", .004), ("fog_height_falloff", .05), ("enable_volumetric_fog", True), ("volumetric_fog_scattering_distribution", .55), ("volumetric_fog_extinction_scale", 2.2), ("volumetric_fog_distance", 5000.0), ("start_distance", 0.0)):
    f.set_editor_property(key, value)
post = ACTOR.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
post.set_editor_property("unbound", True)
s = post.get_editor_property("settings")
for key, value in (("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL), ("auto_exposure_apply_physical_camera_exposure", False), ("auto_exposure_bias", 0.85), ("bloom_intensity", .5), ("ambient_occlusion_intensity", .5),
                   ("film_slope", .86), ("film_toe", .52), ("local_exposure_highlight_contrast_scale", .8), ("local_exposure_shadow_contrast_scale", .8), ("motion_blur_amount", 0.0), ("lumen_final_gather_quality", 1.0), ("lumen_ray_lighting_mode", unreal.LumenRayLightingModeOverride.HIT_LIGHTING_FOR_REFLECTIONS)):
    s.set_editor_property("override_" + key, True)
    s.set_editor_property(key, value)
post.set_editor_property("settings", s)
start = ACTOR.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(5560, 0, 100))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if not unreal.EditorLoadingAndSavingUtils.save_map(world, "/Game/Maps/Gym"):
    raise RuntimeError("the level was not saved")
unreal.log("FORMA_LEVEL_DONE")
