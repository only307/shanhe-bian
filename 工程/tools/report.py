"""Optional local publication of a Chinese QA log with real-time route plots.
Call after guide.py and the signed-off measurement notes in 验收报告.md.
Uses markdown-it-py only to render the local document. No remote resources.
"""
from pathlib import Path
import csv,json,math,hashlib,re,html,bisect
from markdown_it import MarkdownIt
from urllib.parse import unquote,urlsplit
out=Path(__file__).resolve().parents[2]/'交付'
base=out/'验收'
data=base/'实测数据'
segments='河岸街道 上桥 半山回望 上段桥坡 登顶 台心顺时针 走向外缘 台边逆时针 回望来路 下桥 返回街道'.split()
joints='上海与江南 江南与桂林 桂林与张家界 张家界与西藏 西藏与新疆 新疆与敦煌 敦煌与长城 长城与上海'.split()
def series(key,names):
    stat=json.loads((data/(key+'_stats.json')).read_text(encoding='utf-8'))
    avg=stat['overall']
    path=data/(key+'.csv')
    assert hashlib.sha256(path.read_bytes()).hexdigest()==stat['sha256']
    rows=list(csv.DictReader(path.open('r',encoding='utf-8-sig',newline='')))
    assert len(rows)==avg['frames'] and len(stat['segments'])==len(names)
    labels=list(stat['segments'])
    times=[float(r['seconds']) for r in rows]
    dt=[float(r['ms']) for r in rows]
    last=times[-1]+dt[-1]*.001
    assert all(b>a for a,b in zip(times,times[1:]))
    series=[]
    for i,t in enumerate(times):
        if t+1>last:break
        j=bisect.bisect_left(times,t+1)
        # Each entry starts with this frame, and excludes the right endpoint.
        series.append([round(t*1000),j-i,labels.index(rows[i]['segment']),round(max(dt[i:j])*1000)])
    assert min(rec[1] for rec in series)==avg['minimum_1s']
    return dict(values=series,marks=[round(item['start']*1000) for item in stat['segments'].values()],
                end=round(last*1000),labels=names,avg=avg['average'],lo=avg['minimum_1s'])
def main():
    body=(base/'验收报告.md').read_text(encoding='utf-8-sig')
    # Escape all HTML apart from our optional disclosure rows.
    md=MarkdownIt('commonmark',{'html':False}).enable('table')
    page=md.render(body.split('\n',1)[1])
    page=re.sub(r'<p>&lt;details&gt;\s*&lt;summary&gt;([^<]+?)&lt;/summary&gt;</p>',
                r'<details><summary>\1</summary>',page).replace('<p>&lt;/details&gt;</p>','</details>')
    titles=re.findall(r'<h2>(.*?)</h2>',page)
    links=[]
    for i,title in enumerate(titles):
        h='<h2>'+title+'</h2>'
        page=page.replace(h,f'<h2 id="s{i}">'+title+'</h2>',1)
        links.append(f'<a href="#s{i}"><span>{i+1:02d}</span>{title}</a>')
    page=page.replace('<table>','<div class="wide" tabindex="0"><table>').replace('</table>','</table></div>')
    for url in re.findall(r'href="(.*?)"',page):
        ref=urlsplit(html.unescape(url))
        test=(base/unquote(ref.path)).resolve()
        assert not ref.scheme and not ref.netloc and test.is_relative_to(out) and test.is_file(),url
    template=Path(__file__).with_name('report.html').read_text(encoding='utf-8')
    lead,rest=page.split('<h3>',1)
    raw=[series('tour',segments),series('seams',joints)]
    for key,value in [('LEAD',lead),('NAV',''.join(links)),('TAIL','<h3>'+rest),
                      ('SERIES',json.dumps(raw,ensure_ascii=False,separators=(',',':')))]:
        assert template.count('@@'+key+'@@')==1
        template=template.replace('@@'+key+'@@',value)
    target=base/'验收报告.html'
    target.write_text(template,encoding='utf-8')
    print(target.name,target.stat().st_size,[len(r['values']) for r in raw])
    guide=out/'观景手册.html'
    if guide.is_file():
        src=guide.read_text(encoding='utf-8')
        guide.write_text(src.replace('href="验收/验收报告.md"','href="验收/验收报告.html"'),encoding='utf-8')
if __name__=='__main__':main()
