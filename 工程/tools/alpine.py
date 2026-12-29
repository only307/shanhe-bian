"""Foot of the snow range. Never samples a screen-space background.
A red/near-infrared pair shares the Ranwu shoreline's georeferencing.
Use relative vegetation and brightness as art direction, not a land survey.
"""
from pathlib import Path
import numpy as np
import cv2,json,hashlib

def prepare(raw,i,j,tile):
    # Optional remap from original ten-metre COG blocks. 'all' uses the
    # registered, cropped channels in the project. No access keys required.
    from optical import sample_band
    data,records={},[]
    scene=tile['scene']
    for channel in ('B04','B08'):
        url=tile['bands'][0]['src'].replace('B03.tif',channel+'.tif')
        value=sample_band(scene,channel,url,i,j)
        data[channel]=value
        records.append(dict(key=channel,url=url,shape=list(value.shape),
                            mapped_sha256=hashlib.sha256(value.astype('<u2').tobytes()).hexdigest()))
    np.savez_compressed(raw/'ranwu-forest.npz',**data)
    meta=dict(scene=scene,registration='ranwu-hills.json',bands=records,
              notice='Contains modified Copernicus Sentinel data 2024')
    (raw/'ranwu-forest.json').write_text(json.dumps(meta,indent=2)+'\n','utf-8')

def ease(a,b,x):
    u=np.clip((x-a)/(b-a),0,1)
    return u*u*(3-2*u)
def low(a,r):
    return cv2.GaussianBlur(a,(0,0),r,borderType=cv2.BORDER_REPLICATE)

def develop(raw,build,relief):
    with np.load(raw/'ranwu-forest.npz',allow_pickle=False) as src:
        red=src['B04'].astype('f')
        ir=src['B08'].astype('f')
    # Both estimates are deliberately soft. Preserve subsurface brightness
    # variations, with the original solar shadow removed at the broader scales.
    nd=(ir-red)/(ir+red+1)
    green=ease(.11,.63,low(nd,.59))
    edge=ease(5050,4370,relief)
    forest=low(green,1.65)*edge
    soil=np.log1p(red*.0041)
    bright=ease(1630,6552,red)
    fresh=ease(.078,-.046,nd)*bright*ease(4060,4650,relief)
    ice=low(fresh,.49)
    fine=(soil-low(soil,3.5))*.384+(soil-low(soil,16))*.192
    detail=.5+.46*np.tanh(fine*2.42)
    shape=.5+.47*np.tanh((relief-low(relief,13))*.0196)
    forest=np.clip(forest*1.14+(edge*green)*.214,0,1)
    # A second, softer mask for scattering actual three-dimensional trees.
    (low(forest,4.13)*.65+forest*.35).astype('<f4').tofile(build/'planting.bin')
    layer=np.stack([detail,ice,forest,shape],axis=2)
    assert layer.shape==(1025,1025,4) and np.isfinite(layer).all()
    np.rint(255*np.clip(layer,0,1)).astype('u1').tofile(build/'snowslope.bin')