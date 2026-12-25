"""Alpine wardrobe | OpenAI Codex assisted modelling, 25 Dec 2026.
Run with Python 3. No part of this offline tool runs in MountainCabin.
Coordinates are metres, Y up, doors face -Z.
"""
from math import cos, sin, pi, sqrt
from pathlib import Path
import json
import struct

positions, normals, colours, indices = [], [], [], []
walnut, cherry, oak = (.24,.095,.041), (.46,.196,.078), (.67,.36,.16)
shade, gold, teal = (.105,.045,.025), (.98,.63,.19), (.095,.34,.31)


def face(points, colour):
    """Split hard edges by assigning each polygon its own unit normal."""
    a, b, c = points[:3]
    u, v = [[x-y for x,y in zip(q,a)] for q in (b,c)]
    n = [u[1]*v[2]-u[2]*v[1], u[2]*v[0]-u[0]*v[2], u[0]*v[1]-u[1]*v[0]]
    length = sqrt(sum(x*x for x in n))
    base = len(positions)
    positions.extend(points)
    normals.extend([tuple(x/length for x in n)]*len(points))
    colours.extend([colour]*len(points))
    for j in range(1,len(points)-1):
        indices.extend((base,base+j,base+j+1))


def panel(x,y,z,w,h,d,colour,cut=.01,bevel=.008,angle=0):
    """Extrude an octagonal outline with a chamfer around its front."""
    def ring(inset,depth):
        a,b = w/2-inset,h/2-inset
        t = min(cut*.65 if inset else cut, .85*a, .85*b)
        return [(x+i*cos(angle)-j*sin(angle), y+i*sin(angle)+j*cos(angle),z+depth)
                for i,j in [(-a+t,-b),(a-t,-b),(a,-b+t),(a,b-t),
                            (a-t,b),(-a+t,b),(-a,b-t),(-a,-b+t)]]
    back, rim, front = ring(0,d/2),ring(0,-d/2+bevel),ring(bevel,-d/2)
    face(back,colour)
    face(front[::-1],colour)
    for p,q in ((back,rim),(rim,front)):
        for i in range(8):
            face([p[i-1],q[i-1],q[i],p[i]],colour)


def handle(x,y):
    """Turn a brass handle and mounting plate around the Z axis."""
    prev = None
    for z,r in [(-.58,.058),(-.602,.058),(-.612,.031),(-.652,.026),
                (-.672,.056),(-.706,.057),(-.727,.034)]:
        ring = [(x+r*cos(i*pi/8),y+r*sin(i*pi/8),z) for i in range(16)]
        if prev:
            for j in range(16):
                face([prev[j-1],ring[j-1],ring[j],prev[j]],gold)
        else:
            face(ring,gold)
        prev = ring
    face(prev[::-1],gold)


# Stepped crown, recessed case and a raised plinth.
panel(0,1.48,.03,2.56,2.62,.98,walnut,.045,.02)
for y,w,h,d,col in [(.19,2.67,.14,1.13,walnut),(.28,2.6,.05,1.08,oak),
                    (2.765,2.63,.07,1.09,oak),(2.85,2.74,.115,1.16,walnut),
                    (2.93,2.8,.055,1.2,cherry)]:
    panel(0,y,-.02,w,h,d,col,.025,.012)
for sign in (-1,1):
    x = .607*sign
    for z in (-.42,.39):
        panel(sign*1.12,.075,z,.19,.15,.18,walnut,.022,.014)
    panel(x,1.735,-.49,1.195,1.919,.118,cherry,.022,.018)
    panel(x,.53,-.5,1.195,.41,.125,cherry,.024,.014)
    panel(x,.53,-.567,1.07,.285,.047,oak,.035,.012)
    handle(x,.53)
    for y,h in [(1.155,.55),(2.03,1.04)]:
        panel(x,y,-.55,.975,h,.048,shade,.064,.012)
        panel(x,y,-.57,.941,h-.04,.046,oak,.06,.016)
        panel(x,y,-.59,.852,h-.124,.032,teal,.055,.009)
    # Compass inlay on each upper panel.
    for j in range(8):
        angle = j*pi/4
        radius = .214 if j%2==0 else .155
        panel(x+radius*cos(angle),2.03+radius*sin(angle),-.609,
              radius*1.34,.054,.014,gold,.023,.003,angle)
    panel(x,2.03,-.61,.107,.107,.018,oak,.009,.004,pi/4)
    handle(sign*.156,1.454)


def export(path):
    """Write an indexed, vertex-coloured glTF 2.0 binary with aligned buffers."""
    data = bytearray()
    views, accessors = [], []
    for rows in (positions,normals,colours,indices):
        scalar = rows is indices
        block = struct.pack('<%dI'%len(rows),*rows) if scalar else b''.join(
            struct.pack('<3f',*v) for v in rows)
        accessors.append(dict(bufferView=len(views),componentType=5125 if scalar else 5126,
                              count=len(rows),type='SCALAR' if scalar else 'VEC3'))
        views.append(dict(buffer=0,byteOffset=len(data),byteLength=len(block),
                          target=34963 if scalar else 34962))
        data.extend(block)
    accessors[0].update(min=list(map(min,zip(*positions))),max=list(map(max,zip(*positions))))
    primitive = dict(attributes=dict(POSITION=0,NORMAL=1,COLOR_0=2),indices=3)
    doc = dict(asset=dict(version='2.0',generator='make_wardrobe.py | Codex assisted'),
               scene=0,scenes=[dict(nodes=[0])],nodes=[dict(mesh=0)],
               meshes=[dict(name='Alpine wardrobe',primitives=[primitive])],
               accessors=accessors,bufferViews=views,buffers=[dict(byteLength=len(data))])
    header = json.dumps(doc,separators=(',',':')).encode()
    header += b' '*(-len(header)%4)
    path.write_bytes(struct.pack('<4sIII4s',b'glTF',2,28+len(header)+len(data),len(header),b'JSON')
                     +header+struct.pack('<I4s',len(data),b'BIN\0')+data)
    print(path,len(positions),'vertices',len(indices)//3,'triangles')


if __name__ == '__main__':
    export(Path(__file__).resolve().parents[1]/'models'/'alpine_wardrobe.glb')
