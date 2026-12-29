"""Writer Deck V2. Millimetres, +Y toward keys, +Z toward reader."""
from manifold3d import Manifold as M, CrossSection as C, Error
import numpy as np
import struct
from pathlib import Path

OUT = Path(__file__).parent
W,H = 92.66,70.10
play = .55
X,Y = W+2*play,H+2*play
A,B = X+13,Y+5
plate = 14.1
battery = 23.72
seat = battery+2.0-plate
face = seat+plate+.65
rim = face+1.8
floor = 2.2
split = seat

def slab(w,h,z,t,r=0,x=0,y=0):
    p=C.square((w-2*r,h-2*r),True)
    if r: p=p.offset(r,circular_segments=48)
    return p.extrude(t).translate((x,y,z))

def bore(x,y,z,d,t):
    return M.cylinder(t,d/2,circular_segments=40).translate((x,y,z))

def save(name,obj):
    assert obj.status()==Error.NoError and len(obj.decompose())==1
    mesh=obj.to_mesh()
    tri=mesh.vert_properties[mesh.tri_verts,:3]
    normals=np.cross(tri[:,1]-tri[:,0],tri[:,2]-tri[:,0])
    lengths=np.linalg.norm(normals,axis=1)
    assert lengths.min()>0
    with (OUT/(name+'.stl')).open('wb') as f:
        f.write(struct.pack('<80sI',name.encode(),len(tri)))
        for n,t in zip(normals/lengths[:,None],tri):
            f.write(struct.pack('<12fH',*n,*t.flatten(),0))
    print(name,obj.bounding_box(),len(tri))
