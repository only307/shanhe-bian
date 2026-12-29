"""Build two periodic directional gravity/capillary slope spectra for rivers.
Only derivatives are stored. Both cascades are sampled in world space and
advected independently of the camera. No colour or lighting is baked here.
"""
from pathlib import Path
import numpy as np
out=Path(__file__).resolve().parents[2]/'交付'/'山河彼岸'/'data'
N=320
steps=64
def spectrum(seed,metres,peak,small,angle,cycle):
    rng=np.random.default_rng(seed)
    ks=np.fft.fftfreq(N,d=metres/(N*2*np.pi))
    kx,kz=np.meshgrid(ks,ks)
    k=np.maximum(1.e-5,np.hypot(kx,kz))
    # One-sided wind field. The real part of the inverse FFT implicitly
    # supplies the conjugate. Limit the tail to wavelengths above Nyquist.
    wd=(kx*np.sin(angle)+kz*np.cos(angle))/k
    along=np.maximum(0,wd)**3+.014
    damp=np.exp(-.5*(small*k)**2)
    cap=2*np.pi/peak
    ph=np.exp(-(cap/k)**2)*along*damp/k**4
    coeff=(rng.standard_normal((N,N))+1j*rng.standard_normal((N,N)))*np.sqrt(ph)
    coeff[0,0]=0
    omega=np.sqrt(9.81*k+.000073*k**3)
    harmonics=np.round(omega*cycle/(2*np.pi)).clip(1,steps//2-1)
    slope=np.stack([1j*kx*coeff,1j*kz*coeff],axis=0)
    rms=np.sqrt(np.sum(np.abs(slope)**2)/2)/N**2
    return slope/rms,harmonics

def bake():
    layers=[spectrum(128672,97,6.1,.218,1.17,9.10),spectrum(512492,19,.974,.037,.418,5.36)]
    def sample(phase,src):
        ampl,harmonics=src
        d=ampl*np.exp(-2j*np.pi*phase*harmonics)
        return np.fft.ifft2(d,axes=(-2,-1)).real.transpose(1,2,0)
    with (out/'ripples.bin').open('wb') as f:
        for j in range(steps):
            data=np.concatenate([sample(j/steps,s) for s in layers],axis=-1)
            np.uint8(np.clip(127.5+data*49+.5,0,255)).tofile(f)
    print('Spectral slopes',N,N,steps)
if __name__=='__main__':bake()

