"""Reference measurement, not required to build or run the game.
Usage: python wingstudy.py path/to/morphing_birds.zip
Source and license in third_party/morphing_birds. Run with pandas, numpy, scipy.
"""
import hashlib,io,sys,zipfile
import pandas as pd
with zipfile.ZipFile(sys.argv[1]) as archive:
    name,=[e for e in archive.namelist() if e.endswith("/data/FullPigeons.csv")]
    blob=archive.read(name)
assert hashlib.sha256(blob).hexdigest()=="1c79f13b248f73875d76a8e11c5d2857b94389276dd8a9527774ff426ccca683"
data=pd.read_csv(io.BytesIO(blob))
import numpy as np
from scipy.signal import find_peaks
def fit(data):
    data=data[data.GustPosition.eq("Before gust")]
    coeff=[]
    for name,rows in data.groupby("FileName"):
        def track(point):
            p=rows[["Left_"+point+"_"+k for k in "xyz"]].values
            return p*[-1.,1.,1.]
        root=track("Shoulder_Start")
        elbow=track("Shoulder_End")
        wrist=track("Wrist_Trailing_Edge")
        leading=track("Wrist_Leading_Edge")
        tip=track("Tip")
        h=wrist[:,2]
        ix=np.arange(len(h))
        good=np.isfinite(h)
        if good.sum()<32:continue
        hh=np.interp(ix,ix[good],h[good])
        top=find_peaks(hh,prominence=92,distance=19)[0]
        for a,b in zip(top,top[1:]):
            if not 22<=b-a<=36:continue
            # Starting at upper reversal, fit the first two harmonics and the mean.
            u=ix[a:b]*0.+np.arange(b-a)*(2*np.pi/(b-a))
            basis=np.stack([np.ones_like(u),np.cos(u),np.sin(u),np.cos(2*u),np.sin(2*u)],1)
            def tilt(v):
                return np.arctan2(v[:,2],np.hypot(v[:,0],v[:,1]))
            def sweep(v):
                return np.arctan2(-v[:,1],v[:,0])
            measures=[tilt(elbow-root),tilt(leading-root),tilt(wrist-root),
                tilt(tip-wrist),sweep(tip-wrist),sweep(tip-root),np.arctan2(tip[:,2],tip[:,0])]
            block=[]
            for v in measures:
                phase=v[a:b];ok=np.isfinite(phase)
                if ok.sum() < len(u)*.68:break
                block.append(np.linalg.lstsq(basis[ok],phase[ok],rcond=None)[0])
            if len(block)==len(measures):coeff.append(block)
    return np.array(coeff)
q=fit(data)
print(q.shape)
k=np.median(q,0)
print(k.round(3))
print("harmonic amplitude",np.hypot(k[:,1],k[:,2]).round(3))
print("phase",np.arctan2(k[:,2],k[:,1]).round(3))
print("phase IQR",np.quantile(np.arctan2(q[:,:,2],q[:,:,1]),[.25,.75],axis=0).round(3))
