"""Check local report navigation, diagrams and media paths with networking off."""
from pathlib import Path
from html.parser import HTMLParser
from urllib.parse import unquote,urlsplit
import os,json,hashlib
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'
base=root/'交付'
qa=base/'验收'
test=work/'build'/'report-browser'
test.mkdir(exist_ok=True,parents=True)
os.environ['PLAYWRIGHT_BROWSERS_PATH']=str(work/'browsers')
pagefile=qa/'验收报告.html'
result=dict(pages={},errors=[],network=[],layouts=[],points=[])
class Inspector(HTMLParser):
    def __init__(self,path):
        super().__init__();self.source=path
        self.local=0
    def handle_starttag(self,tag,attrs):
        for k,v in attrs:
            if k not in ['href','src'] or not v or v.startswith('#'): continue
            address=urlsplit(v)
            if address.scheme in ('http','https','data'):continue
            assert not address.scheme and not address.netloc
            loc=(self.source.parent/unquote(address.path)).resolve()
            assert loc.is_file() and loc.is_relative_to(base),str(loc)
            self.local+=1
for path in (pagefile,base/'观景手册.html',qa/'原版与优化版.html'):
    check=Inspector(path)
    check.feed(path.read_text('utf-8'));check.close()
    result['pages'][path.name]=check.local
with sync_playwright() as api:
    b=api.chromium.launch(headless=True,args=['--disable-background-networking','--no-first-run','--disable-component-update','--disable-sync','--disable-breakpad','--disable-gpu-shader-disk-cache','--disk-cache-dir='+str(test/'cache')])
    ctx=b.new_context(offline=True,service_workers='block',viewport={'width':1600,'height':1000})
    ctx.set_default_timeout(5000)
    p=ctx.new_page()
    p.on('pageerror',lambda e:result['errors'].append(str(e)))
    p.on('console',lambda m:result['errors'].append(m.text[:160]) if m.type=='error' else None)
    p.on('request',lambda r:result['network'].append(r.url[:128]) if not r.url.startswith('file:') else None)
    def capture(name):
        p.wait_for_timeout(160)
        p.screenshot(path=test/(name+'.png'))
    p.goto(pagefile.as_uri(),wait_until='load')
    assert p.locator('table').count()>=5 and p.locator('details').count()==1
    assert p.locator('aside a').count()==p.locator('h2').count()>=5
    assert p.locator('.strip a').count()==8
    capture('home')
    p.locator('.jump').click()
    p.wait_for_timeout(200)
    def snap():
        return p.evaluate("""()=>[...['moment','piece','fps','slow']].map(k=>document.getElementById(k).textContent)""")
    def testkey(mode):
        canvas=p.locator('#chart')
        canvas.focus()
        canvas.press('Home')
        initial=snap()
        assert initial[0]=='00:00.0'
        canvas.press('ArrowRight')
        nxt=snap()
        assert nxt[0].startswith('00:01') or nxt[0]=='00:00.9'
        canvas.press('End')
        final=snap()
        assert final[1]==('返回街道' if mode==0 else '长城与上海')
        rect=canvas.bounding_box()
        mouse=p.mouse
        mouse.move(rect['x']+50,rect['y']+40);mouse.down()
        mouse.move(rect['x']+rect['width']*.6,rect['y']+60,steps=8);mouse.up()
        drag=snap()
        assert drag!=initial and drag!=final and int(drag[2])>0 and float(drag[3])>0
        result['points'].append([initial,nxt,final,drag])
    testkey(0)
    p.locator('#b').click()
    assert p.locator('#b').get_attribute('aria-pressed')=='true'
    testkey(1);capture('graph')
    p.locator('summary').click()
    assert p.locator('details').evaluate('el=>el.open')
    p.locator('summary').click()
    p.locator('.strip').scroll_into_view_if_needed()
    p.wait_for_function("Array.from(document.querySelectorAll('.strip img')).every(x=>x.complete&&x.naturalWidth===1920)")
    capture('seams')
    for w,h in [(1920,1080),(1366,768),(1030,700),(960,540),(750,780),(390,844),(320,665)]:
        p.set_viewport_size({'width':w,'height':h})
        p.locator('#plot').scroll_into_view_if_needed()
        p.wait_for_timeout(130)
        surface=p.evaluate("""()=>[document.documentElement.scrollWidth,innerWidth,document.querySelector('#chart').width]""")
        assert surface[0]<=surface[1]+1 and surface[2]>160,(w,surface)
        result['layouts'].append(surface)
        if w in (1366,390,320):capture('chart-'+str(w))
        p.evaluate('scrollTo(0,0)')
        if w in (1366,390,320):capture('home-'+str(w))
    p.locator('.strip a').last.click()
    p.wait_for_function("document.querySelector('#stage')?.dataset.ready==='s7'")
    assert p.url.endswith('#s7')
    b.close()
(test.parent/'report-browser.json').write_text(json.dumps(result,indent=2,ensure_ascii=False),encoding='utf-8')
assert not result['errors'] and not result['network'],result
print('Offline report controls, histogram, local links and 8 comparison shortcuts OK',result['layouts'])
