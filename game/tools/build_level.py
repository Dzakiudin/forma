"""Places the assets of build_gym.py in the level Maps/Gym and adds the light.

Run it with the project closed:
  UnrealEditor-Cmd.exe game/Forma.uproject -AllowCommandletRendering -run=pythonscript -script=game/tools/build_level.py
Centimetres; the lifter stands at the origin and faces +X.
"""
import math
import unreal

LIB = unreal.EditorAssetLibrary
if LIB.does_directory_exist("/Game/Maps"):
    LIB.delete_directory("/Game/Maps")


def mesh(name):
    found = unreal.load_asset(f"/Game/Gym/{name}.{name}")
    if not found:
        raise RuntimeError("run build_gym.py first; missing " + name)
    return found


DISC = {kg: mesh(f"SM_Plate_{int(kg * 100)}") for kg in (25, 20, 15, 10, 5)}
RADIUS, WX, SIDE, FAR, TOP = 22.5, -300.0, 700.0, 1700.0, 460.0
B, Y0, Z0, FY, FZ, SECOND = 34.0, -86.0, 50.0, 8, 5, 614.0          # block walls and fans, as in build_gym.py
fan_y, fan_z = Y0 - (FY + .5) * B, Z0 + (FZ + .5) * B

unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
ACTOR = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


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


for thing in ("Walls", "WallBand", "Ceiling", "Beams", "Floor"):
    put(thing)
for shift in (0, SECOND):
    put("BlockWall", 0, shift); put("FanFrame", WX - 5, fan_y + shift, fan_z)
    put("Fan", WX - 2, fan_y + shift, fan_z, tags=["Fan"]).static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)


# ---------- stations. The game reads the actors tagged Station and Board; nothing about places is repeated in its code. ----------
class Station:
    """Places things relative to one lifter, who stands at the station and faces its local +X."""

    def __init__(self, move, x, y, yaw):
        self.move, self.x, self.y, self.yaw = move, x, y, yaw
        a = ACTOR.spawn_actor_from_class(unreal.TargetPoint, unreal.Vector(x, y, 0), unreal.Rotator(0, 0, 0))
        a.set_actor_rotation(unreal.Rotator(pitch=0, yaw=yaw, roll=0), False)
        a.set_actor_label("Station " + move); a.set_folder_path("Stations"); a.tags = ["Station", move]

    def world(self, x, y):
        a = math.radians(self.yaw)
        return self.x + x * math.cos(a) - y * math.sin(a), self.y + x * math.sin(a) + y * math.cos(a)

    def put(self, thing, x=0, y=0, z=0, yaw=0, **more):
        wx, wy = self.world(x, y)
        return put(thing, wx, wy, z, yaw + self.yaw, **more)

    def rest(self, thing, *place, **more):
        """Shown only while nobody trains here; the game draws its own while someone does."""
        a = self.put(thing, *place, tags=["Rest", self.move], **more)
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
            self.put("Board", WX + 2, -2, 176, tags=["Board", self.move]); self.put("BoardFrame", WX + 2, -2, 176); self.put("ChalkSticks", WX + 2, -2, 176)
            return
        a, side = math.radians(look), math.radians(13.5)
        ex, ey = far * math.cos(a), far * math.sin(a)
        out = min(far + 205, (ex + back) / math.cos(a - side))      # stays in front of the wall
        x, y = ex - out * math.cos(a - side), ey - out * math.sin(a - side)
        turn = math.degrees(math.atan2(ey - y, ex - x))
        self.put("Board", x, y, 142, turn, tags=["Board", self.move]); self.put("BoardFrame", x, y, 142, turn, tags=["Solid"]); self.put("ChalkSticks", x, y, 142, turn); self.put("BoardLegs", x, y, 0, turn)


squat = Station("squat", 0, 0, 0)
squat.put("Deck"); squat.put("DeckFrame"); squat.put("Rack", -62, tags=["Solid"]); squat.put("RackHoles", -62); squat.put("PullBar", -62)
squat.bar(-52, 140, ((25, 5.6), (15, 4.0)))
squat.board(480, 41, wall=True)

press = Station("overhead_press", 0, -400, 0)
press.put("Deck"); press.put("DeckFrame"); press.put("Stands", -62, tags=["Solid"])
press.bar(-52, 131.9, ((10, 3.2), (5, 2.5)))
press.board(590, 41)

dead = Station("deadlift", 420, -480, 90)
dead.put("Deck"); dead.put("DeckFrame")
dead.bar(4, RADIUS, ((25, 5.6), (25, 5.6)))
dead.board(490, 41)

bench = Station("bench_press", 800, -480, 90)
bench.put("Pad"); bench.put("BenchRack", -62, tags=["Solid"])
bench.put("BenchPad", 18, scale=(1, 1, .917)); bench.put("BenchLegs", 18, scale=(1, 1, .917), tags=["Solid"])      # 44 cm high, as in the model
bench.bar(-52, 99.9, ((20, 4.8), (10, 3.2)))
bench.board(450, 50)

row = Station("row", 1160, -480, 90)
row.put("Deck"); row.put("DeckFrame")
row.bar(4, RADIUS, ((20, 4.8),))
row.board(470, 50)

dip = Station("dip", 1480, -480, 90)
dip.put("Pad"); dip.put("DipBars", tags=["Solid"])
dip.board(560, 48)

pull = Station("pull_up", 330, 460, -90)
pull.put("Pad"); pull.put("Rig"); pull.put("RigBars"); pull.put("RingStraps"); pull.put("Rings")
for y in (-189, -63, 63, 189):
    for x in (-26, -166):
        pull.put("BoardLegs", x, y, -400, tags=["Post"])      # below the floor; the game only reads where the posts are
pull.board(620, 41, back=205)

push = Station("push_up", 800, 480, -90)
push.put("FloorMat", scale=(1.1, 1.1, 1))
push.board(400, 58)


# ---------- equipment for later branches. "Later" names it for the player, who is told that it does not work yet. ----------
def later(name, things, x, y, yaw=0):
    for n, thing in enumerate(things):
        put(thing, x, y, 0, yaw, tags=["Solid", "Later", name] if n == 0 else ())


later("Treadmill", ("Treadmill", "TreadmillBelt"), 1590, 175, 0)
later("Air bike", ("AirBike", "AirBikeSteel"), 1610, 290, 0)
later("Rowing machine", ("Rower", "RowerSteel"), 1560, 400, 0)
later("Ski machine", ("SkiMachine", "SkiSteel"), 1625, 520, 0)
put("Turf", 1010, 130); put("TurfLines", 1010, 130)
later("Sled", ("Sled",), 1310, 130, 180)
put(DISC[20], 1302, 130, 13); put(DISC[20], 1302, 130, 18)
later("Sandbags", ("Sandbags",), 625, -640, 90)
later("Wall balls", ("WallBalls",), 1010, -660, 90)
later("Jump box", ("BoxJump",), 625, -560, 90)
later("Heavy bag", ("HeavyBag", "BagChain"), 1210, 520)
later("Heavy bag", ("HeavyBag", "BagChain"), 1370, 520)
later("Arm-wrestling table", ("ArmTableTop", "ArmTableFrame"), 300, 60, 20)
later("Cable machine", ("Cables", "CablesSteel"), 1010, 655, -90)
for x in (600, 685):
    put("YogaMat", x, 500, 0, 90, tags=["Later", "Yoga mats"])
put("RolledMats", 650, 672, 0, 0)
for x in (-190, 0):
    for n, thing in enumerate(("BellRack", "Bells", "BellGrips")):
        put(thing, x, SIDE - 32, 0, -90, tags=["Solid", "Later", "Dumbbells"] if n == 0 else ())

# Loose things
for tx, ty in ((-215, 118), (205, -655), (960, -655)):
    put("PlateTree", tx, ty, tags=["Solid"])
    for z, kg, y in ((32, 25, 1), (32, 20, -1), (78, 10, 1), (78, 15, -1)):
        for step in (14, 20):
            put(DISC[kg], tx, ty + y * step, z, roll=90)
for kg, y, lean in ((20, -150, 12), (20, -158, 14), (25, -205, 11), (10, -262, 13)):
    put(DISC[kg], WX + 13, y, RADIUS * .98 - 1.6, 0, 90 - lean)
put("Bucket", -118, -112, 0); put("Powder", -118, -112, 0)
for x, y, yaw in ((-150, -178, 20), (-182, -205, 70), (-250, 330, 0), (-250, 370, 40), (-250, 410, 10)):
    put("Kettlebell", x, y, -1.6, yaw)
for y in (-190, -245, 620):
    put("Chair", 1660, y, 0, 180, tags=["Solid"])
put("Door", FAR - 3, -60, 0, 0)
# Every light casts shadows. Lights without shadows use another path in Unreal 5.9, where the graphics driver stopped three times at the first picture.
LAMPS = [(40, -150), (40, 200), (420, -330), (800, -330), (1160, -330), (1480, -330), (330, 330), (800, 330), (1290, 380), (1590, 330)]
for x, y in LAMPS:
    put("Lamp", x, y, 352); put("Bulb", x, y, 352)


def sign(text, x, y, z, yaw, size=38):
    a = ACTOR.spawn_actor_from_class(unreal.TextRenderActor, unreal.Vector(x, y, z), unreal.Rotator(pitch=0, yaw=yaw, roll=0))
    a.set_actor_label("Sign " + text); a.set_folder_path("Gym")
    c = a.text_render
    c.set_text(text); c.set_world_size(size); c.set_text_render_color(unreal.Color(r=52, g=60, b=64))
    c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)


sign("FORMA", WX + 1.5, 17, 296, 0, 60)
sign("Barbell", 790, -SIDE + 1.5, 300, 90, 52); sign("Bodyweight", 420, SIDE - 1.5, 300, -90, 52); sign("Boxing", 1290, SIDE - 1.5, 300, -90, 52); sign("Conditioning", FAR - 1.5, 360, 300, 180, 52)


def light(kind, x, y, z, pitch=0, yaw=0, name="", **values):
    a = ACTOR.spawn_actor_from_class(kind, unreal.Vector(x, y, z), unreal.Rotator(pitch=pitch, yaw=yaw, roll=0))
    a.set_actor_label(name); a.set_folder_path("Light")
    c = a.get_component_by_class(unreal.LightComponentBase)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    for key, value in values.items():
        c.set_editor_property(key, value)
    return a, c


light(unreal.DirectionalLight, 0, 0, 600, -36, 14, "Sun", intensity=11.0, light_color=unreal.Color(r=255, g=214, b=168), atmosphere_sun_light=True, volumetric_scattering_intensity=1.6, light_source_angle=.6)
light(unreal.SkyLight, 0, 0, 500, name="Sky", real_time_capture=True, intensity=1.0)
ACTOR.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0)).set_folder_path("Light")
UNIT = unreal.LightUnits.CANDELAS
for n, (x, y) in enumerate(LAMPS):
    light(unreal.SpotLight, x, y, 362, -90, 0, f"Lamp{n}", intensity_units=UNIT, intensity=52.0, light_color=unreal.Color(r=255, g=226, b=196), outer_cone_angle=66.0, inner_cone_angle=30.0, attenuation_radius=900.0, source_radius=8.0, volumetric_scattering_intensity=.4)
# Daylight that comes down through the roof lights and spreads in the hall.
for n, x in enumerate((375, 825, 1275)):
    light(unreal.RectLight, x, 0, 440, -90, 0, f"Roof{n}", intensity_units=UNIT, intensity=72.0, light_color=unreal.Color(r=236, g=243, b=255), source_width=850.0, source_height=90.0, attenuation_radius=1500.0, volumetric_scattering_intensity=0.0)
# These two follow the player from station to station.
key, _ = light(unreal.RectLight, 330, 330, 250, -26, -136, "Key", intensity_units=UNIT, intensity=26.0, light_color=unreal.Color(r=255, g=240, b=224), source_width=160.0, source_height=110.0, attenuation_radius=1100.0, volumetric_scattering_intensity=0.0)
rim, _ = light(unreal.RectLight, -205, 190, 230, -24, -42, "Rim", intensity_units=UNIT, intensity=22.0, light_color=unreal.Color(r=190, g=214, b=255), source_width=70.0, source_height=150.0, attenuation_radius=800.0, volumetric_scattering_intensity=0.0)
key.tags = rim.tags = ["Follow"]
fog = ACTOR.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0))
f = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
for key, value in (("fog_density", .012), ("fog_height_falloff", .05), ("enable_volumetric_fog", True), ("volumetric_fog_scattering_distribution", .55), ("volumetric_fog_extinction_scale", 2.2), ("volumetric_fog_distance", 1600.0), ("start_distance", 0.0)):
    f.set_editor_property(key, value)
post = ACTOR.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0))
post.set_editor_property("unbound", True)
s = post.get_editor_property("settings")
for key, value in (("auto_exposure_method", unreal.AutoExposureMethod.AEM_MANUAL), ("auto_exposure_apply_physical_camera_exposure", False), ("auto_exposure_bias", 0.6), ("bloom_intensity", .5), ("ambient_occlusion_intensity", .5),
                   ("film_slope", .86), ("film_toe", .52), ("local_exposure_highlight_contrast_scale", .8), ("local_exposure_shadow_contrast_scale", .8), ("motion_blur_amount", 0.0), ("lumen_final_gather_quality", 1.0)):
    s.set_editor_property("override_" + key, True)
    s.set_editor_property(key, value)
post.set_editor_property("settings", s)
start = ACTOR.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(1500, -60, 100))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if not unreal.EditorLoadingAndSavingUtils.save_map(world, "/Game/Maps/Gym"):
    raise RuntimeError("the level was not saved")
unreal.log("FORMA_LEVEL_DONE")
