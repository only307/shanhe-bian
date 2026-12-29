"""Offline neighbourhoods. The source cut is stored with the project.

--prepare uses the separately downloaded, attributed Figshare v7 city file.
For routine builds the extracted rings and triangulated roofs are sufficient.
"""
from pathlib import Path
import sys,struct,json
import numpy as np

root=Path(__file__).resolve().parents[2]
build=root/'制作记录'/'build'
raw=root/'工程'/'raw'/'data'/'huangpu'
soft=root/'制作记录'/'选材'/'shHeight'
# Cross-stream offset and downrange coordinate, both in metres.
patches=[
 (-2750,1370, -567,1450, .537, -9),
 ( 1620, -650, 569,1450, .555,  6),
]
def pose(ux,uz,du,dz,scale,angle):
    t=np.radians(angle)
    cs=scale*np.cos(t)
    sn=scale*np.sin(t)
    def world(X,Z):
        return du+(X-ux)*cs-(Z-uz)*sn,dz+(X-ux)*sn+(Z-uz)*cs
    return world
def pick(U,D,sign):
    bearing=np.degrees(np.arctan2(abs(U),D))
    return ((U*sign>136)&(U*sign<985)&(bearing>7.9)&(bearing<30.61)
            &(D>623)&(D<2343)&(D>1.82*(363+57*np.sin(.009*U/1.82+.55)+.00029*(U/1.82)**2)+118))

def prepare():
    import hashlib,zipfile,shutil
    sys.path.insert(0,str(root/'制作记录'/'packages'))
    import shapefile,shapely,mapbox_earcut,pyproj
    from shapely.geometry import Polygon
    from shapely.geometry.polygon import orient
    raw.mkdir(exist_ok=True)
    archive=soft/'cmab.zip'
    with archive.open('rb') as stream:
        digest=hashlib.file_digest(stream,'md5').hexdigest()
    if digest!='41c6a0014287fc2101f69c497018ea5c':
        raise ValueError('Use the unmodified Shanghai v7 data file')
    with zipfile.ZipFile(archive) as zf:
        current=next(f[:-4] for f in zf.namelist() if f.endswith('shanghai_20201231_all.shp'))
        for ext in ('.dbf','.prj','.cpg','.shp','.shx'):
            dest=soft/('metropolis'+ext)
            with zf.open(current+ext) as src, dest.open('wb') as out:
                shutil.copyfileobj(src,out,1<<20)
    sr=shapefile.Reader(str(soft/'metropolis.shp'),encodingErrors='replace')
    # Limit candidates by the projected bounds in the shape index. No calls
    # to an online map provider and no spatial database are required.
    ca=soft
    shx=np.memmap(ca/'metropolis.shx','>i4',mode='r',offset=100).reshape(-1,2).astype('i8')
    n=len(shx)
    fh=np.memmap(ca/'metropolis.shp','u1',mode='r')
    def chunk(t,file=fh):
        return file[(2*shx[:,0,None]+t+np.arange(8)[None,:])].view('<f8').ravel()
    x0,y0,x1,y1=[chunk(i) for i in (12,20,28,36)]
    cx=(x0+x1)*.5;cy=(y0+y1)*.5
    lon0,lat0=121.5,31.24
    project=pyproj.Transformer.from_crs(4326,3857,always_xy=True).transform
    mx,my=project(lon0,lat0)
    f=np.cos(np.radians(lat0))
    u,v=(cx-mx)*f,(cy-my)*f
    
    records=[]
    for patch in patches:
        conv=pose(*patch)
        width,height=conv(u,v)
        chosen=pick(width,height,np.sign(patch[2]))
        for ix in np.flatnonzero(chosen):
            shape=sr.shape(int(ix))
            # Sub-pixel courtyards are capped on these background roofs.
            points=np.asarray(shape.points,float)
            world=np.column_stack(conv(*((points-[mx,my])*f).T))
            cuts=list(shape.parts)+[len(points)]
            parts=[world[a:b] for a,b in zip(cuts,cuts[1:]) if b>=a+3]
            if not parts:
                continue
            part=max(parts,key=lambda ring:Polygon(ring).area)
            geo=Polygon(part)
            if not geo.is_valid:
                geo=geo.buffer(0)
            if geo.is_empty:
                continue
            if geo.geom_type=='MultiPolygon':
                geo=max(geo.geoms,key=lambda g:g.area)
            geo=orient(geo.simplify(1.382),1.)
            if geo.area<42 or geo.area>4030 or geo.length>321:
                continue
            if geo.area<geo.convex_hull.area*.36:
                continue
            pts=np.asarray(geo.exterior.coords[:-1],dtype='<f4')
            if len(pts)<3 or len(pts)>64:
                continue
            roof=mapbox_earcut.triangulate_float32(pts,np.array([len(pts)],'u4'))
            if not len(roof):
                continue
            rec=sr.record(int(ix))
            use={'Residence':0,'Office':1,'Business':2,'Public service':3}.get(rec.Function,4)
            year=int(rec.Age) if str(rec.Age).isdigit() else 0
            center=geo.representative_point()
            tag=[int(ix),use,year,len(pts),len(roof)]
            size=[float(center.x),float(center.y),float(rec.Height),float(geo.area)]
            records.append((tag,size,pts,roof))
    np.savez_compressed(raw/'blocks.npz',
        lot=np.asarray([a for a,b,c,d in records],'<u4'),
        size=np.asarray([b for a,b,c,d in records],'<f4'),
        points=np.concatenate([c for a,b,c,d in records]),
        roof=np.concatenate([d for a,b,c,d in records]).astype('<u4'))
    print(len(records),'roofs,',sum(len(c) for a,b,c,d in records),'corners.')
    source=dict(dataset="CMAB-The World's First National-Scale Multi-Attribute Building Dataset",
        release="2025, version 7", authors=["Yecheng Zhang","Huimin Zhao","Ying Long"], publisher="figshare",
        reference="https://doi.org/10.6084/m9.figshare.27992417.v7",
        download="https://ndownloader.figshare.com/files/53799290",filename="shanghai.zip",
        md5=digest,member=current+'.shp',rights="Creative Commons Attribution 4.0 International",
        terms="https://creativecommons.org/licenses/by/4.0/",
        rights_record="https://api.datacite.org/dois/10.6084/m9.figshare.27992417.v7",
        changes="Selected exterior footprints, locally rescaled from EPSG:3857, moved to two fictional blocks, simplified and triangulated. Height and use estimates guide an artistic reconstruction. Roof details, facade materials and illumination are new.",
        lon_lat=[lon0,lat0],patches=patches,count=len(records))
    (raw/'source.json').write_text(json.dumps(source,indent=2)+'\n',encoding='utf8')

def compile_blocks():
    with np.load(raw/'blocks.npz',allow_pickle=False) as data:
        lot,size,pts,roof=(data[k] for k in ('lot','size','points','roof'))
    assert len(lot)==len(size) and lot[:,3].sum()==len(pts) and lot[:,4].sum()==len(roof)
    assert np.isfinite(pts).all() and np.isfinite(size).all()
    with (build/'blocks.src').open('wb') as out:
        out.write(struct.pack('<I',len(lot)))
        vi=ri=0
        for a,b in zip(lot,size):
            n,t=map(int,a[3:])
            assert 3<=n<=64 and 3<=t<=189 and t%3==0 and roof[ri:ri+t].max()<n
            out.write(a.tobytes()+b.tobytes()+pts[vi:vi+n].tobytes()+roof[ri:ri+t].tobytes())
            vi+=n
            ri+=t
    print('Building footprints:',len(lot))

if __name__=='__main__':
    if '--prepare' in sys.argv:
        prepare()
    compile_blocks()
