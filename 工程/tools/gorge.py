"""Keep the two karst displacement fields registered to their material layers."""
from pathlib import Path
import numpy as np
import cv2

root=Path(__file__).resolve().parents[2]
raw=root/'工程/raw/data'
with (root/'制作记录/build/gorge.src').open('wb') as out:
    for name in ['marble_cliff_04','marble_cliff_06']:
        data=cv2.imdecode(np.fromfile(raw/(name+'_d.png'),'u1'),-1)
        assert data.shape==(1024,1024) and data.dtype==np.uint16
        # Suppress sub-metre geometric noise. The source normals retain it.
        field=cv2.resize(data.astype('f4'),(256,256),interpolation=cv2.INTER_AREA)
        mu=field.mean()
        sigma=field.std()
        out.write(np.clip((field-mu)/sigma,-2.55,2.55).astype('<f4').tobytes())
