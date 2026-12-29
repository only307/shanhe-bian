"""Crop open elevation surveys and build the far-range terrain meshes.
The playable valley uses its existing metre scale and shore geometry. Distant
ranges are rotated, compressed and joined below the nearer, planted ridges.
No earth imagery, network or DEM reader is needed by the game.
"""
from pathlib import Path
import math, gzip, json, hashlib, sys, subprocess, functools, struct, os
import numpy as np
import cv2
from geology import flutes
import dunelight
src=Path(__file__).resolve().parents[1]
raw=src/'raw'/'data'
work=src.parent/'制作记录'
build=work/'build'
root=work/'选材'/'dem'
cv2.setNumThreads(4)

def ease(a,b,v):
    t=np.clip((v-a)/(b-a),0,1)
    return t*t*(3-2*t)
@functools.lru_cache(8)
def hgt(name):
    file=root/(name+'.hgt.gz')
    return np.frombuffer(gzip.decompress(file.read_bytes()),'>i2').reshape(3601,3601).astype(np.int16)
def sample(lats,lons):
    i,j=np.floor(lats).astype(int),np.floor(lons).astype(int)
    out=np.zeros(lats.shape,dtype='f')
    deps={}
    for y in range(i.min(),i.max()+1):
        for x in range(j.min(),j.max()+1):
            m=(i==y)&(j==x)
            if not np.any(m):continue
            id='N%02dE%03d'%(y,x)
            if not (root/(id+'.hgt.gz')).exists():raise FileNotFoundError(id)
            deps[id]=hashlib.sha256((root/(id+'.hgt.gz')).read_bytes()).hexdigest()
            h=hgt(id)
            # Keys are south-west tile corners, scanlines run north to south.
            # Remap in strips to stay below the 16-bit raster coordinate limit.
            X=((lons-x)*3600).astype('f');Y=((y+1-lats)*3600).astype('f')
            q=cv2.remap(h,X,Y,cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)
            out[m]=q[m]
    assert np.isfinite(out).all() and out.min()>-200
    return out,deps

def orient(x,z,lat,lon,angle,scale):
    b=math.radians(angle)
    north=(z*math.cos(b)-x*math.sin(b))*scale
    east=(z*math.sin(b)+x*math.cos(b))*scale
    return lat+north/110927,lon+east/(111320*math.cos(math.radians(lat)))

def survey(n,near,far,span,mid,lat,lon,angle,scale):
    v=np.linspace(near,far,n)
    u=np.linspace(-span,span,n)
    x,z=np.meshgrid(u,v)
    y,a=orient(x,z-mid,lat,lon,angle,scale)
    return sample(y,a)

def grid(n,near,far,span):
    v=np.linspace(near,far,n,dtype='f')
    u=np.linspace(-span,span,n,dtype='f')
    return np.meshgrid(u,v)


# side, near, far, transverse half-width, focus distance, latitude, longitude,
# real-world sightline, horizontal compression, in-game azimuth, RTIN error (m).
RANGES={
 'himalaya': (1025,458,3210,1620,1640,27.98889,86.92556,218,10.2,17.8,.90),
 'xingping': (1025, 316, 2310, 1260, 880, 24.9393367, 110.552323, 298.99321, 6.387441, -68, 1.02),
 'tianshan': (1025,545,3350,1840,1640,43.53,84.92,32,12.8,68.3,1.18),
 'mingsha':  (1025,355,2530,1430,824,40.066,94.661,184,5.25,110,.435),
 'yandu':    (1025,857,3580,1730,1800,40.39,116.66,360,8.85,156,1.83),
 'wuling':   (1025,680,2785,1450,1260,29.346,110.43,288,6.65,-24,1.62),
 'tianmu':  (1025,550,3560,1700,2070,30.347,119.428,320,10.64,-119.2,1.46),
}
def prepare():
    inputs={};sources={}
    for name,params in RANGES.items():
        a,deps=survey(*params[:9])
        inputs[name]=np.int16(a)
        sources[name]={'input':list(params[:9]),'tiles':deps}
        print(name,a.min(),a.max(),', '.join(deps),flush=True)
    np.savez_compressed(raw/'relief.npz',**inputs)
    (raw/'relief.json').write_text(json.dumps(sources,indent=2)+'\n',encoding='utf-8')

def blur(a,s):
    return cv2.GaussianBlur(a,(0,0),s,s,borderType=cv2.BORDER_REPLICATE)
def noise(shape,seed):
    rng=np.random.default_rng(seed)
    q=np.zeros(shape,dtype='f')
    for i in range(6):
        n=10<<i
        grid=rng.uniform(-1,1,(n,n)).astype('f')
        q+=cv2.resize(grid,shape[::-1],interpolation=cv2.INTER_CUBIC)*(.56**i)
    return q
def landscape(name,u,x,z):
    """Shape the join *below* the eye-line. Survey azimuths are baked into the
    vertex positions. The direction of the camera is never used at runtime."""
    r=np.hypot(x,z)
    a=np.degrees(np.arctan2(x,z))
    n=noise(u.shape,1448+list(RANGES).index(name))
    p=noise(u.shape,1107+list(RANGES).index(name))
    if name=='himalaya':
        u=blur(u,.52)
        # Leave an unbroken silhouette of the real summit and its shoulders.
        v=u+(u-blur(u,4.8))*.33+(u-blur(u,18))*.118
        y=(v-5030)*.157+67+n*8.0
        y-=91*ease(1410,830,z)*ease(500,135,abs(x))
        y*=1-.27*ease(18,44,abs(a))
        fade=ease(545,1064,z+36*n)*ease(42,23,abs(a+1.81*n-2.1))
        y=y+ease(1600,3037,z)*88
    elif name=='xingping':
        # Rounded domes separated by narrow saddles. A morphological roll-off
        # softens isolated SRTM spurs before amplifying the vertical relief.
        summit=cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(13,13))
        s=blur(u,1.25)
        crown=cv2.dilate(s,summit)
        u=blur(.52*s+.48*crown,2.5)
        # Separate successive limestone saddles while retaining their irregularity.
        y=(u-121)*(.369+.000198*z)+13+z*.118+n*5.24
        y+=12*ease(1030,1801,z)
        # Echo the original river. Its near bend and the fishing rafts remain
        # inside the shared original catchment.
        bend=31*np.sin(.016*z-2.04)+6.53*np.sin(.041*z)+.027*z*np.sin(.025*z)
        fade=ease(381,643,z+n*34)*ease(47,20,abs(a+1.7*n+2))
        fade*=1-ease(78,15,abs(x-bend)+n*7)*ease(1041,597,z)
    elif name=='tianshan':
        u=blur(u,.68)
        y=(u-2170)*.117+34+z*.011+n*8
        y*=.46+.54*ease(3,17,abs(a+4.3))
        fade=ease(692,1370,z+62*n)*ease(41,20,abs(a-1.8+p*4))
    elif name=='mingsha':
        y=(u-1120)*.288+14+(z-340)*.068
        drift=blur(p,12)
        # Lift the first measured ridge crest gently through the near dunes.
        # The shoulder below the steppe remains much lower than the oasis.
        y+=9.42*np.exp(-((z-609)/119)**2-((x+38)/97)**2)
        skirt=abs(a+drift*2)+2.9*ease(-8,-18,a)*ease(1430,857,z)
        fade=ease(380,574,z+11*drift)*ease(35,15,skirt)
    elif name=='tianmu':
        # The low ridges of western Zhejiang behind the river town.
        v=blur(u,.8)
        y=(v-60)*.189+26+z*.033+n*3.5
        y-=ease(10,30,abs(a))*31
        fade=ease(645,1390,z+55*n)*ease(38,18,abs(a+1.75*p))
    elif name=='yandu':
        u=blur(u,.87)
        y=(u-215)*.256+135+z*.026+7*p
        fade=ease(907,1539,z+n*89)*ease(44,24,abs(a+n*3))
    else:
        u=blur(u,.72)
        y=(u-194)*.213+92+z*.071+9*n
        # A pair of deep cuts opens between the stacks. Keep the surveyed
        # rims further back so the country behind them rises in stages.
        canyon=ease(19,4,abs(a-11+4*n-2*p))
        skew=.53+.47*ease(19,3,abs(a+12+5*p))
        y-=ease(2293,1471,z)*(56*skew+96*canyon+19*n)
        y+=ease(1311,2183,z)*19
        fade=ease(707,1218,z+93*n)*ease(41,19,abs(a-1+n*2.4))
    # The broad alluvial plain continues behind the office district. Lower
    # the two inner shoulders where the mountains meet it, preserving the
    # distant line and all surveyed detail along the ramparts and tea hills.
    if name in ('tianmu','yandu'):
        cross=(37.8+a) if name=='tianmu' else (47-a)
        edge=ease(31.1,18.4,cross+1.76*p+1.83*n)
        loss=ease(2470,1539,r)*edge
        knee=ease(1690,2410,r)
        y=(y+16)*(1-edge*(.25+.41*knee))-16
        fade*=1-loss
    near,far,span=RANGES[name][1:4]
    fade*=ease(near+1,near+60,z)*ease(far-1,far-295,z)*ease(span-1,span-220,abs(x))
    return np.maximum(-16,(y+16)*fade-16).astype('f')

def geomap(y,spacingX,spacingZ,yaw):
    # World-space octahedral (upper hemisphere) slopes, multi-scale convexity,
    # and occlusion from a horizon search. Preserve the original DEM detail
    # independently of the silhouette mesh's triangle budget.
    dz,dx=np.gradient(y,spacingZ,spacingX)
    sn,cs=math.sin(yaw),math.cos(yaw)
    inv=1/np.sqrt(dx*dx+dz*dz+1)
    nx,nz=-(dx*cs+dz*sn)*inv,(dx*sn-dz*cs)*inv
    small=y-blur(y,2.23)
    med=y-blur(y,9.7)
    large=y-blur(y,36)
    ridge=np.tanh(small*.225+med*.051+large*.012)
    occlusion=np.zeros_like(y)
    buf=np.pad(y,96,mode='edge')
    size=len(y)
    for j,i in [(1,0),(0,1),(-1,0),(0,-1),(1,1),(-1,-1),(1,-1),(-1,1)]:
        h=np.zeros_like(y)
        a,b=j*spacingZ,i*spacingX
        for k in (2,5,10,22,46,92):
            v,w=96+j*k,96+i*k
            dh=buf[v:v+size,w:w+size]-y
            h=np.maximum(h,(dh-k*(dx*b+dz*a))*inv/np.sqrt(dh*dh+k*k*(a*a+b*b)))
        occlusion+=h
    t=np.stack([nx/(1+inv)*.5+.5,nz/(1+inv)*.5+.5,ridge*.5+.5,1-.133*occlusion],axis=-1)
    return np.uint8(np.clip(t*255+.5,0,255))

def triangle_file(name,h,error):
    height=build/(name+'.height')
    indices=build/(name+'.tri')
    h.tofile(height)
    subprocess.run(['node.exe',str(src/'tools'/'terrain.mjs'),str(height),str(indices),str(len(h)),str(error)],check=True)
    with indices.open('rb') as f:
        nv,ni=struct.unpack('<II',f.read(8))
        xy=np.fromfile(f,'<u2',nv*2).reshape(-1,2)
        faces=np.fromfile(f,'<u4',ni).reshape(-1,3)
    return xy,faces
def build_world():
    build.mkdir(exist_ok=True,parents=True)
    archive=np.load(raw/'relief.npz',allow_pickle=False)
    reflectance=np.load(raw/'optical.npz',allow_pickle=False)
    sources=json.loads((raw/'relief.json').read_bytes())
    out=src.parent/'交付/山河彼岸/data'
    out.mkdir(exist_ok=True,parents=True)
    with (out/'outcrop.bin').open('wb') as f:
        for name in RANGES:reflectance[name].tofile(f)
    with (build/'relief.bin').open('wb') as stream, (out/'geology.bin').open('wb') as atlas:
        stream.write(struct.pack('<I',len(RANGES)))
        for i,(name,params) in enumerate(RANGES.items()):
            n,near,far,span,*_,angle,tolerance=params
            if list(params[:9])!=sources[name]['input']:raise ValueError('New geographical extent requires --prepare')
            yaw=math.radians(angle); sn,cs=math.sin(yaw),math.cos(yaw)
            x,z=grid(n,near,far,span)
            source=archive[name].astype('f')
            if name=='mingsha':
                fine=dunelight.filter_dunes(source)
                source=dunelight.here(fine,n)
            y=landscape(name,source,x,z)
            if name=='mingsha':
                dunelight.gilding(fine,y,out)
            intensity=[1.36,1.09,.94,.0,.58,.82,.68][i]
            detail=flutes(y,intensity,8347+i,2*span/(n-1),(far-near)/(n-1))
            # Keep high frequencies in the normal atlas even when below the mesh threshold.
            ref=cv2.resize(reflectance[name],y.shape,interpolation=cv2.INTER_AREA).astype('f')/255.
            detail+=(ref-blur(ref,4))*[6.7,7,5.3,0,3.6,6.9,4.84][i]
            detail=np.maximum(-16,detail)
            y=np.maximum(-16,y+(blur(detail,.71)-blur(y,.71))*.92)
            xy,faces=triangle_file(name,y,tolerance*[1.42,1.66,1.71,1.,1.29,1.42,1.23][i])
            geo=geomap(detail,2*span/(n-1),(far-near)/(n-1),yaw)
            cv2.resize(geo,(1024,1024),interpolation=cv2.INTER_LINEAR).tofile(atlas)
            v,u=xy[:,1],xy[:,0]
            a,b=x[v,u],z[v,u]
            pos=np.column_stack([a*cs+b*sn,y[v,u],b*cs-a*sn])
            uv=(xy.astype('f')+.5)/n
            # All open edges remain below the original, opaque terrain.
            keep=np.max(pos[faces,1],axis=1)>-12
            faces=faces[keep]
            data=np.column_stack([pos,uv]).astype('<f4')
            print(name,len(pos),'vertices',len(faces),'triangles, highest %.1fm'%y.max(),flush=True)
            stream.write(struct.pack('<II',len(pos),faces.size))
            data.tofile(stream)
            faces.astype('<u4').tofile(stream)
if __name__=='__main__':
    if '--prepare' in sys.argv:prepare()
    build_world()
