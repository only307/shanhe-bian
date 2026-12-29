"""Local presentation smoke test with a private, in-memory QtWebEngine profile."""
from pathlib import Path
import os,sys,json
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'
temp=work/'temp'/'qt-terrace'
temp.mkdir(exist_ok=True)
os.environ.update({
    'QT_QPA_PLATFORM':'offscreen',
    'QSG_RHI_BACKEND':'software',
    'QTWEBENGINE_CHROMIUM_FLAGS':'--disable-background-networking --disable-sync --disable-component-update --disable-breakpad --disable-crash-reporter --disable-gpu-shader-disk-cache --no-first-run --disk-cache-dir='+str(temp/'cache')+' --user-data-dir='+str(temp/'profile')
})
if '--gl' in sys.argv:
    os.environ['QTWEBENGINE_CHROMIUM_FLAGS']+=' --enable-webgl --use-gl=angle --use-angle=swiftshader'
    sys.argv.remove('--gl')
from PySide6.QtWidgets import QApplication
from PySide6.QtCore import QCoreApplication as Core,QUrl,QTimer,Qt,QEventLoop
from PySide6.QtWebEngineCore import QWebEngineProfile,QWebEnginePage,QWebEngineSettings,QWebEngineUrlRequestInterceptor
from PySide6.QtWebEngineWidgets import QWebEngineView
class OnlyLocal(QWebEngineUrlRequestInterceptor):
    def interceptRequest(self,info):
        url=info.requestUrl()
        ok=url.scheme() in ('data','blob','about') or (url.isLocalFile() and Path(url.toLocalFile()).resolve().is_relative_to(root))
        if not ok:info.block(True)
class Page(QWebEnginePage):
    def javaScriptConsoleMessage(self,level,msg,line,src):
        print('page',level,str(msg)[:320],line,flush=True)
app=QApplication(['TerraceReview'])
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
    for tick in range(690):
        if values:break
        pause(11)
    assert values
    return json.loads(values[0]) if values[0] else None

folder=(work/sys.argv[1]).resolve() if len(sys.argv)>1 else root/'交付'
assert folder.is_relative_to(root)
file=folder/'云上观景台.html'
assert file.is_file()
saved=work/'build'/'全景检查'
saved.mkdir(exist_ok=True)
def shot(label):
    pause(130)
    assert view.grab().save(str(saved/(label+'.png')))
def waitFor(test,count=220):
    for _ in range(count):
        if js(test):return True
        pause(40)
    return False
page.settings().setAttribute(QWebEngineSettings.WebAttribute.WebGLEnabled,True)
view.resize(1366,768);view.show()
events=[]
page.loadFinished.connect(lambda ok:events.append(ok))
view.load(QUrl.fromLocalFile(str(file)))
for i in range(750):
    if events:break
    pause(20)
print('load',events,flush=True)
assert events and events[-1]
ready=waitFor("document.body.classList.contains('ready')",460)
status=js("[document.getElementById('view').dataset.mode,document.getElementById('view').dataset.pose,document.getElementById('progress').innerText]")
print(status,flush=True)
pause(722)
shot('open')
assert ready
def press(n):
    js("(()=>{document.getElementById('scenes').children["+str(n)+"].click();return true})()")
def attr():
    return [float(v) for v in js("document.getElementById('view').dataset.pose").split(',')]
poses=[[-110,-6.1,41.5],[-69,-2.44,47],[-23.8,3.42,49],[15.7,4.87,44],[68.9,-2.9,39.1],[112.9,-6.55,42],[148.1,1.3,41.87],[-156.89,5.43,52]]
results={'mode':status[0],'landmarks':[]}
for i,goal in enumerate(poses):
    press(i)
    assert waitFor("document.getElementById('view').dataset.pose==='"+','.join(f'{v:.3f}' for v in goal)+"'")
    shot(f'scenery{i}')
    results['landmarks'].append(attr())
    print(i,attr(),flush=True)
for w,h in [(390,844),(720,360),(1920,1080)]:
    view.resize(w,h);pause(350)
    check=js("""(()=>{let a=[...document.querySelectorAll('nav button,#brand')].filter(b=>b.offsetWidth!==0).map(b=>b.getBoundingClientRect());
    return a.every((r,i)=>r.left>=0&&r.right<=innerWidth+.2&&r.top>=0&&r.bottom<=innerHeight&&a.every((z,j)=>i===j||z.right<=r.left||r.right<=z.left||z.bottom<=r.top||r.bottom<=z.top))})()""")
    print('layout',w,h,check,flush=True)
    shot('size'+str(w));assert check
    results[str(w)]=check
def click(tag):
    js("(document.getElementById('"+tag+"').click(),true)")
click('zoomIn');pause(1240);assert attr()[2]<46
click('zoomOut');pause(1050);assert attr()[2]>47
click('tour');x=attr()[0];pause(860);click('tour');y=attr()[0]
assert ((y-x)%360)>1.1
click('brand')
assert waitFor("document.getElementById('view').dataset.pose==='0.000,0.360,55.200'")
click('help');pause(260);shot('help');assert js("document.getElementById('about').open")
click('close');pause(100)
js("(document.dispatchEvent(new KeyboardEvent('keydown',{key:'h'})),true)")
pause(790)
print('opacity after key',js("[document.body.className,getComputedStyle(document.getElementById('bottom')).opacity,document.getElementById('about').open]"),flush=True)
assert waitFor("getComputedStyle(document.getElementById('bottom')).opacity==='0'",70)
shot('clean')
results['zoom']=results['cruise']=results['clean']=True
(work/'build/terrace.json').write_text(json.dumps(results,ensure_ascii=False,indent=2),encoding='utf-8')
view.close();page.deleteLater();view.deleteLater();pause(80);profile.deleteLater();pause(80)
