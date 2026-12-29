"""Lidar sand shapes for the intermediate slopes between the oasis and Mingsha.
This is an artistic recomposition of a Colorado dune field. See raw/data/erg.json.
The landscape compiler loads the rotated relief; the game needs only valley.bin.
"""
from pathlib import Path
import math
import numpy as np
import cv2

src=Path(__file__).resolve().parents[1]
build=src.parent/'制作记录'/'build'
grid=1025
cv2.setNumThreads(4)


def slipfaces(heights,x,y,u,v,rise):
    # A 400 m x 400 m subset at 39 cm in the compressed valley. Separate
    # the narrow crest from broad corrugations and remove survey striping
    # before taking a derivative. The same transformation is used in make().
    d,s=np.mgrid[0:1024,0:1024].astype('f')
    d=311+(d+.5)*(400/1024)
    s=(s+.5)*(400/1024)-200
    soft=lambda a,r:cv2.GaussianBlur(a,(0,0),r,borderType=cv2.BORDER_REPLICATE)
    q=cv2.remap(soft(heights,1.015),x+u*d+v*s,y-v*d+u*s,cv2.INTER_CUBIC)*rise
    fine=soft(q,1.32)
    d0,s0=np.gradient(fine,400/1024,400/1024)
    slant=np.deg2rad(64-111)
    angle=np.deg2rad(8.7)
    side=(np.sin(angle)-(np.cos(slant)*d0+np.sin(slant)*s0)*np.cos(angle))/np.sqrt(1+d0*d0+s0*s0)
    crest=fine-soft(q,2.25)
    ribbon=soft(q,2.25)-soft(q,6.6)
    foam=soft(q,6.6)-soft(q,13.5)
    ridge=.5+.5*np.tanh(4.61*crest+.78*ribbon)
    strata=.5+.5*np.tanh(ribbon*3.1-.457*foam)
    ripple=.5+.5*np.tanh(9.72*crest-1.16*ribbon)
    atlas=np.stack([.5+.5*side,ridge,strata,ripple],axis=-1)
    out=src.parent/'交付'/'山河彼岸'/'data'/'slip.bin'
    np.uint8(np.clip(atlas*255+.5,0,255)).tofile(out)

def make(x=1351.,y=3249.,bearing=23.,scale=2.54,rise=.754,base=88.):
    with np.load(src/'raw'/'data'/'erg.npz',allow_pickle=False) as archive:
        heights=archive['elevation_cm'].astype('f')*.01
    near=cv2.GaussianBlur(heights,(9,9),1.56)
    d,s=np.mgrid[150:150+grid,-512:513].astype('f')
    v=math.cos(math.radians(bearing))*scale
    u=math.sin(math.radians(bearing))*scale
    slipfaces(heights,x,y,u,v,rise)
    z=cv2.remap(near,x+u*d+v*s,y-v*d+u*s,cv2.INTER_CUBIC,borderMode=cv2.BORDER_REFLECT_101)
    # Allow soft transverse depressions at the valley floor.
    bed=3+.045*(d-300)
    q=6+(z-base)*rise-bed+np.maximum(0,d-460)*.064
    h=bed+.5*(q+np.hypot(q,8))
    edge=303.+13.*np.sin(s*.034+d*.009)+7.*np.sin(s*.043-.019*d)
    limit=10+.644*np.maximum(0,d-edge)+.00051*s*s
    # A rounded approach to the oasis, without cutting a planar shelf.
    h=h/np.power(1.+np.power(h/limit,5),.2)
    assert h.shape==(grid,grid) and np.isfinite(h).all()
    h.astype('<f4').tofile(build/'erg.bin')

if __name__=='__main__':
    make()
    from gobi import deposits
    deposits(src,build)

