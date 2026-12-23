"""Write data/shapes, the models a stage can start from without any file of its own."""

import json
import math
import random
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


def blotches(cells, seed):
    values = random.Random(seed)
    grid = [[values.random() for _ in range(cells)] for _ in range(cells)]

    def at(x, y):
        column, row = x * cells / SIZE, y * cells / SIZE
        left, top = int(column), int(row)
        across, down = (3 * t * t - 2 * t * t * t for t in (column - left, row - top))
        a, b = (grid[(top + step) % cells][left % cells] for step in (0, 1))
        c, d = (grid[(top + step) % cells][(left + 1) % cells] for step in (0, 1))
        return (a * (1 - down) + b * down) * (1 - across) + (c * (1 - down) + d * down) * across

    return at


def mottled(dark, light, layers, seed):
    noises = [(blotches(cells, seed + cells), weight) for cells, weight in layers]
    total = sum(weight for _, weight in layers)

    def color(x, y):
        share = sum(noise(x, y) * weight for noise, weight in noises) / total
        share = min(1.0, max(0.0, (share - 0.5) * 1.8 + 0.5))
        return (*(round(a + (b - a) * share) for a, b in zip(dark, light)), 255)

    return color


PAINTS = {
    "Grass": mottled((58, 84, 34), (128, 150, 66), [(8, 1), (20, 2), (64, 5)], 1),
    "Dirt": mottled((104, 80, 52), (158, 128, 88), [(8, 2), (16, 2), (48, 3)], 2),
    "Rock": mottled((84, 82, 78), (156, 152, 142), [(6, 2), (12, 3), (24, 2), (64, 2)], 3),
    "Sand": mottled((160, 138, 96), (190, 170, 124), [(6, 3), (32, 1), (64, 2)], 4),
    "Snow": mottled((150, 162, 180), (188, 196, 208), [(4, 4), (20, 2), (64, 1)], 5),
}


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


class Glb:
    def __init__(self):
        self.blob = b""
        self.scene = {
            "asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": []}],
            "nodes": [], "meshes": [], "materials": [], "textures": [], "images": [],
            "samplers": [{"wrapS": REPEAT, "wrapT": REPEAT}],
            "bufferViews": [], "accessors": [],
        }

    def add(self, name, item):
        self.scene[name].append(item)
        return len(self.scene[name]) - 1

    def view(self, data):
        view = {"buffer": 0, "byteOffset": len(self.blob), "byteLength": len(data)}
        self.blob += pad(data)
        return self.add("bufferViews", view)

    def list(self, layout, values, kind, component, **limits):
        data = b"".join(struct.pack(layout, *value) for value in values)
        return self.add("accessors", {"bufferView": self.view(data), "componentType": component,
                                      "count": len(values), "type": kind, **limits})

    def material(self, name, color, blended):
        image = self.add("images", {"mimeType": "image/png", "bufferView": self.view(png(color))})
        texture = self.add("textures", {"source": image, "sampler": 0})
        material = {"name": name, "pbrMetallicRoughness": {
            "baseColorTexture": {"index": texture}, "metallicFactor": 0}}
        if blended:
            material["alphaMode"] = "BLEND"
        return self.add("materials", material)

    def shape(self, name, faces, repeats, color, blended=False, at=(0, 0, 0)):
        corners = [corner for face in faces for corner in face]
        order = [(face * 4 + corner,) for face in range(len(faces)) for corner in (0, 1, 2, 0, 2, 3)]
        square = [(0, repeats), (repeats, repeats), (repeats, 0), (0, 0)]
        normals = [normal(face) for face in faces for _ in range(4)]
        attributes = {
            "POSITION": self.list("<3f", corners, "VEC3", FLOAT,
                                  min=[min(axis) for axis in zip(*corners)],
                                  max=[max(axis) for axis in zip(*corners)]),
            "NORMAL": self.list("<3f", normals, "VEC3", FLOAT),
            "TEXCOORD_0": self.list("<2f", square * len(faces), "VEC2", FLOAT),
        }
        mesh = self.add("meshes", {"primitives": [{
            "attributes": attributes,
            "indices": self.list("<H", order, "SCALAR", UNSIGNED_SHORT),
            "material": self.material(name, color, blended)}]})
        node = self.add("nodes", {"name": name, "mesh": mesh, "translation": at})
        self.scene["scenes"][0]["nodes"].append(node)

    def write(self, target):
        self.scene["buffers"] = [{"byteLength": len(self.blob)}]
        text = pad(json.dumps(self.scene, separators=(",", ":")).encode(), b" ")
        body = (struct.pack("<II", len(text), 0x4E4F534A) + text
                + struct.pack("<II", len(self.blob), 0x004E4942) + self.blob)
        target.write_bytes(struct.pack("<4sII", b"glTF", 2, 12 + len(body)) + body)


def write(target, *shape, **options):
    out = Glb()
    out.shape(*shape, **options)
    out.write(target)


def write_paints(target):
    out = Glb()
    for index, (name, color) in enumerate(PAINTS.items()):
        out.shape(name, box((2, 0, 2), ["top"]), 1, color, at=(index * 5, 0, 0))
    out.write(target)


def main(folder):
    folder.mkdir(parents=True, exist_ok=True)
    write(folder / "block.glb", "Block", box((1, 1, 1), FACES, base=1), 1,
          checks((150, 146, 138), (136, 132, 125), (108, 104, 98)))
    write(folder / "water.glb", "Water", box((10, 0, 10), ["top"]), 5, ripples, blended=True)
    write_paints(folder / "paints.glb")


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parents[1] / "data/shapes")
