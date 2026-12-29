"""Convert the licensed ortho crop to ground reflectance and surface texture.

Only the chromatic and band-pass signals are retained for the game. No
photographed shadows determine the direction of the sun or height of a hill.
Normal builds work offline from the unshaded sample in raw/data/alp.
"""
import os
os.environ.setdefault('OPENCV_LOG_LEVEL','ERROR')
from pathlib import Path
import json,hashlib,sys
import numpy as np
import cv2
base=Path(__file__).resolve().parents[2]
out=base/'交付'/'山河彼岸'/'data'
sample=base/'工程'/'raw'/'data'/'alp'
selection=base/'制作记录'/'选材'/'alp'
size=2560

def prepare(index,x,y):
    sample.mkdir(parents=True,exist_ok=True)
    records=json.loads((selection/'selected.json').read_text(encoding='utf8'))
    entry=records[index]
    src=next(v for v in entry['assets'].values() if v['eo:gsd']==.1)
    block=selection/src['href'].split('/')[-1]
    digest=hashlib.sha256(block.read_bytes()).hexdigest()
    if digest!=src['checksum:multihash'][4:].lower():raise ValueError('SWISSIMAGE checksum mismatch')
    photo=cv2.imdecode(np.fromfile(block,np.uint8),cv2.IMREAD_COLOR)
    tile=photo[y:y+3277,x:x+3277]
    assert tile.shape==(3277,3277,3)
    tile=cv2.resize(tile,(size,size),interpolation=cv2.INTER_AREA)
    # Store a source crop so the material response can be re-authored offline.
    cv2.imencode('.png',tile,[cv2.IMWRITE_PNG_COMPRESSION,5])[1].tofile(sample/'sward.png')
    notice=dict(title='SWISSIMAGE 10 cm / '+entry['id'],credit='Derived from Federal Office of Topography swisstopo',
        terms='https://www.swisstopo.admin.ch/en/terms-of-use-free-geodata-and-geoservices',
        reference='https://www.swisstopo.admin.ch/en/source-reference-ogd-swisstopo',
        source=src['href'],sha256=digest,crop=[x,y,3277,3277],resize=[size,size],epsg=2056,
        changes='Subset, resampling, removal of broad illumination, local colour and microrelief extraction. Used only as grass surface data.')
    (sample/'NOTICE.txt').write_text(json.dumps(notice,indent=2,ensure_ascii=False)+'\n',encoding='utf8')

def smooth(z,k):
    step=max(1,int(k/2.7))
    a=cv2.resize(z,((size+step-1)//step,)*2,interpolation=cv2.INTER_AREA) if step>1 else z
    a=cv2.GaussianBlur(a,(0,0),k/step)
    return cv2.resize(a,(size,size),interpolation=cv2.INTER_CUBIC) if step>1 else a

def bake():
    pixels=cv2.imdecode(np.fromfile(sample/'sward.png',np.uint8),cv2.IMREAD_COLOR)
    assert pixels.shape==(size,size,3)
    b,g,r=cv2.split(np.float32(pixels)*(1./255))
    f=np.log(.056+.235*r+.68*g+.085*b)
    sprig=smooth(f,1.06)
    med=smooth(f,6.3)
    long=smooth(f,68.5)
    relative=(f-sprig)*1.53+(sprig-med)*1.106+(med-long)*.707
    response=.5+.452*np.tanh(3.29*relative)
    chroma=(g-r)*2/(r+g+.08)
    verdure=.5+.465*np.tanh(7.21*(chroma-.093-.48*(smooth(chroma,71)-.093)))
    # Relief is generated from the fine-scale texture only. Gradients are
    # encoded in the horizontal ds basis in which the top-down map is used.
    high=cv2.GaussianBlur(.54*f+.46*sprig-.79*med,(0,0),.72)
    dz,dx=np.gradient(high)
    signals=[response,.5-.484*np.tanh(dx*10),.5+.484*np.tanh(dz*10),verdure]
    texture=np.uint8(np.clip(np.stack(signals,axis=2)*255+.5,0,255))
    texture.tofile(out/'sward.bin')
    print('Meadow material',size,texture.nbytes,'bytes')

if __name__=='__main__':
    if '--prepare' in sys.argv:prepare(*map(int,sys.argv[2:5]))
    bake()

