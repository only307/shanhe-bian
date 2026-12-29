"""Check the actual landmark foundations and the ring's support chain."""
import numpy as np
from cliffcheck import batches, idx, pos, verts, minimum_sink, build, height
S=1.82
Y=S*.916
theta=np.radians(-157.)
sn,cs=np.sin(theta),np.cos(theta)
def ground(P):
    x,y,z=P.astype('d').T
    return np.stack([(x*cs-z*sn)/S,(x*sn+z*cs)/S],axis=-1)
def batch(k):
    b=batches[k]
    off=int(b['offset'])
    ix=idx[off:off+int(b['count'])]
    return np.arange(ix.min(),ix.max()+1)
def measure(P):
    return minimum_sink(P.reshape(-1,3),np.roll(P,-1,axis=1).reshape(-1,3))
first=np.flatnonzero((batches['flags']&4096)!=0).item()
rows=np.flatnonzero((batches['flags']==65537))
end=rows[-1]+1
parts=batch(end)
pavement=batch(first+4)
slabs=pos[pavement[:192]].reshape(4,2,24,3)[:,:,0:8].astype('d')
piers=[measure(q[None,0,4:]) for q in slabs]
print('Four supports on the skyline, bottom edge minimum depths in metres:',np.round(piers,4))
start=rows[0]
def planters(r):
    ids=np.concatenate([batch(k-1) for k in r])
    sel=ids[np.all(verts['col'][ids,:3]==[163,162,156],axis=1)].reshape(-1,24)
    P=pos[sel[:,4:8]]
    print('Planters',len(P),'minimum depth',round(measure(P),4))
    return P
wells=planters(rows[:8])
terraces=planters(rows[8:])
assert min(piers)>.25 and np.all(slabs[:,0,0,1]>slabs[:,1,4,1])
assert measure(wells)>.035 and measure(terraces)>.035
base=pos[parts]
granite=np.flatnonzero((verts['col'][parts,:3]==[163,162,156]).all(1))
segments=np.split(granite,np.flatnonzero(np.diff(granite)>1)+1)
def groups(n,k):
    indices=np.array([q for q in segments if len(q)==n])
    assert indices.shape==(k,n)
    return indices
# Actual bottom caps of the pavement and lift cores.
disc=base[194:290]
shafts=base[groups(24,4)][:,4:8]
print("Tarmac footing %.4f m, four lift core footings %.4f m"%(minimum_sink(disc),measure(shafts)))
assert minimum_sink(disc)>.5 and measure(shafts)>.15
pedestals=groups(50,18)
rings=base[pedestals][:,26:38,:]
roadtop=base[290:386]
road=ground(roadtop)
centre=road.mean(0)
inner=np.linalg.norm(road-centre,axis=1).min()*np.cos(np.pi/len(road))
margin=(inner-np.linalg.norm(ground(rings.reshape(-1,3))-centre,axis=1).max())*S
depth=roadtop[:,1].min()-rings[:,:,1].max()
posts=base[pedestals[:,0:1]+50+np.arange(0,20,2)]
tops=base[pedestals][:,38:50]
offset=np.max(np.linalg.norm((posts.mean(1)-tops.mean(1))[:,::2],axis=1))
assert depth>.1 and margin>.32 and offset<.002 and np.min(tops[:,:,1])-np.max(posts[:,:,1])>.1
print("18 piers sit %.4f m inside the curb, embed %.4f m, max horizontal shaft offset %.3f mm"%(margin,depth,1000*offset))
# A ring of 108 granite panels closes without a crack. Both ends of the
# four short access bridges have to reach into the deck and the lift core.
deck=base[groups(4,108)]
seam=np.max(np.linalg.norm(deck[:,1:3]-np.roll(deck,-1,axis=0)[:,[0,3]],axis=2))
assert seam<.002
print("108 spans, max endpoint deviation %.3f mm"%(seam*1e3))
# Check the upper terrace and the hall against the finished top surface of
# the tower base, and the three leg sockets against the broader apron.
def seat(q,platform):
    p=ground(q.reshape(-1,3))
    corners=ground(platform[:4])
    gap=np.minimum(p-corners.min(0),corners.max(0)-p).min()*S
    overlap=platform[0,1]-q[...,1].max()
    assert gap>.1 and overlap>.13
    return float(gap),float(overlap)
sockets=base[groups(98,3)][:,50:74]
hall=base[groups(258,1)][:,130:194]
print("Footings, apron side and vertical overlap %.4f / %.4f m"%seat(sockets,slabs[0,0]))
print("Hall, podium side and vertical overlap %.4f / %.4f m"%seat(hall,slabs[0,1]))
profile=np.fromfile(build/'woodland.src',dtype='<6f4').astype('d')
trees=np.concatenate([batch(k) for k in rows]).reshape(-1,12)[:,4:8]
q=pos[trees].astype('d')
low,high=profile[verts['col'][trees[:,0],3]//3,2:4].T
roots=q.mean(1)-(q[:,0]-q[:,3])*(.5*(high+low)/(high-low))[:,None]
lots=np.loadtxt(build/'streetlots.csv',delimiter=',',skiprows=1)
rootSD=ground(roots)*S
def distances(points):
    rel=np.maximum(lots[None,:,:2]-points[:,None,:],points[:,None,:]-lots[None,:,2:])
    return np.linalg.norm(np.maximum(0,rel),axis=2).min(1)
treegap=distances(rootSD)
print("Across %d lots, %d tree centres, nearest lot boundary %.4f m"%(len(lots),len(roots),treegap.min()))
assert treegap.min()>1.1

spl=len(rows[8:])*2
regular=roots[:-spl]
cap=np.stack([batch(j-1)[48:52] for j in rows[8:]])
buried=height(regular[:,0],regular[:,2])-regular[:,1]
rim=pos[cap][:,:,1].min(1)-roots[-spl:,1].reshape(-1,2).max(1)
assert min(buried.min(),rim.min())>.18
print("Street tree anchor depth %.4f m, terrace tree anchor depth %.4f m"%(buried.min(),rim.min()))
# The deliberately oversized setback lots are for tree planting only.
# For lifts and the roundabout use the projected, built triangle mesh.
lo=int(batches[first+4]['offset']);hi=int(batches[start-1]['offset'])
tri=ground(pos[idx[lo:hi]]).reshape(-1,3,2)
sel=np.maximum(np.maximum(tri.min(1)-centre,centre-tri.max(1)),0)
tri=tri[np.linalg.norm(sel,axis=1)<47]
edges=np.roll(tri,-1,axis=1)-tri
d2=np.maximum(1e-10,np.sum(edges*edges,axis=2))
q=centre-tri
proj=np.clip(np.sum(q*edges,axis=2)/d2,0,1)
clearance=(np.min(np.linalg.norm(q-edges*proj[:,:,None],axis=2))-np.linalg.norm(road-centre,axis=1).max())*S
normal=edges[:,:,::-1]*np.array([1,-1])/np.sqrt(d2[:,:,None])
coords=np.einsum('bai,bji->baj',normal,tri)
at=np.einsum('bai,i->ba',normal,centre)
diff=np.maximum(coords.min(2)-at,at-coords.max(2))
outside=np.maximum(diff.max(1),np.max(sel[np.linalg.norm(sel,axis=1)<47],axis=1))
assert np.min(outside)>0 and clearance>.25
def separation(t):
    corners=ground(t)
    lower=np.einsum('bai,ji->baj',normal,corners)
    gap=np.maximum(coords.min(2)-lower.max(2),lower.min(2)-coords.max(2))
    axes=np.maximum(tri.min(1)-corners.max(0),corners.min(0)-tri.max(1))
    return np.min(np.maximum(gap.max(1),axes.max(1)))*S
lifts=[separation(core) for core in shafts]
print("Clear span from road to buildings %.4f m, guaranteed lift separation in plan"%clearance,np.round(lifts,4))
assert min(lifts)>.26
bridges=base[groups(24,4)[:,:4]-192]
for panel,foot in zip(bridges,shafts):
    unit=ground(foot).mean(0)-centre
    unit/=np.linalg.norm(unit)
    start0=(ground(panel)[:2]-centre)@unit
    assert np.min(ground(foot)@unit)<np.max(ground(panel)@unit)
    assert np.max(start0)<26.3 and np.linalg.norm(ground(panel)[2:].mean(0)-ground(foot).mean(0))<.1
    assert np.max(abs(panel[:,1]-deck[0,0,1]))<.04
    assert separation(panel)>.25
print('All four connectors meet the ring and their lift cores.')
