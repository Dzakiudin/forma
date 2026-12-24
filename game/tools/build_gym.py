"""Builds the materials and meshes of the prototype from code. Nothing is downloaded. build_level.py places them.

Run it with the project closed:
  UnrealEditor-Cmd.exe game/Forma.uproject -AllowCommandletRendering -run=pythonscript -script=game/tools/build_gym.py
Centimetres; the lifter stands at the origin and faces +X.
"""
import math
import os
import random
import sys
import unreal

TOOLS_AT = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()), "tools")
sys.path.insert(0, TOOLS_AT)
from plan import *
BLOCK_SIZE = BLOCK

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
    r = custom(m, "return clamp(Rough + Uneven * Noise, 0, 1);", unreal.CustomMaterialOutputType.CMOT_FLOAT1, ["Rough", "Uneven", "Noise"], -500, 100)
    link(rough, r, "Rough"); link(uneven, r, "Uneven"); link(noise, r, "Noise")
    end(r, unreal.MaterialProperty.MP_ROUGHNESS)
    end(metal, unreal.MaterialProperty.MP_METALLIC)
    m.set_editor_property("used_with_instanced_static_meshes", True)      # the floor tiles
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
WALL = paint("Wall", "#dddad1", .88, 0, .025, .03, (.06, .06, .06))
BLOCK = paint("Block", "#b9ad97", .95, 0, .14, .04, (.25, .25, .25))
RUBBER = paint("Rubber", "#2d3133", .88, 0, .5, .08, (1.6, 1.6, 1.6))
WOOD = paint("Wood", "#9a7148", .52, 0, .34, .14, (.03, .5, .5))
OAK = paint("Frame", "#5f4630", .6, 0, .3, .1, (.5, .06, .5))
SLATE = paint("Slate", "#1f2b28", .92, 0, .22, .04, (.05, .05, .05))
CEILING = paint("Ceiling", "#d2d1cb", .9, 0, .03, 0, (.05, .05, .05))
PAD = paint("Pad", "#1c2023", .5, 0, .06, .06, (1, 1, 1))
TURF = paint("Turf", "#4c6a43", .97, 0, .5, 0, (2.5, 2.5, 2.5))
CANVAS = paint("Canvas", "#7d3a2c", .7, 0, .12, .08, (.4, .4, .4))
LINE = paint("Line", "#c9c7ba", .9, 0, .12)
CONCRETE = paint("Concrete", "#aeada7", .3, 0, .035, .07, (.05, .05, .05))
TRACK = paint("Track", "#a4503c", .9, 0, .3, 0, (2, 2, 2))
FRAME = paint("Machine", "#cfd1cd", .34, 0, .02, .04)
UPHOLSTERY = paint("Upholstery", "#2a2f33", .46, 0, .05, .06, (1, 1, 1))
PLANK = paint("Plank", "#c09a6c", .42, 0, .22, .1, (.03, .5, .5))
MIRROR = paint("Mirror", "#e4e8e8", 0, 1)
LEAF = paint("Leaf", "#3f6b3a", .55, 0, .25, .1, (.3, .3, .3))
POT = paint("Pot", "#d8d4c9", .7, 0, .05)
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
B, PETAL = BLOCK_SIZE, []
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
Y0, Z0, WX, FY, FZ = BLOCK_Y, BLOCK_Z, X0, FAN_COL, FAN_ROW      # the exhaust fan takes three by three blocks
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

# ---------- the hall ----------
Y1, Z1, MID, LONG = Y0 - COLS * B, Z0 + ROWS * B, (X0 + X1) / 2, X1 - X0
m = unreal.DynamicMesh()


def wall(sx, sy, low, high, x, y):
    under = 12 if low == 0 else 0      # reaches below the floor, so no light leaks in
    box(m, (sx, sy, high - low + under), at(x, y, (high + low - under) / 2), 0)


edges = [-SIDE] + [e for shift in WINDOWS for e in (Y1 + shift, Y0 + shift)] + [SIDE]
for a, b in zip(edges[::2], edges[1::2]):
    wall(14, b - a, 0, SILL, X0 - 7, (a + b) / 2)
for shift in WINDOWS:
    wall(14, Y0 - Y1, 0, Z0, X0 - 7, (Y0 + Y1) / 2 + shift); wall(14, Y0 - Y1, Z1, SILL, X0 - 7, (Y0 + Y1) / 2 + shift)
wall(14, 2 * SIDE, 0, SILL, X1 + 7, 0); wall(14, 2 * SIDE, HEAD, TOP, X1 + 7, 0); wall(14, 2 * SIDE, HEAD, TOP, X0 - 7, 0)
for y in (-SIDE - 7, SIDE + 7):
    wall(LONG, 14, 0, SILL, MID, y); wall(LONG, 14, HEAD, TOP, MID, y)
walls = asset(m, "SM_Walls", WALL)
m = unreal.DynamicMesh()
for y in (-SIDE - 7, SIDE + 7):
    for i in range(31):
        box(m, (6, 12, HEAD - SILL), at(X0 + i * LONG / 30, y, (SILL + HEAD) / 2), 0)
    box(m, (LONG, 10, 5), at(MID, y, SILL + 80), 0)
for x in (X0 - 7, X1 + 7):
    for i in range(23):
        box(m, (12, 6, HEAD - SILL), at(x, -SIDE + i * SIDE / 11, (SILL + HEAD) / 2), 0)
    box(m, (10, 2 * SIDE, 5), at(x, 0, SILL + 80), 0)
asset(m, "SM_WindowBars", RACK)
m = unreal.DynamicMesh()
edge = X0 - 30
for x in ROOF + [X1 + 30]:
    box(m, (x - edge, 2 * SIDE + 60, 12), at((x + edge) / 2, 0, TOP + 6), 0)
    edge = x + ROOF_WIDE
for x in ROOF:
    for y in (-1, 1):
        box(m, (ROOF_WIDE, SIDE + 30 - ROOF_HALF, 12), at(x + ROOF_WIDE / 2, y * (SIDE + 30 + ROOF_HALF) / 2, TOP + 6), 0)
asset(m, "SM_Ceiling", CEILING)
m = unreal.DynamicMesh()
for x in ROOF:
    for e in (0, ROOF_WIDE):
        box(m, (5, 2 * ROOF_HALF, 26), at(x + e, 0, TOP + 2), 0)
    for i in range(21):
        box(m, (ROOF_WIDE, 4, 7), at(x + ROOF_WIDE / 2, -ROOF_HALF + i * ROOF_HALF / 10, TOP + 8), 0)
asset(m, "SM_RoofBars", FRAME)
m = unreal.DynamicMesh()       # one roof truss, spanning the hall
for z in (TOP - 8, TOP - 78):
    box(m, (10, 2 * SIDE, 8), at(0, 0, z), 0)
for i in range(44):
    y = -SIDE + 50 + i * 100
    for e in (-1, 1):
        a, b = unreal.Vector(0, y + e * 50, TOP - 10), unreal.Vector(0, y, TOP - 76)
        PRIM.append_cylinder(m, options(), unreal.Transform(location=(a + b) * .5, rotation=unreal.MathLibrary.make_rot_from_z(b - a), scale=[1, 1, 1]), 2.4, (b - a).length(), 8, 0, True, MIDDLE)
asset(m, "SM_Truss", FRAME)
m = unreal.DynamicMesh(); box(m, (LONG + 28, 2 * SIDE + 28, 12), at(MID, 0, -8.6), 0); asset(m, "SM_Floor", CONCRETE)
m = unreal.DynamicMesh()
for i in range(2):
    for j in range(2):
        box(m, (99.6, 99.6, 2.4), at(-50 + i * 100, -50 + j * 100, -2.8), .25)
asset(m, "SM_Tile", RUBBER)
m = unreal.DynamicMesh()
for i in range(10):
    cut = random.choice((-40, 10, 45, -10))
    box(m, (cut + 100, 19.8, 2), at((cut - 100) / 2, -90 + i * 20, -2.6), .12); box(m, (99.8 - cut, 19.8, 2), at((cut + 100.2) / 2, -90 + i * 20, -2.6), .12)
asset(m, "SM_Planks", PLANK)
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


# ---------- more equipment. Local x points to where its user looks; the floor is at -1.6 cm, platforms and pads end at 0. ----------
def pipe(m, r, a, b, steps=16):
    """A round tube between two points."""
    a, b = unreal.Vector(*a), unreal.Vector(*b)
    turn = unreal.MathLibrary.make_rot_from_z(b - a)
    return PRIM.append_cylinder(m, options(), unreal.Transform(location=(a + b) * .5, rotation=turn, scale=[1, 1, 1]), r, (b - a).length(), steps, 0, True, MIDDLE)


def hoop(m, r, tube, place):
    PRIM.append_torus(m, options(), place, unreal.GeometryScriptRevolveOptions(), r, tube, 12, 40, MIDDLE)


def ball(m, r, place):
    PRIM.append_sphere_lat_long(m, options(), place, r, 20, 28, MIDDLE)


new = unreal.DynamicMesh
m = new()
for y in (-1, 1):
    for x in (-1, 1):
        pipe(m, 2, (x * 26 - 5, y * 60, -1), (-5, y * 60, 90))
asset(m, "SM_BoardLegs", OAK)
m = new(); box(m, (250, 130, 3), at(0, 0, -1.5), .4); asset(m, "SM_Pad", PAD)
m = new()
rod(m, 1.4, 130, at(roll=90), 24)
for y in (-1, 1):
    rod(m, 4, 2.6, at(0, y * 66, 0, 0, 0, 90), 28); rod(m, 2.5, 40.5, at(0, y * 87.5, 0, 0, 0, 90), 28)
asset(m, "SM_Bar", STEEL)
# Bench press uprights and press stands take the same safety arms as the squat rack.
for name, tall, hook in (("SM_BenchRack", 122, 96), ("SM_Stands", 172, 128)):
    m = new()
    for y in (-60, 60):
        box(m, (7, 7, tall), at(0, y, tall / 2)); box(m, (110, 7, 6), at(18, y, 3)); box(m, (13, 5, 5), at(9, y, hook)); box(m, (1.8, 5, 11), at(15, y, hook + 4))
    box(m, (5, 127, 6), at(-2, 0, 22))
    asset(m, name, RACK)
# Pull-up rig with three bays. The middle bar is where the model hangs: 222 cm high.
m, r = new(), new()
for y in (-189, -63, 63, 189):
    for x in (-26, -166):
        box(m, (7, 7, 252), at(x, y, 124.4)); box(m, (16, 16, 1.4), at(x, y, -.9))
    box(m, (147, 7, 7), at(-96, y, 248))
for x in (-26, -166):
    box(m, (7, 385, 7), at(x, 0, 248))
asset(m, "SM_Rig", RACK)
rod(r, 1.6, 126, at(-26, 0, 222, 0, 0, 90), 24); rod(r, 1.6, 126, at(-26, 126, 238, 0, 0, 90), 24); rod(r, 1.6, 126, at(-166, 0, 200, 0, 0, 90), 24)
for i in range(4):
    rod(r, 1.5, 126, at(-54 - i * 28, 126, 238, 0, 0, 90), 20)
asset(r, "SM_RigBars", STEEL)
m, r = new(), new()
for y in (-151, -101):
    box(m, (.4, 3.4, 118), at(-96, y, 186)); hoop(r, 9.6, 1.4, at(-96, y, 117, 90))
box(m, (6, 6, 6), at(-96, -151, 246)); box(m, (6, 6, 6), at(-96, -101, 246)); box(r, (7, 126, 7), at(-96, -126, 252))
asset(m, "SM_RingStraps", ORANGE); asset(r, "SM_Rings", OAK)

# Conditioning
m, r = new(), new()
box(m, (190, 5, 9), at(-32, 0, 38), 1); box(m, (8, 46, 5), at(-124, 0, 2), 1); pipe(m, 2.6, (-122, 0, 3), (-122, 0, 36)); box(m, (8, 62, 5), at(96, 0, 2), 1)
for y in (-1, 1):
    pipe(m, 2.4, (96, y * 22, 3), (74, y * 9, 44)); box(m, (30, 13, 2.5), at(38, y * 15, 34, 48), .8)
rod(m, 27, 15, at(80, 0, 58, 0, 0, 90), 48); pipe(m, 1.8, (66, 0, 70), (34, 0, 104)); box(m, (3, 20, 15), at(33, 0, 106, -20), 1)
box(m, (34, 30, 4.5), at(-58, 0, 48), 2); box(m, (18, 12, 6), at(-58, 0, 42.5), 1)
asset(m, "SM_Rower", PAD)
rod(r, 1.5, 48, at(52, 0, 56, 0, 0, 90), 20); box(r, (188, 2, 1), at(-32, 0, 43), .2); hoop(r, 27.4, 1.0, at(80, 7.6, 58, 0, 0, 90)); hoop(r, 27.4, 1.0, at(80, -7.6, 58, 0, 0, 90)); hoop(r, 17, .6, at(80, 7.8, 58, 0, 0, 90))
asset(r, "SM_RowerSteel", STEEL)
m, r = new(), new()
box(m, (118, 60, 4), at(-20, 0, .4), 1); box(m, (9, 12, 200), at(36, 0, 101), 1); rod(m, 25, 17, at(38, 0, 192, 90), 48); box(m, (3, 20, 15), at(29, 0, 142), 1)
for y in (-1, 1):
    rod(m, 1.7, 13, at(14, y * 17, 168, 12), 16); pipe(m, .4, (14, y * 17, 174), (30, y * 12, 200), 8)
asset(m, "SM_SkiMachine", PAD)
for ring in (25.4, 17, 9):
    hoop(r, ring, .7, at(29, 0, 192, 90))
asset(r, "SM_SkiSteel", STEEL)
m, r = new(), new()
for x in (-46, 52):
    box(m, (8, 56, 6), at(x, 0, 2), 1)
box(m, (100, 7, 8), at(3, 0, 12), 1); pipe(m, 3, (-20, 0, 14), (-28, 0, 78)); box(m, (27, 22, 6), at(-29, 0, 82), 2.6); pipe(m, 3, (40, 0, 14), (30, 0, 92)); rod(m, 30, 11, at(38, 0, 42, 0, 0, 90), 48); rod(m, 10, 9, at(2, 0, 30, 0, 0, 90), 32)
box(m, (3, 20, 14), at(30, 0, 104, -15), 1)
asset(m, "SM_AirBike", PAD)
for y in (-1, 1):
    pipe(r, 1.7, (6, y * 14, 26), (26, y * 21, 88)); pipe(r, 1.7, (26, y * 21, 88), (14, y * 22, 116)); pipe(r, 1.2, (2, y * 6, 30), (2 + y * 15, y * 9, 30)); box(r, (10, 10, 2.4), at(2 + y * 15, y * 13, 30), .6)
    for ring in (30.4, 22, 13):
        hoop(r, ring, .7, at(38, y * 6, 42, 0, 0, 90))
asset(r, "SM_AirBikeSteel", STEEL)
m, r = new(), new()
box(m, (176, 76, 13), at(-10, 0, 7), 2); box(m, (40, 72, 20), at(70, 0, 12), 3)
for y in (-1, 1):
    pipe(m, 3, (62, y * 35, 12), (50, y * 35, 128)); pipe(m, 2.2, (52, y * 35, 104), (2, y * 35, 96))
box(m, (10, 78, 26), at(50, 0, 132, -22), 2)
asset(m, "SM_Treadmill", RACK)
box(r, (140, 50, 1.2), at(-22, 0, 14), .2); asset(r, "SM_TreadmillBelt", PAD)
m, r = new(), new()
for y in (-1, 1):
    box(m, (104, 8, 6), at(0, y * 27, 3), 2); pipe(m, 2.2, (-36, y * 27, 5), (-36, y * 27, 98)); pipe(m, 1.6, (-36, y * 27, 60), (-6, y * 20, 9))
for x in (-36, 0, 34):
    box(m, (8, 54, 5), at(x, 0, 8), 1)
rod(m, 2.4, 34, at(8, 0, 24), 20)
asset(m, "SM_Sled", RACK)
m = new()
for i, (x, y, z) in enumerate(((0, 0, 11), (0, 26, 11), (3, 13, 31))):
    turned(m, [(0.05, -33), (7, -32), (10.5, -27), (11.5, 0), (10.5, 27), (7, 32), (0.05, 33)], at(x, y, z, 90), 28); box(m, (30, 3, 2), at(x, y, z + 11.6), .6)
asset(m, "SM_Sandbags", CANVAS, 50)
m = new()
for x, y, z in ((0, 0, 17), (0, 36, 17), (0, 72, 17), (0, 18, 47), (0, 54, 47)):
    ball(m, 16.8, at(x, y, z))
asset(m, "SM_WallBalls", PAD, 80)
m = new(); box(m, (61, 51, 76), at(0, 0, 36.4), .6); asset(m, "SM_BoxJump", WOOD)

# Boxing, arm wrestling, floor work, cables, places to sit
m, r = new(), new()
turned(m, [(0.05, 58), (14, 59), (17, 63), (17.6, 90), (17.4, 150), (17, 168), (15, 172), (0.05, 173)], at(), 56); asset(m, "SM_HeavyBag", CANVAS, 50)
for a in range(4):
    c, d = math.cos(math.pi / 2 * a + .78), math.sin(math.pi / 2 * a + .78)
    pipe(r, .5, (15 * c, 15 * d, 171), (0, 0, 212), 8)
pipe(r, .7, (0, 0, 212), (0, 0, 460), 10)
for z in (74, 160):
    rod(r, 17.9, 3, at(0, 0, z), 56)
asset(r, "SM_BagChain", STEEL)
m, r = new(), new()
box(m, (66, 92, 5), at(0, 0, 98), 1.6)
for y in (-1, 1):
    box(m, (18, 18, 5), at(y * 17, y * 17, 103), 1.6); box(m, (13, 30, 9), at(y * 24, -y * 25, 105), 2)
asset(m, "SM_ArmTableTop", CANVAS)
for x in (-24, 24):
    for y in (-36, 36):
        box(r, (6, 6, 97), at(x, y, 47))
    box(r, (6, 72, 5), at(x, 0, 20))
box(r, (48, 5, 5), at(0, -36, 20)); box(r, (48, 5, 5), at(0, 36, 20))
for y in (-1, 1):
    rod(r, 1.6, 18, at(-y * 20, y * 40, 109), 20)
asset(r, "SM_ArmTableFrame", RACK)
m = new(); box(m, (183, 61, .8), at(0, 0, -1.2), .2); YOGA = paint("Yoga", "#4f6a78", .9, 0, .1); asset(m, "SM_YogaMat", YOGA)
m = new(); box(m, (200, 90, 1.7), at(0, 0, -.85), .3); asset(m, "SM_FloorMat", paint("FloorMat", "#3c4c59", .85, 0, .12, .05))
m = new()
for y, z in ((0, 6), (13, 6), (26, 6), (6.5, 17), (19.5, 17)):
    rod(m, 6, 61, at(0, y, z, 90), 24)
asset(m, "SM_RolledMats", YOGA)
m, r = new(), new()
for y in (-1, 1):
    box(m, (60, 8, 6), at(0, y * 76, 2)); box(m, (8, 40, 6), at(-18, y * 62, 2)); box(m, (8, 8, 216), at(-18, y * 80, 108)); box(m, (8, 8, 216), at(-18, y * 44, 108)); box(m, (8, 44, 8), at(-18, y * 62, 216))
    for i in range(14):
        box(r, (12, 26, 4.2), at(-18, y * 62, 8 + i * 4.8), .5)
    pipe(r, .35, (-18, y * 62, 74), (-18, y * 62, 212), 8); pipe(r, 1.3, (0, y * 80, 10), (0, y * 80, 214), 16); box(m, (14, 9, 14), at(2, y * 80, 150), 1); pipe(r, .35, (8, y * 80, 146), (8, y * 80, 118), 8); rod(r, 1.6, 13, at(8, y * 80, 114, 0, 0, 90), 16)
box(m, (8, 168, 8), at(-18, 0, 220)); pipe(m, 1.7, (-4, -30, 212), (-4, 30, 212))
asset(m, "SM_Cables", RACK); asset(r, "SM_CablesSteel", IRON)
m = new()
box(m, (42, 42, 2.4), at(0, 0, 43), 1); box(m, (2.4, 40, 34), at(-21, 0, 66, 8), 1)
for x in (-18, 18):
    for y in (-18, 18):
        pipe(m, 1.7, (x * 1.1, y * 1.1, -1.4), (x, y, 42))
asset(m, "SM_Chair", paint("Chair", "#3f6f8f", .45))
exec(compile(open(os.path.join(TOOLS_AT, "build_machines.py"), encoding="utf8").read(), "build_machines.py", "exec"))      # uses the helpers above
unreal.log("FORMA_GYM_DONE")
