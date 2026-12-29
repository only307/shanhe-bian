"""Inspect the actual triangle mesh. Run after build.ps1 all, without the game."""
import csv
from pathlib import Path
import sys
import numpy as np

root = Path(__file__).resolve().parents[2]
build = root / '制作记录' / 'build'
p = Path(sys.argv[1]) if len(sys.argv)>1 else root / '交付' / '山河彼岸' / 'data' / 'valley.bin'
with p.open('rb') as file:
    ver, n, ind, count, coll = map(int, np.fromfile(file, '<u4', 5))
verts = np.memmap(p, mode='r', offset=20, dtype=[('p','<3f4'), ('normal','3u1'), ('mat','u1'),
                   ('col','4u1'), ('uv','<2f4'), ('irr','4u1')], shape=n)
idx = np.memmap(p, mode='r', offset=20+verts.nbytes, dtype='<u4', shape=ind)
batches = np.memmap(p, mode='r', offset=20+verts.nbytes+idx.nbytes, dtype=[('c','<3f4'),
                  ('half','<3f4'), ('offset','<u4'), ('count','<u4'), ('flags','<u4')], shape=count)
m = verts['mat']
pos = verts['p']
assert np.array_equal(idx[:6], [0,32,1,32,33,1])
# Shared border vertices are present twice in the binary.
t = np.r_[np.arange(32*32).reshape(32,32)[:,:31].flatten(),1023]
terrain = pos[:1024**2].reshape(32,32,32,32,3).transpose(0,2,1,3,4).reshape(1024,1024,3)[np.ix_(t,t)]
xs, zs, elev = terrain[0,:,0].astype(float), terrain[:,0,2].astype(float), terrain[:,:,1].astype(float)

def height(x,z):
    i = (np.searchsorted(xs,x)-1).clip(0,len(xs)-2)
    j = (np.searchsorted(zs,z)-1).clip(0,len(zs)-2)
    a = (x-xs[i])/(xs[i+1]-xs[i])
    b = (z-zs[j])/(zs[j+1]-zs[j])
    return np.where(a+b<=1, elev[j,i]*(1-a-b)+elev[j,i+1]*a+elev[j+1,i]*b,
                    elev[j+1,i+1]*(a+b-1)+elev[j+1,i]*(1-a)+elev[j,i+1]*(1-b))

def minimum_sink(ring,endpoints=None):
    # Split each straight bottom edge at gridlines, then at cell diagonals.
    # The gap is linear within each subsegment, hence testing endpoints suffices.
    P = ring.astype(float)
    Q = np.roll(P,-1,axis=0) if endpoints is None else endpoints.astype(float)
    steps = [P]
    for g,k in [(xs,0),(zs,2)]:
        lo = np.searchsorted(g,np.minimum(P[:,k],Q[:,k]),side='right')
        hi = np.searchsorted(g,np.maximum(P[:,k],Q[:,k]))
        for n in range(max(0,int(max(hi-lo)))):
            sel = lo+n < hi
            u = (g[lo[sel]+n]-P[sel,k])/(Q[sel,k]-P[sel,k])
            steps.append(P[sel]+(Q[sel]-P[sel])*u[:,None])
    # For each potentially touched cell solve for the intersection with
    # its diagonal, parametrised by (x-x0)/dx + (z-z0)/dz == 1.
    left = np.searchsorted(xs,np.minimum(P[:,0],Q[:,0]))-1
    right = np.searchsorted(xs,np.maximum(P[:,0],Q[:,0]))-1
    low = np.searchsorted(zs,np.minimum(P[:,2],Q[:,2]))-1
    high = np.searchsorted(zs,np.maximum(P[:,2],Q[:,2]))-1
    for a in range(1+max(right-left)):
        for b in range(1+max(high-low)):
            sel = (left+a<=right)&(low+b<=high)
            i, j = left[sel]+a, low[sel]+b
            A, V = P[sel], Q[sel]-P[sel]
            wx, wz = xs[i+1]-xs[i], zs[j+1]-zs[j]
            with np.errstate(invalid='ignore',divide='ignore'):
                u = (1-(A[:,0]-xs[i])/wx-(A[:,2]-zs[j])/wz)/(V[:,0]/wx+V[:,2]/wz)
            go = (u>0)&(u<1)
            steps.append(A[go]+V[go]*u[go,None])
    cloud = np.vstack(steps)
    x,y,z = cloud.T
    return float((height(x,z)-y).min())

def mural():
    groups=0
    for i,b in enumerate(batches):
        f=int(b['offset'])
        first=idx[f]
        if m[first]!=30 or verts['col'][first,3] not in (3,4):continue
        tri=idx[f:f+int(b['count'])].reshape(-1,3)
        p,q,r=pos[tri].astype('d').transpose(1,0,2)
        cross=np.cross(q-p,r-p)
        area=np.linalg.norm(cross,axis=1)
        surface=np.abs(cross@np.array([.390731,0,.920505]))
        edges=np.column_stack((tri.ravel(),np.roll(tri,-1,axis=1).ravel()))
        pairs,count=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
        u,v=pairs[count==1].T
        sink=minimum_sink(pos[u],pos[v])
        print('Li valley',i,'triangles',len(tri),'boundary edges',len(u),'margin %.4f m'%sink,
                'projected %.4f'%surface.min(),'longest %.2f'%np.linalg.norm(pos[edges[:,0]]-pos[edges[:,1]],axis=1).max())
        assert sink>.16 and area.min()>.001 and surface.min()>.001 and count.max()==2
        assert len(u)>0
        groups+=1
    assert groups==2

def columns():
    forms = {52500:100,7800:40,1584:16}
    for bi,b in enumerate(batches):
        size = int(b['count'])
        if size not in forms:
            continue
        lo = int(b['offset'])
        first = int(np.min(idx[lo:lo+size]))
        if m[first] != 30:
            continue
        N = forms[size]
        ring = pos[first:first+N]
        assert np.allclose(ring[0],pos[first+N],atol=1.e-4)
        yield bi, first, N, *map(float,b['c'][[0,2]]), minimum_sink(ring)

def report():
    rows = list(columns())
    print(f'Sandstone columns {len(rows)}, bottom edges {sum(r[2] for r in rows)}, '
          f'exposed {sum(r[-1]<0 for r in rows)}, minimum sink {min(r[-1] for r in rows):.4f} m')
    with (build/'columns.csv').open('w',encoding='utf-8-sig',newline='') as out:
        csv.writer(out).writerows([['batch','first_vertex','sides','center_x','center_z','minimum_sink_m'],*rows])
    assert len(rows)>0 and min(r[-1] for r in rows)>0, 'Unseated foot'


def rocks():
    """Recognise the exact scan index streams carried by the world compiler."""
    models={}
    with (build/'fieldwork.src').open('rb') as file:
        count=int(np.fromfile(file,'<u4',1)[0])
        for i in range(count):
            nv,ni=map(int,np.fromfile(file,'<u4',2))
            file.seek(12+52*nv,1)
            faces=np.fromfile(file,'<u4',ni)
            if 12<=i<=20:
                models[i]=(faces,nv)
    init=m[idx[::3]]
    target=(init>=167)&(init<=169)
    start=np.flatnonzero(target&~np.r_[False,target[:-1]])*3
    stop=(np.flatnonzero(target&~np.r_[target[1:],False])+1)*3
    for lo,hi in zip(start,stop):
        while lo<hi:
            for i,(ix,nv) in models.items():
                shift=int(idx[lo])-int(ix[0])
                if not np.array_equal(ix[:13]+shift,idx[lo:lo+13]):
                    continue
                if not np.array_equal(ix+shift,idx[lo:lo+len(ix)]):
                    continue
                q=pos[shift:shift+nv]
                if q.size:
                    yield lo,i,q,ix
                lo+=len(ix)
                break
            else:
                raise ValueError('Unknown mesh at index '+str(lo))
def through(first,second):
    # Test the three edges of each triangle against its opposite triangle.
    a,b,c=second.transpose(1,0,2)
    d,e=b-a,c-a
    for j in range(3):
        o=first[:,j]
        direction=first[:,(j+1)%3]-o
        u=np.cross(direction,e)
        v=(o-a)
        det=(d*u).sum(1)
        w=np.cross(v,d)
        with np.errstate(invalid='ignore',divide='ignore'):
            s=(v*u).sum(1)/det
            t=(direction*w).sum(1)/det
            length=(e*w).sum(1)/det
        if ((s>=0)&(t>=0)&(s+t<=1)&(length>=0)&(length<=1)).any():return True
    return False
def present(mesh,srf,boundA,boundB):
    a,b=mesh.min(axis=(0,1)),mesh.max(axis=(0,1))
    sub=srf[((boundA<b)&(boundB>a)).all(axis=1)]
    if not len(sub):return False
    ia,ib=np.nonzero(((mesh.min(1)[:,None,:]<=sub.max(1))&(mesh.max(1)[:,None,:]>=sub.min(1))).all(axis=2))
    if len(ia)==0:return False
    return through(mesh[ia],sub[ib]) or through(sub[ib],mesh[ia])

def shoals():
    groups=0
    for i,b in enumerate(batches):
        start=int(b['offset'])
        first=idx[start]
        if b['flags']&16 or m[first]!=26 or pos[first,0]>-200 or pos[first,2]<20:continue
        tri=idx[start:start+int(b['count'])].reshape(-1,3)
        p,q,r=pos[tri].astype('d').transpose(1,0,2)
        edges=np.column_stack((tri.ravel(),np.roll(tri,-1,axis=1).ravel()))
        pairs,count=np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
        u,v=pairs[count==1].T
        sink=minimum_sink(pos[u],pos[v])
        ny=np.cross(q-p,r-p)[:,1].min()
        X,Y,Z=pos[np.unique(tri)].astype(float).T
        D=-.920505*X+.390731*Z
        U=.390731*X+.920505*Z
        offset=U-(31*np.sin(.016*D-2.04)+6.53*np.sin(.041*D)+.027*D*np.sin(.025*D))
        print('Li bank',i,'triangles',len(tri),'boundary edges',len(u),'margin %.4f m'%sink,
                'min Y cross %.5f'%ny,'channel %.3f m'%np.abs(offset).min())
        assert ny>.002 and sink>.126 and np.abs(offset).min()>14
        groups+=1
    assert groups==2

def waterline():
    fac=idx.reshape(-1,3)
    first=fac[:,0]
    near=(m[first]==30)&(np.abs(pos[first,0])<80)&(pos[first,2]<260)&(pos[first,1]<32)
    walls=pos[fac[near]].astype(float)
    low,high=walls.min(1),walls.max(1)
    rows=[]
    for lo,i,q,ix in rocks():
        x,y,z=q.mean(0)
        delta=-29<x<0 and 143<z<216
        slope=69<x<167 and -28<z<20
        if not (delta or slope):
            continue
        gap=q[:,1]-height(q[:,0].astype(float),q[:,2].astype(float))
        terrain=bool(gap.min()<=0<=gap.max())
        pillar=bool(delta and present(q[ix.reshape(-1,3)].astype(float),walls,low,high))
        rows.append(['cliff' if delta else 'saddle',lo,i,x,y,z,gap.min(),gap.max(),int(terrain),int(pillar)])
    with (build/'lakeside-rocks.csv').open('w',encoding='utf-8-sig',newline='') as out:
        csv.writer(out).writerows([['zone','first_index','mesh','x','y','z','gap_min','gap_max','on_ground','on_rock'],*rows])
    for where in ('cliff','saddle'):
        group=[r for r in rows if r[0]==where]
        missing=sum(not any(r[-2:]) for r in group)
        print(where,'stones',len(group),'on terrain',sum(r[-2] for r in group),
              'on crag',sum(r[-1] for r in group),'not supported',missing)
        assert group and not missing

def dune_edges():
    caps = [idx[int(b['offset']):int(b['offset'])+int(b['count'])] for b in batches[1024:] if b['flags'] & 16]
    faces = np.concatenate(caps).reshape(-1,3)
    edges = np.stack((faces,np.roll(faces,-1,axis=1)),axis=-1).reshape(-1,2)
    edges,counts = np.unique(np.sort(edges,axis=1),axis=0,return_counts=True)
    a,b = edges[counts==1].T
    assert counts.max()==2 and a.size
    sink = min(minimum_sink(pos[a],pos[b]),minimum_sink(pos[b],pos[a]))
    print(f'Dune infill faces {len(faces)}, perimeter edges {a.size}, minimum sink {sink:.4f} m')
    with (build/'dune-edges.csv').open('w',encoding='utf-8-sig',newline='') as out:
        csv.writer(out).writerows([['faces','perimeter_edges','min_embed_m'],[len(faces),a.size,sink]])
    assert sink>0, 'Open perimeter on dune insert'

def root_survey():
    with (build/'roots.csv').open() as f:
        data=next(csv.DictReader(f))
    a,b=int(data['first']),int(data['stop'])
    assert 0<a<b<len(verts)
    # Re-extract endpoints from the released atlases, independently of
    # the build tool's terrain evaluator. Walk the actual triangle axes.
    k=np.arange(a,b)
    uv=verts['uv'][k]
    k=k[(uv[:,0]==0)&(uv[:,1]==0)]
    info=[]
    for layered,file,width,total,expected in [
        (False,'forest.bin',384,32,'profiles'),(True,'woodland.bin',320,63,'depthTrees')]:
        alpha=np.memmap(p.parent/file,mode='r',dtype='u1',shape=(total,width,width,4))[:,:,:,3]
        loc=np.zeros((total,2))
        for layer in range(total):
            if layered and layer%3!=1:continue
            y,x=np.where(alpha[layer]>=(48 if layered else 74))
            loc[layer]=((np.mean(x[y>=y.max()-2])+.5)/width,(y.max()+.5)/width)
        tags=verts['col'][k,3] if layered else m[k].astype('i')-60
        valid=((m[k]==176)&(tags%3==1)&(tags<63)) if layered else ((tags>=0)&(tags<32))
        t=k[valid]
        assert len(t)==int(data[expected])>0
        tc=loc[tags[valid]]
        root=pos[t].astype('d')+(pos[t+1]-pos[t])*tc[:,:1]+(pos[t+3]-pos[t])*tc[:,1:]
        delta=height(root[:,0],root[:,2])-root[:,1]
        print(f'{expected} {len(delta)}, exposed {sum(delta<=0)}, minimum embed {delta.min():.4f} m')
        info.append([file,len(t),sum(delta<=0),delta.min(),np.median(delta)])
        assert delta.min()>.006
    with (build/'tree-check.csv').open('w',encoding='utf-8-sig',newline='') as f:
        csv.writer(f).writerows([['atlas','trees','exposed','min_embed_m','median_embed_m']]+info)

if __name__=='__main__':
    root_survey()
    dune_edges()
    report()
    mural()
    shoals()
    waterline()

