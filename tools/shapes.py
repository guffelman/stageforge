"""Write data/shapes, the models a stage can start from without any file of its own."""

import json
import math
import struct
import sys
import zlib
from pathlib import Path

SIZE = 128
REPEAT, FLOAT, UNSIGNED_SHORT = 10497, 5126, 5123
FACES = {
    "top": ((-1, 1, 1), (1, 1, 1), (1, 1, -1), (-1, 1, -1)),
    "bottom": ((-1, -1, -1), (1, -1, -1), (1, -1, 1), (-1, -1, 1)),
    "front": ((-1, -1, 1), (1, -1, 1), (1, 1, 1), (-1, 1, 1)),
    "back": ((1, -1, -1), (-1, -1, -1), (-1, 1, -1), (1, 1, -1)),
    "right": ((1, -1, 1), (1, -1, -1), (1, 1, -1), (1, 1, 1)),
    "left": ((-1, -1, -1), (-1, -1, 1), (-1, 1, 1), (-1, 1, -1)),
}


def checks(light, dark, line):
    def color(x, y):
        edge = x in (0, SIZE - 1) or y in (0, SIZE - 1)
        checked = (x < SIZE // 2) == (y < SIZE // 2)
        return (*(line if edge else light if checked else dark), 255)

    return color


def ripples(x, y):
    across, down = (2 * math.pi * value / SIZE for value in (x, y))
    waves = [(2, 1, 0.0), (-1, 3, 1.7), (3, -2, 4.1), (4, 3, 2.6), (-3, 5, 5.2)]
    height = sum(math.sin(a * across + b * down + start) for a, b, start in waves) / len(waves)
    crest = max(0.0, 1 - abs(height) * 9) ** 2
    base = (44, 104, 122)
    return (*(round(value + crest * (225 - value) * 0.55) for value in base), 150 + round(crest * 60))


def png(color):
    rows = bytearray()
    for y in range(SIZE):
        rows.append(0)
        for x in range(SIZE):
            rows += bytes(color(x, y))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    head = struct.pack(">IIBBBBB", SIZE, SIZE, 8, 6, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head)
            + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def normal(corners):
    a, b, d = corners[0], corners[1], corners[3]
    out = cross([q - p for p, q in zip(a, b)], [q - p for p, q in zip(a, d)])
    length = math.hypot(*out)
    return tuple(value / length for value in out)


def box(half, names, base=0.0):
    return [[(x * half[0], y * half[1] + base, z * half[2]) for x, y, z in FACES[name]]
            for name in names]


def pad(data, fill=b"\0"):
    return data + fill * (-len(data) % 4)


def write(target, name, faces, repeats, color, blended=False):
    corners = [corner for face in faces for corner in face]
    indices = [at * 4 + corner for at in range(len(faces)) for corner in (0, 1, 2, 0, 2, 3)]
    square = [(0, repeats), (repeats, repeats), (repeats, 0), (0, 0)]
    parts = [
        b"".join(struct.pack("<3f", *corner) for corner in corners),
        b"".join(struct.pack("<3f", *normal(face)) * 4 for face in faces),
        b"".join(struct.pack("<2f", *point) for point in square) * len(faces),
        struct.pack(f"<{len(indices)}H", *indices),
        png(color),
    ]
    blob, views = b"", []
    for part in parts:
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(part)})
        blob += pad(part)
    material = {"name": name, "pbrMetallicRoughness": {
        "baseColorTexture": {"index": 0}, "metallicFactor": 0}}
    if blended:
        material["alphaMode"] = "BLEND"
    count = len(corners)
    scene = {
        "asset": {"version": "2.0"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"name": name, "mesh": 0}],
        "meshes": [{"primitives": [{
            "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
            "indices": 3, "material": 0}]}],
        "materials": [material],
        "textures": [{"source": 0, "sampler": 0}],
        "samplers": [{"wrapS": REPEAT, "wrapT": REPEAT}],
        "images": [{"mimeType": "image/png", "bufferView": 4}],
        "bufferViews": views,
        "buffers": [{"byteLength": len(blob)}],
        "accessors": [
            {"bufferView": 0, "componentType": FLOAT, "count": count, "type": "VEC3",
             "min": [min(axis) for axis in zip(*corners)],
             "max": [max(axis) for axis in zip(*corners)]},
            {"bufferView": 1, "componentType": FLOAT, "count": count, "type": "VEC3"},
            {"bufferView": 2, "componentType": FLOAT, "count": count, "type": "VEC2"},
            {"bufferView": 3, "componentType": UNSIGNED_SHORT, "count": len(indices),
             "type": "SCALAR"},
        ],
    }
    text = pad(json.dumps(scene, separators=(",", ":")).encode(), b" ")
    body = (struct.pack("<II", len(text), 0x4E4F534A) + text
            + struct.pack("<II", len(blob), 0x004E4942) + blob)
    target.write_bytes(struct.pack("<4sII", b"glTF", 2, 12 + len(body)) + body)


def main(folder):
    folder.mkdir(parents=True, exist_ok=True)
    write(folder / "ground.glb", "Ground", box((40, 0, 40), ["top"]), 20,
          checks((126, 134, 122), (112, 120, 109), (92, 99, 90)))
    write(folder / "block.glb", "Block", box((1, 1, 1), FACES, base=1), 1,
          checks((150, 146, 138), (136, 132, 125), (108, 104, 98)))
    write(folder / "water.glb", "Water", box((10, 0, 10), ["top"]), 5, ripples, blended=True)


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parents[1] / "data/shapes")
