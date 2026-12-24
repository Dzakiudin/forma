"""Builds the materials and meshes of the prototype from code. Nothing is downloaded. build_level.py places them.

Run it with the project closed:
  UnrealEditor-Cmd.exe game/Forma.uproject -AllowCommandletRendering -run=pythonscript -script=game/tools/build_gym.py
Centimetres; the lifter stands at the origin and faces +X.
"""
import math
import random
import unreal

G = "/Game/Gym/"
PRIM, EDIT, BOOL = unreal.GeometryScript_Primitives, unreal.GeometryScript_MeshEdits, unreal.GeometryScript_MeshBooleans
NORMAL, MODEL, NEW = unreal.GeometryScript_Normals, unreal.GeometryScript_MeshModeling, unreal.GeometryScript_NewAssetUtils
LIB, MAT, TOOLS = unreal.EditorAssetLibrary, unreal.MaterialEditingLibrary, unreal.AssetToolsHelpers.get_asset_tools()
BASE, MIDDLE = unreal.GeometryScriptPrimitiveOriginMode.BASE, unreal.GeometryScriptPrimitiveOriginMode.CENTER
random.seed(7)

if LIB.does_directory_exist("/Game/Gym"):
    LIB.delete_directory("/Game/Gym")


def at(x=0, y=0, z=0, pitch=0, yaw=0, roll=0):
    return unreal.Transform(location=[x, y, z], rotation=unreal.Rotator(pitch=pitch, yaw=yaw, roll=roll), scale=[1, 1, 1])


def linear(code):
    """sRGB hex to the linear colour that lighting works in."""
    part = [int(code[i:i + 2], 16) / 255 for i in (1, 3, 5)]
    return unreal.LinearColor(*[c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4 for c in part], 1)


# ---------- materials ----------
def node(m, kind, x=0, y=0, **values):
    e = MAT.create_material_expression(m, kind, x, y)
    for key, value in values.items():
        e.set_editor_property(key, value)
    return e


def link(a, b, pin="", out=""):
    if not MAT.connect_material_expressions(a, out, b, pin):
        raise RuntimeError(f"could not connect {a.get_name()} to {b.get_name()}.{pin}")


def end(e, prop, out=""):
    if not MAT.connect_material_property(e, out, prop):
        raise RuntimeError(f"could not connect {e.get_name()} to {prop}")


def custom(m, code, kind, names, x, y):
    e = node(m, unreal.MaterialExpressionCustom, x, y, code=code, output_type=kind)
    pins = []
    for n in names:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", n)
        pins.append(pin)
    e.set_editor_property("inputs", pins)
    return e


def surface(name, moving=False):
    m = TOOLS.create_asset(name, G[:-1], unreal.Material, unreal.MaterialFactoryNew())
    scalar = lambda n, v, y: node(m, unreal.MaterialExpressionScalarParameter, -900, y, parameter_name=n, default_value=v)
    colour = node(m, unreal.MaterialExpressionVectorParameter, -900, -300, parameter_name="Colour", default_value=unreal.LinearColor(.5, .5, .5, 1))
    stretch = node(m, unreal.MaterialExpressionVectorParameter, -1300, 0, parameter_name="Stretch", default_value=unreal.LinearColor(1, 1, 1, 1))
    grain, rough, metal, uneven = scalar("Grain", 0, -120), scalar("Roughness", .6, 100), scalar("Metal", 0, 200), scalar("RoughGrain", 0, 300)
    place = node(m, unreal.MaterialExpressionLocalPosition, -1300, -160)
    scaled = node(m, unreal.MaterialExpressionMultiply, -1120, -60)
    link(place, scaled, "A"); link(stretch, scaled, "B")
    noise = node(m, unreal.MaterialExpressionNoise, -900, -40, scale=1.0, levels=4, turbulence=False, output_min=-1.0, output_max=1.0, quality=1)
    link(scaled, noise, "World Position")
    shade = custom(m, "return saturate(Colour.rgb * (1 + Grain * Noise));", unreal.CustomMaterialOutputType.CMOT_FLOAT3, ["Colour", "Grain", "Noise"], -500, -200)
    link(colour, shade, "Colour"); link(grain, shade, "Grain"); link(noise, shade, "Noise")
    end(shade, unreal.MaterialProperty.MP_BASE_COLOR)
    r = custom(m, "return clamp(Rough + Uneven * Noise, 0.05, 1);", unreal.CustomMaterialOutputType.CMOT_FLOAT1, ["Rough", "Uneven", "Noise"], -500, 100)
    link(rough, r, "Rough"); link(uneven, r, "Uneven"); link(noise, r, "Noise")
    end(r, unreal.MaterialProperty.MP_ROUGHNESS)
    end(metal, unreal.MaterialProperty.MP_METALLIC)
    m.set_editor_property("has_pixel_animation", moving)      # points moved by code would smear otherwise
    MAT.recompile_material(m)
    return m


def skin():
    """Clothes are painted by position on the resting body, as in FORMA Lab."""
    m = TOOLS.create_asset("M_Skin", G[:-1], unreal.Material, unreal.MaterialFactoryNew())
    a, b = node(m, unreal.MaterialExpressionTextureCoordinate, -900, 0, coordinate_index=0), node(m, unreal.MaterialExpressionTextureCoordinate, -900, 120, coordinate_index=1)
    tone = node(m, unreal.MaterialExpressionVectorParameter, -900, 260, parameter_name="Skin", default_value=linear("#b98f72"))
    cloth = node(m, unreal.MaterialExpressionVectorParameter, -900, 460, parameter_name="Cloth", default_value=linear("#2b333a"))
    code = """
float x = abs(A.x), y = A.y, z = B.x, e = max(fwidth(y), 0.0006);
float shorts = smoothstep(.700 - e, .700 + e, y) * (1 - smoothstep(1.034 - e, 1.034 + e, y)) * step(x, .25);
float band = smoothstep(1.012 - e, 1.012 + e, y) * shorts;
float hole = length(float2(x, (y - 1.505) * lerp(1.0, .72, smoothstep(-.03, .03, z))));
float side = lerp(.222, .170, smoothstep(1.32, 1.40, y));      // wide enough for the back muscles, narrow at the arm hole
float top = smoothstep(1.026 - e, 1.026 + e, y) * (1 - smoothstep(side, side + .004, x)) * smoothstep(.090, .093, hole) * (1 - smoothstep(1.500 - e, 1.500 + e, y));
float shoe = 1 - smoothstep(.098 - e, .098 + e, y);
float sock = (1 - smoothstep(.165 - e, .165 + e, y)) * (1 - shoe);
float sole = 1 - smoothstep(.020 - e, .020 + e, y);
"""
    c = custom(m, code + "float3 r = lerp(Skin.rgb, Cloth.rgb * 2.6, top); r = lerp(r, Cloth.rgb * .55, shorts); r = lerp(r, float3(.62,.16,.03), band * .9); r = lerp(r, float3(.55,.55,.52), sock); r = lerp(r, Cloth.rgb * .7, shoe); return lerp(r, float3(.6,.58,.52), sole);", unreal.CustomMaterialOutputType.CMOT_FLOAT3, ["A", "B", "Skin", "Cloth"], -450, 0)
    link(a, c, "A"); link(b, c, "B"); link(tone, c, "Skin"); link(cloth, c, "Cloth")
    end(c, unreal.MaterialProperty.MP_BASE_COLOR)
    r = custom(m, code + "return lerp(.52, .86, saturate(top + shorts + shoe + sock));", unreal.CustomMaterialOutputType.CMOT_FLOAT1, ["A", "B"], -450, 300)
    link(a, r, "A"); link(b, r, "B")
    end(r, unreal.MaterialProperty.MP_ROUGHNESS)
    end(node(m, unreal.MaterialExpressionConstant, -450, 420, r=.38), unreal.MaterialProperty.MP_SPECULAR)
    m.set_editor_property("has_pixel_animation", True)
    MAT.recompile_material(m)
    LIB.save_loaded_asset(m)


def glow():
    m = TOOLS.create_asset("M_Glow", G[:-1], unreal.Material, unreal.MaterialFactoryNew())
    m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    c = node(m, unreal.MaterialExpressionVectorParameter, -300, 0, parameter_name="Glow", default_value=unreal.LinearColor(9, 6.6, 4.2, 1))
    end(c, unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    MAT.recompile_material(m)
    LIB.save_loaded_asset(m)
    return m


SURFACE, MOVING = surface("M_Surface"), surface("M_Moving", True)
for made in (SURFACE, MOVING):
    LIB.save_loaded_asset(made)
skin()
GLOW = glow()


def paint(name, code, rough=.6, metal=0, grain=0, uneven=0, stretch=(1, 1, 1), parent=None):
    i = TOOLS.create_asset("MI_" + name, G[:-1], unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
    MAT.set_material_instance_parent(i, parent or SURFACE)
    MAT.set_material_instance_vector_parameter_value(i, "Colour", linear(code))
    MAT.set_material_instance_vector_parameter_value(i, "Stretch", unreal.LinearColor(*stretch, 1))
    for key, value in (("Roughness", rough), ("Metal", metal), ("Grain", grain), ("RoughGrain", uneven)):
        MAT.set_material_instance_scalar_parameter_value(i, key, value)
    MAT.update_material_instance(i)
    LIB.save_loaded_asset(i)
    return i


STEEL = paint("Steel", "#aeb4b6", .36, 1, 0, 0, parent=MOVING)
RACK = paint("Rack", "#27323a", .42, .1, .08, .08, (.6, .6, .6))
IRON = paint("Iron", "#3a4145", .55, .7, .15, .12, (1, 1, 1))
WALL = paint("Wall", "#a8a597", .93, 0, .09, .05, (.06, .06, .06))
BLOCK = paint("Block", "#b9ad97", .95, 0, .14, .04, (.25, .25, .25))
RUBBER = paint("Rubber", "#2d3133", .88, 0, .5, .08, (1.6, 1.6, 1.6))
WOOD = paint("Wood", "#9a7148", .52, 0, .34, .14, (.03, .5, .5))
OAK = paint("Frame", "#5f4630", .6, 0, .3, .1, (.5, .06, .5))
SLATE = paint("Slate", "#1f2b28", .92, 0, .22, .04, (.05, .05, .05))
CEILING = paint("Ceiling", "#5a5e5f", .9, 0, .1, 0, (.05, .05, .05))
PAD = paint("Pad", "#1c2023", .5, 0, .06, .06, (1, 1, 1))
ORANGE = paint("Strap", "#c8501c", .6)
CHALK = paint("Chalk", "#dcdcd4", .95, 0, .1)
PLATE = {25: paint("Plate25", "#a83227", .5, 0, .05, .06), 20: paint("Plate20", "#24568c", .5, 0, .05, .06), 15: paint("Plate15", "#cf9a2a", .5, 0, .05, .06), 10: paint("Plate10", "#2b6f45", .5, 0, .05, .06),
         5: paint("Plate5", "#d6d8d4", .5, 0, .05, .06), 2.5: paint("Plate2", "#7d8689", .45, .6), 1.25: paint("Plate1", "#7d8689", .45, .6), 0: paint("PlateHidden", "#22272a", .7, 0, .1, .06)}


# ---------- meshes ----------
def options(mode=None):
    o = unreal.GeometryScriptPrimitiveOptions()
    o.set_editor_property("uv_mode", unreal.GeometryScriptPrimitiveUVMode.UNIFORM)
    return o


def box(m, size, place, bevel=.4, origin=MIDDLE):
    """A box with a small bevel, so edges catch light."""
    part = unreal.DynamicMesh()
    PRIM.append_box(part, options(), at(), size[0], size[1], size[2], 0, 0, 0, origin)
    if bevel:
        o = unreal.GeometryScriptMeshBevelOptions()
        o.set_editor_property("bevel_distance", min(bevel, min(size) * .3))
        MODEL.apply_mesh_polygroup_bevel(part, o)
    EDIT.append_mesh(m, part, place)
    return m


def rod(m, r, length, place, steps=32, origin=MIDDLE):
    return PRIM.append_cylinder(m, options(), place, r, length, steps, 0, True, origin)


def turned(m, outline, place, steps=72):
    """A closed outline (radius, height) turned around the vertical axis."""
    o = unreal.GeometryScriptRevolveOptions()
    path = [unreal.Vector2D(r, h) for r, h in outline]
    return PRIM.append_revolve_path(m, options(), place, path, o, steps, False)


def asset(m, name, material, sharp=35):
    split = unreal.GeometryScriptSplitNormalsOptions()
    split.set_editor_property("opening_angle_deg", sharp)
    NORMAL.compute_split_normals(m, split, unreal.GeometryScriptCalculateNormalsOptions())
    o = unreal.GeometryScriptCreateNewStaticMeshAssetOptions()
    o.set_editor_property("enable_recompute_tangents", True)
    o.set_editor_property("enable_collision", False)
    made = NEW.create_new_static_mesh_asset_from_mesh(m, G + name, o)
    mesh = made[0] if isinstance(made, tuple) else made
    if not mesh:
        raise RuntimeError("no mesh for " + name)
    mesh.set_editor_property("static_materials", [unreal.StaticMaterial(material_interface=material)])
    LIB.save_loaded_asset(mesh)
    return mesh


def plate(kg, r, t, material, name):
    h, m = t / 2, unreal.DynamicMesh()
    if r > 20:
        line = [(2.6, -h), (7.5, -h), (8, -h * .55), (r * .8, -h * .55), (r * .84, -h), (r - .6, -h), (r, -h + .6), (r, h - .6), (r - .6, h), (r * .84, h), (r * .8, h * .55), (8, h * .55), (7.5, h), (2.6, h), (2.6, -h)]
    else:
        line = [(2.6, -h), (r - .5, -h), (r, -h + .5), (r, h - .5), (r - .5, h), (2.6, h), (2.6, -h)]
    turned(m, line, at())
    return asset(m, name, material, 28)


SIZE = {25: (22.5, 5.6), 20: (22.5, 4.8), 15: (22.5, 4.0), 10: (22.5, 3.2), 5: (11.5, 2.5), 2.5: (9.5, 1.8), 1.25: (8, 1.4)}
DISC = {kg: plate(kg, r, t, PLATE[kg], f"SM_Plate_{int(round(kg * 100))}") for kg, (r, t) in SIZE.items()}
plate(0, 22.5, 6.0, PLATE[0], "SM_Plate_Hidden")

m = unreal.DynamicMesh()
for y in (-60, 60):
    box(m, (7, 7, 226), at(0, y, 113)); box(m, (128, 7, 6), at(14, y, 3)); box(m, (13, 5, 5), at(9, y, 136)); box(m, (1.8, 5, 11), at(15, y, 140))
box(m, (5, 127, 9), at(0, 0, 221)); box(m, (5, 127, 6), at(-2, 0, 22))
rack = asset(m, "SM_Rack", RACK)
m = unreal.DynamicMesh()
for y in (-60, 60):
    for i in range(19):
        rod(m, 1.3, 7.3, at(0, y, 40 + i * 9, 90), 16)
holes = asset(m, "SM_RackHoles", PAD)
m = unreal.DynamicMesh()
box(m, (112, 6, 7), at(-6, 0, -3.5)); box(m, (2.2, 6, 14), at(49, 0, 0)); box(m, (5, 9, 14), at(-62, 0, -3))
asset(m, "SM_Safety", RACK)

# Pull-up bar on the front of the rack: 32 mm thick, 222 cm above the floor. Dip bars: 53 cm apart, 125 cm high.
m = unreal.DynamicMesh()
rod(m, 1.6, 126, at(36, 0, 222, 0, 0, 90), 24)
for y in (-60, 60):
    box(m, (38, 5, 6), at(18, y, 219)); box(m, (3, 7, 12), at(36, y, 221))
asset(m, "SM_PullBar", RACK)
m = unreal.DynamicMesh()
for y in (-1, 1):
    rod(m, 1.6, 78, at(13, y * 26.7, 125, 90), 24)
    box(m, (6, 6, 128), at(54, y * 34, 64)); box(m, (6, 14, 6), at(54, y * 28, 125)); box(m, (120, 6, 5), at(-4, y * 34, 2.5))
box(m, (6, 66, 6), at(54, 0, 46)); box(m, (6, 66, 5), at(54, 0, 2.5))
asset(m, "SM_DipBars", RACK)
m = unreal.DynamicMesh()
for y in (-1, 1):
    rod(m, .35, 32, at(0, y * 5.5, -16, 0, 0, y * 18), 10)
asset(m, "SM_BeltChain", STEEL)

# A concrete block with four petal openings, repeated into a wall that the sun shines through.
B, PETAL = 34.0, []
for k in range(9):
    t = k / 8
    PETAL.append(((1 - t) ** 2 * 2 + 2 * t * (1 - t) * 14.4 + t * t * 14.4, (1 - t) ** 2 * 2 + 2 * t * (1 - t) * 1.8 + t * t * 14.4))
PETAL += [(y, x) for x, y in reversed(PETAL[1:-1])]
one = unreal.DynamicMesh()
PRIM.append_box(one, options(), at(), 10, B - .5, B - .5, 0, 0, 0, MIDDLE)
for turn in range(4):
    tool = unreal.DynamicMesh()
    PRIM.append_simple_extrude_polygon(tool, options(), at(), [unreal.Vector2D(x, y) for x, y in PETAL], 30, 0, True, MIDDLE)
    # The polygon lies flat; turn it upright and around the middle of the block.
    lift = unreal.MathLibrary.compose_transforms(at(yaw=90 * turn), at(pitch=90))
    BOOL.apply_mesh_boolean(one, at(), tool, lift, unreal.GeometryScriptBooleanOperation.SUBTRACT, unreal.GeometryScriptMeshBooleanOptions())
COLS, ROWS, Y0, Z0, WX = 12, 9, -86.0, 50.0, -300.0
FY, FZ = 8, 5      # the exhaust fan takes three by three blocks
m = unreal.DynamicMesh()
for j in range(ROWS):
    for i in range(COLS):
        if abs(i - FY) <= 1 and abs(j - FZ) <= 1:
            continue
        EDIT.append_mesh(m, one, at(WX - 5, Y0 - (i + .5) * B, Z0 + (j + .5) * B))
blocks = asset(m, "SM_BlockWall", BLOCK, 25)
fan_y, fan_z = Y0 - (FY + .5) * B, Z0 + (FZ + .5) * B
m = unreal.DynamicMesh()
PRIM.append_box(m, options(), at(), 12, B * 3, B * 3, 0, 0, 0, MIDDLE)
hole = unreal.DynamicMesh(); rod(hole, B * 1.34, 40, at(pitch=90), 64)
BOOL.apply_mesh_boolean(m, at(), hole, at(), unreal.GeometryScriptBooleanOperation.SUBTRACT, unreal.GeometryScriptMeshBooleanOptions())
fan_frame = asset(m, "SM_FanFrame", BLOCK)
m = unreal.DynamicMesh()
for i in range(5):
    blade = unreal.DynamicMesh()
    PRIM.append_simple_extrude_polygon(blade, options(), at(), [unreal.Vector2D(x, y) for x, y in ((4, -2), (18, -9), (34, -11), (43, -7), (44, 3), (40, 10), (24, 7), (4, 2))], .7, 0, True, MIDDLE)
    tilt = unreal.MathLibrary.compose_transforms(at(roll=20), at(pitch=90))
    EDIT.append_mesh(m, blade, unreal.MathLibrary.compose_transforms(tilt, at(roll=72 * i)))
rod(m, 7.5, 9, at(pitch=90), 32)
fan = asset(m, "SM_Fan", IRON)

SIDE, FAR, TOP = 520.0, 640.0, 420.0
Y1, Z1 = Y0 - COLS * B, Z0 + ROWS * B
m = unreal.DynamicMesh()
def wall(sx, sy, sz, x, y, z):
    under = 12 if z == sz / 2 else 0      # reaches below the floor, so no light leaks in
    box(m, (sx, sy, sz + under), at(x, y, z - under / 2), 0)



wall(14, SIDE - Y0, TOP, WX - 7, (SIDE + Y0) / 2, TOP / 2)
wall(14, SIDE + Y1, TOP, WX - 7, (Y1 - SIDE) / 2, TOP / 2)
wall(14, Y0 - Y1, Z0, WX - 7, (Y0 + Y1) / 2, Z0 / 2); wall(14, Y0 - Y1, TOP - Z1, WX - 7, (Y0 + Y1) / 2, (TOP + Z1) / 2)
wall(FAR - WX, 14, TOP, (FAR + WX) / 2, -SIDE - 7, TOP / 2); wall(FAR - WX, 14, TOP, (FAR + WX) / 2, SIDE + 7, TOP / 2)
wall(14, 2 * SIDE, TOP, FAR + 7, 0, TOP / 2)
walls = asset(m, "SM_Walls", WALL)
m = unreal.DynamicMesh()
box(m, (FAR - WX + 60, 2 * SIDE + 60, 12), at((FAR + WX) / 2, 0, TOP + 6), 0)
ceiling = asset(m, "SM_Ceiling", CEILING)
m = unreal.DynamicMesh()
for x in range(-180, 640, 160):
    box(m, (5, 2 * SIDE, 1), at(x, 0, TOP - 22), 0); box(m, (1, 2 * SIDE, 20), at(x, 0, TOP - 11), 0); box(m, (10, 2 * SIDE, 1), at(x, 0, TOP - 1), 0)
beams = asset(m, "SM_Beams", RACK)
m = unreal.DynamicMesh()
for i in range(10):
    for j in range(11):
        x, y = WX + 47 + i * 94, -SIDE + 47 + j * 94.5
        if -170 < x < 130 and abs(y) < 150:
            continue
        box(m, (93.6, 93.6, 2), at(x, y, -2.6), .25)
box(m, (FAR - WX, 2 * SIDE, 2), at((FAR + WX) / 2, 0, -5.4), 0)
floor = asset(m, "SM_Floor", RUBBER)
m = unreal.DynamicMesh()
for i in range(20):
    y = -133 + i * 14
    cut = random.choice((-40, 10, 55, -5))
    box(m, (cut + 158, 13.8, 3), at((cut - 158) / 2, y, -1.5), .15); box(m, (118 - cut - .2, 13.8, 3), at((cut + 118.2) / 2, y, -1.5), .15)
deck = asset(m, "SM_Deck", WOOD)
m = unreal.DynamicMesh()
for y in (-142.5, 142.5):
    box(m, (284, 4.5, 3.4), at(-20, y, -1.5), .3)
for x in (-160.2, 120.2):
    box(m, (4.5, 280, 3.4), at(x, 0, -1.5), .3)
frame = asset(m, "SM_DeckFrame", IRON)

m = unreal.DynamicMesh(); box(m, (3, 138, 104), at(0, 0, 0), .2); board = asset(m, "SM_Board", SLATE)
m = unreal.DynamicMesh()
for z in (-54, 54):
    box(m, (5, 146, 5), at(1, 0, z))
for y in (-71, 71):
    box(m, (5, 5, 104), at(1, y, 0))
box(m, (9, 60, 1.6), at(5, 0, -57)); board_frame = asset(m, "SM_BoardFrame", OAK)
m = unreal.DynamicMesh()
for i, y in enumerate((-20, -11, 6)):
    rod(m, .9, 7, at(6, y, -55.4, 0, 0, 90), 12)
sticks = asset(m, "SM_ChalkSticks", CHALK)

m = unreal.DynamicMesh(); box(m, (120, 30, 8), at(0, 0, 44), 2.4); bench_pad = asset(m, "SM_BenchPad", PAD)
m = unreal.DynamicMesh()
for x in (-46, 46):
    box(m, (6, 6, 38), at(x, 0, 21)); box(m, (6, 44, 4), at(x, 0, 2))
box(m, (92, 5, 5), at(0, 0, 36)); bench_leg = asset(m, "SM_BenchLegs", RACK)

m = unreal.DynamicMesh()
for z in (34, 74):
    box(m, (4, 170, 5), at(-9, 0, z)); box(m, (4, 170, 5), at(11, 0, z - 5))
for y in (-82, 82):
    box(m, (6, 6, 92), at(-14, y, 46)); box(m, (52, 6, 5), at(0, y, 2.5)); box(m, (30, 5, 4), at(0, y, 30)); box(m, (30, 5, 4), at(0, y, 70))
bells_rack = asset(m, "SM_BellRack", RACK)
m, grip = unreal.DynamicMesh(), unreal.DynamicMesh()
for row, z in ((0, 42), (1, 82)):
    for i in range(6):
        r, y = 9.2 - .55 * i - row * 1.6, -67 + i * 26.5
        for s in (-1, 1):
            rod(m, r, 11, at(s * 11 + 1, y, z, 90), 6)
        rod(grip, 1.7, 16, at(1, y, z, 90), 16)
bells, bell_grip = asset(m, "SM_Bells", PAD), asset(grip, "SM_BellGrips", STEEL)

m = unreal.DynamicMesh()
box(m, (60, 50, 5), at(0, 0, 2.5)); box(m, (6, 6, 120), at(0, 0, 60))
for z in (32, 78, 110):
    rod(m, 2.4, 56, at(0, 0, z, 0, 0, 90), 24)
tree = asset(m, "SM_PlateTree", RACK)
m = unreal.DynamicMesh()
turned(m, [(0.05, 0), (12, 0), (13.5, 1.5), (15, 24), (15.6, 25), (14.4, 25), (13, 3), (0.05, 3)], at()); bucket = asset(m, "SM_Bucket", IRON)
m = unreal.DynamicMesh(); turned(m, [(0.05, 14), (6, 17.5), (13.6, 18), (13.4, 15), (0.05, 13)], at()); powder = asset(m, "SM_Powder", CHALK)
m = unreal.DynamicMesh()
turned(m, [(0.05, 0), (9, 0), (12, 4), (13, 10), (11, 17), (6, 21), (0.05, 22)], at())
ring = unreal.GeometryScriptRevolveOptions()
PRIM.append_torus(m, options(), at(0, 0, 25, 0, 0, 90), ring, 6.2, 1.6, 14, 28, MIDDLE)
bell = asset(m, "SM_Kettlebell", IRON, 60)
m = unreal.DynamicMesh(); turned(m, [(5, 0), (5, 30), (3, 30.5), (34, 10), (35, 9), (36, 9), (4.8, 33), (4, 40), (1, 40), (1, 90), (0.6, 90), (0.6, 0)], at()); lamp = asset(m, "SM_Lamp", RACK, 40)
m = unreal.DynamicMesh(); PRIM.append_sphere_lat_long(m, options(), at(0, 0, 15), 7.5, 16, 24, MIDDLE); bulb = asset(m, "SM_Bulb", GLOW, 80)
m = unreal.DynamicMesh()
for i in range(30):
    rod(m, 5.2, 260, at(0, 0, 105 + i * 9.4, 90), 14)
door = asset(m, "SM_Door", STEEL)
m = unreal.DynamicMesh(); box(m, (70, 200, .8), at(0, 0, .4), .2); mat_ = asset(m, "SM_Mat", ORANGE)
unreal.log("FORMA_GYM_DONE")
