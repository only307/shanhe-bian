"""Near-field tea country. The original playable land, the water village
and the surveyed Tianmu skyline are unchanged. The source grid below spans
a small part of Hangzhou's Longjing hills. Metres are rescaled for composition.
"""
import json, hashlib, math, sys
from pathlib import Path
import numpy as np
import cv2

src=Path(__file__).resolve().parents[1]
raw=src/'raw'/'data'
build=src.parent/'制作记录'/'build'
selection=(30.212,120.1066,276,3.48,142.775409,0.418)

def prepare():
    from survey import hgt,root
    tile='N30E120'
    z=hgt(tile)
    bounds=(2598,3148,0,625)
    a,b,c,d=bounds
    with open(raw/'longjing.npz','wb') as out:
        np.savez_compressed(out,terrain=z[a:b,c:d],offset=np.int32((c,a)))
    entry=dict(grid="Mapzen Skadi 1 arc-second, metres",
        source="https://s3.amazonaws.com/elevation-tiles-prod/skadi/N30/N30E120.hgt.gz",
        sha256=hashlib.sha256((root/(tile+'.hgt.gz')).read_bytes()).hexdigest(),
        window_y0_y1_x0_x1=bounds,extent="Hangzhou foothills, Zhejiang, China")
    (raw/'longjing.json').write_text(json.dumps(entry,indent=2)+'\n',encoding='utf8')

def tea(lat,lon,angle,scale,offset,gain):
    from survey import orient
    with np.load(raw/'longjing.npz',allow_pickle=False) as r:
        relief=cv2.GaussianBlur(r['terrain'].astype('f'),(5,5),.49)
        c,a=r['offset']
    d,u=np.mgrid[400:1425,-512:513].astype('f8')
    y,x=orient(u,d-800,lat,lon,angle,scale)
    x=(x-120)*3600-c
    y=(31-y)*3600-a
    assert min(x.min(),y.min())>2 and x.max()<relief.shape[1]-3 and y.max()<relief.shape[0]-3
    h=cv2.remap(relief,x.astype('f'),y.astype('f'),cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
    base=3.0+(d-565)*.089
    m=(h-offset)*gain
    out=base+.5*(m+np.hypot(m,11))
    assert out.shape==(1025,1025) and np.isfinite(out).all()
    out.astype('<f4').tofile(build/'longjing.bin')

if __name__=='__main__':
    if '--prepare' in sys.argv:prepare()
    tea(*selection)

