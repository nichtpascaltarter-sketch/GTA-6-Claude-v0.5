"""The map Lab: a street of known measures, surfaces of known colours and an obstacle course. Pictures from here tell whether
light, exposure, haze and scale are right, and every movement is tested here before it goes into a city. Not part of the game.
"""
import scene as s

STREET = 5.0        # half the street's width: two lanes of 3.3 m and room to park
KERB = 0.15         # high
WALK = 4.0          # the pavement's width
LANE = 3.3


def build():
    m = s.Scene("/Game/Maps/Lab", "Measured street, colours and obstacles for tests", "nyc", "2026-06-21 13:00")
    m.material("asphalt", (0.075, 0.075, 0.078), 0.88)
    m.material("concrete", (0.36, 0.35, 0.33), 0.85)
    m.material("granite", (0.30, 0.30, 0.31), 0.65)
    m.material("road paint", (0.72, 0.72, 0.70), 0.6)
    m.material("plaster", (0.55, 0.52, 0.47), 0.9)
    m.material("wood", (0.20, 0.11, 0.055), 0.55)
    m.material("white", (0.80, 0.80, 0.80), 0.9)
    m.material("grey", (0.18, 0.18, 0.18), 0.9)
    m.material("black", (0.04, 0.04, 0.04), 0.9)
    m.material("chrome", (0.55, 0.556, 0.554), 0.02, 1.0)
    m.material("steel", (0.56, 0.57, 0.58), 0.35, 1.0)
    m.material("gold", (1.0, 0.78, 0.34), 0.15, 1.0)
    m.material("red paint", (0.35, 0.01, 0.012), 0.08)
    m.material("rubber", (0.025, 0.025, 0.026), 0.95)
    m.material("lamp glass", (0.8, 0.8, 0.8), 0.3, nits=9000.0)

    m.box("ground", "asphalt", (-160, 160), (-160, 160), (-1.0, 0.0), group="street")
    for side, y in (("north", (STREET, STREET + 0.3)), ("south", (-STREET - 0.3, -STREET))):
        for i in range(40):   # kerb stones of two metres with a small joint
            x = -40 + 2 * i
            m.box("kerb %s %02d" % (side, i), "granite", (x + 0.004, x + 1.996), y, (-0.1, KERB), group="street")
    m.box("pavement north", "concrete", (-40, 40), (STREET + 0.3, STREET + 0.3 + WALK), (-0.1, KERB), group="street")
    m.box("pavement south", "concrete", (-40, 40), (-STREET - 0.3 - WALK, -STREET - 0.3), (-0.1, KERB), group="street")
    for i in range(7):        # 3 m long, 9 m apart
        m.box("line %d" % i, "road paint", (-38 + 12 * i, -35 + 12 * i), (-0.05, 0.05), (0.0, 0.003), solid=False, group="street")
    for side, y in (("north", LANE), ("south", -LANE)):
        m.box("lane edge " + side, "road paint", (-40, 40), (y - 0.05, y + 0.05), (0.0, 0.003), solid=False, group="street")

    front = STREET + 0.3 + WALK
    holes = [(-10.45, -9.55, 0.0, 2.1), (-3.45, -2.55, 0.0, 2.1)]                       # doors, 0.9 x 2.1 m
    holes += [(x, x + 1.2, 0.9, 2.4) for x in (-18.0, -15.0, -7.4, 0.0, 3.0, 6.0, 12.0)]  # windows, 1.2 x 1.5 m
    s.wall(m, "house", "plaster", (-20, 20), (front, front + 0.3), 7.0, holes, group="house", z=KERB)
    m.box("house door", "wood", (-10.44, -9.56), (front + 0.12, front + 0.165), (KERB, KERB + 2.09), group="house")
    m.box("house back", "plaster", (-20, 20), (front + 6.0, front + 6.3), (KERB, KERB + 7.0), group="house")
    m.box("house floor", "wood", (-20, 20), (front + 0.3, front + 6.0), (0.0, KERB), group="house")
    m.box("house ceiling", "plaster", (-20, 20), (front, front + 6.3), (KERB + 7.0, KERB + 7.2), group="house")
    for i in range(20):       # a staff of two metres, black and white every ten centimetres
        m.thing("staff %02d" % i, "cylinder", "black" if i % 2 else "white", (2.0, front - 0.25, KERB + 0.05 + 0.1 * i), (0.06, 0.06, 0.1), group="measures")

    balls = ("white", "grey", "black", "chrome", "steel", "gold", "red paint", "rubber")
    for i, name in enumerate(balls):
        x, y = -14.0 + 2.0 * i, -STREET - 0.3 - WALK / 2
        m.box("plinth " + name, "concrete", (x - 0.2, x + 0.2), (y - 0.2, y + 0.2), (KERB, KERB + 0.9), group="measures")
        m.thing("ball " + name, "sphere", name, (x, y, KERB + 0.9 + 0.25), (0.5, 0.5, 0.5), group="measures")

    # Steps of grey, each reflecting half as much as the one before, and the six pure colours at 40 %
    steps = [(0.8 * 0.5 ** i,) * 3 for i in range(6)]
    steps += [(0.4, 0.02, 0.02), (0.02, 0.4, 0.02), (0.02, 0.02, 0.4), (0.4, 0.4, 0.02), (0.02, 0.4, 0.4), (0.4, 0.02, 0.4)]
    for i, color in enumerate(steps):
        m.material("chart %02d" % i, color, 0.95)
        x, z = 5.0 + 0.3 * (i % 6), KERB + 1.5 - 0.3 * (i // 6)
        m.box("chart %02d" % i, "chart %02d" % i, (x, x + 0.28), (-7.4, -7.36), (z, z + 0.28), group="measures")

    for i, far in enumerate((20, 40, 80, 140)):   # seen from (0, 30): how much the haze takes away at a known distance
        y = 36.0 - 4.0 * i
        m.box("board black %d" % far, "black", (far, far + 0.1), (y, y + 1.5), (0.0, 3.0), group="measures")
        m.box("board white %d" % far, "white", (far, far + 0.1), (y + 1.5, y + 3.0), (0.0, 3.0), group="measures")

    for i, x in enumerate((-16.0, 0.0, 16.0)):    # street lamps of about 12,000 lumens, eight metres high
        y = STREET + 0.75
        m.thing("lamp post %d" % i, "cylinder", "steel", (x, y, KERB + 4.0), (0.16, 0.16, 8.0), group="lamps")
        m.box("lamp arm %d" % i, "steel", (x - 0.04, x + 0.04), (y - 1.6, y), (KERB + 7.95, KERB + 8.05), group="lamps")
        m.box("lamp head %d" % i, "steel", (x - 0.15, x + 0.15), (y - 2.2, y - 1.5), (KERB + 7.98, KERB + 8.1), group="lamps")
        m.box("lamp glass %d" % i, "lamp glass", (x - 0.12, x + 0.12), (y - 2.15, y - 1.55), (KERB + 7.96, KERB + 7.98), solid=False, group="lamps")
        m.lamp("lamp %d" % i, (x, y - 1.85, KERB + 7.9), 12000, 3000, 30, cone=(55, 78), source_m=0.12)

    # The obstacle course, south of the street: stairs, a ramp of 10 degrees, boxes to climb, a low passage
    for i in range(10):
        m.box("stair %d" % i, "concrete", (20 + 0.29 * i, 22.9), (-15, -13), (0.17 * i, 0.17 * (i + 1)), group="course")
    m.box("landing", "concrete", (22.9, 26.0), (-15, -13), (0.0, 1.7), group="course")
    m.thing("ramp", "cube", "concrete", (30.73, -14.0, 0.7515), (9.79, 2.0, 0.2), tilt=-10.0, group="course")
    for i, high in enumerate((0.3, 0.6, 1.0, 1.5, 2.2)):
        m.box("block %d" % i, "concrete", (20 + 4 * i, 21.2 + 4 * i), (-20, -18), (0.0, high), group="course")
    m.box("passage", "concrete", (20, 24), (-25, -23), (1.25, 1.45), group="course")
    m.box("passage wall 0", "concrete", (20, 24), (-23, -22.8), (0.0, 1.45), group="course")
    m.box("passage wall 1", "concrete", (20, 24), (-25.2, -25), (0.0, 1.45), group="course")

    m.player((-25.0, STREET + 0.3 + WALK / 2, KERB), 90)
    return m.data()


if __name__ == "__main__":
    import json
    print(json.dumps(build(), indent=1))
