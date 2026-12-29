"""Package the glass-front market from CC0 models and the existing shop plan.
Keep the source meshes and UVs in the window. For the deep aisle displays,
bake each package's front and construct a small solid of the right profile.
No distant shelf uses the old repeated grid of two-dimensional drawings.
"""
from pathlib import Path
import numpy as np,cv2,hashlib,ctypes as ct,struct,sys,json
from PIL import Image,ImageDraw,ImageFont
from nursery import Kit,raw,work,out
from district import compact
p=raw/'pantry'
sets=[
 ('food-drink-bottle-can-kit','CN GB P2 P5 PC'),
 ('food-paper-pack-drink-kit','BC BK BS GC GT'),
 ('food-canned-retort-kit','CL CM CU RB RP TC'),
 ('food-dairy-preserve-kit','JJ YG'),
 ('food-condiment-bottle-kit','KC MY OL SC SY VN'),
 ('food-onigiri-kit','TR GR'),
 ('food-bread-kit','BR_Anpan BR_Croissant BR_MelonPan BR_Shokupan'),
 ('restaurant-bakery-display','BS BB RPT_Basket'),
 ('restaurant-reach-in-refrigerator-cooler','BC'),
 ('restaurant-espresso-machine-grinder','EM CG'),
]
def prefixes(names):
    return tuple(q if '_' in q else q+'_' for q in names.split())
def prepare():
    p.mkdir(parents=True,exist_ok=True)
    log=[]
    for key,names in sets:
        src=work.parent/'选材'/'kits'/(key+'.glb')
        compact(Kit(src),prefixes(names),p/(key+'.glb'))
        log.append(dict(url='https://3d.freegameui.net/en/models/'+key,original_sha256=hashlib.sha256(src.read_bytes()).hexdigest(),
                        selected=prefixes(names),usage='Static components with base colour and transformed coordinates.'))
    (p/'sources.json').write_text(json.dumps(log,indent=2),'utf-8')
lib=ct.CDLL(str(work/'optimize.dll'))
capture=lib.reliefCapture
capture.argtypes=[ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_int,ct.c_int]
capture.restype=ct.c_int
reduce=lib.reducePrimitive
reduce.argtypes=[ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint,ct.c_void_p,ct.c_uint]
reduce.restype=ct.c_uint
def primitive(k,node,geo):
    attr=geo['attributes']
    v=np.column_stack([k.attr(attr[e]) for e in ('POSITION','NORMAL','TEXCOORD_0')])
    return np.ascontiguousarray(v,'<f4'),np.ascontiguousarray(k.attr(geo['indices']),'u4').ravel(),geo['material'],node
def product(k,part):
    pieces=[]
    for node in k.glb['nodes']:
        if 'mesh' not in node or not node['name'].startswith(part):continue
        for geo in k.glb['meshes'][node['mesh']]['primitives']:
            m=k.glb['materials'][geo['material']]
            if node['name'] in ('BC_DoorGlass','BC_ControllerGlass','CN_Drink','P5_Drink','GB_Drink','P2_Drink','PC_Drink','BS_Wrapper','BC_Wrapper'):continue
            pieces.append(primitive(k,node['name'],geo))
    assert pieces
    pos=np.concatenate([v[:,:3] for v,*_ in pieces])
    ext=np.ptp(pos,axis=0)
    origin=pos.min(0)+ext*.5;origin[1]=pos[:,1].min()
    for v,_,i,node in pieces:v[:,:3]-=origin
    return pieces,ext,origin
N=256
def image(k,i):
    q=k.glb['materials'][i]
    props=q['pbrMetallicRoughness']
    im=k.diffuse(i).copy()
    if 'baseColorTexture' in props:
        im[:,:,:3]=np.rint(im[:,:,:3]*np.float32(props.get('baseColorFactor',[1,1,1,1])[:3])**(1/2.2)).clip(0,255)
    # Keep bottle colour visible through the shop glazing at a distance.
    if 'Clear' in q['name'] or q.get('alphaMode')=='BLEND':
        tint=[.70,.865,.93]
        if 'coffee-grinder' in q['name']:tint=[.456,.274,.207]
        if 'pet-2l' in q['name']:tint=[.67,.397,.203]
        elif 'pet-500' in q['name']:tint=[.685,.766,.351]
        elif 'glass-bott' in q['name']:tint=[.583,.302,.129]
        for tag,colour in [('ketchup',(.91,.19,.06)),('mayonnaise',(.995,.912,.712)),('oil-',(.969,.766,.166)),
                           ('sauce',(.351,.14,.09)),('soy-',(.245,.122,.079)),('vinegar',(.919,.733,.393)),('jam-',(.859,.142,.171))]:
            if tag in q['name']:tint=colour
        im[:,:,:3]=(np.array(tint)[None,None,:]*(169+im[:,:,:3].astype('f')*.354)).clip(0,255)
    im[:,:,3]=np.uint8(255*props.get('roughnessFactor',.43))
    return im
def portrait(k,parts,ext):
    # Orthographic, two-sided label projection in the local frame. Looking
    # along -Z in this right-handed glTF space, viewer's right is +X.
    w=N*2
    base=np.zeros((w,w,4),'u1')
    depth=np.full((w,w),-10,'f')
    for v,indices,i,node in parts:
        z=np.full((w,w,3),-100,'f')
        sc=np.column_stack([(v[:,0]/ext[0]+.5)*w-.5,(1-v[:,1]/ext[1])*w-.5,v[:,2],v[:,6:]])
        sc=np.ascontiguousarray(sc,'f')
        assert capture(sc.ctypes.data,len(sc),indices.ctypes.data,len(indices),z.ctypes.data,w,w)
        # Give coincident printed sleeves priority over inside surfaces.
        name=k.glb['materials'][i]['name']
        if 'Label' in name:z[:,:,2]+=.0012
        show=z[:,:,2]>depth
        if not show.any():continue
        img=image(k,i);h,b,_=img.shape
        tex=cv2.remap(img,z[:,:,0]*b-.5,z[:,:,1]*h-.5,cv2.INTER_LINEAR,borderMode=cv2.BORDER_WRAP)
        depth[show]=z[show,2];base[show]=tex[show]
    valid=depth>-10
    assert valid.any()
    _,ix=cv2.distanceTransformWithLabels((~valid).astype('u1'),cv2.DIST_L2,5,labelType=cv2.DIST_LABEL_PIXEL)
    src=np.zeros((int(ix.max())+1,4),'u1');src[ix[valid]]=base[valid]
    base[~valid]=src[ix[~valid]]
    rgb=cv2.resize(base,(N,N),interpolation=cv2.INTER_AREA)
    thumb=rgb[:,:,:3].copy()
    matte=cv2.resize(valid.astype('u1')*255,(N,N))
    thumb[matte<127]=56
    return rgb,thumb

def game_mesh(k,obj,parts,put,fixture=False):
    verts=[];base=0;indices=[]
    for v,ind,i,name in parts:
        attr=k.glb['materials'][i]
        sleeve='Label' in attr['name']
        if name.endswith('_LabelBand') and not sleeve:continue
        if sleeve and ('Bottle' in name or name.endswith(('_LabelBand','_PaperLabel'))):
            v[:,[0,2]]*=1.027
        target=260 if fixture else 96 if sleeve else 144 if name.startswith(('BR_','TR_','GR_')) else 94
        if name.endswith(('Tab','Ring','Rivet','TamperBand','Crown','_Cap')):target=28
        if len(ind)>target*3:
            small=np.empty_like(ind)
            n=reduce(v.ctypes.data,len(v),ind.ctypes.data,len(ind),small.ctypes.data,3*target)
            if n>=6:ind=small[:n]
        take,remap=np.unique(ind,return_inverse=True)
        slot=put(obj,i,k)
        extra=np.broadcast_to(np.float32((1,1,1,255,slot)),(len(take),5))
        verts.append(np.column_stack((v[take],extra)))
        indices.append(remap.ravel()+base);base+=len(take)
    return np.ascontiguousarray(np.concatenate(verts),'<f4'),np.ascontiguousarray(np.concatenate(indices),'<u4')
def browse():
    thumbs=[]
    for obj,(key,names) in enumerate(sets):
        k=Kit(p/(key+'.glb'))
        for name,prefix in zip(names.split(),prefixes(names)):
            if obj==7:
                if name!='BS':continue
                prefix=prefixes(names)
            pieces,ext,org=product(k,prefix)
            v,ind=game_mesh(k,obj,pieces,lambda *args:1,obj>6)
            print(key.split('-')[1],name,len(ind)//3,np.round(ext,4),org.round(4))
            _,s=portrait(k,product(k,prefix)[0],ext)
            a=Image.fromarray(s);a.thumbnail((168,168))
            frame=Image.new('RGB',(184,194),(55,55,55))
            a=a.resize(tuple(max(2,round(166*t/max(ext[:2]))) for t in ext[:2]))
            frame.paste(a,((184-a.width)//2,167-a.height))
            ImageDraw.Draw(frame).text((12,171),name,fill='white')
            thumbs.append(frame)
    img=Image.new('RGB',(184*6,194*((len(thumbs)+5)//6)),(55,55,55))
    for j,frame in enumerate(thumbs):img.paste(frame,(184*(j%6),194*(j//6)))
    img.save(work/'shelves.jpg',quality=95)
if __name__=='__main__' and '--prepare' in sys.argv:prepare()
if __name__=='__main__' and '--preview' in sys.argv:browse()
def artwork(images):
    # New paper tags, customer-facing register, recycling plaques, bakery list.
    font=raw.parent/'NotoSansCJKjp-Bold.otf'
    def put(s):
        tex=np.array(s.resize((N,N),Image.Resampling.LANCZOS))
        tex[:,:,3]=132
        images.append(tex)
    def text(x,y,s,t,color,anchor='mm',limit=0):
        while True:
            m=ImageFont.truetype(str(font),s)
            if not limit or draw.textlength(t,font=m)<=limit or s<=10:break
            s-=2
        draw.text((x,y),t,font=m,anchor=anchor,fill=color)
    ink='#20343f';teal='#007c79';cream='#fffbef';red='#c1301d'
    desc=['クラフトコーラ','ジンジャー','麦茶 2L','緑茶','サイダー','ミルク珈琲','オレンジ','いちごミルク','抹茶','牛乳',
          'トマト','みかん','しょうゆラーメン','ビーフカレー','ボロネーゼ','ライトツナ','いちごジャム','ヨーグルト',
          'トマトケチャップ','マヨネーズ','キャノーラ油','中濃ソース','しょうゆ','穂の香','おむすび','焼おにぎり',
          'あんぱん','クロワッサン','メロンパン','食パン']
    yen=[118,158,178,138,126,128,249,108,129,223,348,158,168,278,216,123,299,138,220,258,380,250,298,238,138,158,145,182,155,282]
    for n,(name,price) in enumerate(zip(desc,yen)):
        if n%12==0:
            a=Image.new('RGBA',(768,768),cream);draw=ImageDraw.Draw(a)
        x,y=n%2*384,n//2%6*128
        col=red if n%7==2 or n in [4,7,24] else ink
        draw.rectangle((x,y,x+383,y+127),fill=cream if col==ink else '#ffdf51')
        draw.rectangle((x,y+2,x+383,y+13),fill=teal if col==ink else red)
        text(x+12,y+53,32,name,ink,'lm',188)
        for j in range(58):
            if (j*j+j*7)%17<9:draw.rectangle((x+14+3*j,y+81,x+15+3*j,y+112),fill=ink)
        text(x+332,y+66,76,str(price),col,'rm',132)
        text(x+354,y+84,35,'円',ink)
        if n%12==11 or n==len(desc)-1:put(a)
    a=Image.new('RGBA',(512,384),'#eaf1eb');draw=ImageDraw.Draw(a)
    draw.rectangle((0,0,512,83),fill=teal)
    text(19,41,45,'なぎさ',cream,'lm');text(485,43,28,'NAGISA  MART',cream,'rm')
    text(256,140,39,'いらっしゃいませ',ink)
    text(256,205,28,'ご利用ありがとうございます',teal)
    draw.line((25,248,480,248),fill='#8d9c96',width=3)
    for j,x in enumerate(['現金','カード','電子マネー']):
        l=12+j*167;draw.rounded_rectangle((l,269,l+153,357),radius=12,fill='#93cfc9')
        text(l+77,310,23,x,ink)
    put(a)
    for j,name in enumerate(['ペットボトル','缶 ・ びん','もえるごみ']):
        c=['#146393','#278060','#a63421'][j]
        a=Image.new('RGBA',(512,368),cream);draw=ImageDraw.Draw(a)
        draw.rectangle((0,0,512,91),fill=c)
        text(256,43,53,name,cream)
        text(256,311,24,['PET   BOTTLES','CANS   /   GLASS','BURNABLE'][j],c)
        if j==0:
            for x in (194,302):
                draw.rounded_rectangle((x-30,169,x+30,268),radius=18,fill=c)
                draw.rectangle((x-12,134,x+12,184),fill=c)
                draw.rectangle((x-24,198,x+24,230),fill=cream)
        if j==1:
            draw.rounded_rectangle((176,159,234,263),radius=9,fill=c)
            draw.rounded_rectangle((272,167,324,263),radius=20,fill=c)
            draw.rectangle((288,124,308,190),fill=c)
        if j==2:
            draw.polygon([(195,268),(170,216),(231,178),(212,137),(301,137),(281,178),(346,226),(310,268)],fill=c)
        put(a)
    a=Image.new('RGBA',(640,384),'#682d1c');draw=ImageDraw.Draw(a)
    draw.rectangle((10,10,629,373),outline='#d69459',width=5)
    text(320,103,80,'店内焼きたて','#f5daac')
    text(320,209,52,'なぎさのパン',cream)
    text(320,304,31,'B A K E R Y    /    0 7 : 0 0',cream)
    put(a)
    assert len(images)==8

def compile():
    images=[]
    artwork(images)
    print('Tags at 0..7')
    slots={}
    def push(obj,i,k):
        if (obj,i) not in slots:
            slots[obj,i]=len(images)
            images.append(cv2.resize(image(k,i),(N,N),interpolation=cv2.INTER_AREA))
        return slots[obj,i]
    items=[];profiles=[]
    for obj,(key,names) in enumerate(sets):
        k=Kit(p/(key+'.glb'))
        for name,prefix in zip(names.split(),prefixes(names)):
            if obj==7:
                if name!='BS':continue
                prefix=prefixes(names)
            parts,ext,org=product(k,prefix)
            if obj<7:
                pic,thumb=portrait(k,parts,ext)
                profiles.append(pic)
            v,ind=game_mesh(k,obj,parts,push,obj>6)
            items.append((ext,v,ind))
    print('Shelf models',len(items),'UV layers',len(images),'templates',len(profiles))
    assert len(items)==34 and len(profiles)==30 and len(images)<=80
    while len(images)<80:images.append(images[0])
    images.extend(profiles)
    np.stack(images).tofile(out/'stock.bin')
    with (work/'stock.src').open('wb') as f:
        f.write(struct.pack('<I',len(items)))
        for ext,v,ind in items:
            assert np.isfinite(v).all() and ind.max()<len(v) and len(ind)%3==0
            f.write(struct.pack('<II3f',len(v),len(ind),*ext))
            v.tofile(f);ind.tofile(f)
if __name__=='__main__' and '--preview' not in sys.argv:compile()

