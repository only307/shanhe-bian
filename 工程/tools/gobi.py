"""Resample the natural braid pattern of an alluvial fan west of Yumen.
Only two scalar soil controls are used. No aerial images, roads or georeferenced
tiles are drawn in the game. Contains modified Copernicus Sentinel data 2024.
"""
from pathlib import Path
import hashlib,json
import cv2
import numpy as np

def deposits(src,build):
    base=src/'raw'/'data'
    with np.load(base/'wash.npz',allow_pickle=False) as stream:
        dn=stream['red']
    record=json.loads((base/'wash.json').read_text())
    if dn.shape!=(2048,1216) or hashlib.sha256(dn.astype('<u2').tobytes()).hexdigest()!=record['red_uint16_le_sha256']:
        raise ValueError('Source wash sample is corrupt')
    sample=dn.astype('f')
    # Relative grain size, excluding regional illumination and the broad
    # albedo gradient. Blur the large radii on a smaller grid for build time.
    def smooth(a,b,v):
        q=np.clip((v-a)/(b-a),0,1)
        return q*q*(3-2*q)
    def blur(a,r):
        if r<6:
            return cv2.GaussianBlur(a,(0,0),r)
        s=cv2.resize(a,None,fx=.125,fy=.125,interpolation=cv2.INTER_AREA)
        return cv2.resize(cv2.GaussianBlur(s,(0,0),r/8),a.shape[::-1],interpolation=cv2.INTER_CUBIC)
    ash=sample-blur(sample,121)
    channel=smooth(-51,288,.78*blur(ash,5.1)+.22*blur(ash,19)+.28*(sample-1980))
    aggregate=np.clip(.49+(sample-blur(sample,15.7))/736,0,1)
    substrate=np.dstack([channel,aggregate])
    z,x=np.mgrid[0:512,0:1024].astype('f')
    z=z*.5-127.75
    x=x*.5+80.25
    def project(u,v):
        return cv2.remap(substrate,u,v,cv2.INTER_AREA,borderMode=cv2.BORDER_REFLECT_101)
    lateral=z-2.2+.113*(x-294)+3.7*np.sin(.063*x+.07*z)+1.37*np.sin(.133*x+.083*z)
    distal=project(619-9.45*lateral,52+(x-296)*7.68+2.53*z+18*np.sin(.11*z))
    flank=project(615+7.21*(x-199)+1.44*z,516+15.3*(z+.112*x)+113*np.sin(.031*x))
    geom=flank+(distal-flank)*smooth(244,312,x)[:,:,None]
    output=np.uint8(np.clip(geom,0,1)*255+.5)
    assert output.shape==(512,1024,2)
    output.tofile(build/'deposits.src')

