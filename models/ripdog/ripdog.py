# ripdog.py - 5.5.0 the Ripdog: an original wide-arched rally hatchback, loud and happy in the dirt (car 3). No badges
# or names. Built with models/carkit.py; its wheels where carspec.h puts them (x1.12 in the game).
# Run: python3 tools/blender/fcf_model.py -- models/ripdog/ripdog.py ripdog
import sys, os, math
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(globals().get('__file__', sys.argv[0]))), '..'))   # (the conduit runs this with no __file__: sys.argv[0] is the script)
import carkit as K
from carkit import pw, lerp, smooth, box, cyl, part, panel, nose_panel

K.reset(); K.materials({'rimw': ((0.88, 0.88, 0.86), 0.2, 0.35), 'mudflap': ((0.05, 0.05, 0.055), 0.0, 0.7)})

class Car:
    YF, YR = -2.20, 2.05
    axles = (-1.357, 1.268); wr = 0.357; arch = 0.05; flare = 0.10
    capBulge = 0.05; capCrease = 0.7
    creases = {1: 0.6, 3: 0.4, 4: 0.85, 5: 0.6, 6: 0.95, 7: 0.95, 8: 0.9}
    seatY = 0.10; dashY = -0.42; rhd = False
    G0, G1, G2, G3 = -0.72, -0.08, 0.92, 1.80      # windscreen foot and head, the roof's end, the hatch's foot
    def t(self, y):
        if y <= self.G0 or y >= self.G3: return 0.0
        if y < self.G1: return (y - self.G0) / (self.G1 - self.G0)
        if y <= self.G2: return 1.0
        return (self.G3 - y) / (self.G3 - self.G2)
    def sec(self, y):
        YF, YR = self.YF, self.YR
        return dict(
            zb=pw(y, [(YF, 0.36), (YF + 0.3, 0.24), (-0.9, 0.21), (1.0, 0.22), (YR - 0.25, 0.30), (YR, 0.42)]),
            w=pw(y, [(YF, 0.72), (YF + 0.14, 0.82), (YF + 0.5, 0.84), (0.0, 0.83), (YR - 0.35, 0.84), (YR - 0.06, 0.80), (YR, 0.74)]),
            zr=0.36, zc=pw(y, [(YF, 0.55), (0.0, 0.60), (YR, 0.66)]),
            zl=pw(y, [(YF, 0.70), (YF + 0.2, 0.82), (self.G0, 0.88), (0.6, 0.90), (YR - 0.2, 0.92), (YR, 0.88)]),
            zd=pw(y, [(YF, 0.72), (YF + 0.25, 0.80), (self.G0, 0.90), (0.0, 0.92), (self.G3, 0.94), (YR - 0.1, 0.96), (YR, 0.93)]),
            crown=pw(y, [(YF, 0.03), (-1.0, 0.05), (YR, 0.02)]),
            t=self.t(y), roof=pw(y, [(self.G0, 1.36), (0.3, 1.38), (self.G3, 1.30)]),
            gb=pw(y, [(self.G0, 0.76), (0.4, 0.74), (self.G3, 0.70)]), gr=pw(y, [(self.G0, 0.62), (0.4, 0.62), (self.G3, 0.56)]),
            tumble=0.06)
    def mat(self, kind, y):
        if kind == 'under': return 'trim'
        if kind == 'win' and self.G0 + 0.10 < y < self.G2 + 0.15 and not (0.06 < y < 0.14): return 'glass'   # side windows, B pillar
        if kind in ('edge', 'roof') and self.G0 + 0.04 < y < self.G1 - 0.02: return 'glass'                  # the windscreen
        if kind in ('edge', 'roof') and self.G2 + 0.06 < y < self.G3 - 0.10: return 'glass'                  # the hatch's window
        if kind == 'sill': return 'trim'
        if kind == 'side' and abs(y - self.axles[0]) > 0.47 and abs(y - self.axles[1]) > 0.47: return 'trim'  # the lower door rubbing strip
        return 'paint'
    def gapKinds(self, y):
        return ('side', 'crease', 'upper', 'shoulder') if -1.5 < y < 1.5 else ('deck', 'edge', 'roof')
car = Car()
body = K.loft(car, ns=140, gaps=(-0.74, 0.10, 0.95, -1.75, 1.84))

# the nose: a wide dark grille and air dam, round headlamps in square bezels, fogs; a bonnet vent; a light pod
nose_panel(car, (-0.48, 0.48), (0.50, 0.66), 'trim', end=-1)
nose_panel(car, (-0.70, 0.70), (0.26, 0.40), 'trim', end=-1)
for sx in (-1, 1):
    nose_panel(car, (sx * 0.52, sx * 0.76), (0.54, 0.68), 'headlight', end=-1)
    cyl((sx * 0.58, car.YF - 0.02, 0.34), 0.045, 0.03, 'headlight', rot=(math.pi / 2, 0, 0), verts=20)
box((0, car.YF + 0.06, 0.23), (0.74, 0.10, 0.012), 'trim', bevel=0.005)                              # the splitter
panel(car, -1.55, -1.10, 9.15, 9.85, 'trim', out=0.006, side=1)                                       # bonnet vents
panel(car, -1.55, -1.10, 9.15, 9.85, 'trim', out=0.006, side=-1)
box((0, car.YF + 0.30, 0.88), (0.66, 0.06, 0.012), 'trim', bevel=0.006)                               # the light pod
for k in range(4): cyl(((k - 1.5) * 0.32, car.YF + 0.25, 0.94), 0.075, 0.07, 'headlight', rot=(math.pi / 2 - 0.15, 0, 0), verts=24)
for k in range(4): part('torus', ((k - 1.5) * 0.32, car.YF + 0.22, 0.94), (1, 1, 1), (math.pi / 2 - 0.15, 0, 0), 'trim', 0, 2, major_radius=0.08, minor_radius=0.012, major_segments=24, minor_segments=6)
# the roof scoop, the hatch's wing on its end plates, the tail lamps, the exhaust out of the side
box((0, -0.05, 1.42), (0.22, 0.22, 0.04), 'paint', bevel=0.035, seg=3); box((0, -0.27, 1.42), (0.16, 0.008, 0.025), 'trim')
for sx in (-1, 1): box((sx * 0.64, car.G3 - 0.08, 1.30), (0.012, 0.18, 0.12), 'paint', bevel=0.006)
box((0, car.G3 - 0.05, 1.40), (0.66, 0.16, 0.014), 'paint', rot=(0.12, 0, 0), bevel=0.01)
box((0, car.G3 - 0.30, 1.36), (0.60, 0.10, 0.010), 'trim', rot=(0.05, 0, 0), bevel=0.006)
for sx in (-1, 1):
    nose_panel(car, (sx * 0.48, sx * 0.76), (0.84, 0.92), 'taillight', end=1)
    nose_panel(car, (sx * 0.48, sx * 0.76), (0.78, 0.84), 'indicator', end=1)
nose_panel(car, (-0.70, 0.70), (0.28, 0.44), 'trim', end=1)
cyl((0.84, 0.55, 0.30), 0.05, 0.22, 'chrome', rot=(0, math.pi / 2, 0), verts=16)
# mud flaps; mirrors; bonnet pins; tow straps
for yy in (car.axles[0] + 0.50, car.axles[1] + 0.50):
    for sx in (-1, 1): box((sx * 0.84, yy, 0.25), (0.14, 0.006, 0.15), 'mudflap')
for sx in (-1, 1):
    m = K.surf(car, car.G0 + 0.12, 6.5, sx); box((m.x + sx * 0.10, m.y, m.z + 0.08), (0.075, 0.05, 0.05), 'paint', bevel=0.025, seg=3)
    cyl((sx * 0.55, car.YF + 0.10, 0.84), 0.016, 0.02, 'chrome', verts=10)
    box((sx * 0.55, car.YR + 0.03, 0.40), (0.03, 0.01, 0.08), 'caliper')
K.cabin(car, car.G0 + 0.02, car.G2 + 0.2, 0.28, 0.76)
box((0, 0.42, 0.98), (0.62, 0.025, 0.025), 'steel' if 'steel' in K.M else 'grey')                    # the roll cage seen through the glass
for sx in (-1, 1): cyl((sx * 0.62, 0.42, 0.68), 0.02, 0.62, 'grey', verts=10)
for nm, x, y in (('wheel_fl', 0.830, -1.357), ('wheel_fr', -0.830, -1.357), ('wheel_rl', 0.830, 1.268), ('wheel_rr', -0.830, 1.268)):
    K.wheel(nm, x, y, car.wr, 0.27, style='rally', rimFrac=0.62, sidewallBulge=0.02)
K.finish(body)
import bpy
for o in bpy.data.objects:   # the rally wheels are white
    if o.name.startswith('wheel_'):
        for i, m in enumerate(o.data.materials):
            if m.name == 'rim': o.data.materials[i] = K.M['rimw']
args = sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else []
if args and args[0] == 'look': K.look(args[1])
