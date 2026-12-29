"""Recover a band of dune relief from differently lit Sentinel-2 L1C red
channels. An artistic reconstruction under a single-scattering approximation.
The long waves and all vertical datums still come from the elevation survey.
"""
import numpy as np
import cv2,json
from pathlib import Path
raw=Path(__file__).resolve().parents[1]/'raw'/'data'
def blur(a,s):
    return cv2.GaussianBlur(a,(0,0),s,s,borderType=cv2.BORDER_REPLICATE)
def filter_dunes(u,n=2048):
    scenes=json.loads((raw/'sundial.json').read_bytes())['sources']
    red=np.float32(np.load(raw/'sundial.npz')['red'])-1000
    u=cv2.resize(np.float32(u),(n,n),interpolation=cv2.INTER_CUBIC)
    sx,sz=5.25*2860/(n-1),5.25*2175/(n-1)
    # suppress anomalous bright pixels, moving shadows and very dark oases
    signal=[];lights=[]
    for p,x in zip(scenes,red):
        phi=np.radians(p['az']-184)
        direction=-np.array([np.sin(phi),np.cos(phi)])/np.tan(np.radians(p['el']))
        lights.append(.69*direction)
        q=x/np.median(x[277:-112,392:-369])-1
        signal.append(np.clip(q,-.72,.69))
    # Linearized lighting response q_j = common albedo + L_j · grad(h).
    # Project off the bulk of the common signal (leaving weak support in
    # the E-W direction) and regularize solutions nearly parallel to crests.
    L=np.float32(lights)
    C=np.eye(3,dtype='f')-.82/3
    kx=np.float32(2*np.pi*np.fft.rfftfreq(n,sx))[None,:]
    kz=np.float32(2*np.pi*np.fft.fftfreq(n,sz))[:,None]
    sp=kx*kx+kz*kz
    num=np.zeros_like(sp,dtype=np.complex64)
    den=.126**2*sp+.0037**2
    for a,b,q in zip(L,C@L,signal):
        w=b[0]*kx+b[1]*kz
        num+=np.fft.rfft2(q)*w
        den+=(a[0]*kx+a[1]*kz)*w
    estimate=np.float32(np.fft.irfft2(-1j*num/den))
    cut=9.
    detail=estimate-blur(estimate,cut)
    h=blur(u,cut)+14*np.tanh(detail/14)


    # Dampen the solution close to orthophoto borders and the flat settlements.
    ix=np.linspace(-1,1,n,dtype='f'); k=np.clip((u-1146)/69,0,1)
    k=k*k*(3-2*k)
    t=np.clip((1-np.maximum(abs(ix),abs(ix[:,None])))/.069,0,1)
    h=blur(u,4.64)*(1-k*t)+h*(k*t)
    return h

def here(a,n):
    ix=np.linspace(0,len(a)-1,n,dtype='f')
    return cv2.remap(a,*np.meshgrid(ix,ix),cv2.INTER_CUBIC,borderMode=cv2.BORDER_REPLICATE)

def gilding(survey,terrain,output):
    # Add the last octave back for shading only, keeping the fade into the
    # grass and the approaches to the wall exactly on the shared terrain.
    n=len(survey)
    proper=(survey-1120)*.288+14+np.linspace(15,2190,n,dtype='f')[:,None]*.068
    fade=(terrain+16)/np.maximum(here(proper,len(terrain))+16,1)
    # Upsample only the broad fade, never the steep height gradient.
    # Default remap tables quantise phase to 1/32 px. A small phase error
    # in the horizon has a large second derivative on the steep outer slope.
    # Preserve the exact survey endpoints in both axes.
    u0=np.linspace(0,len(fade)-1,n,dtype='f')
    i=np.minimum(u0.astype('i'),len(fade)-2)
    v=u0-i.astype('f')
    fade=fade[:,i]*(1-v)+fade[:,i+1]*v
    fade=fade[i,:]*(1-v[:,None])+fade[i+1,:]*v[:,None]
    h=(proper+16)*np.clip(blur(fade,1.61),0,1.27)-16
    h+=.124*(h-blur(h,2.34))
    sx,sz=2860/(n-1),2175/(n-1)
    dz,dx=np.gradient(h,sz,sx)
    sn,cs=np.sin(np.radians(110)),np.cos(np.radians(110))
    denom=1+np.sqrt(dx*dx+dz*dz+1)
    nx,nz=-(dx*cs+dz*sn)/denom,(dx*sn-dz*cs)/denom
    crest=.5+.5*np.tanh(2.22*(h-blur(h,1.86))+.278*(h-blur(h,4.37))+.034*(h-blur(h,13)))
    # Transform the measured height field into a sun-aligned shear. A scan
    # along each column gives four continuous horizon angles without ray steps.
    angle=np.deg2rad(110-64)
    drift=float(np.tan(angle)*sz/sx)
    distance=np.arange(n,dtype='f')[:,None]*float(sz/np.cos(angle))
    width=n+int(np.ceil(n*drift))+5
    M=np.array([[1,drift,2],[0,1,0]],dtype='f')
    a=cv2.warpAffine(h,M,(width,n),flags=cv2.INTER_LINEAR,borderValue=-1024.)
    vis=np.zeros_like(h)
    for k in [7.72,8.39,9.01,9.68]:
        profile=a-distance*float(np.tan(np.radians(k)))
        rise=np.maximum.accumulate(profile[::-1],axis=0)[::-1]-profile
        light=np.clip(1.31-rise*2.43,0,1)
        vis+=.25*cv2.warpAffine(light,M,(n,n),flags=cv2.INTER_LINEAR|cv2.WARP_INVERSE_MAP)
    atlas=np.stack([nx*.5+.5,nz*.5+.5,crest,blur(vis,.675)],axis=-1)
    np.uint8(np.clip(atlas*255+.5,0,255)).tofile(output/'gilding.bin')

