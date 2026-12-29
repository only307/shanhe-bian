"""Exercise all the comparison controls against local files with networking off."""
from pathlib import Path
import os,json
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[2]
work=root/'制作记录';out=work/'build'/'pair-browser'
out.mkdir(exist_ok=True,parents=True)
os.environ['PLAYWRIGHT_BROWSERS_PATH']=str(work/'browsers')
pagefile=root/'交付'/'验收'/'原版与优化版.html'
assert pagefile.is_file()
log={'errors':[], 'external':[], 'seen':[], 'sizes':[]}
with sync_playwright() as w:
    b=w.chromium.launch(headless=True,args=['--no-first-run','--disable-component-update','--disable-background-networking','--disable-gpu-shader-disk-cache','--disable-breakpad','--disable-sync','--disk-cache-dir='+str(out/'cache')])
    c=b.new_context(offline=True,service_workers='block',viewport={'width':1600,'height':900})
    c.set_default_timeout(5500)
    p=c.new_page()
    p.on('pageerror',lambda ex:log['errors'].append(str(ex)))
    p.on('request',lambda r:log['external'].append(r.url[:150]) if not r.url.startswith('file:') else None)
    p.on('console',lambda m:log['errors'].append(m.text[:300]) if m.type=='error' else None)
    def shot(key):
        p.wait_for_timeout(125)
        p.screenshot(path=str(out/(key+'.png')))
    def ready(i):
        p.wait_for_function("""i=>document.querySelector('#stage').dataset.ready===views[i].id
                    &&[...document.querySelectorAll('#stage img')].every(e=>e.complete&&e.naturalWidth===1920&&e.naturalHeight===1080)
                    &&document.querySelector('#state').textContent===''""",arg=i)
    p.goto(pagefile.as_uri(),wait_until='load')
    ready(7)
    shot('home')
    rect=p.locator('#stage').bounding_box()
    x,y,r=rect['x'],rect['y']+rect['height']*.6,rect['width']
    m=p.mouse
    m.move(x+r*.3,y);m.down();m.move(x+r*.81,y,steps=12);m.up()
    def value():return float(p.locator('#stage').get_attribute('aria-valuenow'))
    assert abs(value()-81)<.2
    for key,want in [('1',100),('2',50),('3',0),('ArrowRight',3),('ArrowLeft',0)]:
        p.keyboard.press(key)
        assert value()==want
    p.keyboard.press('ArrowUp');ready(6)
    p.keyboard.press('ArrowDown');ready(7)
    for i in range(3):
        p.locator('#switch button').nth(i).click()
        assert value()==100-i*50
    p.keyboard.press('2')
    p.locator('#expand').click()
    p.wait_for_selector('#shrink',state='visible')
    p.locator('#shrink').click()
    p.wait_for_selector('#shrink',state='hidden')
    for j in range(4):
        p.locator('nav button').nth(j).click()
        ready(j*8)
        for i in range(8):
            p.locator('#cards button').nth(i).click()
            ready(j*8+i)
            log['seen'].append(p.locator('#stage').get_attribute('data-ready'))
            if i==2:shot('group'+str(j))
    assert len(set(log['seen']))==32
    p.locator('#next').click();ready(0)
    p.locator('#prev').click();ready(31)
    p.reload();ready(31)
    p.goto(pagefile.as_uri()+'#s7');ready(23)
    for width,height in [(1920,1080),(1366,768),(960,540),(710,780),(550,780),(390,790),(365,729),(320,640)]:
        p.set_viewport_size({'width':width,'height':height})
        shot('w'+str(width))
        stats=p.evaluate("""()=>[document.documentElement.scrollWidth,document.documentElement.clientWidth,
                  ...['#stage','.line','#cards'].map(s=>document.querySelector(s).getBoundingClientRect().bottom)]""")
        log['sizes'].append([width,height,stats])
        assert stats[0]<=stats[1]+1
    b.close()
print('Offline comparison',len(log['seen']),'poses,',len(log['sizes']),'sizes',log['external'][:1],log['errors'][:2])
(out.parent/'comparison-browser.json').write_text(json.dumps(log,ensure_ascii=False,indent=2),encoding='utf-8')
assert not log['errors'] and not log['external']
