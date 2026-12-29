"""Optional field-data preparation only. Set up project-local pyproj, tifffile,
requests, OpenCV, NumPy. Reads public Copernicus Sentinel-2 L2A COG rectangles
without fetching full scenes. Normal builds use saved, reprojected data.
Contains modified Copernicus Sentinel data 2024.
"""
from survey import *
import requests,io,zlib,tifffile,concurrent.futures as cf
from pyproj import Transformer
cache=work/'选材'/'sat'
cache.mkdir(parents=True,exist_ok=True)
# A visible desktop application never contacts the services listed here.
def where(name):
    n,near,far,span,mid,lat,lon,angle,scale,*_=RANGES[name]
    x,z=grid(2048,near,far,span)
    lt,ln=orient(x.astype('d'),z.astype('d')-mid,lat,lon,angle,scale)
    return ln,lt
def scenes(name):
    p=cache/(name+'.json')
    if p.exists():return json.loads(p.read_bytes())
    ln,lt=where(name)
    box=[ln.min(),lt.min(),ln.max(),lt.max()]
    opts={'collections':'sentinel-2-l2a','bbox':','.join(str(round(k,5)) for k in box),
          'datetime':'2024-01-01T00:00:00Z/2024-12-31T23:59:59Z','limit':98}
    r=requests.get('https://earth-search.aws.element84.com/v1/search',params=opts,timeout=60)
    r.raise_for_status()
    db={}
    for item in r.json()['features']:
        k=item['properties']
        src0=item['assets']['visual']
        db[item['id']]={'cloud':k['eo:cloud_cover'],'cover':k['s2:nodata_pixel_percentage'],
                        'az':k['view:sun_azimuth'],'el':k['view:sun_elevation'],
                        'epsg':k['proj:epsg'],'proj':src0['proj:transform'],'url':src0['href']}
    p.write_text(json.dumps(db,indent=1))
    return db
def block(id,url,offset,length):
    file=cache/(id+'_'+str(offset)+'.deflate')
    if not file.exists():
        for trial in range(3):
            try:
                with requests.get(url,headers={'Range':'bytes=%s-%s'%(offset,offset+length-1)},stream=True,timeout=(8,24)) as r:
                    r.raise_for_status()
                    if r.status_code!=206 or len(r.content)!=length:raise IOError(str(r.headers))
                    file.write_bytes(r.content)
                    break
            except Exception:
                if trial==2:raise
    data=file.read_bytes()
    assert len(data)==length
    return data
def measure(name,ids,red=False):
    db=scenes(name)
    ln,lt=where(name)
    channels=1 if red else 3
    form='<u2' if red else 'u1'
    ret=np.zeros((*ln.shape,channels),form)
    for id in ids:
        scene=db[id]
        u,_,l,_,v,t=scene['proj']
        px,py=Transformer.from_crs(4326,scene['epsg'],always_xy=True).transform(ln,lt)
        mx=((px-l)/u-.5).astype('f');my=((py-t)/v-.5).astype('f')
        url=scene['url']
        if red:url=url.replace('TCI.tif','B04.tif');id+='_B04'
        assert url.startswith('https://sentinel-cogs.s3.us-west-2.amazonaws.com/')
        with tifffile.TiffFile(io.BytesIO(block(id,url,0,32768))) as f:
            p=f.pages[0]
            assert p.predictor==2 and int(p.compression)==8 and (p.shape[2:] in ((3,),()))
            b=p.tilewidth; assert p.tilelength==b
            mi=(mx>=1)&(mx<p.shape[1]-2)&(my>=1)&(my<p.shape[0]-2)&(ret[:,:,0]==0)
            if not mi.any():continue
            left=int((mx[mi].min()-1)//b);right=int((mx[mi].max()+1)//b)+1
            up=int((my[mi].min()-1)//b);down=int((my[mi].max()+1)//b)+1
            buf=np.zeros(((down-up)*b,(right-left)*b,channels),form)
            tiles=[(x,y) for x in range(left,right) for y in range(up,down)
                   if (mi&(mx>x*b-2)&(mx<(x+1)*b+1)&(my>y*b-2)&(my<(y+1)*b+1)).any()]
            print(name,id,len(tiles),'tiles',flush=True)
            def run(pair):
                x,y=pair
                ix=x+y*((p.shape[1]+b-1)//b)
                a=block(id,url,p.dataoffsets[ix],p.databytecounts[ix])
                colors=np.frombuffer(zlib.decompress(a),dtype=form).reshape(b,b,channels)
                buf[(y-up)*b:(y+1-up)*b,(x-left)*b:(x+1-left)*b]=np.cumsum(colors,axis=1,dtype=form)
            with cf.ThreadPoolExecutor(4) as pool:list(pool.map(run,tiles))
            data=cv2.remap(buf,mx-left*b,my-up*b,cv2.INTER_CUBIC)
            ret[mi]=data.reshape(*ln.shape,channels)[mi]
        print('pixels without coverage',np.mean(ret[:,:,0]==0),flush=True)
    if red:
        name+='_red'
        ids=[k for k in ids]
    np.savez_compressed(cache/(name+'.npz'),reflectance=ret)
    (cache/(name+'_source.json')).write_text(json.dumps({k:db[k] for k in ids},indent=1))
    if red:ret=np.repeat(np.uint8(np.clip((ret.astype('f')-1000)/42,0,255)),3,axis=2)
    cv2.imencode('.png',cv2.resize(ret,(738,738),interpolation=cv2.INTER_AREA)[:,:,::-1])[1].tofile(cache/(name+'.png'))
if __name__=='__main__':
    if len(sys.argv)>2:measure(sys.argv[1],sys.argv[2:-1] if sys.argv[-1]=='--red' else sys.argv[2:],sys.argv[-1]=='--red')
    else:
        for name in RANGES:
            db=scenes(name);print(name,len(db),flush=True)
            for tile in sorted(set(k.split('_')[1] for k in db)):
                good=sorted([k for k in db if k.split('_')[1]==tile],key=lambda k:db[k]['cloud']+db[k]['cover'])
                print(tile,[(k,round(db[k]['cloud'],1),round(db[k]['cover'],1)) for k in good[:2]],flush=True)


def compact():
    """Save one terrain-control channel per range. The game never shows
    aerial photographs; only reprojected material control fields are retained."""
    source={}
    planes={}
    for tag in RANGES:
        snow=tag in ('himalaya','tianshan')
        name=tag+('_red' if snow else '')
        original=json.loads((cache/(name+'_source.json')).read_text())
        if snow:
            for info in original.values():info['url']=info['url'].replace('TCI.tif','B04.tif')
        p=np.load(cache/(name+'.npz'))['reflectance'].astype('f')
        if snow:
            channel=(np.clip((p[:,:,0]-970)/11100,0,1)**.53)
        else:
            l=p@np.array([.25,.61,.14],'f')
            if name=='mingsha':
                channel=.51+np.clip((l-blur(l,26))/79,-.49,.49)
            else:
                channel=np.clip(l/131,.0,1)
        planes[tag]=np.uint8(channel*255+.5)
        source[tag]=original
        print(tag,np.quantile(channel,[.1,.5,.9]))
    np.savez_compressed(raw/'optical.npz',**planes)
    (raw/'optical.json').write_text(json.dumps(source,indent=2)+'\n')



def sample_band(scene,channel,url,i,j):
    """Reproject a cropped 10 m single-band reflectance field from its COG tiles."""
    if not url.startswith('https://sentinel-cogs.s3.us-west-2.amazonaws.com/'):
        raise ValueError('Unrecognized Sentinel host')
    key=scene+'_'+channel
    with tifffile.TiffFile(io.BytesIO(block(key,url,0,32768))) as f:
        p=f.pages[0]
        b=p.tilewidth
        assert int(p.compression)==8 and p.predictor==2 and p.tilelength==b
        x0,x1=int((i.min()-2)//b),int((i.max()+2)//b)
        y0,y1=int((j.min()-2)//b),int((j.max()+2)//b)
        grid=np.zeros((b*(y1-y0+1),b*(x1-x0+1)),dtype='<u2')
        for x in range(x0,x1+1):
            for y in range(y0,y1+1):
                k=y*((p.shape[1]+b-1)//b)+x
                buf=block(key,url,p.dataoffsets[k],p.databytecounts[k])
                pix=np.frombuffer(zlib.decompress(buf),'<u2').reshape((b,b))
                a,c=(x-x0)*b,(y-y0)*b
                grid[c:c+b,a:a+b]=np.cumsum(pix,axis=1,dtype='<u2')
    value=cv2.remap(grid,(i-x0*b).astype('f'),(j-y0*b).astype('f'),cv2.INTER_CUBIC)
    return value

