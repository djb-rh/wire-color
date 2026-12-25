"""List every solid in a STEP file with its bounding box in mm, largest first.

    python -I tools/step_parts.py <file.step>     (needs cadquery-ocp)
"""
import sys
from OCP.STEPControl import STEPControl_Reader
from OCP.TopExp import TopExp_Explorer
from OCP.TopAbs import TopAbs_SOLID
from OCP.Bnd import Bnd_Box
from OCP.BRepBndLib import BRepBndLib
from OCP.GProp import GProp_GProps
from OCP.BRepGProp import BRepGProp


def bbox(shape):
    b = Bnd_Box()
    BRepBndLib.AddOptimal_s(shape, b, False, False)
    lo, hi = b.CornerMin(), b.CornerMax()
    return lo.X(), lo.Y(), lo.Z(), hi.X(), hi.Y(), hi.Z()


r = STEPControl_Reader()
if r.ReadFile(sys.argv[1]) != 1:
    sys.exit("cannot read " + sys.argv[1])
r.TransferRoots()
shape = r.OneShape()
x0, y0, z0, x1, y1, z1 = bbox(shape)
print("ALL    x %7.2f %7.2f  y %7.2f %7.2f  z %6.2f %6.2f   (%.2f x %.2f x %.2f)"
      % (x0, x1, y0, y1, z0, z1, x1 - x0, y1 - y0, z1 - z0))
rows = []
ex = TopExp_Explorer(shape, TopAbs_SOLID)
while ex.More():
    s = ex.Current()
    p = GProp_GProps()
    BRepGProp.VolumeProperties_s(s, p)
    rows.append((p.Mass(),) + bbox(s))
    ex.Next()
rows.sort(key=lambda t: -t[0])
print("SOLIDS", len(rows))
for v, x0, y0, z0, x1, y1, z1 in rows:
    print("vol %8.2f  x %7.2f %7.2f  y %7.2f %7.2f  z %6.2f %6.2f   (%.2f x %.2f x %.2f)"
          % (v, x0, x1, y0, y1, z0, z1, x1 - x0, y1 - y0, z1 - z0))
