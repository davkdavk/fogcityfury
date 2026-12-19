# bruiser.py - 5.5.0 the Bruiser 4x4: an original off-road pickup, a big cab and a load bed, on tall beadlock wheels
# (car 2). No badges or names. Built with models/carkit.py; its wheels where carspec.h puts them (x1.12 in the game).
# Run: python3 tools/blender/fcf_model.py -- models/bruiser/bruiser.py bruiser
import sys, os, math
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(globals().get('__file__', sys.argv[0]))), '..'))   # (the conduit runs this with no __file__: sys.argv[0] is the script)
import carkit as K
from carkit import pw, lerp, smooth, box, cyl, part, panel, nose_panel

K.reset(); K.materials({'steel': ((0.20, 0.20, 0.21), 0.7, 0.4)})

class Car:
    YF, YR = -2.42, 2.50
    axles = (-1.429, 1.429); wr = 0.446; arch = 0.07; flare = 0.085
    capBulge = 0.025; capCrease = 0.85
    creases = {1: 0.7, 2: 0.6, 4: 0.8, 5: 0.9, 6: 0.95, 7: 0.95, 8: 0.95}
    seatY = -0.05; dashY = -0.62; rhd = False
    G0, G1, G2, G3 = -0.80, -0.30, 0.50, 0.58     # windscreen foot and head, the roof's end, the cab's back
    BED = 0.66                                     # the load bed from here back
    steps = (0.62,)
    def t(self, y):
        if y <= self.G0 or y >= self.G3: return 0.0
        if y < self.G1: return (y - self.G0) / (self.G1 - self.G0)
        if y <= self.G2: return 1.0
        return (self.G3 - y) / (self.G3 - self.G2)
    def sec(self, y):
        YF, YR = self.YF, self.YR; bed = y > self.BED
        return dict(
            zb=pw(y, [(YF, 0.62), (YF + 0.3, 0.52), (-1.0, 0.47), (1.0, 0.48), (YR - 0.3, 0.56), (YR, 0.64)]),
            w=pw(y, [(YF, 0.84), (YF + 0.12, 0.92), (-1.6, 0.94), (0.6, 0.95), (YR - 0.1, 0.95), (YR, 0.92)]),
            zr=0.60, zc=pw(y, [(YF, 0.86), (0.0, 0.84), (YR, 0.86)]),
            zl=pw(y, [(YF, 1.08), (YF + 0.15, 1.13), (self.G0, 1.17), (0.6, 1.17), (YR - 0.05, 1.19), (YR, 1.15)]),
            zd=(0.80 if bed else pw(y, [(YF, 1.10), (YF + 0.2, 1.14), (self.G0, 1.18), (0.0, 1.2), (0.62, 1.2)])),
            crown=0.03 if not bed else 0.0, bed=bed,
            t=self.t(y), roof=1.86, gb=0.86, gr=pw(y, [(self.G0, 0.80), (0.0, 0.78), (self.G3, 0.80)]), tumble=0.03)
    def mat(self, kind, y):
        if kind == 'under': return 'trim'
        if y > self.BED and kind in ('edge', 'roof'): return 'trim'                        # the bed floor (a liner)
        if y > self.BED and kind == 'win': return 'paint'                                  # the bed's inner wall
        if kind == 'win' and self.G0 + 0.10 < y < self.G2 - 0.04 and not (-0.10 < y < -0.02): return 'glass'   # side windows, B pillar
        if kind in ('edge', 'roof') and self.G0 + 0.04 < y < self.G1 - 0.02: return 'glass'  # the windscreen
        if kind in ('edge', 'roof') and self.G2 + 0.008 < y < self.G3 - 0.008: return 'glass' # the cab's back window
        if kind == 'sill': return 'steel'                                                  # rock sliders
        return 'paint'
    def gapKinds(self, y):
        return ('side', 'crease', 'upper', 'shoulder')
car = Car()
body = K.loft(car, ns=150, gaps=(-0.82, -0.06, 0.60, 0.64, -0.9))

# the nose: a big grille with bars, square headlamps, a steel bumper with a bull bar and a winch
box((0, car.YF - 0.012, 0.92), (0.52, 0.012, 0.12), 'trim')   # (5.5.4 the grille's back a solid plate: as a patch on the nose it fought it too)
for k in range(6): box((0, car.YF - 0.03, 0.83 + k * 0.04), (0.50, 0.008, 0.006), 'steel')
for sx in (-1, 1):   # (5.5.4 the user: "the headlighs on teh bruiser are fucked": thin patches on the bulging nose fought it. A
    # housing and its lens standing proud of the nose instead, the indicator under it)
    box((sx * 0.72, car.YF - 0.03, 0.95), (0.15, 0.03, 0.075), 'trim')
    box((sx * 0.72, car.YF - 0.062, 0.95), (0.13, 0.004, 0.058), 'headlight')
    box((sx * 0.72, car.YF - 0.025, 0.845), (0.13, 0.025, 0.022), 'trim')
    box((sx * 0.72, car.YF - 0.052, 0.845), (0.115, 0.004, 0.014), 'indicator')
box((0, car.YF - 0.10, 0.62), (0.98, 0.08, 0.09), 'steel', bevel=0.02)
for sx in (-1, 1):
    box((sx * 0.42, car.YF - 0.17, 0.905), (0.03, 0.022, 0.195), 'steel')                         # the bull bar's uprights (5.5.4 the user: "make the bull bar rectangular": square steel, flat faces)
    box((sx * 0.80, car.YF - 0.16, 0.70), (0.09, 0.02, 0.035), 'chrome', bevel=0.01)              # recovery points
box((0, car.YF - 0.17, 1.078), (0.45, 0.022, 0.022), 'steel')                                     # its top rail
box((0, car.YF - 0.17, 0.90), (0.39, 0.018, 0.016), 'steel')                                      # and a middle rail
box((0, car.YF - 0.18, 0.62), (0.22, 0.07, 0.06), 'trim', bevel=0.015)                             # the winch
cyl((0, car.YF - 0.20, 0.62), 0.05, 0.36, 'chrome', rot=(0, math.pi / 2, 0), verts=16)
# the roof: a light bar with four lamps; a snorkel up the right-hand pillar
box((0, car.G0 + 0.62, 1.92), (0.70, 0.05, 0.04), 'trim', bevel=0.01)
for k in range(4): cyl(((k - 1.5) * 0.34, car.G0 + 0.56, 1.92), 0.06, 0.05, 'headlight', rot=(math.pi / 2, 0, 0), verts=20)
for sx in (-1, 1): box((sx * 0.68, car.G0 + 0.66, 1.88), (0.02, 0.03, 0.05), 'trim')
p = K.surf(car, car.G0 + 0.06, 5.0, 1); sx0 = p.x + 0.07   # (the snorkel: out of the wing, up the pillar, a head facing forward)
cyl((sx0, car.G0 + 0.06, 1.44), 0.05, 0.62, 'trim', verts=16)
cyl((sx0, car.G0 + 0.06, 1.75), 0.05, 0.14, 'trim', rot=(0.5, 0, 0), verts=16)
box((sx0, car.G0 + 0.02, 1.86), (0.065, 0.10, 0.06), 'trim', bevel=0.02)
box((sx0 - 0.07, car.G0 + 0.06, 1.17), (0.06, 0.08, 0.02), 'trim', bevel=0.01)
# the bed: a sports bar behind the cab, tie-down rails; the tailgate's handle and the tail lamps
for sx in (-1, 1): cyl((sx * 0.72, 0.80, 1.45), 0.035, 0.56, 'steel', verts=12)
cyl((0, 0.80, 1.72), 0.035, 1.48, 'steel', rot=(0, math.pi / 2, 0), verts=12)
for sx in (-1, 1): cyl((sx * 0.72, 0.98, 1.42), 0.03, 0.45, 'steel', rot=(0.6, 0, 0), verts=12)
for sx in (-1, 1): box((sx * 0.86, 1.55, 1.21), (0.012, 0.85, 0.012), 'chrome')
# (5.5.4 the user: "same with the tailgate": it had followed the body's rounded tail, sagging in the middle, the lamps lost
# in it. A flat tailgate across the bed, square, its handle on it; the lamps in housings on the corners)
box((0, car.YR + 0.045, 0.935), (0.66, 0.025, 0.235), 'paint')
box((0, car.YR + 0.072, 1.08), (0.14, 0.006, 0.022), 'trim')
for sx in (-1, 1):
    box((sx * 0.81, car.YR + 0.035, 0.99), (0.09, 0.03, 0.13), 'trim')
    box((sx * 0.81, car.YR + 0.067, 1.03), (0.075, 0.004, 0.08), 'taillight')
    box((sx * 0.81, car.YR + 0.067, 0.90), (0.075, 0.004, 0.03), 'indicator')
box((0, car.YR + 0.07, 0.62), (0.92, 0.07, 0.07), 'steel', bevel=0.015)                            # the step bumper
cyl((0, car.YR + 0.12, 0.56), 0.02, 0.12, 'chrome', verts=12)                                       # tow ball
# mud flaps; mirrors on arms; side steps
for yy in (car.axles[0] + 0.58, car.axles[1] + 0.58):
    for sx in (-1, 1): box((sx * 0.86, yy, 0.47), (0.10, 0.006, 0.13), 'trim')
for sx in (-1, 1):
    m = K.surf(car, car.G0 + 0.14, 6.5, sx); box((m.x + sx * 0.16, m.y, m.z + 0.14), (0.05, 0.04, 0.12), 'trim', bevel=0.02)
    cyl((m.x + sx * 0.07, m.y, m.z + 0.06), 0.012, 0.2, 'trim', rot=(0, math.pi / 2, 0), verts=8)
    box((sx * 0.99, (car.axles[0] + car.axles[1]) / 2 - 0.25, 0.50), (0.08, 0.62, 0.02), 'steel', bevel=0.01)
K.cabin(car, car.G0 + 0.02, car.G2, 0.62, 0.86)
for nm, x, y in (('wheel_fl', 0.839, -1.429), ('wheel_fr', -0.839, -1.429), ('wheel_rl', 0.839, 1.429), ('wheel_rr', -0.839, 1.429)):
    K.wheel(nm, x, y, car.wr, 0.33, style='steel', rimFrac=0.58, sidewallBulge=0.03)
K.finish(body)
args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
if args and args[0] == 'look': K.look(args[1])
