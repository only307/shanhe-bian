"""Build the offline guide's alternate WebM media. The verified MP4s remain intact."""
from pathlib import Path
from credits import compact
import os,subprocess,hashlib,json,math,shutil
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'/'build'
out=root/'交付'/'验收'/'手册兼容视频'
evidence=root/'交付'/'验收'/'实测数据'
out.mkdir(parents=True,exist_ok=True)
def digest(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def execute(args):
    return subprocess.check_output(args,cwd=work,stderr=None,creationflags=subprocess.CREATE_NO_WINDOW)
def info(args):
    return json.loads(execute(['ffprobe.exe','-v','error','-of','json']+args))
def encode(name,i):
    source=work/(name+'_full.mp4')
    media=json.loads((work/(name+'_media.json')).read_text(encoding='utf-8'))
    assert media['sha256']==digest(source),'Source recording changed'
    frames=media['frames_decoded']
    path=work/(name+'_guide.webm')
    target=out/(f'{i:02d}.webm')
    print('Making optional browser version',name,flush=True)
    args=['ffmpeg.exe','-hide_banner','-loglevel','error','-nostdin','-y','-i',str(source),
          '-map','0:v:0','-map','0:a:0','-vf','format=nv12','-c:v','vp9_qsv','-b:v','4200k',
          '-maxrate:v','5700k','-bufsize:v','9000k','-g','48','-preset','medium',
          '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709',
          '-af','atrim=end_sample=%d'%(frames*1600),'-c:a','libopus','-b:a','128k','-ar','48000',
          '-metadata','title=山河彼岸 · 观景手册兼容版 %02d'%i,'-metadata','comment='+compact(),str(path)]
    execute(args)
    # Decode and check the output rather than trusting nominal duration alone.
    streams=info(['-show_entries','format=duration,size:stream=codec_name,width,height,channels,start_time,sample_rate,r_frame_rate,color_space',str(path)])
    video,audio=streams['streams']
    assert video['codec_name']=='vp9' and (video['width'],video['height'])==(1920,1080)
    assert video['r_frame_rate']=='30/1' and video['color_space']=='bt709'
    assert audio['codec_name']=='opus' and audio['channels']==2 and int(audio['sample_rate'])==48000
    assert abs(float(streams['format']['duration'])-frames/30)<.035
    ts=info(['-select_streams','v:0','-show_frames','-show_entries','frame=best_effort_timestamp_time',str(path)])['frames']
    assert len(ts)==frames,(len(ts),frames)
    drift=max(abs(i/30-float(t['best_effort_timestamp_time'])) for i,t in enumerate(ts))
    assert drift<.0011
    raw=execute(['ffmpeg.exe','-v','error','-xerror','-nostdin','-i',str(path),'-map','0:a:0','-ar','48000','-ac','2','-f','s16le','-'])
    actual=len(raw)//4
    assert abs(actual-frames*1600)<960,(actual,frames*1600)
    check=digest(path)
    shutil.copyfile(path,target)
    assert check==digest(target)
    streams.update({'verified_mp4':media['sha256'],'frames_decoded':frames,'peak_pts_error_s':round(drift,7),
                    'pcm_samples_per_channel':actual,'sha256':check})
    report=work/(name+'_webm.json')
    report.write_text(json.dumps(streams,indent=2),encoding='utf-8')
    evidence.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(report,evidence/report.name)
    print(target.name,frames,'frames, maximum PTS error',round(drift,7),'audio frames',actual,'bytes',path.stat().st_size,flush=True)
if __name__=='__main__':
    encode('movie',1)
    encode('seamfilm',2)
