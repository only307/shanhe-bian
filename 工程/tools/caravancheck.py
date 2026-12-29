"""Check the two paths around Crescent Spring on the final mesh."""
from cliffcheck import pos, verts, m, idx, batches, height, p
import numpy as np


def oasis():
    def h(dist,off):
        t=np.radians(111.)
        return height(np.sin(t)*dist+np.cos(t)*off,np.cos(t)*dist-np.sin(t)*off)
    for a,b,low,high,width,n in [(252.638,257.938,.698,4.218,2.827,18),(260.944,270.986,4.218,8.761,3.157,24)]:
        d=np.linspace(a,b,n*16+1)[:,None]
        u=np.linspace(-width+.223,width-.223,61)[None,:]-1
        H=h(d,u)
        step=low+np.clip(np.ceil((d-a)/(b-a)*n),1,n)/n*(high-low)
        assert np.min(step-H)>.32
        print(n,'treads',np.round((step-H).min(),4),'m clear, maximum cross slope break %.4f m'%np.abs(np.diff(H,axis=1)).max())
    for d0,depth,w,y in [(259.423,3.136,8.612,4.218),(251.52,2.463,8.14,.698)]:
        gap=y-h(np.linspace(d0-depth/2,d0+depth/2,101)[:,None],np.linspace(-.5*w,.5*w,81)[None,:]-1)
        assert gap.min()>.32
        print('landing',d0,round(gap.min(),5),int((gap<0).sum()))
def cable(start,sections):
    points=pos[start:start+12*sections].astype('d').reshape(sections,12,3)
    A=points[:,:10:2].mean(1)
    B=points[:,1:11:2].mean(1)
    assert np.linalg.norm(A[1:]-B[:-1],axis=-1).max()<.0001
    return A[0],B[-1],float((points[:,:,1]-height(points[:,:,0],points[:,:,2])).min())

def caravan():
    # The indices, not the draw transform or a second copy of the path
    # function, identify each of the eleven finished models.
    camel=np.flatnonzero(m==136).reshape(11,-1)
    hit=np.flatnonzero(idx==camel[-1,0])[0]
    b=batches[(batches['offset']<=hit)&(batches['offset']+batches['count']>hit)][0]
    batch=idx[b['offset']:b['offset']+b['count']]
    stop=int(batch.max()+1)
    assert np.all(np.isin(camel,np.unique(batch)))
    dev,gaps=[],[]
    def check(point,candidates):
        dev.append(float(np.linalg.norm(point-candidates,axis=1).min()))
    for j in range(1,11):
        last=camel[j+1,0] if j<10 else stop
        muzzle,saddle,gap=cable(last-156,13)
        check(muzzle,pos[camel[j]])
        check(saddle,pos[camel[j-1]])
        gaps.append(gap)
    print('Lead ends %d, max error %.3f mm, minimum clearance %.4f m'%(len(dev),max(dev)*1000,min(gaps)))
    assert min(gaps)>1 and max(dev)<.0001
    hands=np.flatnonzero((m==253)&(pos[:,2]<0)&(verts['col'][:,3]//32==4)).reshape(2,-1)
    dev.clear()
    for ids,j in zip(hands,[0,6]):
        # Left and right reins. There are 65 vertices in the stirrup ring
        # and 22 in the stirrup leather. Resolve both without using side data.
        start=ids[-1]+1
        for k in range(2):
            hand,knot,_=cable(start,6)
            knot2,bit,_=cable(start+6*12,9)
            check(hand,pos[ids])
            check(knot,knot2[None])
            check(bit,pos[camel[j,-1]+1:ids[0]])
            start+=(6+9)*12+13*5+22
    print('Reins 4, hand and guide error %.3f mm'% (1000*max(dev)))
    assert max(dev)<.0001
    packed=np.fromfile(p.parent/'spoor.bin','u1').reshape(2880,960,2)
    outer=np.vstack([packed[[0,-1]].reshape(-1,2),packed[:,[0,-1]].reshape(-1,2)])
    assert np.all(outer==[128,0])
    assert np.sum(packed[...,1]>128)>450
    print('Track mask border continuous. Darkest contacts',np.count_nonzero(packed[...,1]>128))

if __name__=='__main__':
    oasis()
    caravan()
