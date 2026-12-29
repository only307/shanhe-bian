"""Pose the five pasture meshes once with libigl, then export for the C++ baker.

Normal builds only decode the supplied NPZ. Optional --prepare after changing
the source herd needs scipy and the MPL-2.0 libigl Python bindings (2.6.3).
https://libigl.github.io/libigl/tutorial/#as-rigid-as-possible
"""
import hashlib
import json
import struct
import sys
from pathlib import Path
import numpy as np

root=Path(__file__).resolve().parents[2]
work=root/'制作记录/build'
raw=root/'工程/raw/data/flock'
# Pitch (radians), grazing reach and muzzle clearance in animal heights.
handles={132:(.878,.605,.093),133:(.882,.603,.086),134:(1.275,.558,.054),
         135:(1.161,.543,.059),137:(.771,.517,.068)}

def sources():
    with (work/'models.src').open('rb') as f:
        for k in range(130,130+int(np.fromfile(f,'u4',1)[0])):
            nv,count,a,b,c=struct.unpack('<IIfff',f.read(20))
            pts=np.fromfile(f,'f4',nv*8).reshape(-1,8)
            indices=np.fromfile(f,'u4',count).reshape(-1,3)
            if k in handles:
                yield k,pts,indices,np.array([a,b,c])
                
def fit(k,pts,faces,dims,steps=12):
    import igl
    from scipy.sparse import coo_matrix
    from scipy.sparse.csgraph import connected_components
    sheep=k<134
    yak=k==137
    d=1.37/1.016 if sheep else 2.63/2.19
    scale=np.array([1/dims[1],1/dims[1],d/dims[2]])
    base=pts[:,:3]*scale
    # Merge UV islands only while solving. Normals remain separate at creases.
    _,indices,back=np.unique(base.round(6),axis=0,return_index=True,return_inverse=True)
    back=back.ravel()
    X=base[indices]
    F=back[faces]
    A,B,C=X[F].transpose(1,0,2)
    area=np.linalg.norm(np.cross(B-A,C-A),axis=1)
    F=F[area>1.e-9].astype(np.int64)
    n=len(X)
    i=F.ravel()
    j=np.roll(F,1,axis=1).ravel()
    g=coo_matrix((np.ones(len(i)),(i,j)),shape=(n,n))
    _,lab=connected_components(g,directed=False)
    keep=lab==np.argmax(np.bincount(lab))
    y=X[:,1]
    s=X[:,2]/d
    # Hooves and the back are constrained to the bind pose. Bring the
    # muzzle forward along an arc so the jaw never passes through the chest.
    if sheep:
        head=(s+.113*(y-.81)>.326)&(y>.691)
    elif yak:
        head=(s>.294)&(y>.558)
    else:
        head=(s+.085*(y-.817)>.375)&(y>.664)
    body=(s<(-.017 if sheep else -.008 if yak else -.063))|(y<(.251 if sheep else .252))
    fixed=np.flatnonzero(head|body|~keep).astype(np.int32)
    data=igl.ARAPData()
    data.max_iter=24
    data.energy=igl.ARAP_ENERGY_TYPE_SPOKES_AND_RIMS
    igl.arap_precomputation(X,F,3,fixed,data)
    tilt,reach,lo=handles[k]
    bottom=X[:,1]*np.cos(tilt)-X[:,2]*np.sin(tilt)
    p=X[np.argmin(np.where(head,bottom,1.e9))]
    rays=X[i]-X[j]
    rest=pts[:,3:6]/scale
    rest/=np.maximum(1e-10,np.linalg.norm(rest,axis=1,keepdims=True))
    previous=X
    keys=[np.column_stack((X[back],rest))]
    for t in np.arange(1,steps+1)/steps:
        a=t*tilt
        cc=np.cos(a)
        ss=np.sin(a)
        r=X.copy()
        r[head,2]=p[2]+(reach-p[2])*t+(X[head,2]-p[2])*cc+(X[head,1]-p[1])*ss+(.10 if sheep else .136)*np.sin(t*np.pi)
        r[head,1]=p[1]+(lo-p[1])*t+(X[head,1]-p[1])*cc-(X[head,2]-p[2])*ss
        U=igl.arap_solve(r[fixed],data,previous)
        # Best local rotation transfers the sculpted source normals.
        # Never average across a UV seam or flip the tangent frame.
        H=np.zeros((n,3,3))
        bands=(U[i]-U[j])[:,:,None]*rays[:,None,:]
        np.add.at(H,i,bands)
        np.add.at(H,j,bands)
        L,_,R=np.linalg.svd(H)
        L[:,:,2]*=np.sign(np.linalg.det(L@R))[:,None]
        rotate=(L@R)[back]
        normals=(rotate@rest[:,:,None])[:,:,0]
        keys.append(np.column_stack((U[back],normals)))
        previous=U
    original=np.linalg.norm(rays,axis=1)
    ratio=np.linalg.norm(previous[i]-previous[j],axis=1)/original
    result=np.array(keys,dtype='<f4')
    assert np.isfinite(result).all() and np.min(np.linalg.norm(result[:,:,3:],axis=2))>.98
    print('  %d: %d keys. Edges outside [0.67, 1.5] times rest length: %.2f%%'%
        (k,len(keys),100*np.mean((ratio<.67)|(ratio>1.5))))
    return result

def prepare():
    keys={}
    info={'solver':'libigl 2.6.3, ARAP spokes and rims, 24 iterations',
          'references':'https://github.com/libigl/libigl-python-bindings',
          'sources':'Mint CC0 meshes in raw/data/harbour. See tools/models.py',
          'steps':12,'parameters':handles,'meshes':{}}
    for k,pts,faces,dims in sources():
        pose=fit(k,pts,faces,dims)
        keys['pose'+str(k)]=pose
        keys['bind'+str(k)]=(pts[:,:3]/dims).astype('f4')
        info['meshes'][str(k)]={'faces':len(faces),'vertices':len(pts),
            'indices_sha256':hashlib.sha256(faces.tobytes()).hexdigest(),
            'pose_sha256':hashlib.sha256(pose.tobytes()).hexdigest()}
    np.savez_compressed(raw/'poses.npz',**keys)
    (raw/'poses.json').write_text(json.dumps(info,indent=2)+'\n',encoding='utf8',newline='\n')

def export():
    info=json.loads((raw/'poses.json').read_bytes())
    with np.load(raw/'poses.npz',allow_pickle=False) as data,(work/'pose.src').open('wb') as file:
        for k,pts,faces,dims in sources():
            key='pose'+str(k)
            pose=data[key]
            checks=info['meshes'][str(k)]
            assert hashlib.sha256(pose.tobytes()).hexdigest()==checks['pose_sha256']
            error='Herd topology changed. Run graze.py --prepare after building the new models.'
            assert pose.shape==(13,len(pts),6),error
            assert np.max(abs(pts[:,:3]/dims-data['bind'+str(k)]))<1.e-5,error
            assert hashlib.sha256(faces.tobytes()).hexdigest()==checks['indices_sha256'],error
            file.write(struct.pack('<III',k-130,len(pts),len(pose)))
            file.write(pose.tobytes())

if __name__=='__main__':
    if '--prepare' in sys.argv:
        prepare()
    export()
