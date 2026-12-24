"""A scene as plain data: what stands where in a map. Written by the scripts in this folder, read by the map builder in the
editor (Tools/content/maps.py), by the previews and by the tests. No Unreal and no other packages in here.

Coordinates are the map's own, as everywhere outside Unreal: metres, x east, y north, z up. A turn is in degrees, counter-
clockwise seen from above, 0 when a thing's front looks east. Compass angles run clockwise from north.
"""
import math

SHAPES = ("cube", "sphere", "cylinder", "cone")   # each one metre in size, its middle at the origin


class Scene:
    def __init__(self, map_path, about, city, clock):
        self.map, self.about = map_path, about
        self.sky = {"city": city, "clock": clock, "clouds": 0.1, "visibility_m": 25000.0}
        self.start = None
        self.materials, self.things, self.lamps = {}, [], []
        self._names = set()

    def material(self, name, color, roughness, metallic=0.0, nits=0.0):
        """A plain surface. The colour is what it reflects, linear, 0 to 1 (fresh snow 0.8, asphalt 0.08, coal 0.04)."""
        assert name not in self.materials, name
        assert all(0.0 <= c <= 1.0 for c in color) and 0.0 <= roughness <= 1.0 and 0.0 <= metallic <= 1.0 and nits >= 0.0, name
        self.materials[name] = {"color": [float(c) for c in color], "roughness": float(roughness), "metallic": float(metallic),
                                "nits": float(nits)}

    def thing(self, name, shape, material, at, size, turn=0.0, tilt=0.0, solid=True, group=""):
        """One object; `at` is its middle, `size` along its own x, y and z. `tilt` lifts its front (x) end."""
        assert name not in self._names, "twice: " + name
        assert shape in SHAPES, shape
        assert material in self.materials, material
        assert all(s > 0.0 for s in size), name
        assert all(math.isfinite(v) for v in (*at, *size, turn, tilt)), name
        self._names.add(name)
        self.things.append({"name": name, "shape": shape, "material": material, "at": [float(v) for v in at],
                            "size": [float(v) for v in size], "turn": float(turn), "tilt": float(tilt), "solid": bool(solid),
                            "group": group})

    def box(self, name, material, x, y, z, **more):
        """A box from its two ends along each axis: x=(from, to)."""
        for a in (x, y, z):
            assert a[0] < a[1], (name, a)
        self.thing(name, "cube", material, [(a[0] + a[1]) / 2 for a in (x, y, z)], [a[1] - a[0] for a in (x, y, z)], **more)

    def lamp(self, name, at, lumens, kelvin, radius_m, cone=None, source_m=0.05, group="lamps"):
        """A lamp in real units. `cone` = (inner, outer) half angles in degrees: it shines down; without: to all sides."""
        assert name not in self._names, "twice: " + name
        assert lumens > 0 and 1700 <= kelvin <= 12000 and radius_m > 0
        self._names.add(name)
        self.lamps.append({"name": name, "at": [float(v) for v in at], "lumens": float(lumens), "kelvin": float(kelvin),
                           "radius_m": float(radius_m), "cone": list(cone) if cone else None, "source_m": float(source_m),
                           "group": group})

    def player(self, at, compass):
        """Where the player starts: the point under the feet."""
        self.start = {"at": [float(v) for v in at], "compass": float(compass)}

    def data(self):
        assert self.start, "the player needs a place to start"
        return {"map": self.map, "about": self.about, "sky": self.sky, "start": self.start, "materials": self.materials,
                "things": self.things, "lamps": self.lamps}


def wall(scene, name, material, x, y, height, holes, group="", z=0.0):
    """A wall along x with holes: x=(from, to), y=(front, back), holes = [(from x, to x, from z, to z)], not overlapping in x."""
    at, n = x[0], 0

    def piece(x0, x1, z0, z1):
        nonlocal n
        if x1 - x0 > 1e-6 and z1 - z0 > 1e-6:
            n += 1
            scene.box("%s %d" % (name, n), material, (x0, x1), y, (z + z0, z + z1), group=group)

    for x0, x1, z0, z1 in sorted(holes):
        assert at <= x0 < x1 <= x[1] and 0.0 <= z0 < z1 <= height, (name, x0, x1, z0, z1)
        piece(at, x0, 0.0, height)
        piece(x0, x1, 0.0, z0)
        piece(x0, x1, z1, height)
        at = x1
    piece(at, x[1], 0.0, height)


def free_way(scene_data, path, radius=0.35, low=0.45, high=1.75):
    """The names of solid things that stand in the way of a person who walks along `path` on level ground (z about 0.15)."""
    blocked = []
    for t in scene_data["things"]:
        bottom, top = t["at"][2] - t["size"][2] / 2, t["at"][2] + t["size"][2] / 2
        if not t["solid"] or top < low or bottom > high:
            continue
        a = math.radians(t["turn"])
        for (x0, y0), (x1, y1) in zip(path, path[1:]):
            steps = max(1, int(math.hypot(x1 - x0, y1 - y0) / 0.1))
            for i in range(steps + 1):
                dx = x0 + (x1 - x0) * i / steps - t["at"][0]
                dy = y0 + (y1 - y0) * i / steps - t["at"][1]
                u, v = dx * math.cos(a) + dy * math.sin(a), -dx * math.sin(a) + dy * math.cos(a)
                gap = math.hypot(max(0.0, abs(u) - t["size"][0] / 2), max(0.0, abs(v) - t["size"][1] / 2))
                if gap < radius:
                    blocked.append(t["name"])
                    break
            else:
                continue
            break
    return blocked
