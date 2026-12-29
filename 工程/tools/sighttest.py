"""Hardware visibility diagnostic for the climb.
Run in the output directory prepared by env.ps1. The regular game opens no
window. A depth query precedes fog and colour grading, so it must not be
misread as a count of recognisable features. Compare post-processed frames
with and without the requested geometry as a separate measurement.
"""
from pathlib import Path
import csv, numpy as np, subprocess, shutil, cv2
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'
build=work/'build'
app=root/'交付'/'山河彼岸'
dest=build/'sight-test'
dest.mkdir(exist_ok=True)
p=app/'data/valley.bin'
with open(p,'rb') as f: ver,n,ind,batch,coll=np.fromfile(f,'u4',5)
verts=np.memmap(p,mode='r',offset=20,dtype=np.dtype([('p','3f4'),('n','3u1'),('mat','u1'),('col','4u1'),('uv','2f4'),('ao','4u1')]),shape=(n,))
m=verts["mat"]
batches=np.memmap(p,mode='r',offset=20+verts.nbytes+4*int(ind),dtype=np.dtype([('c','3f4'),('size','3f4'),('offset','u4'),('count','u4'),('flags','u4')]),shape=(batch,))

ib=np.memmap(p,mode='r',offset=20+verts.nbytes,dtype='u4',shape=(ind,))
def material_batches(ids):
 belongs=np.isin(m,ids)
 q=np.flatnonzero(belongs[ib[::3]])*3
 marks=batches['offset']
 assert np.all(marks[1:]>marks[:-1])
 return np.unique(np.searchsorted(marks,q,side='right')-1)
wall=material_batches([182,183])
print('Rampart',wall)
print('Groups',[(k,np.flatnonzero((batches['flags']&(1<<k))>0)[:6]) for k in range(12,16)])
assert len(wall)==8 and np.all(np.diff(wall)==1)

def auditlist(city=True):
 with (build/'audit.txt').open('w',encoding='ascii') as f:
  for k,j in enumerate(wall):print('Course'+str(k+1) if k<7 else 'Towers',j,j,file=f)
  if city:
   for k,name in enumerate(['Pearl','Spiral','SWFC','Jinmao']):
    q=np.flatnonzero((batches['flags']&(1<<(12+k)))>0)
    assert len(q)==1
    print(name,q[0],q[0],file=f)
sample="""a5 0 0 111 -1.5 54.5 149
a6 0 0 154 -1.5 54.5 156
a7 0 0 -157 -1.5 54.5 163
z6 0 0 154 5 31 156
z7 0 0 -157 7 31 163
pass 0 0 132.7 -1 22 145
arch 0 0 -15 13.45 10 120
peekA 1 -251 122 10 61 14
peekB 2.5 -238 121.5 10 62 14
peekC 1.8 -211 133.5 7 62 24
peekD -3.1 -180 132 6 62 30
peekE 0 -151 142 8 62 47
peekF 1.7 -89 144 6.1 62 56
peekG 0 -46 144.5 6.76 56 80
peekH 0 -24 144 6 55.3 84
peekI 0 -12 145 5.4 55.2 89
peekJ 1.75 -1.31 146 5 55.2 94
wallView0 0 0 151.4 5.83 31 137
wallView7 .44 -.85 155.64 4.81 7.1 155""".splitlines()
for z in range(-293,-168,4):
 for dx,side in ((-6.1,'L'),(2.24,'R')):
  for target,yaw0,pitch in (('Wall',133,18),('Bund',-165,26)):
   sample.append(f'aud{target}{side}{-z} {dx} {z} {yaw0} {pitch} 62 100')
for z in range(-168,1,3):
 for target,angle in (('Wall',149),('Bund',-165)):
  sample.append(f'aud{target}A{-z} 0 {z} {angle} 12 62 132')
short='peekA peekB peekC peekD peekE peekF peekG peekH peekI peekJ audWallR293 audWallR269 audWallR253 audWallR245 audWallR237 audWallR209 audWallR193 audWallR177 audWallL169 audWallA150 audWallA132 audWallA114 audWallA99 audWallA81 audWallA60 audWallA30 audWallA3'.split()
subset=[v for v in sample if v.split()[0] in short]
def run(poses,args):
 info=subprocess.STARTUPINFO()
 info.dwFlags|=subprocess.STARTF_USESHOWWINDOW
 info.wShowWindow=subprocess.SW_HIDE
 (build/'views.txt').write_text('\n'.join(poses)+'\n',encoding='ascii')
 subprocess.run([str(app/'山河彼岸.exe'),'-shots','-phase','0',*args],
                cwd=app,startupinfo=info,check=True)
def audit():
 assert len(sample)==261 and len(subset)==len(short)
 auditlist()
 run(sample,['-sightcheck','-nopic','-frames','1','-width','1920'])
 for src in ['audit.csv','views.txt','audit.txt']:shutil.copyfile(build/src,dest/src)
 assert len((dest/'audit.csv').read_text('ascii').splitlines())==len(sample)+1
 auditlist(False)
 # Use the exact same jitter cycle, camera and simulation times for both runs.
 for case in ['view','control']:
  path=dest/case
  path.mkdir(exist_ok=True)
  run(subset,['-frames','9','-width','1600']+(['-subtract'] if case=='control' else []))
  for label in short:shutil.copyfile(work/'预览'/(label+'.png'),path/(label+'.png'))
  shutil.copyfile(build/'shots.log',path/'shots.log')
 def read(case,key):
  return cv2.imdecode(np.fromfile(dest/case/(key+'.png'),np.uint8),cv2.IMREAD_COLOR)
 with (dest/'afterfog.csv').open('w',newline='',encoding='ascii') as f:
  out=csv.writer(f)
  out.writerow(['camera','pixels','mean_abs_max','max_abs','above3','above10','above40'])
  for key in short:
   a,b=(read(c,key) for c in ('view','control'))
   assert a.shape==b.shape==(900,1600,3)
   d=cv2.absdiff(a,b).max(2)
   out.writerow([key,d.size,round(float(d.mean()),7),int(d.max()),*(int((d>i).sum()) for i in (3,10,40))])
 print('Measured',len(sample),'depth poses and',len(short),'controlled frame changes in',dest)
# Restore the previous shot list and any user camera captures.
paths=[build/'views.txt',build/'audit.txt']+[work/'预览'/(key+'.png') for key in short]
saved={p:p.read_bytes() if p.exists() else None for p in paths}
try:
 audit()
finally:
 del verts,ib,batches,m
 for p,original in saved.items():
  if original is not None:p.write_bytes(original)
  elif p.is_file():p.unlink()
