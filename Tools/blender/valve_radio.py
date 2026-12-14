"""Small walnut valve radio, in metres. Run with Blender like flat_props.py."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from flat_props import box, clear, cyl, finish

clear()
box("case", (.16,.38,.225), (0,0,.124), "Wood", .024, 5)
box("front surround", (.013,.348,.183), (.079,0,.127), "DarkWood", .006)
box("speaker cloth", (.006,.176,.148), (.086,-.073,.13), "Fabric", .002)
for i in range(9):
    box("grille", (.009,.007,.15), (.091,-.153+.020*i,.13), "Wood", .003)
box("dial bezel", (.012,.129,.066), (.089,.091,.163), "Metal", .004)
box("tuning scale", (.004,.116,.05), (.096,.091,.163), "Ceramic", .001)
for i in range(17):
    box("frequency", (.002,.0015,.019 if i%4==0 else .01), (.099,.041+.00625*i,.166), "Metal", 0)
box("needle", (.002,.002,.042), (.101,.078,.163), "DarkWood", 0)
for y in (.053,.129):
    cyl("collar", .025, .009, (.091,y,.079), "Metal", (0,math.pi/2,0))
    cyl("bakelite", .021, .021, (.105,y,.079), "DarkWood", (0,math.pi/2,0))
    box("index", (.002,.002,.012), (.116,y,.09), "Ceramic", 0)
for y in (-.139,.139):
    box("foot", (.11,.036,.018), (0,y,.009), "Metal", .004)
finish("SM_ValveRadio")
