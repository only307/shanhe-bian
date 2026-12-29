"""Local presentation smoke test with a private, in-memory QtWebEngine profile."""
from pathlib import Path
import os,sys,json
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'
temp=work/'temp'/'qt-review'
temp.mkdir(exist_ok=True)
os.environ.update({
    'QT_QPA_PLATFORM':'offscreen',
    'QSG_RHI_BACKEND':'software',
    'QTWEBENGINE_CHROMIUM_FLAGS':'--disable-background-networking --disable-sync --disable-component-update --disable-breakpad --disable-crash-reporter --disable-gpu-shader-disk-cache --no-first-run --disk-cache-dir='+str(temp/'cache')+' --user-data-dir='+str(temp/'profile')
})
from PySide6.QtWidgets import QApplication
from PySide6.QtCore import QCoreApplication as Core,QUrl,QTimer,Qt,QEventLoop
from PySide6.QtWebEngineCore import QWebEngineProfile,QWebEnginePage,QWebEngineSettings,QWebEngineUrlRequestInterceptor
from PySide6.QtWebEngineWidgets import QWebEngineView
class OnlyLocal(QWebEngineUrlRequestInterceptor):
    def interceptRequest(self,info):
        url=info.requestUrl()
        ok=url.isLocalFile() and Path(url.toLocalFile()).resolve().is_relative_to(root)
        if not ok:info.block(True)
class Page(QWebEnginePage):
    def javaScriptConsoleMessage(self,level,msg,line,src):
        print('page',level,msg,line)
app=QApplication([])
app.setApplicationName('RiversLocalInspection')
profile=QWebEngineProfile()
assert profile.isOffTheRecord()
profile.setHttpCacheType(QWebEngineProfile.HttpCacheType.MemoryHttpCache)
profile.setPersistentCookiesPolicy(QWebEngineProfile.PersistentCookiesPolicy.NoPersistentCookies)
profile.setCachePath(str(temp/'cache'));profile.setPersistentStoragePath(str(temp/'profile'))
only=OnlyLocal(profile);profile.setUrlRequestInterceptor(only)
view=QWebEngineView()
page=Page(profile,view);page.setAudioMuted(True);view.setPage(page)
page.settings().setAttribute(QWebEngineSettings.WebAttribute.LocalContentCanAccessRemoteUrls,False)
page.settings().setAttribute(QWebEngineSettings.WebAttribute.PlaybackRequiresUserGesture,False)
def pause(ms):
    e=QEventLoop()
    QTimer.singleShot(ms,e.quit);e.exec()
def js(text):
    values=[]
    page.runJavaScript('JSON.stringify('+text+')',0,lambda r:values.append(r))
    for tick in range(120):
        if values:break
        pause(11)
    assert values
    return json.loads(values[0]) if values[0] else None
view.resize(1366,944)
view.show()
events=[]
page.loadFinished.connect(lambda ok:events.append(ok))
view.load(QUrl.fromLocalFile(str(root/'交付'/'观景手册.html')))
for i in range(240):
    if events:break
    pause(15)
pause(450)
assert events and events[0]
results={}
results['VP9_Opus']=js("""document.querySelector('video').canPlayType('video/webm; codecs="vp9, opus"')""")
results['H264_AAC']=js("""document.querySelector('video').canPlayType('video/mp4; codecs="avc1.640028, mp4a.40.2"')""")
for width,height in ((1366,944),(900,922),(393,852)):
    view.resize(width,height);pause(250)
    ev=js("""({total:document.documentElement.scrollWidth,view:innerWidth,nav:document.querySelectorAll('[data-film]').length,
       images:[...document.querySelectorAll('.view img')].map(im=>im.naturalWidth),header:document.querySelector('h1').innerText,overlap:[...document.querySelectorAll('button,dl div')].filter(v=>v.offsetWidth&&v.scrollWidth>v.clientWidth+2).map(v=>v.innerText)})""")
    print(width,ev);results[str(width)]=ev
    assert ev['total']<=ev['view']+1 and ev['nav']==30 and not ev['overlap']
    assert view.grab().save(str(work/'预览'/('手册'+str(width)+'.png')))
    js("(window.scrollTo(0,document.body.scrollHeight),true)");pause(250)
    assert js("[...document.querySelectorAll('.view img')].every(im=>im.naturalWidth>0)")
    js("(window.scrollTo(0,0),true)")
js("(document.getElementById('close').click(),true)");pause(400)
assert js("!document.querySelector('#joint').hidden&&document.querySelector('#route').hidden")
js("(document.querySelectorAll('#joint button')[3].click(),true)");pause(700)
results['seam']=js("({source:decodeURIComponent(document.querySelector('video').src.split('/').pop()),position:document.querySelector('video').currentTime,message:document.querySelector('#notice').innerText})")
assert results['seam']['source'].startswith('02')
js("(document.querySelectorAll('.view')[3].click(),true)");pause(700)
results['mountain']=js("({source:decodeURIComponent(document.querySelector('video').src.split('/').pop()),position:document.querySelector('video').currentTime,ready:document.querySelector('video').readyState})")
assert js("!document.querySelector('#route').hidden&&document.querySelector('#joint').hidden")
assert results['mountain']['source'].startswith('01')
print('players',results['seam'],results['mountain'])
assert results["seam"]["position"]>=js("Number(document.querySelectorAll('#joint button')[3].dataset.t)")-.025 and not results["seam"]["message"]
assert results["mountain"]["position"]>=js("Number(document.querySelectorAll('.view')[3].dataset.t)")-.025 and results["mountain"]["ready"]>=2
results['chapter_checks']=[]
for i in range(30):
    spot=js("""(()=>{const el=document.querySelectorAll('[data-film]')[%d];el.click();return {target:+el.dataset.t,video:1+(+el.dataset.film),name:el.dataset.name}})()"""%i)
    for j in range(90):
        pause(45)
        pos=js("""(()=>{const v=document.querySelector('video');return {ts:v.currentTime,ok:!v.seeking&&!v.paused&&v.readyState>=2,video:decodeURIComponent(v.currentSrc.split('/').pop()).slice(0,2),width:v.videoWidth,height:v.videoHeight}})()""")
        if pos['ok'] and pos['video']==str(spot['video']).zfill(2) and spot['target']-.025<=pos['ts']<=spot['target']+1.6:
            break
    else:raise AssertionError((i,spot,pos))
    assert (pos['width'],pos['height'])==(1920,1080)
    spot['played']=pos['ts']
    results['chapter_checks'].append(spot)
print('Chapter playback verified',len(results['chapter_checks']))
js("(document.querySelector('video').pause(),true)")
view.resize(1366,944)
js("(document.getElementById('scenes').scrollIntoView(),true)")
pause(420)
assert view.grab().save(str(work/'预览'/'手册八景.png'))
(work/'build'/'guideTest.json').write_text(json.dumps(results,ensure_ascii=False,indent=2),encoding='utf-8')
view.close();page.deleteLater();view.deleteLater();pause(80);profile.deleteLater();pause(80)
