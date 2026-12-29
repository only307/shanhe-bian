"""Read the playable file and check body, rig and bamboo motion together."""
from pathlib import Path
import sys, csv
import numpy as np
target=Path(__file__).resolve().parents[2]/'交付/山河彼岸/data/valley.bin'
sys.argv=[sys.argv[0],str(target)]
from cliffcheck import verts,m,pos,height,build

def sails(sheet):
    strip=sheet.reshape(7,7,19)
    uv=verts['uv'][strip].astype(float)
    P=pos[strip].astype(float)
    N=verts['normal'][strip].astype(float)*(2/255)-1
    u,v=uv.transpose(3,0,1,2)
    assert np.max(abs(P[1:,0]-P[:-1,-1]))<.0001
    fixed=np.maximum(abs(np.sin(v*np.pi)),0)*4*u*(1-u)<1e-5
    # Use the same rounded HLSL constant, including rounding at v=7.
    knot=4*u*(1-u)*np.abs(np.sin((3.141593*v).astype('f4')))
    phase=verts['irr'][sheet[0],0]*6.283/255.
    assert np.max(knot[fixed])<.00001
    pin=np.max(knot[fixed])*1.34*.046
    # Batten seams use identical vertex positions. Check every frame of a
    # 30-second gust sequence for collapsed or inverted cloth triangles.
    def areas(p):
        a=p[...,:-1,:-1,:]
        b=p[...,:-1,1:,:]
        c=p[...,1:,1:,:]
        d=p[...,1:,:-1,:]
        return np.stack((np.cross(b-a,c-a),np.cross(c-a,d-a)),axis=-2)
    base=areas(P)
    denom=(base*base).sum(-1)
    assert denom.min()>0
    worst=1.
    for start in range(0,900,30):
        t=(start+np.arange(30))[:,None,None,None]/30
        wave=np.sin(t*2.28+phase+.926*v-u*1.15)+.34*np.sin(t*3.86+u*13.24-v*1.76)
        d=N*(wave*.046*knot)[...,None]
        worst=min(worst,((areas(P+d)*base).sum(-1)/denom).min())
    return float(pin),float(worst)

def check():
    a=verts['irr']
    hit=(a[:,0]>0)&(a[:,2]==0)&~((m>=206)&(m<=210))&(m!=39)&(m!=149)
    ix=np.flatnonzero(hit)
    groups=np.split(ix,np.where((np.diff(ix)>1)|(np.diff(a[ix,0])!=0))[0]+1)
    boats=[seq for seq in groups if len(seq)>55 and pos[seq,1].min()<1.4]
    records=[];bundles=[];panels=[]
    for k,seq in enumerate(boats):
        area=pos[seq].astype(float)
        assert not np.any(a[seq,:3]!=a[seq[0],:3])
        amp=.099*(a[seq[0],1]/255 if a[seq[0],1] else 1.)
        x,y,z=area[area[:,1]<amp].T
        bed=np.max([height(x+shift,z) for shift in np.linspace(-.081,.081,7)],axis=0)
        gap=(y-amp-bed).min()
        bottom=area[:,1].min()+amp
        top=area[:,1].max()-amp
        assert bottom<0<top and gap>.13
        typ='other'
        if 38 in m[seq]:
            typ='lug'
            sheet=seq[m[seq]==38]
            panels.append(sails(sheet))
        elif 251 in m[seq]:
            typ='raft'
            u,v=verts['uv'][seq].T
            start=np.where((v>7.1)&(u==0)&(m[seq]==252))[0][:11]
            assert len(start)==11
            for j in start:
                # Test both end rings of each separate bamboo shaft.
                wall=pos[seq[j:j+22],1].reshape(11,2)
                bundles.extend(zip(wall.min(0)+amp,wall.max(0)-amp))
        records.append([k,typ,len(seq),amp,bottom,top,gap])
    assert len(records)==36 and len(bundles)==132 and len(panels)==3
    with (build/'mooring-check.csv').open('w',encoding='utf-8-sig',newline='') as file:
        csv.writer(file).writerows([['index','kind','vertices','heave_m','bottom_high_m','top_low_m','bed_gap_m'],*records])
    print('Hull checks %d, min bed gap %.4f m, least immersion %.4f m'%
          (len(records),min(r[6] for r in records),-max(r[4] for r in records)))
    below,above=np.asarray(bundles).T
    print('Bamboo ends %d, highest low %.4f m, lowest high %.4f m'%(len(below),below.max(),above.min()))
    assert below.max()<0<above.min()
    pin,orient=np.asarray(panels).T
    print('Three sails, 21 bays, seam shift bound %.4f mm, projected area ratio min %.4f'%(pin.max()*1000,orient.min()))
    assert pin.max()<1e-5 and orient.min()>.185

if __name__=='__main__':
    check()
