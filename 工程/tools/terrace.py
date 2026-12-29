"""Bundle the native six-face exports into a single offline viewer."""
from pathlib import Path
import argparse, base64, html, json, shutil
tools=Path(__file__).resolve().parent
project=tools.parent
root=project.parent
work=root/'制作记录'
parser=argparse.ArgumentParser()
parser.add_argument('--plates',default='build/sphere')
parser.add_argument('--release',action='store_true')
args=parser.parse_args()
plates=(work/args.plates).resolve()
assert plates.is_relative_to(work.resolve())
lib=project/'third_party'/'pannellum'
read=lambda p:p.read_text(encoding='utf-8-sig')
page=read(tools/'terrace.html')
from credits import compact
credits=compact()
def write_sphere(path,dest):
    # Add the same distribution notice to the existing GPano metadata.
    # Keep image coefficients, quantization and subsampling byte for byte.
    from xml.etree import ElementTree as ET
    blob=path.read_bytes()
    assert blob[:4]==b'\xff\xd8\xff\xe1'
    n=int.from_bytes(blob[4:6],'big')
    prefix,xmp=blob[6:4+n].split(b'\0',1)
    assert prefix==b'http://ns.adobe.com/xap/1.0/'
    extra=('<rdf:Description rdf:about="" xmlns:dc="http://purl.org/dc/elements/1.1/">'
           '<dc:title><rdf:Alt><rdf:li xml:lang="x-default">山河彼岸 · 云上观景台</rdf:li></rdf:Alt></dc:title>'
           '<dc:rights><rdf:Alt><rdf:li xml:lang="x-default">'+html.escape(credits)+'</rdf:li></rdf:Alt></dc:rights>'
           '</rdf:Description>').encode('utf-8')
    xmp=xmp.replace(b'</rdf:RDF>',extra+b'</rdf:RDF>')
    assert b'GPano:ProjectionType' in xmp and b'swisstopo' in xmp
    ET.fromstring(xmp)
    data=prefix+b'\0'+xmp
    dest.write_bytes(blob[:4]+(len(data)+2).to_bytes(2,'big')+data+blob[4+n:])
faces=['Front','Right','Back','Left','Up','Down']
out=(root/'交付') if args.release else plates
for key,part in [('SOURCE',html.escape(credits)),('LICENSE',html.escape(read(lib/'COPYING'))),
                 ('LIB',read(lib/'libpannellum.js')),('CONTROLLER',read(tools/'terrace.js'))]:
    assert page.count('@@'+key+'@@')==1
    page=page.replace('@@'+key+'@@',part)
assert page.count('@@PHOTOS@@')==1
p=out/'云上观景台.html'
a,b=page.split('@@PHOTOS@@')
with p.open('wb') as f:
    f.write(a.encode('utf-8'))
    f.write(b'[')
    for i,face in enumerate(faces):
        if i:f.write(b',')
        f.write(b'"'+base64.b64encode((plates/(face+'.jpg')).read_bytes())+b'"')
    f.write(b']')
    f.write(b.encode('utf-8'))
if args.release:
    write_sphere(plates/'sphere.jpg',out/'云上观景台_全景原片.jpg')
    evidence=out/'验收/实测数据'
    evidence.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(plates/'edges.csv',evidence/'全景边界.csv')
print(p,p.stat().st_size)
