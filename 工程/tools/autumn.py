"""The low forested spur between the walled ridge and the city.
Terrain source is the same SRTM tile as the existing Yanshan range. Select
a different viewing direction and register its canopy separately. The
result is an art-directed secondary fold, not a reconstruction of the site.
"""
from pathlib import Path
import json,hashlib,sys
import cv2
import numpy as np
from survey import raw,work,build,RANGES,ease
from alpine import low

def grid():
    # Pass walls in the game are on the left. Beyond the right slope a
    # river spills through the last hills into the office district.
    d,x=np.mgrid[496.:1521.,-64.:257.]
    n,near,far,span,mid,lat,lon,_,scale,*_=RANGES['yandu']
    angle=np.radians(280.)
    origin=(40.4476,116.5251)
    north=((d-955)*np.cos(angle)-(x-88)*np.sin(angle))*6.1
    east=((d-955)*np.sin(angle)+(x-88)*np.cos(angle))*6.1
    lt=origin[0]+north/110927
    ln=origin[1]+east/(111320*np.cos(np.radians(origin[0])))
    u=(ln-lon)*111320*np.cos(np.radians(lat))/scale
    v=(lt-lat)*110927/scale+mid
    U=(u+span)/(2*span)
    V=(v-near)/(far-near)
    assert min(U.min(),V.min())>0 and max(U.max(),V.max())<1
    return U,V,ln,lt

def prepare():
    # Only used to remake the archive. Blocks may already exist from
    # preparing the far ranges. A normal rebuild uses local files.
    from optical import sample_band,Transformer
    U,V,lon,lat=grid()
    scene,meta=next(iter(json.loads((raw/'optical.json').read_text('utf-8'))['yandu'].items()))
    A,_,B,_,C,D=meta['proj']
    x,y=Transformer.from_crs(4326,meta['epsg'],always_xy=True).transform(lon,lat)
    data={};rec=[]
    for tag in ('B04','B08'):
        url=meta['url'].replace('TCI.tif',tag+'.tif')
        mapped=sample_band(scene,tag,url,(x-B)/A-.5,(y-D)/C-.5)
        data[tag]=mapped.astype('<u2')
        rec.append(dict(channel=tag,source=url,sha256=hashlib.sha256(data[tag].tobytes()).hexdigest()))
        print(tag,np.percentile(mapped,[1,15,50,85,99]),flush=True)
    from optical import cache
    rgb=np.load(cache/'yandu.npz')['reflectance'].astype('f')
    autumn=cv2.remap(rgb,((rgb.shape[1]-1)*U).astype('f'),((rgb.shape[0]-1)*V).astype('f'),cv2.INTER_LINEAR)
    # Chromaticity is relatively insensitive to the source sun.
    r,g,b=autumn.transpose(2,0,1)
    data['ochre']=np.rint(255*np.clip(.42+(r-g)/np.maximum(25,g+r)*3.28,0,1)).astype('u1')
    rec.append(dict(channel='TCI colour contrast',source=meta['url'],sha256=hashlib.sha256(data['ochre'].tobytes()).hexdigest()))
    meta=dict(scene=scene,channels=rec,srtm='relief.json, yandu',shape=[1025,321],
              mapping='tools/autumn.py grid()',copyright='Contains modified Copernicus Sentinel data 2024')
    np.savez_compressed(raw/'autumn.npz',**data)
    (raw/'autumn.json').write_text(json.dumps(meta,indent=2)+'\n','utf-8')

if __name__=='__main__' and '--prepare' in sys.argv: prepare()

def compile_spur():
    x,y,_,_=grid()
    with np.load(raw/'relief.npz') as data:
        h0=data['yandu'].astype('f')
    h=cv2.remap(h0,(x*(h0.shape[1]-1)).astype('f'),(y*(h0.shape[0]-1)).astype('f'),cv2.INTER_CUBIC)
    with np.load(raw/'autumn.npz',allow_pickle=False) as data:
        red,ir,fall=[data[k].astype('f') for k in ('B04','B08','ochre')]
    nd=(ir-red)/(ir+red+1)
    density=.72*low(ease(.304,.622,nd),2.73)+.28*ease(.263,.593,nd)
    warmth=low(fall/255,1.75)*.39+low(fall/255,5.46)*.61
    # Let the lower bench stand apart from the higher of the two ridges.
    # Tighten the gullies without exaggerating the outer boundary of the crop.
    yy,xx=np.mgrid[496.:1521.,-64.:257.]
    rolloff=ease(997,742,yy)*ease(218,111,xx)
    shoulder=(h-590.13)*.254+75.4+np.clip(h-low(h,22),-55,57)*.068
    shoulder-=rolloff*9.47
    field=np.stack([np.maximum(shoulder,8),density,warmth],axis=-1)
    assert field.shape==(1025,321,3) and np.isfinite(field).all()
    field.astype('<f4').tofile(build/'october.src')
    print('Wooded spur, source range %.1f .. %.1f m'%(h.min(),h.max()))

if __name__=='__main__':compile_spur()
