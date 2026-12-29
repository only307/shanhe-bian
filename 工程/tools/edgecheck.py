"""Validate every alternate mesh against the exported fixed topology."""
from pathlib import Path
import numpy as np
base=Path(__file__).resolve().parents[2]
p=base/'交付'/'山河彼岸'/'data'/'valley.bin'
result=base/'制作记录'/'build'/'relief-edges.csv'
with open(p,'rb') as f: ver,n,ind,batch,coll=np.fromfile(f,'u4',5)
verts=np.memmap(p,mode='r',offset=20,dtype=np.dtype([('p','3f4'),('n','3u1'),('mat','u1'),('col','4u1'),('uv','2f4'),('ao','4u1')]),shape=(n,))
batches=np.memmap(p,mode='r',offset=20+verts.nbytes+4*int(ind),dtype=np.dtype([('c','3f4'),('size','3f4'),('offset','u4'),('count','u4'),('flags','u4')]),shape=(batch,))

fo=np.memmap(p.parent/'levels.bin',mode='r',dtype=np.uint32)
ids=np.memmap(p,mode='r',offset=20+verts.nbytes,dtype='u4',shape=ind)
assert fo[1]==n and fo[2]==ind and fo[4]==batch
k=int(fo[5])
lv=fo[6:6+batch*2*k].reshape(batch,k,2)
extra=fo[6+batch*2*k:]
assert len(extra)==fo[3]
def boundary(tris):
 tri=tris.reshape(-1,3).astype(np.int64)
 a=tri.ravel()
 b=tri[:,[1,2,0]].ravel()
 e,idx,count=np.unique((np.minimum(a,b)<<32)+np.maximum(a,b),return_index=True,return_counts=True)
 # Include winding as well as vertex identity in the comparison.
 side=idx[count==1]
 return (a[side]<<32)+b[side]
import csv
faults=edges=locks=levels=0
with result.open('w',newline='') as f:
 w=csv.writer(f)
 w.writerow(['patch','kind','level','original_triangles','new_triangles','boundary_edges','locked_vertices','mispaired_edges','missing_locks'])
 for i,b in enumerate(batches):
  if not b['flags']&(16|2048):continue
  original=ids[b['offset']:b['offset']+b['count']]
  border=boundary(original)
  if b['flags']&16:
   q=np.unique(original)
   near=q[np.abs(verts['p'][q,1])<1.65]
  else:
   q=np.unique(original)
   near=q[(verts['mat'][q]==51)&(verts['p'][q,1]>363)]
  done=set()
  for j,(a,num) in enumerate(lv[i]):
   if a<ind or a in done:continue
   done.add(a)
   patch=extra[int(a)-int(ind):int(a)+int(num)-int(ind)]
   new=boundary(patch)
   missing=len(np.setdiff1d(near,patch)) if len(near) else 0
   diff=len(np.setxor1d(border,new,assume_unique=True))
   faults+=missing+diff
   w.writerow([i,'ground' if b['flags']&16 else 'survey',j,len(original)//3,len(patch)//3,len(border),len(near),diff,missing])
   edges+=len(border);locks+=len(near);levels+=1
print(levels,'alternate ranges,',edges,'oriented boundary tests,',locks,'shore and snow vertex checks,',faults,'faults.')
if faults or not levels:raise RuntimeError('Alternate patches need review')

