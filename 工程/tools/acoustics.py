"""Field recordings and individual footfalls for the native stereo mixer.

For a regular offline build, only wave and numpy are required. Optional
--prepare trims the original files from the in-workspace selection archive,
using a read-only ffmpeg process. No remote requests occur in this program.
"""
from pathlib import Path
import hashlib, json, math, struct, subprocess, sys, wave
import numpy as np
root=Path(__file__).resolve().parents[2]
raw=root/'工程'/'raw'/'data'/'recordings'
raw.mkdir(exist_ok=True,parents=True)
cache=root/'制作记录'/'选材'/'sound'
rate=24000
# archive key, trim-in, source duration, noise floor HP, air LP, loop overlap
tracks={
    'lapping': (129,2.31,36.411,136,5840,2.51),
    'willows': (94,8.41,48.163,349,7640,4.91),
    'gusts': (64,78,57.785,128,7390,6.74),
    'meadow': (137,8.12,53.643,270,6850,4.12),
    'insects': (147,9.28,58.476,229,9250,6.19),
    'stream': (100,4.16,42.503,181,4030,3.47),
    'sneaker': (24,0,13.251,51,9050,0),
    'riser': (91,0,6.048,58,6130,0),
    'sole': (146,0,9.424,77,8560,0)
}
sources={64:('Félix Blume','https://freesound.org/people/felix.blume/sounds/187756/'),
         94:('kvgarlic','https://freesound.org/people/kvgarlic/sounds/686115/')}
def prepare():
    records=json.loads((cache/'sounds.json').read_text('utf8'))
    notice={'collection':'AustralWaves, curated by yörgen','catalog':'https://australwaves.com/',
            'terms':'https://yorgenmusic.itch.io/australwaves-cc0-field-recordings',
            'license':'CC0 1.0','rights':'https://creativecommons.org/publicdomain/zero/1.0/',
            'changes':'Trimmed excerpts, sample rate conversion, band-limiting, fades, dynamics and spatial mixing. Non-musical field recordings and footwear only.',
            'recordings':[]}
    for key,(idx,start,duration,hp,lp,cross) in tracks.items():
        q=records[idx]
        f=cache/'src'/(str(idx)+Path(q['src']).suffix)
        digest=hashlib.sha256(f.read_bytes()).hexdigest()
        if digest[:8] not in q['src']:raise ValueError('Check source digest '+str(f))
        dest=raw/(key+'.wav')
        channels,sr=(2,rate) if cross else (1,48000)
        subprocess.run(['ffmpeg.exe','-nostdin','-hide_banner','-v','error','-y','-ss',str(start),'-i',str(f),
            '-t',str(duration),'-vn','-map_metadata','-1','-af',f'highpass=f={hp}:p=2,lowpass=f={lp}:p=2',
            '-ar',str(sr),'-ac',str(channels),'-c:a','pcm_s16le',str(dest)],check=True)
        rec={'file':dest.name,'title':q['title'],'key':q['key'],'source':q['src'],'hash':digest,
             'start_s':start,'length_s':duration,'hash_wav':hashlib.sha256(dest.read_bytes()).hexdigest()}
        if idx in sources:rec.update(dict(zip(('author','original_page'),sources[idx])))
        notice['recordings'].append(rec)
        print(key,dest.stat().st_size)
    (raw/'sources.json').write_text(json.dumps(notice,ensure_ascii=False,indent=2)+'\n',encoding='utf8')

def read(key):
    with wave.open(str(raw/(key+'.wav')),'rb') as w:
        ch=w.getnchannels()
        assert w.getsampwidth()==2 and w.getframerate()==(48000 if ch==1 else rate)
        a=np.frombuffer(w.readframes(w.getnframes()),'<i2').astype('f')/32768.
        return a.reshape(-1,2) if ch==2 else a
def write(f,a):
    f.write(struct.pack('<I',len(a)))
    f.write(np.int16(np.rint(np.clip(a,-.975,.975)*32767)).astype('<i2').tobytes())
def tame(a,rms):
    gain=rms/np.sqrt(np.mean(a*a))
    return np.tanh(a*gain*1.67)/1.67
def seamless(key):
    a=read(key)
    n=int(tracks[key][-1]*rate+.5)
    t=np.linspace(0,1,n,dtype='f')[:,None]
    t=(t*t*(3-2*t))*(np.pi/2)
    a[:n]=a[:n]*np.sin(t)+a[-n:]*np.cos(t)
    return tame(a[:-n],.078)
def contacts():
    # Keep only the normal landing of each shoe. The scrapes, door and
    # other impacts adjacent to the selected steps are outside these windows.
    instants={'sneaker':[1.71,3.81,6.77,8.84,5.92,10.57,9.24,2.96],
              'riser':[1.65,2.12,2.59,3.05,3.52,4.01,4.55,.70],
              'sole':[1.13,1.68,2.31,2.90,3.51,4.08,5.31,6.53]}
    a={}
    for k,centres in instants.items():
        rawAudio=read(k)
        a[k]=[]
        for t in centres:
            n=int(.358*48000)
            j=round((t-.041)*48000)
            q=rawAudio[j:j+n].copy()
            envelope=np.minimum(np.arange(n)/1031,np.arange(n-1,-1,-1)/4117).clip(0,1).astype('f')
            a[k].append(tame(q*envelope,.064))
    for material in range(3):
        for i in range(8):
            shoe=a['sneaker'][i]
            board=a['riser'][(3*i+2)%8]
            soft=a['sole'][(5*i+1)%8]
            step=[.79*shoe+.29*soft,.28*shoe+.481*board+.356*soft,.46*shoe+.633*soft][material]
            step=tame(step,.0435)*[1,.91,.89][material]
            yield step
def build():
    bank=root/'交付'/'山河彼岸'/'data'/'fieldnotes.bin'
    bank.parent.mkdir(exist_ok=True,parents=True)
    with bank.open('wb') as f:
        f.write(struct.pack('<4I',0x53524442,1,rate,6))
        for k,v in tracks.items():
            if v[-1]:
                a=seamless(k)
                print(k,'loop',round(len(a)/rate,4),'sec',np.round(np.max(abs(a)),3))
                write(f,a)
        for x in contacts():write(f,x)
    print('Acoustic bank',bank.stat().st_size,'bytes')
if __name__=='__main__':
    if '--prepare' in sys.argv:prepare()
    build()

