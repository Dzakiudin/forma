"""Places the assets of build_gym.py in the level Maps/Gym and adds the light.

Run it with the project closed:
  UnrealEditor-Cmd.exe game/Forma.uproject -AllowCommandletRendering -run=pythonscript -script=game/tools/build_level.py
Centimetres; the lifter stands at the origin and faces +X.
"""
import unreal

LIB = unreal.EditorAssetLibrary
if LIB.does_directory_exist("/Game/Maps"):
    LIB.delete_directory("/Game/Maps")


def mesh(name):
    found = unreal.load_asset(f"/Game/Gym/{name}.{name}")
    if not found:
        raise RuntimeError("run build_gym.py first; missing " + name)
    return found


rack = mesh("SM_Rack")
holes = mesh("SM_RackHoles")
blocks = mesh("SM_BlockWall")
fan_frame = mesh("SM_FanFrame")
fan = mesh("SM_Fan")
walls = mesh("SM_Walls")
ceiling = mesh("SM_Ceiling")
beams = mesh("SM_Beams")
floor = mesh("SM_Floor")
deck = mesh("SM_Deck")
frame = mesh("SM_DeckFrame")
board = mesh("SM_Board")
board_frame = mesh("SM_BoardFrame")
sticks = mesh("SM_ChalkSticks")
bench_pad = mesh("SM_BenchPad")
bench_leg = mesh("SM_BenchLegs")
bells_rack = mesh("SM_BellRack")
bell_grip = mesh("SM_BellGrips")
tree = mesh("SM_PlateTree")
bucket = mesh("SM_Bucket")
powder = mesh("SM_Powder")
bell = mesh("SM_Kettlebell")
lamp = mesh("SM_Lamp")
bulb = mesh("SM_Bulb")
bells = mesh("SM_Bells")
DISC = {kg: mesh(f"SM_Plate_{int(kg * 100)}") for kg in (25, 20, 15, 10)}
RADIUS, WX, SIDE = 22.5, -300.0, 520.0
B, Y0, Z0, FY, FZ = 34.0, -86.0, 50.0, 8, 5          # block wall and fan, as in build_gym.py
fan_y, fan_z = Y0 - (FY + .5) * B, Z0 + (FZ + .5) * B

unreal.EditorLoadingAndSavingUtils.new_blank_map(False)
ACTOR = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def put(thing, x=0, y=0, z=0, yaw=0, pitch=0, roll=0, name=None):
    a = ACTOR.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, z), unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll))
    a.static_mesh_component.set_static_mesh(thing)
    a.set_actor_label(name or thing.get_name()[3:])
    a.set_folder_path("Gym")
    return a


for thing in (blocks, walls, ceiling, beams, floor, deck, frame):
    put(thing)
put(fan_frame, WX - 5, fan_y, fan_z)
turning = put(fan, WX - 2, fan_y, fan_z, name="Fan")
turning.static_mesh_component.set_mobility(unreal.ComponentMobility.MOVABLE)
turning.tags = ["Fan"]
put(rack, -62); put(holes, -62); put(mesh("SM_PullBar"), -62)
put(mesh("SM_DipBars"), 150, -330, 0, 160)
for thing in (board, board_frame, sticks):
    put(thing, WX + 2, -2, 176)
put(bench_pad, -60, -330, 0, 72); put(bench_leg, -60, -330, 0, 72)
for thing in (bells_rack, bells, bell_grip):
    put(thing, -40, -SIDE + 32, 0, 90)
put(tree, -215, 118)
for z, kg, y in ((32, 25, 1), (32, 20, -1), (78, 10, 1), (78, 15, -1)):
    side = 118 + y * 14
    put(DISC[kg], -215, side, z, roll=90)
    put(DISC[kg], -215, side + y * 6, z, roll=90)
for kg, y, lean in ((20, -150, 12), (20, -158, 14), (25, -205, 11), (10, -262, 13)):
    put(DISC[kg], WX + 13, y, RADIUS * .98, 0, 90 - lean)
put(bucket, -118, -112, 0); put(powder, -118, -112, 0)
put(bell, -150, -178, -1.6, 20); put(bell, -182, -205, -1.6, 70)
for x, y in ((40, -150), (40, 160), (360, 0)):
    put(lamp, x, y, 312); put(bulb, x, y, 312)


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
for n, (x, y) in enumerate(((40, -150), (40, 160), (360, 0))):
    light(unreal.SpotLight, x, y, 322, -90, 0, f"Lamp{n}", intensity_units=UNIT, intensity=42.0, light_color=unreal.Color(r=255, g=205, b=150), outer_cone_angle=66.0, inner_cone_angle=30.0, attenuation_radius=900.0, source_radius=8.0, volumetric_scattering_intensity=.4)
light(unreal.RectLight, 330, 330, 250, -26, -136, "Key", intensity_units=UNIT, intensity=26.0, light_color=unreal.Color(r=255, g=240, b=224), source_width=160.0, source_height=110.0, attenuation_radius=1100.0, volumetric_scattering_intensity=0.0)
light(unreal.RectLight, -210, 190, 230, -24, -42, "Rim", intensity_units=UNIT, intensity=22.0, light_color=unreal.Color(r=190, g=214, b=255), source_width=70.0, source_height=150.0, attenuation_radius=800.0, volumetric_scattering_intensity=0.0)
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
start = ACTOR.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100))
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
if not unreal.EditorLoadingAndSavingUtils.save_map(world, "/Game/Maps/Gym"):
    raise RuntimeError("the level was not saved")
unreal.log("FORMA_LEVEL_DONE")
