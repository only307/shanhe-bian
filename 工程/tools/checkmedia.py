"""Verify the delivered captures, decoded frame by frame. No desktop input."""
from pathlib import Path
import csv, sys, math, json, hashlib, subprocess
import numpy as np
D=Path(__file__).resolve().parents[2]/'制作记录'/'build'
def run(*cmd):
    return subprocess.check_output(cmd,cwd=D,stdin=subprocess.DEVNULL,creationflags=subprocess.CREATE_NO_WINDOW)
def probe(file):
    j=json.loads(run('ffprobe.exe','-v','error','-show_entries',
        'stream=index,codec_type,codec_name,duration,width,height,r_frame_rate,nb_frames,start_time,channels,sample_rate,color_space,pix_fmt:format=duration,size',
        '-of','json',str(file)))
    video,audio=j['streams']
    assert video['codec_name']=='h264' and (video['width'],video['height'])==(1920,1080)
    assert video['r_frame_rate']=='30/1' and video['pix_fmt']=='yuv420p'
    assert audio['codec_name']=='aac' and audio['channels']==2 and int(audio['sample_rate'])==48000
    assert abs(float(video['duration'])-float(audio['duration']))<.04
    assert max(abs(float(x['start_time'])) for x in (video,audio))<.04
    return j
def verify(name):
    f=D/(name+'_full.mp4')
    report=probe(f)
    timing=json.loads((D/(name+'_stats.json')).read_text(encoding='utf-8'))
    n=int(report['streams'][0]['nb_frames'])
    assert n==timing['video_frames'] and abs(n/30-timing['overall']['duration'])<.35
    pts=run('ffprobe.exe','-v','error','-select_streams','v','-show_packets','-show_entries','packet=pts_time','-of','csv=p=0',str(f))
    stamps=sorted(float(s.split(',')[0]) for s in pts.decode('ascii').splitlines() if s.strip())
    assert len(stamps)==n and all(abs(v-i/30)<.000003 for i,v in enumerate(stamps))
    args=['ffmpeg.exe','-nostdin','-v','error','-xerror','-threads','5','-i',str(f)]
    pixels=320*180
    peaks=[];last=None;repeat=longest=0;means=[];rms=[];frames=0;duplicates=[]
    p=subprocess.Popen(args+['-an','-map','0:v:0','-vf','scale=320:180:flags=area,format=gray','-fps_mode','passthrough','-f','rawvideo','-'],
                       cwd=D,stdin=subprocess.DEVNULL,stdout=subprocess.PIPE,creationflags=subprocess.CREATE_NO_WINDOW)
    with p.stdout as pipe:
        while True:
            buf=pipe.read(pixels)
            if not buf:break
            assert len(buf)==pixels
            y=np.frombuffer(buf,dtype=np.uint8).astype(np.int16)
            means.append(float(y.mean()));rms.append(float(y.std()))
            if last is not None:
                error=np.abs(y-last)
                value=float(error.mean())
                peaks.append((round(value,6),round(frames/30,5)))
                if value<.014:
                    repeat+=1
                    longest=max(repeat,longest)
                    duplicates.append(round(frames/30,4))
                else:repeat=0
            last=y;frames+=1
    assert p.wait()==0 and frames==n
    wave=run(*(args+['-map','0:a:0','-vn','-c:a','pcm_s16le','-ar','48000','-ac','2','-f','s16le','-']))
    audio=np.frombuffer(wave,dtype='<i2').astype('f').reshape(-1,2)/32768
    assert abs(audio.shape[0]/48000-frames/30)<.05
    level=float(np.abs(audio).max())
    assert .001<level<.998
    assert min(means)>15 and max(means)<242 and min(rms)>8
    report.update(frames_decoded=frames,ordered_pts_30fps=True,mean_luma=[round(min(means),2),round(max(means),2)],
        min_frame_contrast_std=round(min(rms),2),largest_adjacent_changes=sorted(peaks,reverse=True)[:12],
        max_run_very_similar=longest,similar_frame_count=len(duplicates),similar_first_8=duplicates[:8],
        pcm_samples_per_channel=audio.shape[0],audio_peak=round(level,6),
        rms_dbfs=[round(float(10*np.log10((a*a).mean())),3) for a in audio.T])
    with f.open('rb') as source:report['sha256']=hashlib.file_digest(source,'sha256').hexdigest()
    (D/(name+'_media.json')).write_text(json.dumps(report,indent=2),encoding='utf-8')
    print(name,frames,'decoded, no PTS gap, mean luminance range',report['mean_luma'],'similar run',longest,'peak',round(level,4),
          'largest adjacent changes',report['largest_adjacent_changes'][:3],flush=True)
if __name__=='__main__':
    for n in sys.argv[1:]:verify(n)
