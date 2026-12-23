"""Write data/ground.glb, the floor a new stage starts with."""

import json
import struct
import sys
import zlib
from pathlib import Path

HALF = 40.0
REPEATS = 20
SIZE = 128
LIGHT = (126, 134, 122)
DARK = (112, 120, 109)
LINE = (92, 99, 90)
REPEAT, FLOAT, UNSIGNED_SHORT = 10497, 5126, 5123


def png():
    rows = bytearray()
    for y in range(SIZE):
        rows.append(0)
        for x in range(SIZE):
            edge = x in (0, SIZE - 1) or y in (0, SIZE - 1)
            checked = (x < SIZE // 2) == (y < SIZE // 2)
            rows += bytes(LINE if edge else LIGHT if checked else DARK)

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    head = struct.pack(">IIBBBBB", SIZE, SIZE, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head)
            + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


def pad(data, fill=b"\0"):
    return data + fill * (-len(data) % 4)


def main(target):
    corners = [(-HALF, HALF), (HALF, HALF), (HALF, -HALF), (-HALF, -HALF)]
    parts = [
        b"".join(struct.pack("<3f", x, 0, z) for x, z in corners),
        struct.pack("<3f", 0, 1, 0) * 4,
        struct.pack("<8f", 0, REPEATS, REPEATS, REPEATS, REPEATS, 0, 0, 0),
        struct.pack("<6H", 0, 1, 2, 0, 2, 3),
        png(),
    ]
    blob, views = b"", []
    for part in parts:
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(part)})
        blob += pad(part)
    scene = {
        "asset": {"version": "2.0"},
        "scene": 0,
        "scenes": [{"nodes": [0]}],
        "nodes": [{"name": "Ground", "mesh": 0}],
        "meshes": [{"primitives": [{
            "attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2},
            "indices": 3, "material": 0}]}],
        "materials": [{"name": "Ground", "pbrMetallicRoughness": {
            "baseColorTexture": {"index": 0}, "metallicFactor": 0}}],
        "textures": [{"source": 0, "sampler": 0}],
        "samplers": [{"wrapS": REPEAT, "wrapT": REPEAT}],
        "images": [{"mimeType": "image/png", "bufferView": 4}],
        "bufferViews": views,
        "buffers": [{"byteLength": len(blob)}],
        "accessors": [
            {"bufferView": 0, "componentType": FLOAT, "count": 4, "type": "VEC3",
             "min": [-HALF, 0, -HALF], "max": [HALF, 0, HALF]},
            {"bufferView": 1, "componentType": FLOAT, "count": 4, "type": "VEC3"},
            {"bufferView": 2, "componentType": FLOAT, "count": 4, "type": "VEC2"},
            {"bufferView": 3, "componentType": UNSIGNED_SHORT, "count": 6, "type": "SCALAR"},
        ],
    }
    text = pad(json.dumps(scene, separators=(",", ":")).encode(), b" ")
    body = (struct.pack("<II", len(text), 0x4E4F534A) + text
            + struct.pack("<II", len(blob), 0x004E4942) + blob)
    target.write_bytes(struct.pack("<4sII", b"glTF", 2, 12 + len(body)) + body)


if __name__ == "__main__":
    main(Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).parents[1] / "data/ground.glb")
