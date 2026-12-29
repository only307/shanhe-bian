"""Extract selected assemblies from CC0 architectural glTF kits.
--prepare refreshes the editable, self-contained GLBs. The standard offline
build reads these GLBs and needs no separate downloads or glTF runtime.
"""
from pathlib import Path
from io import BytesIO
import json,struct,sys,hashlib
from PIL import Image
import numpy as np
import cv2
from nursery import Kit,raw,work,out
source=raw/'blocks'
# A prefix selects the actual authored components, including their UV islands.
parts=[
 ('business-hotel-building','RF_Tank','Tank',222),
 ('business-hotel-building','RF_Fan','Fans',222),
 ('business-hotel-building','RF_PH_','Access',223),
 ('tiled-condominium-tower','SH_Tank','Drum',222),
 ('tiled-condominium-tower','SH_Aerial','Yagi',222),
 ('midrise-office-external-stair-building','OF_GStair','FireEscape',222),
 ('midrise-office-external-stair-building','OF_SStair','Flight',222),
 ('midrise-office-external-stair-building','OF_RCub','Generator',222),
 ('house-service-yard-kit','HPW_','HeatPump',222),
 ('house-service-yard-kit','LDS_','Laundry',222),
 ('house-service-yard-kit','LPG_','Cylinder',222),
 ('retro-wall-lantern-kit','HL_','Square',222),
 ('retro-wall-lantern-kit','GN_','Hood',222),
 ('retro-wall-lantern-kit','CL_','Coach',222),
 ('izakaya-shopfront-dressing-kit','CHL_','Chochin',224),
 ('izakaya-shopfront-dressing-kit','SDR_','Sudare',223),
 ('shopfront-display-kit','AFB_','Board',223),
 ('shopfront-display-kit','DWG_','Cart',223),
 ('back-alley-crate-clutter-kit','BC2_','Milk',223),
 ('back-alley-crate-clutter-kit','OC_','Storage',223),
 ('motorcycle-kit','MCA_','Motorbike',222),
]
def frames(g):
    poses={}
    def traverse(index,parent):
        n=g['nodes'][index]
        if 'matrix' in n:a=np.float64(n['matrix']).reshape(4,4).T
        else:
            a=np.eye(4)
            x,y,z,w=n.get('rotation',[0,0,0,1])
            a[:3,:3]=np.array([[1-2*(y*y+z*z),2*(x*y-w*z),2*(x*z+w*y)],
                                [2*(x*y+w*z),1-2*(x*x+z*z),2*(y*z-w*x)],
                                [2*(x*z-w*y),2*(y*z+w*x),1-2*(x*x+y*y)]])
            a[:3,:3]*=n.get('scale',[1,1,1])
            a[:3,3]=n.get('translation',[0,0,0])
        a=parent@a;poses[index]=a
        for k in n.get('children',[]):traverse(k,a)
    for i in g['scenes'][g.get('scene',0)]['nodes']:traverse(i,np.eye(4))
    return poses

def compact(k,prefixes,where):
    g=k.glb
    h=dict(asset={'version':'2.0','generator':'Rivers Beyond, static subset of CC0 source meshes'},
           scene=0,scenes=[{'nodes':[]}],nodes=[],meshes=[],images=[],textures=[],materials=[],bufferViews=[],accessors=[])
    blob=bytearray()
    def add(table,item):
        i=len(h[table]);h[table].append(item)
        return i
    def view(data):
        blob.extend(bytes((-len(blob))%4))
        v=add('bufferViews',dict(buffer=0,byteOffset=len(blob),byteLength=len(data)))
        blob.extend(data)
        return v
    cache={}
    def material(i):
        if i in cache:return cache[i]
        src=g['materials'][i]
        pbr=src['pbrMetallicRoughness']
        factors={a:b for a,b in pbr.items() if a.endswith('Factor')}
        if 'baseColorTexture' in pbr:
            pic=g['images'][g['textures'][pbr['baseColorTexture']['index']]['source']]
            img=Image.open(BytesIO(k.stream(pic['bufferView']))).convert('RGBA')
            img.thumbnail((1024,1024),Image.Resampling.LANCZOS)
            buf=BytesIO();img.save(buf,format='PNG')
            im=add('images',dict(mimeType='image/png',bufferView=view(buf.getvalue())))
            factors['baseColorTexture']={'index':add('textures',dict(source=im))}
        mat=dict(name=src['name'],pbrMetallicRoughness=factors,doubleSided=True)
        for key in ('alphaMode','alphaCutoff','emissiveFactor'):
            if key in src:mat[key]=src[key]
        cache[i]=add('materials',mat)
        return cache[i]
    def arr(v,pos=False):
        v=np.ascontiguousarray(v)
        a=dict(bufferView=view(v.tobytes()),componentType=5126 if v.dtype.kind=='f' else 5125,
               count=len(v),type={1:'SCALAR',2:'VEC2',3:'VEC3'}[v.shape[1]])
        if pos:a.update(min=v.min(0).tolist(),max=v.max(0).tolist())
        return add('accessors',a)
    pose=frames(g)
    for i,n in enumerate(g['nodes']):
        if 'mesh' not in n or not n['name'].startswith(prefixes):continue
        t=pose[i];primitives=[]
        for geo in g['meshes'][n['mesh']]['primitives']:
            a=geo['attributes'];mid=geo['material']
            pos=(k.attr(a['POSITION'])@t[:3,:3].T+t[:3,3]).astype('<f4')
            norm=k.attr(a['NORMAL'])@np.linalg.inv(t[:3,:3])
            norm/=np.maximum(1e-8,np.linalg.norm(norm,axis=1,keepdims=True))
            prm=g['materials'][mid]['pbrMetallicRoughness']
            key='TEXCOORD_'+str(prm.get('baseColorTexture',{}).get('texCoord',0))
            uv=k.attr(a[key]) if key in a else np.zeros((len(pos),2))
            attr=dict(POSITION=arr(pos,True),NORMAL=arr(norm.astype('<f4')),TEXCOORD_0=arr(uv.astype('<f4')))
            idx=k.attr(geo['indices']).astype('<u4')
            if np.linalg.det(t[:3,:3])<0:idx=idx.reshape(-1,3)[:,::-1].reshape(-1,1)
            primitives.append(dict(attributes=attr,material=material(mid),indices=arr(idx)))
        slot=add('meshes',dict(name=n['name'],primitives=primitives))
        h['scenes'][0]['nodes'].append(add('nodes',dict(name=n['name'],mesh=slot)))
    blob.extend(bytes((-len(blob))%4));h['buffers']=[{'byteLength':len(blob)}]
    meta=json.dumps(h,separators=(',',':')).encode('utf8');meta+=b' '*((-len(meta))%4)
    with where.open('wb') as dest:
        dest.write(struct.pack('<5I',0x46546c67,2,28+len(meta)+len(blob),len(meta),0x4e4f534a))
        dest.write(meta);dest.write(struct.pack('<II',len(blob),0x004e4942));dest.write(blob)

def prepare():
    source.mkdir(parents=True,exist_ok=True)
    log=[]
    for kit in dict.fromkeys(a[0] for a in parts):
        name='town-'+kit
        path=work.parent/'选材'/'kits'/(name+'.glb')
        prefixes=tuple(a[1] for a in parts if a[0]==kit)
        compact(Kit(path),prefixes,source/(name+'.glb'))
        log.append(dict(url='https://3d.freegameui.net/en/models/'+name,
                        originalSHA256=hashlib.sha256(path.read_bytes()).hexdigest(),selected=prefixes))
        print(name,(source/(name+'.glb')).stat().st_size)
    (source/'sources.json').write_text(json.dumps(log,indent=2),'utf-8')

if __name__=='__main__' and '--prepare' in sys.argv:prepare()


def pack():
    slots,images={},[]
    geo=(work/'district.src').open('wb')
    geo.write(struct.pack('<I',len(parts)))
    kits={}
    for kit,prefix,key,kind in parts:
        if kit not in kits:kits[kit]=Kit(source/('town-'+kit+'.glb'))
        k=kits[kit]
        g=k.glb;vv=[];ii=[];base=0
        for node in g['nodes']:
            if 'mesh' not in node or not node['name'].startswith(prefix):continue
            for part in g['meshes'][node['mesh']]['primitives']:
                attrs=part['attributes'];i=part['material'];mat=g['materials'][i]
                p=k.attr(attrs['POSITION']);n=k.attr(attrs['NORMAL']);uv=k.attr(attrs['TEXCOORD_0'])
                name=mat['name']
                pbr=mat['pbrMetallicRoughness']
                col=np.power(np.float32(pbr.get('baseColorFactor',[1,1,1,1])[:3]),1/2.2)
                textured='baseColorTexture' in pbr
                style=kind
                if 'Glass' in name and not textured:style=225
                if 'MAT_RWL_Light_' in name or 'MAT_IZK_Bulb' in name:style=226
                if style in (225,226):col=np.ones(3,dtype='f')
                if 'MC_Bulbs' in name:style=227
                if (kit,i) not in slots:
                    im=k.diffuse(i)
                    if not textured:im=np.uint8(np.ones((1,1,4))*255)
                    small=cv2.resize(im,(512,512),interpolation=cv2.INTER_AREA)
                    slots[kit,i]=len(images)
                    images.append(small)
                slot=slots[kit,i]
                packed=np.broadcast_to(np.float32([*col,style,slot]),(len(p),5))
                vv.append(np.column_stack((p,n,uv,packed)))
                ii.append(k.attr(part['indices']).ravel()+base);base+=len(p)
        xyz=np.concatenate(vv).astype('<f4')
        index=np.concatenate(ii).astype('<u4')
        hi=xyz[:,:3].max(0);lo=xyz[:,:3].min(0)
        origin=(hi+lo)*.5;origin[1]=lo[1]
        xyz[:,:3]-=origin
        assert index.max()<len(xyz) and np.isfinite(xyz).all() and np.all(hi>lo)
        geo.write(struct.pack('<II3f',len(xyz),len(index),*(hi-lo)))
        xyz.tofile(geo);index.tofile(geo)
        print('%s: %d tris, %s'%(key,len(index)//3,np.round(hi-lo,3)))
    geo.close()
    print('district texture layers',len(images))
    assert 0<len(images)<=128
    with (out/'district.bin').open('wb') as f:
        for im in images:im.tofile(f)
if __name__=='__main__':pack()
