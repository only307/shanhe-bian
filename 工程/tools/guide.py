"""Prepare a local, single-file navigation guide and evidence set.
No video cuts or transcoding here. Thumbnails come from the delivered MP4 frames.
"""
from pathlib import Path
import os, subprocess, csv, json, hashlib, shutil, html
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'/'build'
delivery=root/'交付'
evidence=delivery/'验收'
pictures=evidence/'实录画面'
measure=evidence/'实测数据'
for d in (pictures,measure):d.mkdir(parents=True,exist_ok=True)
names=['01_街道登桥_双环视与折返.mp4','02_八处交界_摇望与横移.mp4']
def digest(p):
    with p.open('rb') as src:return hashlib.file_digest(src,'sha256').hexdigest()
def data(name,suffix='_stats'):
    return json.loads((work/(name+suffix+'.json')).read_text(encoding='utf-8'))
def read(name):
    with (work/(name+'.csv')).open('r',encoding='utf-8') as source:
        return list(csv.DictReader(source))
def frame(row):
    return int(row['video_frame'])/30
def mmss(t):
    s=int(t+.0001)
    return '%02d:%02d'%divmod(s,60)
def save_frame(v,t,out,width):
    command=['ffmpeg.exe','-hide_banner','-nostdin','-loglevel','error','-y',
             '-ss',f'{t:.6f}','-i',str(evidence/names[v]),'-map','0:v:0','-an',
             '-vf',f'scale={width}:-1:flags=lanczos:out_range=full','-frames:v','1',
             '-q:v','2','-update','1',str(pictures/out)]
    subprocess.run(command,cwd=work,check=True,creationflags=subprocess.CREATE_NO_WINDOW)
    assert (pictures/out).stat().st_size>1000
def install():
    for v,id in enumerate(('movie','seamfilm')):
        src=work/(id+'_full.mp4')
        target=evidence/names[v]
        ref=data(id,'_media')['sha256']
        assert digest(src)==ref
        if not target.exists() or digest(target)!=ref:shutil.copyfile(src,target)
        assert digest(target)==ref
        shutil.copyfile(work/(id+'_media.json'),measure/(id+'_media.json'))
    for id in ('tour','seams','movie','seamfilm'):
        for suffix in ('.csv','.txt','_stats.json'):
            src=work/(id+suffix)
            shutil.copyfile(src,measure/src.name)
        assert digest(measure/(id+'.csv'))==data(id)['sha256']
    logs=['pathcheck.txt','controls.txt','soundcheck.txt','sound-levels.csv','sound-loops.csv',
          'still.txt','still.csv','practice.txt','practice-seams.txt','launch_seams.txt','launch_tour.txt',
          'lookout-test.txt','lookout-test.csv','route-test.txt','route-test.csv','interactive_start.txt','interactive_summit.txt',
          'bastions.csv','columns.csv','dune-edges.csv','lakeside-rocks.csv','mooring-check.csv',
          'relief-edges.csv','tree-check.csv']
    logs += [key+'-check.txt' for key in ('surface','cliff','mooring','flock','pasture','caravan','wall','city','listen')]
    logs+=['sight-test/audit.csv','sight-test/afterfog.csv','sight-test/views.txt']
    for key in logs:
        src=work/key
        shutil.copyfile(src,measure/src.name)
    for tag in ('movie','seamfilm'):
        log=work/(tag+'_webm.json')
        if log.is_file() and data(tag,'_webm')['verified_mp4']==data(tag,'_media')['sha256']:
            shutil.copyfile(log,measure/log.name)
def chapters():
    a=read('movie');b=read('seamfilm')
    positions={}
    for line in a:
        positions.setdefault(int(line['waypoint']),frame(line))
    starts=[(0,'河畔小镇'),(2,'便利店与阳台'),(6,'转向夕阳'),(9,'走近桥头'),(11,'踏上木桥'),
            (14,'半山回望'),(18,'望远看街巷'),(23,'再上桥坡'),(25,'登顶前的几步'),
            (27,'台心顺时针一周'),(31,'边缘逆时针一周'),(34,'回看桥面'),(36,'下桥'),(40,'重返河岸')]
    walk=[dict(video=0,t=positions[i],label=title) for i,title in starts]
    scenes=[
        ('江南水乡',-112,'石拱桥、河巷和白墙黛瓦'),
        ('桂林山水',-67,'峰林间的漓江与竹筏'),
        ('张家界',-22,'林海里拔起的石柱'),
        ('西藏雪山',22,'暮光照在雪线和湖面'),
        ('新疆草原',67,'毡房、马群与草坡'),
        ('敦煌大漠',111,'穿过沙丘的驼队与月牙泉'),
        ('长城秋色',154,'秋林尽头的烽火台'),
        ('上海都市',-157,'沿黄浦江亮起的陆家嘴')]
    circle=[r for r in a if r['segment']=='centre360']
    ring=[]
    save_frame(0,.63,'起点.jpg',1600)
    for i,(title,angle,caption) in enumerate(scenes):
        pick=min(circle,key=lambda r:abs(float(r['yaw'])-angle))
        t=frame(pick)
        out='景%02d.jpg'%(i+1)
        save_frame(0,t,out,720)
        ring.append(dict(video=0,t=t,label=title,caption=caption,source='验收/实录画面/'+out,bearing=angle))
    joints=[]
    for j,(part,st) in enumerate(data('seamfilm')['segments'].items()):
        q=next(r for r in b if r['segment']==part and int(r['waypoint'])%13==1)
        title=scenes[j-1][0]+'　/　'+scenes[j][0]
        joints.append(dict(video=1,t=frame(q),label=title,bearing=st['test']['bearing']))
    return walk,ring,joints
def button(entry,klass='timeLink',inner=None):
    value='%.5f'%entry['t']
    if inner is None:inner=f'<span>{html.escape(entry["label"])}</span><time>{mmss(entry["t"])}</time>'
    return f'<button class="{klass}" type="button" data-film="{entry["video"]}" data-t="{value}" data-name="{html.escape(entry["label"])}">{inner}</button>'
def generate():
    install()
    walk,ring,joints=chapters()
    tmpl=Path(__file__).with_name('guide.html').read_text(encoding='utf-8')
    cards=[]
    for j,entry in enumerate(ring):
        content=f'''<img src="{entry['source']}" loading="lazy" width="720" height="405" alt="{entry['caption']}">
        <span class="descr"><strong>{entry['label']}</strong><time>{mmss(entry['t'])}</time></span>
        <span class="note">{entry['caption']}</span>'''
        cards.append(button(entry,'view',content))
    alt=['验收/手册兼容视频/01.webm','验收/手册兼容视频/02.webm']
    versions=[]
    for i,tag in enumerate(('movie','seamfilm')):
        copy=delivery/alt[i]
        status=work/(tag+'_webm.json')
        if copy.is_file() and status.is_file():
            version=data(tag,'_webm')
            if version['verified_mp4']==data(tag,'_media')['sha256'] and version['sha256']==digest(copy):
                versions.append(alt[i])
    alternate=json.dumps(versions if len(versions)==2 else None,ensure_ascii=False)
    parts={'%%ALTERNATE%%':alternate,'%%MAIN%%':names[0],'%%JOINTS%%':names[1],'%%CARDS%%':'\n'.join(cards),
        '%%ROUTE%%':'\n'.join(map(button,walk)),
        '%%LIST%%':'\n'.join(map(button,joints)),
        '%%DURATION%%':mmss(data('movie')['video_frames']/30),
        '%%SEAMTIME%%':mmss(data('seamfilm')['video_frames']/30)}
    for key,value in parts.items():
        assert key in tmpl
        tmpl=tmpl.replace(key,value)
    if (evidence/'验收报告.html').is_file():
        tmpl=tmpl.replace('href="验收/验收报告.md"','href="验收/验收报告.html"')
    (delivery/'观景手册.html').write_text(tmpl,encoding='utf-8')
    with (measure/'视频章节.csv').open('w',encoding='utf-8-sig',newline='') as fp:
        writer=csv.writer(fp)
        writer.writerow(['视频序号','类别','章节','时间','秒','方向（度）'])
        for label,listing in [('路线',walk),('八景',ring),('交界',joints)]:
            for item in listing:
                writer.writerow([item['video']+1,label,item['label'],mmss(item['t']),'%.5f'%item['t'],item.get('bearing','')])
    print('Guide ready.',len(walk),'route marks,',len(ring),'views,',len(joints),'transitions.')
if __name__=='__main__':generate()
