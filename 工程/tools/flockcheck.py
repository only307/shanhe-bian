"""Angular clearance study for the gull groups built by src/life.hpp.
Reads the shipping mesh directly. Envelopes intentionally include the transparent
corners of leaves and nearby small props. No support for arbitrary new routes.
"""
import numpy as np
from pathlib import Path
p=Path(__file__).resolve().parents[2]/"交付/山河彼岸/data/valley.bin"
with p.open('rb') as f: ver,n,ind,batch,coll=map(int,np.fromfile(f,'<u4',5))
verts=np.memmap(p,mode='r',offset=20,dtype=np.dtype([('p','3f4'),('n','3u1'),('mat','u1'),('col','4u1'),('uv','2f4'),('ao','4u1')]),shape=(n,))
faces=np.memmap(p,mode='r',offset=20+verts.nbytes,dtype='<u4',shape=ind)
batches=np.memmap(p,mode='r',offset=20+verts.nbytes+faces.nbytes,dtype=np.dtype([('c','3f4'),('size','3f4'),('offset','u4'),('count','u4'),('flags','u4')]),shape=(batch,))
m=verts['mat']
sel=verts[m==39]
pp=sel["p"].copy()
pp[:,[0,2]]-=sel["uv"]
key=np.column_stack((pp[:,[0,2]].round(2),sel['col'][:,3],sel['ao'][:,2]))
nom,ix=np.unique(key,axis=0,return_index=True)
which=np.argsort(ix)
nom=nom[which];ix=ix[which]
loc=pp[ix]
phi=nom[:,2].astype('d')/255.
wing=nom[:,3].astype('d')/255.

sp=sel["ao"][ix,1].astype(float)/255*2
loc[:,1]-=(sel["ao"][ix,3]/255.-.5)*sp/4
assert len(loc)==27
radius=.614*sp+.012
i,j=np.triu_indices(len(phi),1)
dz=np.abs(loc[i,1]-loc[j,1])
dd=np.linalg.norm(loc[i][:,[0,2]]-loc[j][:,[0,2]],axis=1)
common=np.floor(4*phi[i])==np.floor(4*phi[j])
assert np.all((dd>=74)|(dz>=7.3)|common)
near=common&(dd<74)
i,j=i[near],j[near]
a=np.arange(32768)*2*np.pi/32768
A=a[:,None]+phi[None,:]*np.pi*2
tx=loc[:,0]+27*np.sin(A);tz=loc[:,2]+35*np.cos(A)
# Even a pair crossing head-on moves < 0.007 m in half a sample.
D=np.hypot(tx[:,i]-tx[:,j],tz[:,i]-tz[:,j]).min(0)
gap=D-(radius[i]+radius[j])-.007
print("Gulls",len(loc),"pair minimum %.4f m at %d/%d, envelope gap %.4f m"%(D.min(),i[D.argmin()],j[D.argmin()],gap.min()))
assert gap.min()>0
# Bound the entire path by an elliptical annulus expanded in the XZ plane.
# Test triangle boxes against its full height, including crest and trough.
hits=0
for k,(c,r) in enumerate(zip(loc,radius)):
    ext=np.array([27.,2.16,35.])+r+.27
    mask=np.all(np.abs(batches['c']-c)<=batches['size']+ext,1)
    for b in batches[mask]:
        if b['flags']&(512|1024):continue
        ids=faces[b['offset']:b['offset']+b['count']].reshape(-1,3)
        t=verts['p'][ids]
        lo=t.min(1)-c;hi=t.max(1)-c
        keep=(lo[:,1]<ext[1])&(hi[:,1]>-ext[1])
        if not np.any(keep):continue
        lo=lo[keep][:,[0,2]]-r-.23
        hi=hi[keep][:,[0,2]]+r+.23
        inner=np.maximum(0,np.maximum(-hi,lo))/[27.,35.]
        outer=np.maximum(-lo,hi)/[27.,35.]
        overlap=(np.sum(inner**2,1)<=1)&(np.sum(outer**2,1)>=1)
        if overlap.any():
            sample=t[keep][overlap]
            print("candidate",k,overlap.sum(),np.unique(m[ids[keep][overlap,0]]),sample.min((0,1)),sample.max((0,1)))
            hits+=int(overlap.sum())
print("Potential triangle intersections",hits)
assert hits==0
