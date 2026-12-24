"""Turns downloaded glTF models into one clean mesh each: true size, few materials, no brand names.

  python -I game/tools/prepare_art.py <folder with the downloads> game/art
Origins, authors and licences are in game/art/CREDITS.md. Needs numpy and Pillow.
"""
import io
import json
import os
import struct
import sys
import numpy as np
from PIL import Image

KIND = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}
WIDE = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}


def matrix(node):
    if "matrix" in node:
        return np.array(node["matrix"], float).reshape(4, 4).T
    m = np.eye(4)
    x, y, z, w = node.get("rotation", (0, 0, 0, 1))
    m[:3, :3] = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)], [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)], [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    m[:3, :3] *= np.array(node.get("scale", (1, 1, 1)))
    m[:3, 3] = node.get("translation", (0, 0, 0))
    return m


def read(path):
    """Everything in the scene, by material: position, normal, texture place, triangles. Also the pictures."""
    raw = open(path, "rb").read()
    n = struct.unpack("<I", raw[12:16])[0]
    doc, body = json.loads(raw[20:20 + n]), raw[28 + n:]

    def values(i):
        a = doc["accessors"][i]; v = doc["bufferViews"][a["bufferView"]]; t = np.dtype(KIND[a["componentType"]]); c = WIDE[a["type"]]
        return np.array(np.ndarray((a["count"], c), t, body, v.get("byteOffset", 0) + a.get("byteOffset", 0), (v.get("byteStride", 0) or t.itemsize * c, t.itemsize)))

    parts = {}

    def walk(i, above):
        node = doc["nodes"][i]; m = above @ matrix(node)
        for p in doc["meshes"][node["mesh"]]["primitives"] if "mesh" in node else ():
            at = p["attributes"]; place = values(at["POSITION"]) @ m[:3, :3].T + m[:3, 3]
            turn = values(at["NORMAL"]) @ np.linalg.inv(m[:3, :3]); turn /= np.maximum(np.linalg.norm(turn, axis=1, keepdims=True), 1e-9)
            uv = values(at["TEXCOORD_0"]).astype(float) if "TEXCOORD_0" in at else np.zeros((len(place), 2))
            face = values(p["indices"]).reshape(-1, 3).astype(int)
            if np.linalg.det(m[:3, :3]) < 0:
                face = face[:, ::-1]
            parts.setdefault(doc["materials"][p["material"]]["name"], []).append((place, turn, uv, face))
        for k in node.get("children", ()):
            walk(k, m)

    for r in doc["scenes"][doc.get("scene", 0)]["nodes"]:
        walk(r, np.eye(4))
    pictures = []
    for im in doc.get("images", ()):
        v = doc["bufferViews"][im["bufferView"]]; o = v.get("byteOffset", 0)
        pictures.append(Image.open(io.BytesIO(body[o:o + v["byteLength"]])).convert("RGB"))
    return parts, pictures


def join(pieces):
    base, out = 0, ([], [], [], [])
    for place, turn, uv, face in pieces:
        for store, x in zip(out, (place, turn, uv, face + base)):
            store.append(x)
        base += len(place)
    return [np.concatenate(x) for x in out]


def write(path, parts):
    """One glTF mesh with one surface for each material."""
    doc = {"asset": {"version": "2.0", "generator": "FORMA prepare_art.py"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": os.path.basename(path)[:-4]}], "meshes": [{"name": os.path.basename(path)[:-4], "primitives": []}], "materials": [], "accessors": [], "bufferViews": []}
    body = b""

    def add(x, kind, shape, target, **more):
        nonlocal body
        doc["bufferViews"].append({"buffer": 0, "byteOffset": len(body), "byteLength": x.nbytes, "target": target})
        body += x.tobytes() + b"\0" * (-x.nbytes % 4)
        doc["accessors"].append({"bufferView": len(doc["bufferViews"]) - 1, "componentType": kind, "count": x.size // WIDE[shape], "type": shape, **more})
        return len(doc["accessors"]) - 1

    for name, (place, turn, uv, face) in parts.items():
        place = place.astype(np.float32)
        doc["materials"].append({"name": name})
        doc["meshes"][0]["primitives"].append({"material": len(doc["materials"]) - 1, "attributes": {
            "POSITION": add(place, 5126, "VEC3", 34962, min=place.min(0).tolist(), max=place.max(0).tolist()), "NORMAL": add(turn.astype(np.float32), 5126, "VEC3", 34962), "TEXCOORD_0": add(uv.astype(np.float32), 5126, "VEC2", 34962)},
            "indices": add(face.astype(np.uint32), 5125, "SCALAR", 34963)})
    doc["buffers"] = [{"byteLength": len(body)}]
    head = json.dumps(doc).encode(); head += b" " * (-len(head) % 4)
    with open(path, "wb") as f:
        f.write(struct.pack("<III", 0x46546C67, 2, 28 + len(head) + len(body)) + struct.pack("<II", len(head), 0x4E4F534A) + head + struct.pack("<II", len(body), 0x004E4942) + body)


def build(source, target, scale, names, keep=None, quarter=0):
    """Metres, standing on the floor, centred. names: material of the download -> material of the game."""
    parts, pictures = read(source)
    whole = {}
    for old, pieces in parts.items():
        place, turn, uv, face = join(pieces)
        if keep is not None:
            face = face[keep(place)[face].all(1)]
            used = np.unique(face); back = np.zeros(len(place), int); back[used] = np.arange(len(used))
            place, turn, uv, face = place[used], turn[used], uv[used], back[face]
        for _ in range(quarter):
            place, turn = place[:, [2, 1, 0]] * (1, 1, -1), turn[:, [2, 1, 0]] * (1, 1, -1)
        if len(face):
            whole.setdefault(names[old], []).append((place * scale, turn, uv, face))
    whole = {k: join(v) for k, v in whole.items()}
    every = np.concatenate([v[0] for v in whole.values()]); low, high = every.min(0), every.max(0)
    move = np.array([(low[0] + high[0]) / 2, low[1], (low[2] + high[2]) / 2])
    whole = {k: (v[0] - move, *v[1:]) for k, v in whole.items()}
    write(target, whole)
    print(os.path.basename(target), "size in metres", np.round(high - low, 2), "triangles", sum(len(v[3]) for v in whole.values()))
    return np.concatenate([v[0] for v in whole.values()]), pictures


if __name__ == "__main__":
    source, target = sys.argv[1:3]
    places, _ = build(os.path.join(source, "atlas_group_training_system_-_3d_gym_model.glb"), os.path.join(target, "TrainingRig.glb"), .235,
                      {"Anodized_AL_Dark_Grey": "Machine", "PVC_-Grey": "Pad", "Vanadium": "Steel", "Anodized_AL_Black": "Rack", "White": "Chalk"}, quarter=1)
    # Where its posts stand, so that a walking player cannot pass through them: 40 cm cells with something in them up to chest height.
    cells = np.unique(np.floor(places[places[:, 1] < 1.2][:, [0, 2]] / .4).astype(int), axis=0)
    json.dump([[round(float(x * 40 + 20)), round(float(z * 40 + 20))] for x, z in cells], open(os.path.join(target, "TrainingRig_posts.json"), "w"))
    build(os.path.join(source, "gym_trainer.glb"), os.path.join(target, "MultiGym.glb"), .01,
          {"material_0": "Machine", "Tubes": "Machine", "Tubes_2": "Machine", "Rubber": "Pad", "Rubber_temnee": "Pad", "Cloth": "Upholstery", "Leather_Black": "Upholstery", "Leather_Red": "Canvas", "Metall": "Steel", "Plastic": "Pad"},
          keep=lambda p: p[:, 1] < 215)      # one loose piece floats far above the machine
    _, (colour, rough, _) = build(os.path.join(source, "gym_cycle.glb"), os.path.join(target, "SpinBike.glb"), 1, {"ASSET_MAT_MR1": "SpinBike"})
    # The brand name around the two flywheel covers and the logo are painted over.
    c = np.array(colour); y, x = np.mgrid[0:4096, 0:4096]
    plain = np.array([31, 31, 31], np.uint8)
    for cx, cy in ((2100, 371), (2143, 1952)):
        r = np.hypot(x - cx, y - cy); c[(r > 206) & (r < 345)] = plain
    box = (x > 500) & (x < 885) & (y > 1010) & (y < 1570)
    c[box & (c.max(2) > 75)] = plain
    Image.fromarray(c).resize((2048, 2048), Image.LANCZOS).save(os.path.join(target, "SpinBike_colour.png"), optimize=True)
    rough.resize((2048, 2048), Image.LANCZOS).save(os.path.join(target, "SpinBike_rough_metal.png"), optimize=True)
