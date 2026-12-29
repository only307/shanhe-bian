"""Compile the attributed Polyfork GLB meshes into a material-aware riverfront.
The project records CC BY 4.0 notices and each original mesh in raw/data/waitan.
No network or procedural model source is needed to build this file.
"""
import hashlib,json,struct
import numpy as np
from nursery import Kit,raw,work

def triangles(k):
 g=k.glb
 for v in g['bufferViews']:
  if 'byteStride' in v:
   assert v['byteStride']==12
   del v['byteStride']
 frames=[]
 def visit(node,off):
  nd=g['nodes'][node]
  assert not any(x in nd for x in ('scale','matrix','rotation'))
  local=off+np.asarray(nd.get("translation",[0]*3),'f')
  if 'mesh' in nd:
   for prim in g['meshes'][nd['mesh']]['primitives']:
    attr=prim['attributes']
    a=k.attr(attr['POSITION'])+local
    b=k.attr(attr['NORMAL'])
    c=k.attr(attr['COLOR_0'])[:,:3]
    indices=k.attr(prim['indices']).ravel()
    mat=np.full(len(a),prim['material'])
    frames.append(np.c_[a,b,c,mat][indices])
  for j in nd.get('children',[]):visit(j,local)
 for node in g['scenes'][0]['nodes']:visit(node,np.zeros(3,'f'))
 return np.vstack(frames).astype('f')

def classify(mesh,code):
    a=mesh.reshape(-1,3,10).astype('d')
    p=a[:,:,:3]
    n=a[:,:,3:6]
    weights=np.linalg.norm(np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0]),axis=1)
    a=a[weights>1.e-7]
    p=a[:,:,:3]
    n=a[:,:,3:6]
    lo=p.min(axis=(0,1))
    hi=p.max(axis=(0,1))
    p-=np.array([.5*(lo[0]+hi[0]),lo[1],.5*(lo[2]+hi[2])])
    rgb=np.clip(1.055*np.maximum(0,a[:,:,6:9])**(1/2.4)-.055,0,1)
    r,g,b=np.rint(rgb.mean(axis=1).T*255)
    face=n.mean(1)
    top=np.abs(face[:,1])>.71
    u=np.where(top[:,None],p[:,:,0],p[:,:,0]*face[:,2:3]-p[:,:,2]*face[:,0:1])
    v=np.where(top[:,None],p[:,:,2],p[:,:,1])
    tx=np.stack([u,v],axis=-1)
    # Geometric pane rectangles include the complete face, with matching
    # parameterizations on both triangles, rather than generic box mapping.
    box0=tx.min(1)
    extent=np.maximum(tx.max(1)-box0,.003)
    units=np.maximum(1,np.rint(extent/np.array([1.57,3.66])))
    if code=='Customs':
        # The original facade has a continuous pane behind each run of
        # openings. Register mullions to the actual stone piers.
        units[:,0]=np.where(extent[:,0]>10,4,np.where(extent[:,0]>7,3,np.maximum(1,np.rint(extent[:,0]/2.66))))
        units[:,1]=np.where(extent[:,1]>7,3,np.where(extent[:,1]>4,2,1))
    panes=(tx-box0[:,None,:])/extent[:,None,:]*units[:,None,:]
    role=np.full(len(a),240)
    role[(r-g>21)&(r-b>33)&(r<205)]=241
    role[top]=243
    role[(r+g+b<331)&(r-b<38)]=244
    glass=(b>r+15)&(b>g+5)
    if code=='Globes': glass&=r<107
    if code=='Cruise':
        glass=(b>r+25)&(g>r+25)
        role[:]=246
        role[r+g+b<275]=244
    if code=='Customs':
        role[(r+g+b>651)&(p[:,:,1].mean(axis=1)>24.9)]=245
        role[(g>r+15)&(b>r+13)]=247
    role[glass]=242
    tx[glass]=panes[glass]
    if code=='Globes':
        # Analytic sphere normals replace faceted reflections. Preserve
        # original vertical members, turn the frame glass a cool blue.
        for cx,cy,cz,radius in [(-14.89974,9.37416,-.88,7.097),(16.53835,9.23765,-.88,5.4583)]:
            offset=p-np.array([cx,cy,cz])
            distance=np.linalg.norm(offset,axis=-1)
            shell=np.max(np.abs(distance-radius),axis=1)<.473
            glazing=shell&((r==63)|(r==169))
            frame=shell&(r==230)
            directions=offset[glazing]/np.maximum(.01,distance[glazing,:,None])
            n[glazing]=directions
            p[glazing]=directions*(radius-.054)+[cx,cy,cz]
            role[glazing]=248
            role[frame]=249
            rgb[frame]=[.628,.665,.713]
            rgb[glazing]=[.215,.316,.42]
    # Preserve the sculpted clock, canopy, glazing and carved stone as
    # individual surfaces. Their detail must survive index simplification.
    center=(p.min(1)+p.max(1))*.5
    random=np.mod(np.sin(np.round(center,2)@np.array([13.54,51.177,142.16]))*230.362,1)
    token=np.where(glass,random,.6)
    result=np.concatenate([p,n,rgb,tx,np.repeat(role[:,None,None],3,axis=1),np.repeat(token[:,None,None],3,axis=1)],axis=-1)
    # Reuse exact matching vertices within each source; no welding between
    # masonry, lamps and windows. The city uses the same 32-byte runtime vertex.
    values,index=np.unique(result.reshape(-1,13).astype('<f4'),axis=0,return_inverse=True)
    assert np.isfinite(values).all()
    return hi-lo,values,index.ravel().astype('<u4')

def compile_city():
    root=raw/'waitan'
    manifest=json.loads((root/'sources.json').read_text(encoding='utf8'))
    with (work/'waitan.src').open('wb') as file:
        file.write(struct.pack('<I',len(manifest)))
        for desc in manifest:
            name=desc['key'];path=root/desc['glb']
            if hashlib.sha256(path.read_bytes()).hexdigest()!=desc['sha256']:
                raise ValueError('Mesh source differs from the waitan manifest: '+name)
            size,v,i=classify(triangles(Kit(path)),name)
            file.write(struct.pack('<12sII3f',name.encode(),len(v),len(i),*size))
            v.tofile(file);i.tofile(file)
            print(name, len(v),len(i)//3,'triangles')
if __name__=='__main__':compile_city()
