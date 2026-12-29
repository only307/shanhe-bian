"""Select actual leaf sprays from glTF tree crowns by stratified spatial sampling.
Low branches retain their source world coordinates. Only opaque wood is reduced
with meshoptimizer. Every selected spray keeps its four source texture corners.
"""
from pathlib import Path
import ctypes as ct, struct
import numpy as np
from nursery import work

def simplify(v, idx, target):
    lib = ct.CDLL(str(work/'optimize.dll'))
    op = lib.reducePrimitive
    op.argtypes = [ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint]
    op.restype = ct.c_uint
    pos = np.zeros((len(v),8),np.float32)
    pos[:,:3] = v[:,:3]
    # Bark in the distant canopy uses averaged vertex reflectance.
    pos[:,3:6] = v[:,3:6] * .31
    idx0 = np.empty_like(idx)
    count = op(pos.ctypes.data,len(v),idx.ctypes.data,len(idx),idx0.ctypes.data,target*3)
    keep, remap = np.unique(idx0[:count],return_inverse=True)
    return np.ascontiguousarray(v[keep]), np.ascontiguousarray(remap, dtype='<u4')

def sprays(v, idx, budget, seed):
    tiles = v.reshape(-1,4,12)
    assert np.all(np.ptp(idx.reshape(-1,3)//4,axis=1)==0)
    centres = tiles[:,:,:3].mean(1)
    span = np.ptp(tiles[:,:,:3],axis=1)
    size = np.linalg.norm(span,axis=1)
    # Grow a maximal sample on the outside of each crown and throughout its
    # depth. Jittered importance weights retain the shape of lateral branches.
    rng = np.random.default_rng(seed)
    score = np.clip(size/np.mean(size),.53,1.47)*rng.uniform(.71,1.22,len(centres))
    distance = np.full(len(centres),np.inf)
    index = int(centres[:,1].argmax())
    sel = []
    for repeat in range(budget):
        sel.append(index)
        diff = centres-centres[index]
        distance = np.minimum(distance,np.einsum('ij,ij->i',diff,diff))
        index = int((distance*score).argmax())
    tiles = tiles[sel].copy()
    center = centres[sel,None,:]
    # The selected branch clusters catch roughly half the original projected
    # leaf area and leave small holes for late sunshine.
    scale = min(3.09,(len(centres)/budget)**.5*.677)
    spread =  rng.uniform(.81,1.17,(len(tiles),1,1))
    tiles[:,:,:3] = center+(tiles[:,:,:3]-center)*scale*spread
    order = np.uint32([0,1,3,0,3,2])[None,:]+np.arange(len(tiles),dtype='<u4')[:,None]*4
    return np.ascontiguousarray(tiles.reshape(-1,12)),order.ravel()

def compile():
    with (work/'nursery.src').open('rb') as f, (work/'branches.src').open('wb') as dest:
        assert struct.unpack('<I',f.read(4))[0]==18
        ids = (0,1,3,4,5,6)
        dest.write(struct.pack('<I',len(ids)))
        for j in range(7):
            nv,ni,nl,nn=struct.unpack('<4I',f.read(16))
            v = np.fromfile(f,'<f4',nv*12).reshape(-1,12)
            i = np.fromfile(f,'<u4',ni)
            q = np.fromfile(f,'<f4',nl*12).reshape(-1,12)
            faces = np.fromfile(f,'<u4',nn)
            if j not in ids:continue
            v,i=simplify(v,i,188)
            q,faces=sprays(q,faces,261 if j!=6 else 220,2154+j)
            dest.write(struct.pack('<4I',len(v),len(i),len(q),len(faces)))
            for array in (v,i,q,faces):array.tofile(dest)
            print('Crown',j,len(i)//3,'branch triangles,',len(q)//4,'sprays')

if __name__=='__main__':compile()

