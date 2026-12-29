"""Directional surface breakdown on the real survey, evaluated once at build time."""
import cv2,numpy as np

def flutes(u,amount,seed,dx,dz):
    # Sample streaks along the local fall line at successively finer scales.
    # The subsequent octave follows the tributaries carved by the preceding one.
    if amount==0:return u
    y=u.copy()
    Z,X=np.indices(y.shape,dtype='f')
    rng=np.random.default_rng(seed)
    def smooth(a,k):
        return cv2.GaussianBlur(a,(0,0),k,borderType=cv2.BORDER_REPLICATE)
    for scale,gain in ((34,.238),(13,.306),(5,.354),(2,.264)):
        gz,gx=np.gradient(smooth(y,max(.41,scale*.31)),dz,dx)
        norm=np.sqrt(gz*gz+gx*gx+.0002)
        h=np.clip((norm+.02)*1.37,0,1)
        vx,vz=gx/norm/dx,gz/norm/dz
        field=rng.standard_normal(y.shape,dtype='f')
        k=max(.38,.314*scale/dx)
        field=smooth(field,k)
        field*=1/max(.001,field.std())
        # A filtered ridge signal avoids regularly spaced furrows.
        streak=field*1.3
        for t in (-2.38,-1.67,-.86,.82,1.59,2.43):
            streak+=cv2.remap(field,X+t*scale*vx,Z+t*scale*vz,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REFLECT)*np.exp(-.35*abs(t))
        streak*=.33
        carved=(.5-.94*np.abs(streak)+.27*streak)
        y+=gain*amount*scale*h*carved
    return y

