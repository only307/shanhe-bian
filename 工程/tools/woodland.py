"""Prepare and expand world-space tree samples. The game and default
offline build never need the multi-million triangle originals. The glTF
sources for --prepare are packed under raw/data/forest.
"""
from pathlib import Path
from PIL import Image
import numpy as np,json,ctypes as ct,sys
from nursery import Kit,raw,work,out
trees={'fir_tree_01':[0,1,2], 'island_tree_01':[0], 'island_tree_03':[0],
       'tree_small_02':[0], 'jacaranda_tree':[0], 'shrub_01':[0],
       'shrub_02':[1,3],'shrub_03':[0],'shrub_04':[0]}
woods=raw/'forest'
packed=raw/'arboretum.npz'
class Source(Kit):
    def __init__(self,key):
        self.folder=woods/key
        self.glb=json.loads((self.folder/(key+'.gltf')).read_text('utf8'))
        self.data=np.memmap(self.folder/(key+'.bin'),dtype=np.uint8,mode='r')
        self.cover=next(self.folder.glob('*.png'))
        self.images={}
    def bitmap(self,m):
        if m not in self.images:
            tex=self.glb['materials'][m]['pbrMetallicRoughness']['baseColorTexture']['index']
            im=self.glb['images'][self.glb['textures'][tex]['source']]['uri']
            col=Image.open(self.folder/im).convert('RGBA')
            assert col.width==col.height
            leaf='leaves' in im or 'twig' in im or len(self.glb['materials'])==1
            if leaf:col.putalpha(Image.open(self.cover).convert('L').resize(col.size))
            self.images[m]=(np.ascontiguousarray(np.asarray(col)),int(leaf))
        return self.images[m]
    def draw(self,index,dll):
        node=self.glb['nodes'][index]
        assert 'scale' not in node and 'matrix' not in node
        parts=self.glb['meshes'][node['mesh']]['primitives']
        def rotate(v):
            if 'rotation' not in node:return v
            q=np.float32(node['rotation'])
            return v+2*np.cross(q[:3],np.cross(q[:3],v)+q[3]*v)
        samples=[rotate(self.attr(p['attributes']['POSITION'])) for p in parts]
        lo=np.min([v.min(0) for v in samples],0)
        hi=np.max([v.max(0) for v in samples],0)
        ground=[v[v[:,1]<lo[1]+.041*(hi[1]-lo[1])] for v in samples]
        base=np.concatenate(ground).mean(0);base[1]=lo[1]
        inv=1./(hi[1]-lo[1])
        extent=np.float32(np.maximum(hi-base,base-lo)*inv);extent[1]=.5
        transform=np.array([*base,inv],dtype='<f4')
        dll.beginTree(extent.ctypes.data)
        for p,x in zip(parts,samples):
            attr=p['attributes']
            n=rotate(self.attr(attr['NORMAL']))
            uv=self.attr(attr['TEXCOORD_0']) if 'TEXCOORD_0' in attr else np.zeros((len(n),2),dtype='f')
            tex,leaf=self.bitmap(p['material'])
            ids=np.ascontiguousarray(self.attr(p['indices']).ravel(),dtype='<u4')
            assert ids.max()<len(x) and len(ids)%3==0 and x.dtype==n.dtype==uv.dtype==np.float32
            assert all(t.flags.c_contiguous for t in [x,n,uv,ids,tex])
            dll.addTree(x.ctypes.data,n.ctypes.data,uv.ctypes.data,ids.ctypes.data,len(x),len(ids),
                         tex.ctypes.data,len(tex),transform.ctypes.data,leaf)
        img=np.empty((3,3,320,320,4),np.uint8)
        shape=np.empty((3,6),'<f4')
        dll.finishTree(img.ctypes.data,shape.ctypes.data)
        print(node['name'],(hi-lo).round(2),np.round((img[...,3]>58).mean(axis=(1,2,3)),3),flush=True)
        assert img[...,3].max()>150
        return img,shape

def prepare():
    dll=ct.CDLL(str(work/'woodland.dll'))
    P=ct.c_void_p;I=ct.c_uint
    dll.beginTree.argtypes=[P];dll.beginTree.restype=None
    dll.addTree.argtypes=[P,P,P,P,I,I,P,I,P,I];dll.addTree.restype=None
    dll.finishTree.argtypes=[P,P];dll.finishTree.restype=None
    arrays=[]; shapes=[]
    for name,ids in trees.items():
        kit=Source(name)
        for i in ids:
            data,record=kit.draw(i,dll)
            arrays.append(data);shapes.append(record)
    np.savez_compressed(packed,atlas=np.stack(arrays),shape=np.stack(shapes))
def expand():
    with np.load(packed) as leaf:
        assert leaf['atlas'].shape==(12,3,3,320,320,4)
        # Use one fixed, pre-composited crown on cliffs over a kilometre
        # away. At that range the largest movement on the platform separates
        # front and back branches by much less than one pixel at 1080p.
        # Normal offsets and luminance are all premultiplied in woodland.cpp.
        data=leaf['atlas']
        blocks=data[3:7].astype('f')/255
        merged=np.zeros_like(blocks[:,:,0])
        for k in range(3):
            layer=blocks[:,:,k]
            merged=layer+merged*(1-layer[...,3:4])
        far=np.uint8(np.clip(255*merged+.5,0,255))
        with (out/'woodland.bin').open('wb') as dest:
            data.tofile(dest)
            far.tofile(dest)
        leaf['shape'].tofile(work/'woodland.src')
if __name__=='__main__':
    if '--prepare' in sys.argv:prepare()
    expand()

