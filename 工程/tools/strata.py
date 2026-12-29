"""Build a set of seamless, displacement-matched rock faces from open scans.
R8G8B8A8 contains brightness, two fine slopes, and the joint/moss mask.
The actual 3D profile is also applied when the sandstone columns are meshed.
"""
from pathlib import Path
import ctypes as ct
import json,sys
import cv2
import numpy as np
from PIL import Image
from nursery import Kit,raw,work,out

specimens=['coastal_cliff_02','namaqualand_cliff_02','rock_face_02']
cap=ct.CDLL(str(work/'optimize.dll')).reliefCapture
cap.argtypes=[ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_int,ct.c_int]
cap.restype=ct.c_int

class Quarry(Kit):
    def __init__(self,name):
        self.folder=raw/'scarps'/name
        self.glb=json.loads((self.folder/(name+'.gltf')).read_text('utf-8'))
        self.data=(self.folder/(name+'.bin')).read_bytes()

    def sample(self):
        mesh=self.glb['meshes'][0]['primitives'][0]
        v=mesh['attributes']
        p=self.attr(v['POSITION'])
        uv=self.attr(v['TEXCOORD_0'])
        idx=self.attr(mesh['indices']).ravel().astype('<u4')
        # Rectify the mean plane. Keep the original bedding horizontal.
        pu=p-p.mean(0)
        a,b=np.linalg.lstsq(pu[:,:2],pu[:,2],rcond=None)[0]
        n=np.array([-a,-b,1.],dtype='f')
        n/=np.linalg.norm(n)
        u=np.array([n[2],0.,-n[0]],dtype='f')
        u/=np.linalg.norm(u)
        t=pu@np.stack([u,np.cross(n,u),n],axis=1)
        span=np.ptp(t[:,:2],axis=0)
        t[:,:2]=(t[:,:2]-t[:,:2].min(0))/span
        w,h=2048,1536
        t[:,:2]=t[:,:2]*[w,h]-.5
        points=np.column_stack([t,uv]).astype('<f4')
        film=np.full((h,w,3),-1000,dtype='<f4')
        if cap(points.ctypes.data,len(points),idx.ctypes.data,len(idx),film.ctypes.data,w,h)!=1:
            raise ValueError("Scan coverage error")
        filled=film[:,:,2]>-999
        def sample_map(name):
            k=next((self.folder/'textures').glob('*'+name+'*jpg'))
            pixels=np.asarray(Image.open(k).convert('RGB')).astype('f')/255
            return cv2.remap(pixels,film[:,:,:2]*pixels.shape[1]-.5,None,cv2.INTER_LINEAR,
                             borderMode=cv2.BORDER_REPLICATE)
        rgb=sample_map('_diff')
        access=sample_map('_arm')[:,:,0]
        y=rgb@np.array([.294,.618,.088],dtype='f')
        moss=rgb[:,:,1]-.9*rgb[:,:,0]-.1*rgb[:,:,2]
        data=np.stack([film[:,:,2],y,moss,access],axis=-1)
        return data,filled,span


regions=[(.014,.123,.974,.783),(.161,.195,.763,.746),(.323,.167,.842,.797)]
W,H=768,512

def soft(m,s):
    return cv2.GaussianBlur(m,(0,0),s)

def join(film,extent):
    # Content-aware cut across the overlap, with a short feather along it.
    height,wide=film.shape[:2]
    n=wide-extent
    a=film[:,:n]
    b=film[:,extent:]
    cost=np.sum(((a-b)*np.array([1.,3.9,.97,.8],'f'))**2,axis=2)
    cost=soft(cost,1.8)+.012
    cost[:,:7]=cost[:,-7:]=1e3
    path=np.zeros((height,n),np.int16)
    total=cost[0].copy()
    for y in range(1,height):
        base=np.pad(total,1,constant_values=1e12)
        around=np.stack((base[:n]+.014,base[1:-1],base[2:]+.014))
        path[y]=around.argmin(axis=0)-1
        total=cost[y]+around.min(axis=0)
    trail=np.empty(height,np.int32)
    i=int(total.argmin())
    for y in range(height-1,-1,-1):
        trail[y]=i
        i+=int(path[y,i])
    t=soft(np.float32(np.arange(n)[None,:]>trail[:,None]),1.583)
    wide=film[:,:extent].copy()
    wide[:,:n]=a*t[:,:,None]+b*(1-t[:,:,None])
    return wide

def compile_face(k):
    data,filled,span=Quarry(k).sample()
    u0,v0,u1,v1=regions[specimens.index(k)]
    a=data[int(1536*v0):int(1536*v1),int(2048*u0):int(2048*u1)].copy()
    if a[:,:,0].min()<-999:
        raise RuntimeError('A hole in the cliff survey at '+k)
    a=cv2.resize(a,(W+192,H+128),interpolation=cv2.INTER_AREA)
    z=a[:,:,0]
    # Remove the broad tilt of the source escarpment. The scene already
    # supplies this curvature on the scale of a complete sandstone pillar.
    z-=cv2.resize(soft(cv2.resize(z,(120,80),interpolation=cv2.INTER_AREA),6.73),(W+192,H+128),interpolation=cv2.INTER_CUBIC)
    z/=(z.std()*3.412)
    a[:,:,2]-=np.median(a[:,:,2])
    a=join(join(a,W).transpose(1,0,2),H).transpose(1,0,2)
    z,grey,green,ao=a.transpose(2,0,1)
    def blur(p,s):
        n=int(s*3.7)+2
        return soft(np.pad(p,n,mode='wrap'),s)[n:-n,n:-n]
    profile=blur(z,2.24)
    detail=blur(z,.67)-blur(z,11.456)*.811
    def gradient(axis):
        v=np.roll(detail,-1,axis=axis)-np.roll(detail,1,axis=axis)
        return .5-.417*np.tanh(v*3.261)
    score=grey/np.median(grey)*(.388+.146*ao)+.116*(ao-.763)+.067*profile
    mask=.5+green*3.08+.187*(ao-.779)-.111*profile
    packed=np.stack([score,gradient(1),gradient(0),mask],axis=-1)
    low=cv2.resize(blur(profile,5.61),(192,128),interpolation=cv2.INTER_AREA)
    displacement=np.tanh(low*1.987)
    print(k,tuple(np.round(span,2)),'relief sigma %.3f'%displacement.std())
    return np.uint8(np.clip(packed*255+.5,0,255)),displacement.astype('<f4')

if __name__=='__main__':
    out.mkdir(parents=True,exist_ok=True)
    values=[compile_face(k) for k in specimens]
    np.stack([v[0] for v in values]).tofile(out/'bedding.bin')
    np.stack([v[1] for v in values]).tofile(work/'bedding.src')

