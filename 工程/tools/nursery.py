"""Offline glTF 2.0 reader for the six CC0 model kits used in Rivers Beyond.
Only local, uncompressed, static data is accepted. The runtime consumes the
existing vertex/index format and texture arrays. No glTF library is shipped.
"""
from pathlib import Path
from io import BytesIO
import struct,json,numpy as np,cv2,sys
from PIL import Image
base=Path(__file__).resolve().parents[1]
raw=base/'raw'/'data'
work=base.parent/'制作记录'/'build'
out=base.parent/'交付'/'山河彼岸'/'data'
cv2.setNumThreads(4)
DIM=1024
class Kit:
    def __init__(self,path):
        with path.open('rb') as f:
            sig,v,l,n,chunk=struct.unpack('<5I',f.read(20))
            assert sig==0x46546c67 and v==2 and chunk==0x4e4f534a
            self.glb=json.loads(f.read(n))
            n,chunk=struct.unpack('<2I',f.read(8)); assert chunk==0x004e4942
            self.data=f.read(n)
        assert len(self.data)==n
        self.images={}
    def stream(self,index):
        v=self.glb['bufferViews'][index]
        assert v['buffer']==0 and not v.get('byteStride')
        a=v.get('byteOffset',0)
        return memoryview(self.data)[a:a+v['byteLength']]
    def attr(self,idx):
        a=self.glb['accessors'][idx]
        dtype={5121:'u1',5123:'<u2',5125:'<u4',5126:'<f4'}[a['componentType']]
        dim={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]
        v=np.frombuffer(self.stream(a['bufferView']),dtype=dtype,count=a['count']*dim,offset=a.get('byteOffset',0))
        if a.get('normalized'):v=v.astype('f')/np.iinfo(dtype).max
        return v.reshape(a['count'],dim)
    def diffuse(self,c):
        if c not in self.images:
            mat=self.glb['materials'][c]
            params=mat.get('pbrMetallicRoughness',{})
            if 'baseColorTexture' in params:
                t=self.glb['textures'][params['baseColorTexture']['index']]
                view=self.glb['images'][t['source']]['bufferView']
                self.images[c]=np.asarray(Image.open(BytesIO(self.stream(view))).convert('RGBA'))
            else:self.images[c]=np.uint8(np.array(params.get('baseColorFactor',[1,1,1,1]))[None,None,:]*255)
        return self.images[c]
    def glazing(self,mat,uv):
        # This asset uses a small palette for windows and lamp lenses.
        # Each island refers to exactly one RGBA swatch. Bake unfiltered
        # transmission parameters so no mip level can mix unlike glass.
        t=self.diffuse(mat)
        u,v=np.int32((uv%1)*[t.shape[1],t.shape[0]]).T
        rgba=t[v,u].astype('f')/255
        return rgba[:,:3],np.ascontiguousarray(np.column_stack([rgba[:,3],np.zeros(len(u),'f')]))
    def model(self,name,vehicle=False):
        solids=[];leaves=[]
        for node in self.glb['nodes']:
            if not node['name'].startswith(name+'_'):continue
            assert all(k not in node for k in ('scale','matrix','skin','children'))
            # Cars have scene display translations, the trees are already in world coords.
            for face in self.glb['meshes'][node['mesh']]['primitives']:
                assert face.get('mode',4)==4
                m=face['material']; at=face['attributes']
                pos=self.attr(at['POSITION']);n=self.attr(at['NORMAL'])
                if 'rotation' in node:
                    q=np.asarray(node['rotation'],dtype='f')
                    def rotate(v):
                        return v+2*np.cross(q[:3],np.cross(q[:3],v)+q[3]*v)
                    pos=rotate(pos); n=rotate(n)
                if 'translation' in node:pos=pos+np.asarray(node['translation'],dtype='f')
                uv=self.attr(at['TEXCOORD_0']) if 'TEXCOORD_0' in at else np.zeros((len(pos),2),'f')
                vcol=self.attr(at['COLOR_0'])[:,:3] if 'COLOR_0' in at else np.ones_like(pos)
                ids=self.attr(face['indices']).ravel().astype('<u4')
                leaf='Foliage' in node['name']
                tex=self.diffuse(m)
                if leaf:
                    rgb=np.sqrt(np.clip(vcol,.06,1))
                    self.leafImage=tex
                    leaves.append((pos,n,uv,rgb,ids,1))
                elif not vehicle:
                    w,h=tex.shape[1],tex.shape[0]
                    clr=tex[np.int32((uv[:,1]%1)*h)%h,np.int32((uv[:,0]%1)*w)%w,:3].astype('f')/255
                    color=(.36*clr+.64*np.mean(clr,axis=0))*np.sqrt(np.clip(vcol,.15,1))
                    solids.append((pos,n,uv,color,ids,0))
                else:
                    paint=('Paint' in node['name'] or 'Door' in node['name'] or 'Bonnet' in node['name'])
                    kind={0:120,4:121,1:14,2:13,3:122,5:123}[m]
                    clr=np.ones_like(pos)
                    if m==1:clr,uv=self.glazing(m,uv)
                    if m==2:clr[:]=[.593,.632,.715]
                    if paint and (m==0 or m==4):kind+=4
                    solids.append((pos,n,uv,clr,ids,kind))
        all0=np.concatenate([r[0] for r in solids+leaves])
        lo,hi=all0.min(axis=0),all0.max(axis=0)
        anchor=(lo+hi)*.5
        if not vehicle:
            ground=all0[all0[:,1]<lo[1]+.035*(hi[1]-lo[1])]
            anchor=ground.mean(axis=0)
        anchor[1]=lo[1]
        k=1 if vehicle else 1/(hi[1]-lo[1])
        print(name,np.round(hi-lo,2),'m',sum(len(q[4])//3 for q in solids+leaves),'triangles')
        def merge(sets):
            points=[]; indices=[];start=0
            for p,n,t,c,i,mat in sets:
                points.append(np.column_stack([(p-anchor)*k,n,t,c,np.full(len(p),mat,'f')]))
                indices.append(i+start);start+=len(p)
            if not points:return np.zeros((0,12),'<f4'),np.zeros(0,'<u4')
            return np.concatenate(points).astype('<f4'),np.concatenate(indices).astype('<u4')
        (v0,f0),(v1,f1)=merge(solids),merge(leaves)
        if not vehicle:
            # Back sides of the leaf cards are duplicates. The game rasterizer
            # draws both faces, so keep only unique position + uv triangles.
            sig=np.int32(np.round(v1[:,[0,1,2,6,7]]*16384))
            _,vert=np.unique(sig,axis=0,return_inverse=True)
            key=np.sort(vert.reshape(-1)[f1].reshape(-1,3),axis=1)
            _,ix=np.unique(key,axis=0,return_index=True)
            f1=f1.reshape(-1,3)[np.sort(ix)].ravel()
        return v0,f0,v1,f1


def finishes():
    """Additional channels for the five cars. The first four layers match
    nursery.py's original UV set. MR/normal data are linear, not sRGB.
    Layer 8 preserves each near vehicle's authored ambient occlusion mask.
    """
    models=(('town-parked-kei-car',0),('town-parked-kei-car',4),
            ('fieldwork/town-parked-kei-truck',3),('fieldwork/sport',0))
    def resample(k,entry):
        img=k.glb['textures'][entry['index']]['source']
        view=k.glb['images'][img]['bufferView']
        result=np.array(Image.open(BytesIO(k.stream(view))).convert('RGB'))
        mode=cv2.INTER_AREA if len(result)>=1024 else cv2.INTER_NEAREST
        return cv2.resize(result,(1024,1024),interpolation=mode)
    layers=[]
    cavities=[]
    for name,index in models:
        k=Kit(raw/(name+'.glb'))
        mat=k.glb['materials'][index]
        pbr=mat['pbrMetallicRoughness']
        tex=pbr['metallicRoughnessTexture']
        assert tex.get('texCoord',0)==pbr['baseColorTexture'].get('texCoord',0)
        source=resample(k,tex)
        props=np.full((1024,1024,4),128,dtype='u1')
        if 'normalTexture' in mat:
            assert mat['normalTexture'].get('texCoord',0)==tex.get('texCoord',0)
            props[:,:,:2]=resample(k,mat['normalTexture'])[:,:,:2]
        props[:,:,2:]=source[:,:,1:3]
        layers.append(props)
        cavities.append(source[:,:,0] if 'occlusionTexture' in mat else np.full((1024,1024),255,'u1'))
    return layers+[np.stack(cavities,axis=2)]

def coaches(kit):
    with (out/'coach.bin').open('wb') as dst:
        for m in [0,4,3,5]:
            pixels=kit.diffuse(m)
            cv2.resize(pixels,(1024,1024),interpolation=cv2.INTER_AREA).tofile(dst)
        for layer in finishes():layer.tofile(dst)

def compile_kits():
    species=[('nature-tree-broadleaf-kit','TBE TOK TBI TLI'),('nature-tree-seasonal-kit','TCH TMA TGI TWI'),
             ('nature-tree-conifer-kit','CFI CSP CPS'),('nature-tree-japan-conifer-kit','JKR JAK JHN JSG'),
             ('nature-bamboo-kit','BCL'),('town-parked-kei-car','KCA KCB')]
    work.mkdir(exist_ok=True,parents=True); out.mkdir(exist_ok=True,parents=True)
    with (work/'nursery.src').open('wb') as stream,(out/'leaves.bin').open('wb') as atlas:
        stream.write(struct.pack('<I',18))
        for path,ls in species:
            kit=Kit(raw/(path+'.glb'))
            for group in ls.split():
                v0,i0,v1,i1=kit.model(group,group.startswith('KC'))
                stream.write(struct.pack('<4I',len(v0),len(i0),len(v1),len(i1)))
                for a in (v0,i0,v1,i1):a.tofile(stream)
                if len(v1):
                    # Preserve premultiplied coverage through downsampling; dilate
                    # colour only into fully transparent texels for mip filtering.
                    im=kit.leafImage.astype('f')/255
                    im[:,:,:3]*=im[:,:,3:4]
                    im=cv2.resize(im,(DIM,DIM),interpolation=cv2.INTER_AREA)
                    im[:,:,:3]/=np.maximum(im[:,:,3:4],.001)
                    rgb=im[:,:,:3].copy()
                    for k in range(3):
                        rgb=np.where(rgb.max(axis=2,keepdims=True)>.05,rgb,cv2.dilate(rgb,np.ones((3,3),'u1')))
                    im[:,:,:3]=rgb
                    im[:,:,3]=im[:,:,3]**.79
                    np.uint8(np.clip(im,0,1)*255+.5).tofile(atlas)
        coaches(kit)
if __name__=='__main__':compile_kits()

