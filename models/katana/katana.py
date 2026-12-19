# katana.py - 5.5.0 the Katana RS: an original mid-engined wedge, low, wide and fast (car 1). No badges or names.
# Built with models/carkit.py. Real size: 4.27 m long, 1.13 m tall; its wheels where carspec.h puts them (x1.12 in the
# game). Run: python3 tools/blender/fcf_model.py -- models/katana/katana.py katana
import sys, os, math
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(globals().get('__file__', sys.argv[0]))), '..'))   # (the conduit runs this with no __file__: sys.argv[0] is the script)
import carkit as K
from carkit import pw, lerp, smooth, box, cyl, part, panel, nose_panel

K.reset(); K.materials()

class Car:
    YF, YR = -2.15, 2.12
    axles = (-1.205, 1.161); wr = 0.304; arch = 0.045; flare = 0.055
    capBulge = 0.07; capCrease = 0.55
    creases = {1: 0.5, 4: 0.75, 6: 0.95, 7: 0.95, 8: 0.9}
    seatY = 0.18; dashY = -0.50; rhd = False
    G0, G1, G2, G3 = -0.86, -0.12, 0.40, 1.15     # the greenhouse: windscreen foot and head, the roof's end, the buttresses' end
    def t(self, y):
        if y <= self.G0 or y >= self.G3: return 0.0
        if y < self.G1: return (y - self.G0) / (self.G1 - self.G0)
        if y <= self.G2: return 1.0
        return (self.G3 - y) / (self.G3 - self.G2)
    def sec(self, y):
        YF, YR = self.YF, self.YR
        return dict(
            zb=pw(y, [(YF, 0.30), (YF + 0.35, 0.17), (-0.8, 0.14), (1.4, 0.15), (YR - 0.3, 0.30), (YR, 0.40)]),
            w=pw(y, [(YF, 0.70), (YF + 0.16, 0.84), (YF + 0.55, 0.89), (-0.3, 0.88), (0.5, 0.90), (YR - 0.45, 0.91), (YR - 0.12, 0.88), (YR, 0.80)]),
            zr=0.31,
            zc=pw(y, [(YF, 0.42), (YF + 0.4, 0.47), (-0.6, 0.50), (0.4, 0.53), (1.0, 0.60), (YR, 0.62)]),
            zl=pw(y, [(YF, 0.50), (YF + 0.25, 0.63), (-1.25, 0.72), (-0.8, 0.70), (-0.2, 0.69), (0.4, 0.74), (1.05, 0.84), (YR - 0.25, 0.83), (YR, 0.78)]),
            zd=pw(y, [(YF, 0.48), (YF + 0.3, 0.56), (-1.0, 0.64), (self.G0, 0.74), (0.0, 0.76), (self.G3, 0.84), (YR - 0.2, 0.86), (YR, 0.84)]),
            crown=pw(y, [(YF, 0.02), (-1.0, 0.035), (0.9, 0.02), (YR, 0.01)]),
            t=self.t(y), roof=pw(y, [(self.G0, 1.11), (self.G1, 1.125), (self.G2, 1.13), (self.G3, 1.10)]),
            gb=pw(y, [(self.G0, 0.78), (0.0, 0.76), (self.G3, 0.80)]), gr=pw(y, [(self.G0, 0.66), (0.0, 0.58), (self.G3, 0.62)]),
            tumble=0.05)
    def mat(self, kind, y):
        if kind == 'under': return 'trim'
        if kind == 'win' and self.G0 + 0.12 < y < 0.62: return 'glass'                               # the side window
        if kind in ('edge', 'roof') and self.G0 + 0.03 < y < self.G1 - 0.03: return 'glass'           # the windscreen
        if kind in ('roof', 'edge') and self.G2 + 0.02 < y < self.G3 - 0.06: return 'glass'                              # louvred engine cover
        if kind in ('crease', 'upper') and 0.66 < y < 1.12: return 'trim'                              # the side intake
        if kind == 'sill' and -0.85 < y < 0.80: return 'carbon'                                       # the side skirt
        return 'paint'
    def gapKinds(self, y):
        return ('side', 'crease', 'upper', 'shoulder') if y > -1.5 else ('edge', 'roof', 'shoulder')
car = Car()
body = K.loft(car, ns=140, gaps=(-0.86, 0.63, -1.72))

# lamps: slim swept headlights on the nose corners, a light bar across the tail, indicators
panel(car, car.YF + 0.06, car.YF + 0.42, 6.15, 7.6, 'headlight', out=0.006, side=0)
panel(car, car.YF + 0.10, car.YF + 0.40, 5.3, 6.1, 'trim', out=0.004, side=0)                       # the dark lower lamp housing
nose_panel(car, (-0.82, 0.82), (0.745, 0.775), 'taillight', end=1)
for sx in (-1, 1): nose_panel(car, (sx * 0.83, sx * 0.62), (0.70, 0.745), 'taillight', end=1)
# the nose: two big intakes, a centre one, the splitter
for sx in (-1, 1): nose_panel(car, (sx * 0.38, sx * 0.76), (0.20, 0.38), 'trim', end=-1)
nose_panel(car, (-0.26, 0.26), (0.22, 0.32), 'trim', end=-1)
box((0, car.YF + 0.16, 0.14), (0.78, 0.13, 0.008), 'carbon', bevel=0.004)
# the tail: diffuser fins, twin exhausts, the wing on two struts
box((0, car.YR - 0.20, 0.30), (0.62, 0.16, 0.010), 'carbon')
for i in range(5): box(((i - 2) * 0.22, car.YR - 0.20, 0.27), (0.007, 0.16, 0.035), 'carbon')
for sx in (-1, 1): cyl((sx * 0.14, car.YR + 0.03, 0.36), 0.045, 0.16, 'chrome', rot=(math.pi / 2, 0, 0), verts=20)
for sx in (-1, 1): box((sx * 0.55, car.YR - 0.22, 0.96), (0.015, 0.05, 0.10), 'carbon', rot=(0.25, 0, 0), bevel=0.006)
box((0, car.YR - 0.17, 1.065), (0.86, 0.13, 0.014), 'carbon', rot=(0.10, 0, 0), bevel=0.01)
for sx in (-1, 1): box((sx * 0.865, car.YR - 0.17, 1.05), (0.006, 0.13, 0.04), 'carbon', bevel=0.003)
# mirrors on stalks, door handles as slots, a fuel flap
for sx in (-1, 1):
    p = K.surf(car, -0.70, 6.6, sx)
    box((p.x + sx * 0.10, p.y, p.z + 0.08), (0.08, 0.05, 0.045), 'paint', bevel=0.03, seg=3)
    box((p.x + sx * 0.04, p.y + 0.01, p.z + 0.03), (0.04, 0.012, 0.012), 'carbon')
    q = K.surf(car, 0.50, 4.6, sx); box((q.x + sx * 0.002, q.y, q.z), (0.004, 0.07, 0.012), 'trim')
K.cabin(car, -0.80, 0.60, 0.20, 0.80)
for nm, x, y in (('wheel_fl', 0.786, -1.205), ('wheel_fr', -0.786, -1.205), ('wheel_rl', 0.786, 1.161), ('wheel_rr', -0.786, 1.161)):
    K.wheel(nm, x, y, car.wr, 0.25, style='spoke', spokes=10, rimFrac=0.70)
K.finish(body)
args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
if args and args[0] == 'look': K.look(args[1])
