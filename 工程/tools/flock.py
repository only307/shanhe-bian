"""Prepare five reference distributions of grazing animals for the terrain baker.
Source and complete attribution: raw/data/flock/NOTICE.txt and sources.json.
Only the tiny hand annotations are used, never the underlying drone frames.
"""
import hashlib
import json
import math
import struct
from pathlib import Path
from statistics import median

root=Path(__file__).resolve().parents[2]
src=root/"工程/raw/data/flock"
folder=root/"制作记录/build"
spec=json.loads((src/"sources.json").read_bytes())
with (folder/"flock.src").open("wb") as out:
    for index,meta in enumerate(spec['selected']):
        blob=(src/meta['labels']).read_bytes()
        assert hashlib.sha256(blob).hexdigest()==meta['sha256']
        marks=[]
        for line in blob.decode("ascii").splitlines():
            cls,x,y,width,height=map(float,line.split())
            assert cls==0 and width>0 and height>0
            # Screen aspect is a layout parameter. The input is normalised
            # detection boxes, not a survey in absolute ground coordinates.
            marks.append((.5-y, (x-.5)*4/3, math.atan2(4*width/3,height)))
        # Retain close neighbours, including at the less crowded edges.
        distances=[[math.dist(a[:2],b[:2]) if a!=b else 10. for b in marks] for a in marks]
        density=[min(row) for row in distances]
        m=median(density)
        centroid=[sum(q[j] for q in marks)/len(marks) for j in [0,1]]
        rank=[math.dist(q[:2],centroid)+.044*min(2.1,density[j]/m) for j,q in enumerate(marks)]
        order=sorted(range(len(marks)),key=lambda j:rank[j])
        out.write(struct.pack('<I',len(order)))
        for j in order:
            d,x,angle=marks[j]
            out.write(struct.pack('<4f',d-centroid[0],x-centroid[1],angle,min(2.,density[j]/m)))
