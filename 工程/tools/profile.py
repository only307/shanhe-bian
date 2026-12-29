from pathlib import Path
import numpy as np, math
root=Path(__file__).resolve().parents[2]
with open(root/'交付'/'山河彼岸'/'data'/'valley.bin','rb') as f:
    v=np.fromfile(f,dtype="<u4",count=5)
    a=np.fromfile(f,dtype="<f4",count=32*32*32*32*8).reshape(32,32,32,32,8).transpose(0,2,1,3,4).reshape(1024,1024,8)
x=a[0,:,0]
z=a[:,0,2]
def height(u,v):
    i=np.searchsorted(x,u,'right').clip(1,len(x)-1)
    j=np.searchsorted(z,v,'right').clip(1,len(z)-1)
    fx=(u-x[i-1])/(x[i]-x[i-1])
    fz=(v-z[j-1])/(z[j]-z[j-1])
    p,q,t,b=a[j-1,i-1,1],a[j-1,i,1],a[j,i-1,1],a[j,i,1]
    return np.where(fx+fz<=1,p+(q-p)*fx+(t-p)*fz,b+(t-b)*(1-fx)+(q-b)*(1-fz))
def profile(a,x=0,z=0,y=59.252):
    s=np.sin(a*np.pi/180);c=np.cos(a*np.pi/180)
    r=np.arange(15,3500,3.)
    h=height(x+r*s,z+r*c)
    k=np.arctan((h-y)/r)*180/np.pi
    print('%4d %4.0f@%4d'%(a,k.max(),r[k.argmax()]),' '.join('%4d'%height(x+t*s,z+t*c) for t in [55,95,120,165,195,225,265,315,400,500,650,800,1000,1200,1500,2000,2800]))
if __name__=='__main__':
    print('deg elev@dist 55 95 120 165 195 225 265 315 400 500 650 800 1000 1200 1500 2000 2800')
    for ang in range(-180,180,10):profile(ang)
    for zz in range(-245,-165,10):profile(64,0,zz,5.87)
