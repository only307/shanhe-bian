"""Import local glTF 2.0 model parts and photoscanned foliage.
Nodes are kept in their artists' common coordinate frame until an entire
assembly has been extracted. Reduction never combines separate materials.
"""
from pathlib import Path
import ctypes as ct,struct,json
import numpy as np
from PIL import Image
import cv2
from nursery import Kit,raw,work,out
source=raw/'fieldwork'
SIZE=768
FIRST=150
OPAQUE=20
COUNT=42
class Scan(Kit):
    def __init__(self,name):
        here=source/name
        self.glb=json.loads((here/(name+'.gltf')).read_text('utf-8'))
        self.data=(here/(name+'.bin')).read_bytes()
        im=Image.open(next((here/'textures').glob('*diff*jpg'))).convert('RGBA')
        a=here/'alpha.png'
        if a.is_file():im.putalpha(Image.open(a).convert('L'))
        pixels=np.array(im)
        if name in ('food_apple_01','food_lime_01'):
            # Extend colour into the unused black gutters of the UV islands.
            # It should bleed into the filter kernel, not the model's silhouette.
            k=pixels[:,:,:3]
            for radius in (3,5,9):
                empty=k.max(axis=2)<29
                k[empty]=cv2.dilate(k,np.ones((radius,radius),np.uint8))[empty]
        self.images={0:pixels}

def parts(v,idx):
    _,group=np.unique(np.round(v[:,:3],5),axis=0,return_inverse=True)
    root=np.arange(group.max()+1,dtype=np.int64)
    I=group.reshape(-1)[idx]
    for a,b in np.vstack((I[:,[0,1]],I[:,[1,2]])):
        while root[a]!=a:a=root[a]
        while root[b]!=b:b=root[b]
        root[max(a,b)]=min(a,b)
    while np.any(root[root]!=root):root=root[root]
    link=root[I[:,0]]
    for i in np.unique(link):
        use=idx[link==i]
        vv=v[use.flatten(),:3]
        yield use,vv.min(0),vv.max(0)

def luggage(v,idx,rule):
    # Connected shells keep trim and buckles. Omit the display stand and
    # the pillow; the animal's harness replaces the short leather bridge.
    use=[]
    for it,lo,hi in parts(v,idx.reshape(-1,3)):
        if rule==2:
            if lo[1]>.301 and lo[2]>.063:use.append(it)
        elif hi[2]<.06:use.append(it)
    kept,faces=np.unique(np.concatenate(use).ravel(),return_inverse=True)
    return v[kept].copy(),faces.ravel().astype('<u4')

def pack():
    dll=ct.CDLL(str(work/'optimize.dll'))
    reduce=dll.reducePrimitive
    reduce.argtypes=[ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint]
    reduce.restype=ct.c_uint
    dest=(work/'fieldwork.src').open('wb')
    pictures=[None]*COUNT
    items=0
    dest.write(struct.pack('<I',0))
    def load(name):return Kit(source/(name+'.glb'))
    def cache(k,mat,idx,rule):
        s=idx-FIRST if idx<192 else 26+idx-192
        if idx>=229:s=32+idx-229
        if idx==251:s=38+rule
        if s<0 or pictures[s] is not None:return
        x=k.diffuse(mat)
        if s>=OPAQUE:
            # Premultiplied foliage colours survive hardware mip-map generation.
            x=x.copy()
            x[:,:,:3]=np.uint8(np.float32(x[:,:,:3])*(np.float32(x[:,:,3:4])/255))
        pictures[s]=cv2.resize(x,(SIZE,SIZE),interpolation=cv2.INTER_AREA)
    def process(k,name,materials,target=0,root=False):
        nonlocal items
        gltf=k.glb
        arrays=[];faces=[];count=0
        for i,node in enumerate(gltf['nodes']):
            if 'mesh' not in node:continue
            label=node['name']
            if name=='GT':
                if 'LOD' in label or label.startswith('UCX'):continue
            elif name=='Traffic':
                if 'LOD' in label or label.startswith(('Brake_Discs','UCX')):continue
            elif isinstance(name,str):
                if not label.startswith(name+'_'):continue
            elif i!=name:continue
            assert 'matrix' not in node and 'skin' not in node and 'children' not in node
            for part in gltf['meshes'][node['mesh']]['primitives']:
                mat=part.get('material',0)
                if mat not in materials:continue
                a=part['attributes']
                pos=k.attr(a['POSITION']);n=k.attr(a['NORMAL'])
                if 'scale' in node:
                    scale=np.array(node['scale'],dtype='f')
                    pos=pos*scale;n=n/scale
                if 'rotation' in node:
                    q=np.array(node['rotation'],dtype='f')
                    def rotate(v):return v+2*np.cross(q[:3],np.cross(q[:3],v)+q[3]*v)
                    pos=rotate(pos);n=rotate(n)
                pos=pos+np.array(node.get('translation',[0,0,0]),dtype='f')
                params=gltf['materials'][mat].get('pbrMetallicRoughness',{})
                uvname='TEXCOORD_'+str(params.get('baseColorTexture',{}).get('texCoord',0))
                if 'baseColorTexture' in params:assert uvname in a
                uv=k.attr(a[uvname]) if uvname in a else np.zeros((len(n),2),'f')
                rgb=np.ones_like(pos)
                if 'COLOR_0' in a:rgb*=np.sqrt(np.clip(k.attr(a['COLOR_0'])[:,:3],.04,1))
                kind,rule=materials[mat][:2]
                if len(materials[mat])>2:rgb*=materials[mat][2]
                elif kind<FIRST:
                    factor=gltf['materials'][mat].get('pbrMetallicRoughness',{}).get('baseColorFactor',[1]*4)
                    rgb*=np.power(np.float32(factor[:3]),1/2.2)
                else:cache(k,mat,kind,rule)
                if name=='KTB' and ('Paint' in label or 'Door' in label or 'Bonnet' in label):rule=6
                if name=='KTB' and mat==1:rgb,uv=k.glazing(mat,uv)
                tags=np.full((len(n),2),[kind,rule],'f')
                v=np.ascontiguousarray(np.column_stack((pos,n,uv,rgb,tags)),dtype='<f4')
                idx=k.attr(part['indices']).ravel().astype('<u4')
                if kind==251 and rule in (2,3):v,idx=luggage(v,idx,rule)
                if target and len(idx)>3*target:
                    r=np.ascontiguousarray(v[:,:8])
                    smaller=np.empty_like(idx)
                    size=reduce(r.ctypes.data,len(r),idx.ctypes.data,len(idx),smaller.ctypes.data,3*target)
                    assert size and size%3==0
                    taken,remap=np.unique(smaller[:size],return_inverse=True)
                    v=v[taken];idx=remap.astype('<u4')
                arrays.append(v);faces.append(idx+count);count+=len(v)
        assert arrays,name
        v=np.concatenate(arrays);idx=np.concatenate(faces)
        lo=v[:,:3].min(0);hi=v[:,:3].max(0)
        anchor=(lo+hi)/2
        if root:
            bottom=v[v[:,1]<lo[1]+.071*(hi[1]-lo[1])]
            anchor=bottom[:,:3].mean(0)
        anchor[1]=lo[1]
        v[:,:3]-=anchor
        assert idx.max()<len(v) and np.isfinite(v).all()
        dest.write(struct.pack('<II3f',len(v),len(idx),*(hi-lo)))
        v.tofile(dest);idx.tofile(dest)
        print('%2d %18s %5d triangles %s'%(items,str(name),len(idx)//3,np.round(hi-lo,3)))
        items+=1
    # 0..5 street transport. The sports car file contains three alternate
    # detail levels plus physics hulls. Only take the main scene.
    process(load('sport'),'GT',{0:(150,1),1:(18,0),2:(0,0),3:(13,0),4:(151,1),
            5:(14,0),6:(13,0,(.88,.95,1)),7:(13,0,(.74,.083,.092))})
    glass=(14,0,(.154,.205,.259))
    process(load('town-parked-kei-truck'),'KTB',{3:(152,1),1:glass,4:(153,2)})
    k=load('town-parked-bicycle-kit')
    process(k,'MCB',{0:(154,1),1:(13,0),2:glass})
    process(k,'MCK',{3:(155,1),1:(13,0),4:glass})
    process(load('town-parked-scooter'),'SCC',{5:(156,1),6:(157,2),2:glass})
    k=load('town-alley-potted-plant-cluster')
    process(k,'CLA',{1:(158,3),0:(172,5)})
    process(k,'CLB',{2:(159,3),0:(172,5)})
    process(k,'PRP',{6:(160,3),0:(172,5)})
    k=load('town-street-tree-kit')
    process(k,'TDW',{2:(161,4),3:(173,5)},root=True)
    process(k,'TGK',{4:(162,4),5:(174,5)},root=True)
    k=load('town-japanese-style-andon-streetlight')
    process(k,'WA',{4:(163,4),5:(164,7)})
    process(k,'LF',{0:(165,4),1:(166,7)})
    # 12..20 rounded granite, mossy shore rock and dry talus. Coarser
    # fragments in a cluster share lighting but have distinct silhouettes.
    for name,idx,ids,target in [('rock_moss_set_02',167,[1,3,5],156),
                    ('namaqualand_stones_01',168,[0,2,4],66),
                    ('namaqualand_rocks_01',169,[0,1,3],166)]:
        k=Scan(name)
        for n in ids:process(k,n,{0:(idx,0)},target=target)
    k=Scan('grass_bermuda_01')
    for n in (0,1,3,4,6,7,15,18):process(k,n,{0:(170,5)})
    process(Scan('celandine_01'),0,{0:(171,5)},target=221)
    k=load('nature-grass-reed-kit')
    for name in ('GrassReedClump','GrassDune','GrassMiscanthusPlume','GrassCattail'):
        process(k,name,{1:(175,5),0:(0,0,(.44,.32,.19))},target=168)
    for i,(name,node,budget) in enumerate([
            ('didelta_spinosa',2,475),('wild_rooibos_bush',3,231),
            ('shrub_sorrel_01',5,208),('flower_gazania',3,861),
            ('flower_ursinia',4,1012),('flower_heliophila',2,1166)]):
        process(Scan(name),node,{0:(192+i,5)},target=budget)
    process(load('sport'),'Traffic',{0:(150,1),1:(18,0),2:(0,0),3:(13,0),4:(151,1),
            5:(14,0),6:(15,0,(.839,.928,1)),7:(15,0,(1,.197,.072))},target=124)
    for idx,name in enumerate(['food_apple_01','food_lime_01','food_pears_asian_01']):
        k=Scan(name)
        for j in range(3 if idx==2 else 1):
            process(k,j,{0:(229+idx,3)},target=1250)
    for idx,(name,n) in enumerate([('lifebuoy',971),('old_tyre',551),('ocean_buoy',1810)]):
        process(Scan(name),0,{0:(232+idx,3)},target=n)
    # The two nodes share the lamp origin. The wick lights only the glass.
    process(load("fisherman-with-fishing-net"),0,{0:(251,0)},target=7210)
    process(Scan("Lantern_01"),"Lantern",{0:(251,1),1:(15,8,(1,.652,.298))},target=1670)
    process(load('saddlebags'),0,{0:(251,2)},target=1920)
    process(load('bedroll'),0,{0:(251,3)},target=1330)
    dest.seek(0); dest.write(struct.pack('<I',items));dest.close()
    assert items==53
    assert all(v is not None for v in pictures),[i for i,v in enumerate(pictures) if v is None]
    with (out/'fieldwork.bin').open('wb') as f:
        for p in pictures:p.tofile(f)
if __name__=='__main__':pack()

