"""Reconstruct the Ranwu shoreline from the two stored 10 m bands, offline."""
from pathlib import Path
import numpy as np
import cv2

root=Path(__file__).resolve().parents[2]
raw=root/'工程'/'raw'/'data'
build=root/'制作记录'/'build'
# Crop-local centre, counterclockwise orientation, horizontal and vertical scales.
pose=(486,375,189,1.97,1.17)

def mask(g,a):
    g=g.astype('f')
    a=a.astype('f')
    ratio=(g-a)/np.maximum(a+g,1)
    water=((ratio>.22)&(a<1282)&(g>764)).astype('uint8')
    count, labels, stats, centers=cv2.connectedComponentsWithStats(water)
    labels_kept=np.flatnonzero(stats[:,4]>101)
    selected=labels_kept[labels_kept!=0]
    lake=np.isin(labels,selected).astype('uint8')
    kernel=cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(3,3))
    return cv2.morphologyEx(lake,cv2.MORPH_CLOSE,kernel,iterations=1)

def contour(g,a):
    w=mask(g,a)
    out=cv2.distanceTransform(1-w,cv2.DIST_L2,5)
    wet=cv2.distanceTransform(w,cv2.DIST_L2,5)
    return cv2.GaussianBlur(out-wet,(7,7),.932)

def shape(field,X,Z,u,v,angle,sx,sz):
    x=X-245
    z=Z-460
    cs,sn=np.cos(np.radians(angle)),np.sin(np.radians(angle))
    col=u+cs*x*sx-sn*z*sz
    row=v-sn*x*sx-cs*z*sz
    D=cv2.remap(field,col.astype('f'),row.astype('f'),cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
    return D/np.sqrt(sx*sz)

def make():
    with np.load(raw/'ranwu.npz',allow_pickle=False) as source:
        field=contour(source['b3'],source['b8'])
    z,x=np.mgrid[221:733.25:.5,-32:480.25:.5].astype('f')
    delta=shape(field,x,z,*pose)
    assert delta.shape==(1025,1025) and np.isfinite(delta).all()
    delta.astype('<f4').tofile(build/'ranwu.bin')

def prepare_hills():
    # Reuse the lake's local axes and reproject centres from its 10 m pixels
    # onto the 1 arc-second grid. Only preparation requires the original HGT.
    import json
    from survey import sample
    from pyproj import Transformer
    z,x=np.mgrid[288:1313,-128:897].astype('f8')
    x-=245
    z-=460
    u,v,angle,sx,sz=pose
    c,s=np.cos(np.radians(angle)),np.sin(np.radians(angle))
    i=u+c*x*sx-s*z*sz
    j=v-s*x*sx-c*z*sz
    tile=json.loads((raw/'ranwu.json').read_text('utf-8'))
    a,b=tile['pixel_bounds_x0_y0_x1_y1'][:2]
    dx,_,x0,_,dy,y0=tile['affine']
    tr=Transformer.from_crs(tile['crs'],4326,always_xy=True)
    lon,lat=tr.transform(x0+(a+i+.5)*dx,y0+(b+j+.5)*dy)
    surface,source=sample(lat,lon)
    import alpine
    alpine.prepare(raw,a+i,b+j,tile)
    assert list(source)==['N29E096']
    np.savez_compressed(raw/'ranwu-hills.npz',terrain=np.int16(surface))
    info=dict(source='https://s3.amazonaws.com/elevation-tiles-prod/skadi/N29/N29E096.hgt.gz',
              sha256=source['N29E096'],projection='Mapzen Skadi, 1 arc-second, resampled to the lake transform',
              wgs84=[lon.min(),lat.min(),lon.max(),lat.max()],position=pose,local_origin=[-128,288],
              notice='SRTM data courtesy of the U.S. Geological Survey.')
    (raw/'ranwu-hills.json').write_text(json.dumps(info,indent=2)+'\n','utf-8')

def hills():
    with np.load(raw/'ranwu-hills.npz',allow_pickle=False) as r:
        dem=r['terrain'].astype('f')
    assert dem.shape==(1025,1025)
    # This is only the middle-distance bench. The snow massif has its own
    # observed profile. The conifer forest does not reach all the way to it.
    import alpine
    alpine.develop(raw,build,dem)
    dem=cv2.GaussianBlur(dem,(7,7),1.04)
    dem+=.23*(dem-cv2.GaussianBlur(dem,(0,0),13))
    ridge=5.3+np.maximum(0,dem-3922)*.109
    ridge.astype('<f4').tofile(build/'ranwu-hills.bin')

if __name__=='__main__':
    import sys
    if '--prepare' in sys.argv:prepare_hills()
    make()
    hills()
