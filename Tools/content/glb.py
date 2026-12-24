"""Writes small meshes as .glb files, for tests of the import. Plain Python. (Real models come out of Blender.)"""
import json
import struct


def box(path, name, size, color):
    """A box from (0, 0, 0) to `size` in metres, z up. Every corner has the vertex colour `color`; three UV sets with
    different values; one normal for each side."""
    lo, hi = (0.0, 0.0, -size[1]), (size[0], size[2], 0.0)   # the same box in glTF's axes: (x, z, -y)
    corners, normals, uvs, order = [], [], [[], [], []], []
    for axis in range(3):
        for side in (0, 1):
            u, v = (axis + 1) % 3, (axis + 2) % 3
            ring = [(0, 0), (1, 0), (1, 1), (0, 1)]
            if not side:
                ring.reverse()   # the front stays outside
            first = len(corners)
            for a, b in ring:
                p = [0.0] * 3
                p[axis], p[u], p[v] = (lo, hi)[side][axis], (lo, hi)[a][u], (lo, hi)[b][v]
                corners.append(p)
                normals.append([(1.0 if side else -1.0) if i == axis else 0.0 for i in range(3)])
                for k in range(3):
                    uvs[k].append([(a + k) / 4.0, b / 2.0])
            order += [first, first + 1, first + 2, first, first + 2, first + 3]

    blob, views, accessors = b"", [], []

    def add(rows, form, component, kind, target, bounds=False):
        nonlocal blob
        raw = b"".join(struct.pack("<" + form, *r) for r in rows)
        views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": len(raw), "target": target})
        a = {"bufferView": len(views) - 1, "componentType": component, "count": len(rows), "type": kind}
        if bounds:
            a["min"], a["max"] = [min(c) for c in zip(*rows)], [max(c) for c in zip(*rows)]
        accessors.append(a)
        blob += raw + b"\0" * (-len(raw) % 4)
        return len(accessors) - 1

    parts = {"POSITION": add(corners, "3f", 5126, "VEC3", 34962, True), "NORMAL": add(normals, "3f", 5126, "VEC3", 34962)}
    for k in range(3):
        parts["TEXCOORD_%d" % k] = add(uvs[k], "2f", 5126, "VEC2", 34962)
    parts["COLOR_0"] = add([[*color, 1.0]] * len(corners), "4f", 5126, "VEC4", 34962)
    indices = add([[i] for i in order], "H", 5123, "SCALAR", 34963)
    doc = {"asset": {"version": "2.0"}, "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"mesh": 0, "name": name}],
           "meshes": [{"name": name, "primitives": [{"attributes": parts, "indices": indices}]}],
           "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}
    text = json.dumps(doc).encode()
    text += b" " * (-len(text) % 4)
    with open(path, "wb") as f:
        f.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(text) + 8 + len(blob)))
        f.write(struct.pack("<II", len(text), 0x4E4F534A) + text + struct.pack("<II", len(blob), 0x004E4942) + blob)
