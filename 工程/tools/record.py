"""Uncut real-time capture. Start from PowerShell with tools/env.ps1 loaded.
Only raw frames from Rivers Beyond's own D3D11 output enter this anonymous pipe.
"""
import argparse, os, subprocess, pathlib, sys, time
from credits import compact
root=pathlib.Path(__file__).resolve().parents[2]
work=root/'制作记录'/'build'
app=root/'交付'/'山河彼岸'
exe=app/'山河彼岸.exe'
def main():
    parser=argparse.ArgumentParser()
    parser.add_argument('--sample',action='store_true')
    parser.add_argument('--qsv',action='store_true')
    parser.add_argument('--seams',action='store_true')
    parser.add_argument('--background',action='store_true')
    parser.add_argument('--pace',action='store_true',help='Use a private wall-clock timer for a background capture.')
    parser.add_argument('--hz',type=int,choices=[30,60],default=30,help='Game frame cadence with --pace. The video is always 30 Hz.')
    parser.add_argument('--surface',action='store_true',help='Capture the game output directly, without submitting a second copy to the hidden desktop swap chain.')
    parser.add_argument('--interval',type=int,choices=[1,2],default=1)
    parser.add_argument('--preset',choices=['veryfast','faster','fast','medium'],default='veryfast')
    parser.add_argument('--crf',type=int,default=16)
    parser.add_argument('--threads',type=int,default=9)
    args=parser.parse_args()
    flag='sample' if args.sample else 'seamfilm' if args.seams else 'movie'
    encoder=work/(flag+'_video.mp4')
    dest=work/(flag+'_full.mp4')
    output=work/(flag+'_encode.txt')
    game_args=[str(exe),'-tour','-record','-width','1920','-interval',str(args.interval)]
    if args.background:game_args+=['-background']
    if args.pace:
        assert args.background and args.interval==1, 'Use --pace only with --background and without --interval 2'
        game_args+=['-pace','-pacerate',str(args.hz)]
    if args.surface:
        assert args.pace, 'Use --surface with --background --pace'
        game_args+=['-surface']
    if args.sample:game_args+=['-sample']
    if args.seams:game_args+=['-seams']
    encode=['ffmpeg.exe','-nostdin','-y','-hide_banner','-loglevel','warning','-f','rawvideo',
            '-framerate','30','-video_size','1920x1080','-pixel_format','rgba','-i','pipe:0','-an',
            '-vf','scale=in_range=full:out_range=tv:out_color_matrix=bt709,format=yuv420p',
            '-c:v','libx264','-preset',args.preset,'-crf',str(args.crf),'-threads',str(args.threads),
            '-color_primaries','bt709','-color_trc','bt709','-colorspace','bt709','-g','60',
            '-metadata','title=山河彼岸 · 游戏实机记录',str(encoder)]
    if args.qsv:
        vf=encode.index('-vf')+1
        encode[vf]=encode[vf].replace('format=yuv420p','format=nv12')
        encode[encode.index('-c:v'):encode.index('-color_primaries')]=['-c:v','h264_qsv','-preset','medium','-global_quality',str(args.crf),'-look_ahead','0','-async_depth','3']
    print('Starting real-time take',flag,flush=True)
    before=time.monotonic()
    with output.open('wb') as f:
        ff=subprocess.Popen(encode,stdin=subprocess.PIPE,stdout=f,stderr=f,cwd=work,
                            creationflags=subprocess.CREATE_NO_WINDOW)
        try:
            game=subprocess.Popen(game_args,stdin=subprocess.DEVNULL,stdout=ff.stdin,stderr=f,cwd=app,
                                  creationflags=subprocess.CREATE_NO_WINDOW)
        finally:
            ff.stdin.close()
        code=game.wait()
        result=ff.wait()
    print('Game exit',code,'encoder exit',result,'time %.2fs'%(time.monotonic()-before),flush=True)
    if code or result:
        print(output.read_text('utf-8',errors='replace')[-1300:])
        if (work/'error.log').exists():print((work/'error.log').read_text('utf-8',errors='replace')[-520:])
        return code or result
    cmd=['ffmpeg.exe','-nostdin','-y','-loglevel','error','-i',str(encoder),'-i',str(work/(flag+'.wav')),
         '-map','0:v:0','-map','1:a:0','-c:v','copy','-c:a','aac','-b:a','224k','-metadata','comment='+compact(),'-movflags','+faststart',str(dest)]
    subprocess.run(cmd,cwd=work,check=True,creationflags=subprocess.CREATE_NO_WINDOW)
    print(dest.name,dest.stat().st_size,'bytes',flush=True)
    return 0
if __name__=='__main__':
    sys.exit(main())
