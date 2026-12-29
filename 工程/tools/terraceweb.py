"""Offline app test. Dedicated, workspace-local Playwright headless shell."""
import os,sys,json,math
from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'
os.environ['PLAYWRIGHT_BROWSERS_PATH']=str(work/'browsers')
out=work/'build'/'sphere-browser'
out.mkdir(parents=True,exist_ok=True)
file=(work/sys.argv[1] if len(sys.argv)>1 else root/'交付')/'云上观景台.html'
assert file.is_file() and file.resolve().is_relative_to(root)
log={'requests':[],'errors':[],'poses':[]}
with sync_playwright() as w:
    browser=w.chromium.launch(headless=True,args=['--no-first-run','--disable-component-update','--disable-background-networking','--disable-domain-reliability','--disable-gpu-shader-disk-cache','--disable-breakpad','--disable-sync','--disk-cache-dir='+str(out/'cache')])
    ctx=browser.new_context(offline=True,service_workers='block',viewport={'width':1600,'height':900})
    ctx.set_default_timeout(11000)
    page=ctx.new_page()
    page.on('pageerror',lambda ex:log['errors'].append(str(ex)[:200]))
    page.on('request',lambda req:log['requests'].append(req.url[:150]) if not req.url.startswith(('file:','data:','blob:')) else None)
    page.on('console',lambda obj:print(obj.type,obj.text[:240],flush=True) if obj.type in ('error','warning') else None)
    def pic(key):
        page.wait_for_timeout(170);page.screenshot(path=str(out/(key+'.png')))
    def until(fn):
        for _ in range(160):
            if fn():return
            page.wait_for_timeout(50)
        raise AssertionError('Unexpected pose or mode')
    def current():
        return [float(x) for x in page.locator('#view').get_attribute('data-pose').split(',')]
    page.goto(file.resolve().as_uri(),wait_until='load',timeout=40000)
    page.wait_for_selector('body.ready',timeout=21000)
    page.wait_for_timeout(680)
    log['engine']=page.locator('#view').get_attribute('data-mode')
    print('ready',log['engine'],flush=True)
    pic('home')
    m=page.mouse;m.move(811,412);m.down();m.move(560,500,steps=16);m.up()
    page.wait_for_timeout(230)
    x,y,z=current();print('drag',x,y,z,flush=True)
    assert x>6 and y>1
    m.wheel(0,-170);page.wait_for_timeout(800);assert current()[2]<51
    page.keyboard.press('h');page.wait_for_timeout(850);assert float(page.locator('#top').evaluate("e=>getComputedStyle(e).opacity"))<.01
    pic('drag')
    page.keyboard.press('h');page.wait_for_timeout(610)
    page.keyboard.press('Home')
    until(lambda:current()==[0.0,.36,55.2])
    for i,goal in enumerate((-110,-69,-23.8,15.7,68.9,112.9,148.1,-156.89)):
        page.locator('#scenes button').nth(i).click()
        until(lambda:abs(current()[0]-goal)<.0052)
        pic('v'+str(i))
        log['poses'].append(current());print(i,current(),flush=True)
        assert page.locator('#scenes button').nth(i).get_attribute('aria-current')=='true'
    page.locator('#zoomIn').click();page.wait_for_timeout(800);assert current()[2]<43
    page.locator('#tour').click();x=current()[0];page.wait_for_timeout(680);page.locator('#tour').click()
    assert (current()[0]-x)%360>1.1
    page.locator('#help').click();assert page.locator('#about').is_visible()
    page.keyboard.press('Escape')
    assert not page.locator('#about').is_visible()
    page.locator('#full').click()
    until(lambda:page.evaluate('!!document.fullscreenElement'))
    page.locator('#full').click()
    until(lambda:page.evaluate('!document.fullscreenElement'))
    for width,height in [(390,844),(320,668),(740,362),(850,460),(1366,768)]:
        page.set_viewport_size({'width':width,'height':height})
        page.mouse.move(width-76,140)
        pic('w'+str(width))
        assert page.evaluate("""()=>{let a=[...document.querySelectorAll('nav button,#brand')].filter(b=>b.offsetWidth!==0).map(b=>b.getBoundingClientRect());
        return a.every((r,i)=>r.left>=0&&r.right<=innerWidth+.1&&r.top>=0&&r.bottom<=innerHeight&&a.every((z,j)=>i===j||z.right<=r.left||r.right<=z.left||z.bottom<=r.top||r.bottom<=z.top))}"""),(width,height)
    ctx.close();browser.close()
assert not log['errors'] and not log['requests'],log
print('Browser controls and layouts passed',flush=True)
(work/'build/sphere-browser.json').write_text(json.dumps(log,ensure_ascii=False,indent=2),encoding='utf-8')

