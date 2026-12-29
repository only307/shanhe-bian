"""Read measured QPC frame times. A capture with an incomplete route is not valid evidence."""
from pathlib import Path
from collections import OrderedDict
from statistics import fmean
import math, csv, json, sys, hashlib
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'/'build'
def series(rows,key):
    return [float(row[key]) for row in rows]
def stats(rows):
    times=series(rows,'seconds')
    ms=series(rows,'ms')
    n=len(rows)
    duration=sum(ms)*.001
    peak=max(ms);p=ms.index(peak)
    worst=sorted(ms,reverse=True)
    # Count starts of real frames in [start,start+1). No partial windows at the end.
    right=0
    low=None
    lowtime=None
    for j,t in enumerate(times):
        if t+1>times[-1]+ms[-1]*.001:break
        while right<n and times[right]<t+1:right+=1
        if low is None or right-j<low:
            low=right-j;lowtime=t
    def pct(q):return worst[n-math.ceil(q*n)]
    d=dict(start=times[0],duration=round(duration,5),frames=n,average=round(n/duration,3),
           p50_ms=pct(.50),p95_ms=pct(.95),p99_ms=pct(.99),
           slowest1pct_fps=round(1000/fmean(worst[:math.ceil(n*.01)]),3),
           max_ms=peak,peak_s=times[p],peak_phase=rows[p]['segment'],
           over33ms=sum(t>1000/30 for t in ms),over50ms=sum(t>50 for t in ms),
           minimum_1s=low,minimum_time=lowtime,mean_draws=round(fmean(series(rows,'draws')),1))
    return d
def winding(rows):
    angles=series(rows,'yaw')
    yaw=[angles[0]]
    for a,b in zip(angles,angles[1:]):
        yaw.append(yaw[-1]+(b-a+180)%360-180)
    d={'total_degrees':round(yaw[-1]-yaw[0],4),
       'reverse_degrees':round(sum(abs(j-i) for i,j in zip(yaw,yaw[1:]))-abs(yaw[-1]-yaw[0]),4),
       'maximum_step':round(max(abs(a-b) for a,b in zip(yaw,yaw[1:])),4)}
    for k in ['pitch','eye_x','eye_z','fov']:
        a=series(rows,k);d[k]=[min(a),max(a)]
    return d
def diagnose(label):
    f=work/(label+'.csv')
    rows=list(csv.DictReader(f.open('r',encoding='utf-8')))
    groups=OrderedDict()
    skips=[]
    for i,row in enumerate(rows):
        if i:
            assert float(row['seconds'])>float(rows[i-1]['seconds'])
            gap=int(row['video_frame'])-int(rows[i-1]['video_frame'])-1
            if gap>0:skips.append([float(row['seconds']),gap])
        groups.setdefault(row['segment'],[]).append(row)
    overall=stats(rows)
    log=work/(label+'.txt')
    if label!='sample' and log.is_file():
        assert '\nSuccess 1 ' in log.read_text('utf-8'), 'missing success marker'
    print(label,overall)
    output={'sha256':hashlib.sha256(f.read_bytes()).hexdigest(),'overall':overall,'segments':{key:stats(items) for key,items in groups.items()},
            'spikes':[{k:row[k] for k in ('seconds','segment','ms','present_ms','render_ms','tap_ms','eye_x','eye_y','eye_z','yaw','pitch')} for row in rows if float(row['ms'])>1000/30],
            'holds':skips,'held_frames':sum(x[1] for x in skips),'clock_origin':float(rows[0]['seconds'])}
    if 'centre360' in groups:
        for segment in ['centre360','rim360']:
            d=winding(groups[segment])
            print(segment,d)
            direction=1 if segment=='centre360' else -1
            assert 359.9<direction*d['total_degrees']<360.1 and d['reverse_degrees']<.1
            radius=math.hypot(d['eye_x'][0],d['eye_z'][0])
            assert (radius<.08 if direction>0 else 2.31<radius<=2.5)
            d['radius_m']=round(radius,6)
            assert all(p[1]-p[0]<.01 for p in [d['eye_x'],d['eye_z'],d['pitch']])
            output['segments'][segment]['turn']=d
        assert float(rows[0]['eye_z'])< -240 and float(rows[-1]['eye_z'])< -210
        assert max(series(rows,'eye_y'))>55 and min(series(rows,'eye_y'))<6
        jump=0;speed=0
        for a,b in zip(rows,rows[1:]):
            difference=math.dist([float(a[k]) for k in ['eye_x','eye_y','eye_z']],[float(b[k]) for k in ['eye_x','eye_y','eye_z']])
            jump=max(jump,difference);speed=max(speed,difference/(float(b['seconds'])-float(a['seconds'])))
        assert speed<8.0 and jump<.65, 'unexpected jump'
        output['largest_eye_step_m']=jump;output['max_eye_speed_m_s']=speed
        output['arrival_y_range']=[min(series(rows,'eye_y')),max(series(rows,'eye_y'))]
        print('largest camera step',round(jump,4),'max camera speed',round(speed,4))
    elif 'city_canals' in groups:
        assert len(groups)==8
        for index,(name,r) in enumerate(groups.items()):
            centre=[-134.5,-89.5,-44.5,0,44.5,89,132.5,178.5][index]
            lateral=[float(row['eye_x'])*math.cos(math.radians(centre))-float(row['eye_z'])*math.sin(math.radians(centre)) for row in r]
            arc=[(float(row['yaw'])-centre+180)%360-180 for row in r if int(row['waypoint'])%13 in range(1,7)]
            # Skip the swing between joints. Report excursions and physical distance.
            reversals=[];side=0
            for a in arc:
                if abs(a)>8 and side*a<=0:
                    reversals.append(1 if a>0 else -1);side=reversals[-1]
            assert reversals==[-1,1,-1,1] and min(lateral)<-1.52 and max(lateral)>1.52
            output['segments'][name]['test']={'bearing':centre,'angle':[round(min(arc),3),round(max(arc),3)],'swing':reversals,'across_m':[round(min(lateral),3),round(max(lateral),3)]}
    if int(rows[-1]['video_frame'])>=0:
        print('Slots held:',output['held_frames'],'worst',skips[:3])
        output['video_frames']=int(rows[-1]['video_frame'])+1
        samples={}
        for r in rows:
            samples.setdefault(int(r['video_frame']),float(r['seconds']))
        values=list(samples.values())
        intervals=sorted(1000*(after-before) for before,after in zip(values,values[1:]))
        def pick(q):return round(intervals[max(0,math.ceil(q*len(intervals))-1)],5)
        rms=math.sqrt(fmean((v-1000/30)**2 for v in intervals))
        offsets=[1000*(t-i/30) for i,t in samples.items()]
        output['video_timing']={'sample_count':len(samples),'p01_ms':pick(.01),'p50_ms':pick(.5),'p99_ms':pick(.99),
           'rms_delta_ms':round(rms,5),'offset_min_ms':round(min(offsets),5),'offset_max_ms':round(max(offsets),5)}
        if log.is_file():
            import re
            m=re.search(r'Video frames (\d+) repeated (\d+) queue peak (\d+) stalls (\d+); PCM frames (\d+)',log.read_text('utf-8'))
            assert m, 'missing stream diagnostics'
            n,rep,peak,wait,pcm=map(int,m.groups())
            assert n==output['video_frames'] and rep==output['held_frames'] and n*1600==pcm
            output['capture']={'queue_peak':peak,'stalls':wait,'pcm_samples':pcm}
        print('Actual sampling intervals',output['video_timing'])
    else:
        output['video_frames']=None
    (work/(label+'_stats.json')).write_text(json.dumps(output,indent=2),encoding='utf-8')
if __name__=='__main__':
    for label in sys.argv[1:]:diagnose(label)
