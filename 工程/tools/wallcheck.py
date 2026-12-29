"""Check both wall footings and all twelve tower perimeters.
Reconstruct their nominal layout from the same control points, resolve
the nearest actual dressed-stone vertices, then intersect each segment
with every crossed edge and diagonal of the rendered terrain.
"""
from pathlib import Path
import numpy as np
from cliffcheck import m,pos,height,minimum_sink,build

import re
t=(Path(__file__).resolve().parents[1]/'src/land.hpp').read_text('utf-8').split('vector<V> cp={{')[1].split(';')[0]
cp=np.array([int(i) for i in re.findall(r'-?\d+',t)]).reshape(-1,3)
p=np.pad(cp,((1,1),(0,0)),mode="edge")
A,B,C,D=[p[i:i+26,None,:] for i in range(4)]
u=np.arange(16)[None,:,None]/16
line=(B+((C-A)+(A*2-B*5+C*4-D+(B*3-A-C*3+D)*u)*u)*(.5*u)).reshape(-1,3)
line=np.concatenate((line,cp[-1:]))
X,Y,Z=line.T
dX,dZ=np.gradient(X),np.gradient(Z)
s=np.hypot(dX,dZ)


indices=np.array([0,3,5,7,10,12,14,17,19,21,23,26])*16
core=np.isin(indices//16,[3,7,14,21])
r=(np.where(core,19.3,15.26)*.5+.41)+.111*(1.92+22.91)
front=-np.stack((dX,np.zeros_like(dX),dZ),1)/s[:,None]
side=np.stack((dZ,np.zeros_like(dX),-dX),1)/s[:,None]
sx,sz=np.array([[-1,-1],[-1,1],[1,1],[1,-1]]).T
ring=line[indices,None]+np.array([0,8.47-22.91,0])+r[:,None,None]*(front[indices,None]*sx[None,:,None]+side[indices,None]*sz[None,:,None])

idx0=np.flatnonzero(m==187)
l=pos[idx0].astype("d")

def actual(req):
    loc=(l[:,0]//8).astype(int)+10000*(l[:,2]//8).astype(int)
    order=loc.argsort()
    grid=loc[order]
    def one(v):
        key=int(v[0]//8)+10000*int(v[2]//8)
        candidates=order[np.searchsorted(grid,key):np.searchsorted(grid,key,side='right')]
        if len(candidates)==0:return np.full(3,np.nan)
        return l[candidates[np.square(l[candidates]-v).sum(1).argmin()]]
    out=np.array([one(t) for t in req.reshape(-1,3)]).reshape(req.shape)
    assert np.abs(out-req).max()<.0003, 'Wall registration differs from built vertices'
    return out
for k in [-1,1]:
 pts=np.stack((X+k*dZ/s*6.23,Y-9.53,Z-k*dX/s*6.23),axis=-1)
 hull=actual(pts)
 sink=minimum_sink(hull[:-1],hull[1:])
 print('Wall %+d, %d edges, shallowest embed %.4f m'%(k,len(hull)-1,sink))
 assert sink>1

tower=actual(ring)
roof=[minimum_sink(q) for q in tower]
print('Towers %d, %d edges, shallowest embed %.4f m'%(len(roof),4*len(roof),min(roof)))
assert len(roof)==12 and min(roof)>1
u,v=np.mgrid[91:101.3:.1,-339.56:-330.39:.1]
margin=5.14-np.max(height(u,v))
print('Clearance at the east tunnel, sampled grid, %.3f m'%margin)
assert margin>.3
np.savetxt(build/'bastions.csv',np.array([indices//16,roof]).T,fmt='%d,%.6f',header='control_point,min_embed_m',comments='')
