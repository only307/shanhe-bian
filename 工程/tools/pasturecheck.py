"""Numerical contacts for the high pasture after the terrain bake."""
import struct
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[2]
p=root/'交付/山河彼岸/data/valley.bin'
with open(p,'rb') as f: ver,n,ind,batch,coll=np.fromfile(f,'u4',5)
verts=np.memmap(p,mode='r',offset=20,dtype=np.dtype([('p','3f4'),('n','3u1'),('mat','u1'),('col','4u1'),('uv','2f4'),('ao','4u1')]),shape=(n,))
x,y,z=verts['p'].T;m=verts['mat']
tidx=np.r_[np.arange(32*32).reshape(32,32)[:,:31].flatten(),1023]
terrain=y[:1024*1024].reshape(32,32,32,32).transpose(0,2,1,3).reshape(1024,1024)[np.ix_(tidx,tidx)]
models={}
with (root/"制作记录/build/models.src").open('rb') as q:
 items=np.fromfile(q,'u4',1)[0]
 for j in range(items):
  nv,i,a,b,c=struct.unpack('<IIfff',q.read(20))
  xyz=np.fromfile(q,'f4',nv*8).reshape(-1,8)
  idx=np.fromfile(q,'u4',i)
  models[j+130]=xyz[:,:3]/np.array([a,b,c])
def surface(X,Z):
 a=np.arange(-496,497)
 ax=np.sign(a)*154*(np.exp(abs(a)/146)-1)
 i=np.searchsorted(ax,X,'right')-1;j=np.searchsorted(ax,Z,'right')-1
 u=(X-ax[i])/(ax[i+1]-ax[i]);v=(Z-ax[j])/(ax[j+1]-ax[j])
 return np.where(u+v<=1,terrain[j,i]*(1-u-v)+terrain[j,i+1]*u+terrain[j+1,i]*v,terrain[j+1,i+1]*(u+v-1)+terrain[j+1,i]*(1-u)+terrain[j,i+1]*(1-v))

from itertools import combinations
def observed(k):
    model=models[k]
    if k<138: ids=np.flatnonzero(m==k)
    else:
        ids=np.flatnonzero(m==253)
        ids=ids[verts['col'][ids,3]//32==k-150]
        # Two other figures in this outfit are mounted in the neighbouring oasis.
        if k==154:ids=ids[verts['p'][ids,2]>0]
    v=verts['p'][ids.reshape(-1,len(model))].astype('d')
    return model,v,ids
def contacts(k,count):
    name={132:'sheep',133:'suffolk',134:'bay',135:'appaloosa',136:'camel',137:'yak',
        154:'herder',155:'chestnut',156:'collie'}[k]
    original,pos,ids=observed(k)
    gaps=pos[:,:,1]-surface(pos[:,:,0],pos[:,:,2])
    contact=[]
    for sign in (True,False):
        for fore in ([True,False] if count==4 else [None]):
            mask=((original[:,0]>0)==sign)&(original[:,1]<.20)
            if fore is not None:mask&=((original[:,2]>0)==fore)
            assert mask.any()
            contact.extend(gaps[:,mask].min(1))
    print('%12s %3d  feet %3d  min%+.4f m  max%+.4f m'%(name,len(pos),len(contact),min(contact),max(contact)))
    assert max(contact)<.012 and min(contact)>-.135
    if 132<=k<=137 and k!=136:
        uv=verts['uv'][ids].reshape(len(pos),len(original),2).astype('d')
        rig=np.floor(uv)
        assert np.max(np.ptp(rig[:,:,0],axis=1))==0
        assert rig.max()<=127 and rig.min()>=0
        assert np.count_nonzero(rig[:,original[:,1]<.20,1])==0
        assert np.min(verts['ao'][ids,2])>0
        # The product of two sines in the vertex shader has magnitude <=1.
        # The test therefore also bounds every intermediate animation time.
        motion=.054*rig[:,:,1]/127
        moving=motion>.001
        minimum=(gaps-motion)[moving].min()
        snout=np.where(motion>.04,gaps,999.).min(1)
        print('             grazing <.25 m: %3d  minimum moving point at full stroke %+.4f m'%
              (int(np.sum(snout<.25)),minimum))
        assert minimum>.004
    return list(pos)
# Separating axis theorem on the convex hulls, projected into XZ. A
# separation here also rules out contact in 3D in the baked pose.
def hull(p):
    points=sorted(set(map(tuple,p[:,[0,2]])))
    def line(arr):
        result=[]
        for c in arr:
            while len(result)>1:
                a,b=result[-2:]
                cross=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0])
                if cross>0:break
                result.pop()
            result.append(c)
        return result[:-1]
    return np.array(line(points)+line(points[::-1]))
def leads():
    # homebound appends a 13-section, five-sided tether just after the collie.
    first=int(observed(156)[2][-1])+1
    cable=verts['p'][first:first+156].reshape(13,12,3)
    for k,end in [(154,cable[0,:10:2].mean(0)),(155,cable[-1,1:11:2].mean(0))]:
        v=observed(k)[1][0]
        err=float(np.linalg.norm(v-end,axis=1).min())
        print('Lead %d, attachment offset %.3f mm'%(k,err*1000))
        assert err<.0001


def camps():
    p=verts['p']
    ids=np.flatnonzero((m==10)&(x>150)&(z>0)&(x<372)&(z<203)&(y>10)&(y<60))
    ids=ids[(y[ids+1]-y[ids]>.45)&(y[ids+1]-y[ids]<.72)]
    ids=ids[np.linalg.norm(p[ids].astype('d')-p[ids+12],axis=1)<.0001]
    ids=ids[(abs(y[ids+13]-y[ids+1])<.0001)&(abs(y[ids+14]-y[ids])<.0001)]
    bottom=np.mean(p[ids[:,None]+np.arange(0,12,2)],axis=1,dtype='d')
    # Check the full set of six-sided ground pegs, including the deep end.
    depth=surface(bottom[:,0],bottom[:,2])-bottom[:,1]
    mask=(abs(depth-.31)<.003)
    pegs=ids[mask]
    tips=p[pegs[:,None]+np.arange(0,12,2)+1].mean(1,dtype='d')
    # Six tents have a 24-vertex knot at the top of the tie.
    skip=np.where(abs(y[pegs+26]-y[pegs+27])<.2,24,0)
    knots=p[(pegs+skip)[:,None]+np.arange(1,11,2)+26+24].mean(1,dtype='d')
    distance=np.linalg.norm((tips-knots)[:,[0,2]],axis=1)
    paid=tips[:,1]-knots[:,1]
    print("Anchor stakes",len(pegs),"max rope offset %.3f mm"%(1000*distance.max()),"tip clearance %.4f..%.4f m"%(paid.min(),paid.max()))
    print("depth",depth[mask].min(),depth[mask].max())
    assert len(pegs)==68 and distance.max()<.0001
    assert paid.min()>.09 and paid.max()<.121
    # Both channels are used. Five lit thresholds must remain separate.
    grid=np.fromfile(root/'交付/山河彼岸/data/stubble.bin','u1').reshape(2048,2048,2)
    yy,xx=np.nonzero(grid[:,:,1]>64)
    lit=np.c_[(yy+.5)*320/2048+64,(xx+.5)*320/2048-160]
    for d,s in [(251,-37),(237,-57),(174,46),(335,71),(343,88)]:
        assert np.sum(np.hypot(lit[:,0]-d,lit[:,1]-s)<10)>50
    print('Five homes, lit ground footprint %.1f m2'%(len(lit)*(320/2048)**2))

def test():
    camps()
    leads()
    animals=[]
    for k in [132,133,134,135,136,137,154,155,156]:
        animals.extend(contacts(k,2 if k==154 else 4))
    hh=[hull(v) for v in animals]
    mins=np.array([h.min(0) for h in hh]);maxs=np.array([h.max(0) for h in hh])
    shortest=(1e4,0,0)
    for i,j in combinations(range(len(hh)),2):
        if np.max(np.maximum(mins[i]-maxs[j],mins[j]-maxs[i]))>1.0:continue
        directions=[]
        for h in [hh[i],hh[j]]:
            edge=np.roll(h,-1,axis=0)-h
            directions.append(edge[:,::-1]*[1,-1]/np.hypot(*edge.T)[:,None])
        axes=np.concatenate(directions)
        a=hh[i]@axes.T;b=hh[j]@axes.T
        pad=max(np.max(a.min(0)-b.max(0)),np.max(b.min(0)-a.max(0)))
        shortest=min(shortest,(float(pad),i,j))
    print("Animals and handler",len(hh),"closest separating axis %.4f m, pair %d %d"%shortest)
    assert shortest[0]>.06
if __name__=='__main__':test()
