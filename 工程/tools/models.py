"""Static commodity props imported under CC0, scaled in the world compiler.
Repack only the shader channels we need. Reduce each animal according to its
size on screen. Raw GLBs remain editable and can be replaced independently.
"""
from io import BytesIO
from pathlib import Path
import numpy as np
from PIL import Image
import cv2, ctypes as ct, struct
from nursery import Kit,raw,work,out

catalog = [
    ('potala-palace',19532), ('tibetan-buddhist-monastery',18500),
    ('white-sheep',3710), ('woolly-sheep',2690), ('bay-horse',4250),
    ('appaloosa-horse',3860), ('bactrian-camel',4320), ('domestic-yak',4140),
    ('nomad-yurt-tent',5900), ('wooden-sampan-boat',4100),
    ('chinese-garden-pavilion',8250), ('chinese-courtyard-house',5810),
    ('ancient-chinese-house',8400), ('chinese-junk-ship',9380),
    ('red-car',20600), ('small-fishing-boat',10600),
    ('lobster-fishing-boat',8100), ('river-cruise-ship',11800), ('luxury-motor-yacht',8400),
    ('flying-red-tailed-hawk',8926),
    ('woman-holding-umbrella',3680), ('elderly-asian-man',2380),
    ('elderly-asian-woman',2370), ('street-vendor-with-fruit-cart',3620),
    ('mongolian-man-in-deel',3178), ('saddled-riding-horse',4980),
    ('border-collie-sheepdog',2116),
]
def build():
    dll=ct.CDLL(str(work/'optimize.dll'))
    reduce=dll.reducePrimitive
    reduce.argtypes=[ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint]
    reduce.restype=ct.c_uint
    smooth=dll.reduceArticulated
    smooth.argtypes=reduce.argtypes
    smooth.restype=ct.c_uint
    retain={name for name,_ in catalog[2:9]}|{name for name,_ in catalog[24:]}
    dest=work/'models.src'
    with dest.open('wb') as f,(out/'models.bin').open('wb') as tex:
        f.write(struct.pack('<I',len(catalog)))
        for name,target in catalog:
            k=Kit(raw/'harbour'/(name+'.glb'))
            h=k.glb
            assert len(h['nodes'])==len(h['meshes'])==1 and len(h['meshes'][0]['primitives'])==1
            assert all(n not in h['nodes'][0] for n in ('matrix','rotation','scale','translation','skin'))
            part=h['meshes'][0]['primitives'][0]
            att=part['attributes']
            v=np.ascontiguousarray(np.column_stack([k.attr(att[e]) for e in ('POSITION','NORMAL','TEXCOORD_0')]),dtype='<f4')
            ind=k.attr(part['indices']).astype('<u4').ravel()
            assert ind.max()<len(v) and np.isfinite(v).all()
            smaller=np.empty_like(ind)
            collapse=smooth if name in retain else reduce
            size=collapse(v.ctypes.data,len(v),ind.ctypes.data,len(ind),smaller.ctypes.data,3*target)
            assert size>0 and size<=len(ind) and size%3==0
            taken,remap=np.unique(smaller[:size],return_inverse=True)
            u=v[taken].copy()
            lo,hi=u[:,:3].min(0),u[:,:3].max(0)
            root=(lo+hi)*.5;root[1]=lo[1]
            u[:,:3]-=root
            f.write(struct.pack('<II3f',len(u),size,*(hi-lo)))
            u.tofile(f);remap.astype('<u4').tofile(f)
            diffuse=k.diffuse(0).copy()
            pbr=h['materials'][0]['pbrMetallicRoughness']
            mat=h['textures'][pbr['metallicRoughnessTexture']['index']]['source']
            mr=np.asarray(Image.open(BytesIO(k.stream(h['images'][mat]['bufferView']))).convert('RGB'))
            diffuse[:,:,3]=mr[:,:,1]
            cv2.resize(diffuse,(768,768),interpolation=cv2.INTER_AREA).tofile(tex)
            print('%-28s %5d -> %5d tris'%(name,len(ind)//3,size//3))
if __name__=='__main__':build()

