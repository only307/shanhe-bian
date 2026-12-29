"""Compile the editable source materials and original art into texture arrays."""
from pathlib import Path
import os, sys, math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFont
import cv2
from vista import EXTRA, radiance
src=Path(__file__).resolve().parents[1]
out=src.parent/'交付'/'山河彼岸'/'data'
out.mkdir(exist_ok=True,parents=True)
os.chdir(src/'raw')
cv2.setNumThreads(4)
def save(n,a):
    f=out/(n+'.bin')
    with f.open('wb') as file: file.write(memoryview(np.ascontiguousarray(a,dtype=np.uint8)))
    print(n,f.stat().st_size)
def byte(a):
    return np.uint8(np.clip(a*255+.5,0,255))

def surfaces():
    names=('aerial_grass_rock asphalt_03 bark_brown_01 concrete concrete_pavement '
           'painted_plaster_wall red_brick rock_boulder_dry rock_face_03 rough_wood '
           'sand_01 weathered_planks').split()+EXTRA
    a=np.empty((len(names),1024,1024,4),np.uint8)
    assert len(names)==57
    for k,n in enumerate(names):
        diff='data/'+n+'.jpg' if k>=12 else n+'_diff_1k.jpg'
        nor='data/'+n+'_nor_dx.jpg' if k>=12 else n+'_nor_dx_1k.jpg'
        if n in ('rattan','culm','sudare'):
            diff='data/fieldwork/'+n+'_basecolor.png'
            nor='data/fieldwork/'+n+'_normal.png'
        if n=='izakaya':
            # Antique brushed brass. Preserve the authored packed roughness/occlusion.
            tex=cv2.resize(cv2.imread('data/izakaya.png'),(1024,1024),interpolation=cv2.INTER_AREA)
            orm=cv2.resize(cv2.imread('data/izakaya_orm.png'),(1024,1024),interpolation=cv2.INTER_AREA)
            l=cv2.cvtColor(tex,cv2.COLOR_BGR2GRAY).astype('f')
            a[k,:,:,0]=byte(.5*l/l.mean())
            a[k,:,:,1:4]=orm[:,:,::-1]
            continue
        rgb=cv2.imread(diff)[:,:,::-1].astype('f')/255
        normal=cv2.imread(nor)[:,:,::-1]
        if rgb.shape[:2]!=(1024,1024):
            rgb=cv2.resize(rgb,(1024,1024),interpolation=cv2.INTER_AREA)
        if normal.shape[:2]!=(1024,1024):
            normal=cv2.resize(normal,(1024,1024),interpolation=cv2.INTER_AREA)
        l=rgb@np.array([.29,.6,.11],np.float32)
        a[k,:,:,0]=byte(.5*l/l.mean())
        a[k,:,:,1:3]=normal[:,:,:2]
        a[k,:,:,3]=byte(.5+(rgb[:,:,0]-rgb[:,:,2])*1.3-(rgb[:,:,0]-rgb[:,:,2]).mean()*1.3)
        if n=='Metal013':
            a[k,:,:,3]=cv2.imread('data/Metal013_rough.jpg',cv2.IMREAD_GRAYSCALE)
    save('surface',a)
    # Waterways textures, copyright Kasper Arnklit Frandsen, MIT.
    water=Path('../third_party/Waterways')
    foam=np.asarray(Image.open(water/'foam_noise.png').convert('L'))
    offset=np.asarray(Image.open(water/'flow_offset_noise.png').convert('L'))
    bump=np.asarray(Image.open(water/'water1_normal_bump.png').convert('RGB'))
    save('cascades',np.dstack((foam,offset,bump[:,:,:2])))
def skylight():
    save('sky',radiance())
def turbulence():
    n=512
    rg=np.random.default_rng(72)
    a=np.empty((n,n,4),np.uint8)
    yy,xx=np.mgrid[:n,:n].astype(np.float32)/n
    x,y=xx*0,yy*0
    for i in range(104):
        f=rg.uniform(1.6,10)*2**(i/29)
        u=round(float(f*rg.normal()*.45))
        v=round(float(f*rg.normal()))
        t=(xx*u+yy*v)*math.tau+rg.uniform(0,math.tau)
        m=math.hypot(u,v)
        if m==0:continue
        dh=np.sin(t)/(f**.36*m)
        x+=dh*u
        y+=dh*v
    d=max(x.std(),y.std())*5
    a[:,:,0]=byte(.5+x/d)
    a[:,:,1]=byte(.5+y/d)
    def tiling(h):
        t=rg.uniform(size=(h,h)).astype('f')
        return cv2.resize(np.tile(t,(3,3)),(n*3,n*3),interpolation=cv2.INTER_CUBIC)[n:2*n,n:2*n]
    q=sum((.59**i)*(tiling(4<<i)-.5) for i in range(7))
    a[:,:,2]=byte(.5+q*.66)
    a[:,:,3]=byte(rg.uniform(size=(n,n)))
    save('water',a)

def plants():
    rng=random.Random(318)
    R=rng.uniform
    a=np.empty((9,512,512,4),'uint8')
    for i in range(9):
        im=Image.new('RGBA',(1024,1024),(155,165,115,0))
        d=ImageDraw.Draw(im)
        def paint(x,y,angle,l,w,c):
            dx,dy=math.cos(angle)*l,math.sin(angle)*l
            px,py=-math.sin(angle)*w*.5,math.cos(angle)*w*.5
            d.polygon([(x,y),(x+.4*dx+px,y+.4*dy+py),(x+dx,y+dy),(x+.45*dx-px,y+.45*dy-py)],c)
        def tint(v):
            v=int(max(10,min(244,v)))
            return (v,min(252,v+6),int(v*.91),255)
        def compound(x,y,r,s,angle=-1.57,count=110):
            for _ in range(count):
                ps=R(0,math.tau); q=math.sqrt(rng.random())
                dx=math.cos(ps)*r*q;dy=math.sin(ps)*r*q*.8
                t=angle+R(-1.3,1.3)
                l=R(.1,.37)*r
                paint(x+dx,y+dy,t,l,l*R(.43,.94),tint(s+R(-54,42)-dy*.27))
        if i in (0,2):
            if i==0:
                for k in range(22):
                    t=k*2.4
                    r=math.sqrt(k/22)*335
                    x=512+r*math.cos(t);y=522+r*math.sin(t)
                    compound(x,y,R(102,155),166-(y-500)*.08,t,147)
            else:
                for k in range(132):
                    t=k*2.4
                    r=math.sqrt(k/132)
                    x=512+410*r*math.cos(t)
                    y=490+408*r*math.sin(t)
                    compound(x,y,R(58,106),157-(y-500)*.095+R(-28,28),t,71)
        elif i==1:
            # Evergreen sprays have a single tip and small notches between whorls.
            d.line((506,1003,512,51),'#553f2a',15)
            d.line((512,88,508,13),tint(95),5)
            for j in range(24,-1,-1):
                y=51+j*32
                for side in (-1,1):
                    for b in range(5):
                        end=side*R(.59,1.21)*(j*13.2+12)
                        dy=abs(end)*R(.223,.496)+R(-19,12)
                        d.line((512,y,512+end,y+dy),tint(97),5)
                        for k in range(51):
                            t=R(0,1)
                            x=512+t*end;h=y+t*dy-min(32,4+j*3)*math.sin(t*math.pi)
                            angle=(-1.57+side*R(.37,3))
                            l=R(9,32)*(1.61-t)*min(.64+j*.14,1)
                            paint(x,h,angle,l,min(l*.48,11),tint(152+R(-53,53)-b*7+63*t))
        elif i in (3,4,5):
            for k in range([0,0,0,126,44,63][i]):
                x=R(160,860);h=R(186,908)*(1-.31*abs(x-512)/360);f=R(-178,178)
                if x>720:f=min(f,111)
                if x<300:f=max(f,-111)
                width=R(4,17)
                p=[(x+f*(t/12)**1.7,1018-h*t/12) for t in range(13)]
                for j in range(12):
                    d.line((p[j],p[j+1]),tint(68+127*j/12+R(-18,19)),width=max(2,int(width*(12-j)/11)))
                ex,ey=p[-1]
                if i==4:
                    for j in range(6):
                        xx,yy=p[rng.randint(2,9)]
                        paint(xx,yy,-1.57+R(-.85,.85),R(125,274),R(10,26),tint(R(127,212)))
                    for j in range(42):
                        paint(ex+R(-8,8),ey+R(-19,109),R(-2.2,-.83),R(17,56),12,tint(R(140,241)))
                if i==5:
                    l=R(12,43)
                    for j in range(6):
                        paint(ex,ey,j*math.tau/6,l,l*.63,(252,152,192,255) if k%4 else (253,228,162,255))
                    d.ellipse((ex-l*.25,ey-l*.25,ex+l*.25,ey+l*.25),(254,202,66,255))
        elif i>=6:
            # Irregular crown profile with two forks, nested light and dark leaf
            # sprays. Every tip is allowed enough space to terminate inside the card.
            rng.seed(7107+i)
            stem=(76,61,47,255)
            off=R(-74,74)
            trunk=[(512,1024),(513,891),(508+off*.38,711),(512+off*.71,510),(512+off,245),(498+off,119)]
            for j in range(len(trunk)-1):d.line(trunk[j:j+2],stem,max(5,32-j*6))
            tips=[]
            N=[21,19,15][i-6]
            base=[789,812,836][i-6]
            for j in range(N):
                t=j/(N-1)
                side=1 if j%2 else -1
                y=base-t*535+R(-14,12)
                x=512+(877-y)*off/682
                fan=math.sin(math.pi*(.15+.805*t))**.67
                if i==6:fan*=1.07
                if i==7:fan*=.97
                if i==8:fan=.96-.78*t
                ex=max(143,min(877,x+side*(60+fan*288)*R(.47,1.09)))
                ey=y-(R(96,187) if i!=8 else R(26,92))
                mid=(x+(ex-x)*R(.27,.49),y+(ey-y)*R(.18,.51))
                d.line([(x,y),mid],stem,int(16-t*8));d.line([mid,(ex,ey)],stem,6)
                for b in range(5 if i!=8 else 6):
                    a0=R(.23,1.03)
                    bx=mid[0]+(ex-mid[0])*a0
                    by=mid[1]+(ey-mid[1])*a0
                    tx=max(113,min(911,bx+R(-76,79)))
                    ty=max(94+abs(500-tx)*(.27 if i!=8 else .58)+R(-12,14),by-R(25,103 if i!=8 else 68))
                    size=R(53,94) if i!=8 else R(41,69)
                    size=min(size,ty*.616,tx*.54,(1024-tx)*.54)
                    d.line([(bx,by),(tx,ty)],stem,4)
                    tips.append((tx,ty,size,R(96,158)))
            for j in range(6):
                tx=503+off+R(-84,84)
                ty=R(87,161)+abs(tx-503-off)*.28
                tips.append((tx,ty,min(ty*.593,R(54,87)),R(112,167)))
            for x,y,r,c in tips[::-1]:
                for k in range(4):
                    dx=R(-.47,.47)*r
                    dy=R(-.51,.41)*r
                    light=c+(514-y)*.064-35*dy/r+14*dx/r
                    compound(x+dx,y+dy,r*R(.41,.815),light,R(-2.58,-.53),104)
        a[i]=np.asarray(im.resize((512,512),Image.Resampling.LANCZOS))
        mask=a[i,:,:,3]<15
        a[i,:,:,:3][mask]=[144,154,133]
    save('plant',a)

def lettering():
    rng=random.Random(48)
    W,H=768,384
    allart=Image.new('RGB',(W*4,H*12),'#e6ddc9')
    fonts={}
    def font(s,cn=False):
        key=s,cn
        if key not in fonts: fonts[key]=ImageFont.truetype('NotoSansCJKsc-Medium.otf' if cn else 'NotoSansCJKjp-Bold.otf',s)
        return fonts[key]
    def label(t,x,y,s,fill,cn=False,ma=716):
        while s>8 and d.textlength(t,font=font(s,cn))>ma:s-=2
        d.text((x,y),t,font=font(s,cn),anchor='mm',fill=fill)
    teal='#076d71'; red='#d04b37'; ochre='#f5ac45'; ink='#203641'; milk='#fff6dd'
    def border(f,w=6,pad=17):d.rectangle((pad,pad,W-pad,H-pad),outline=f,width=w)
    def wave(x,y,r,co):
        for k in range(3): d.arc((x-r,y-r+k*22,x+r,y+r+k*22),215,325,co,width=12)
        d.ellipse((x-20,y-87,x+20,y-47),fill=ochre)
    for i in range(48):
        im=Image.new('RGB',(W,H),milk); d=ImageDraw.Draw(im)
        if i==0:
            d.rectangle((0,0,W,H),'#eefbfa')
            for y,c,h in [(0,teal,37),(41,ochre,13),(330,ochre,13),(347,teal,37)]:
                d.rectangle((0,y,W,y+h),c)
            wave(136,253,114,teal)
            label('なぎさ',466,151,116,teal)
            label('N A G I S A     M A R T',467,267,39,ink)
        elif i==1:
            d.rectangle((0,0,W,H),teal);border('#e4fdf0')
            label('24 h',260,169,169,'white')
            label('OPEN',579,200,73,'#ffd88d')
            label('いつでも、そばに。',385,305,35,'white')
        elif i==2:
            d.rectangle((0,0,W,H),'#154d5b');border(milk,6,11)
            label('夕凪橋',316,133,117,milk)
            label('Y U N A G I    B R I D G E',316,282,35,milk)
            d.polygon(((631,93),(713,196),(658,196),(658,281),(604,281),(604,196),(549,196)),milk)
        elif i==3:
            d.rectangle((0,0,W,H),'#183c67');border('#d0deef')
            label('彼岸川',380,140,125,'white');label('H I G A N    R I V E R',380,287,42,'white')
        elif i in (4,5):
            cc,cc2,big,tag=(('#c54732','#f0a535','夏  祭','川辺花火大会     8月 17日') if i==4 else ('#135272','#218d98','夕凪珈琲','自家焙煎   /   アイスコーヒー'))
            d.rectangle((0,0,W,H),cc);d.ellipse((0,30,300,316),cc2)
            for j in range(28):
                a=j*.224
                d.line((148+40*math.cos(a),169+40*math.sin(a),148+120*math.cos(a),169+120*math.sin(a)),milk,width=5)
            label(big,515,160,104,milk,ma=415)
            d.rectangle((12,282,W-12,H-12),milk)
            label(tag,384,321,46,ink)
        elif i in (6,7):
            d.rectangle((0,0,W,H),'#f4f0df' if i==6 else '#f0b737');border(ink)
            label('相模   5 0 3' if i==6 else '湘南   5 8 0',384,85,73,'#244233')
            label('ほ  23 - 64' if i==6 else 'ふ  19 - 08',384,243,145,'#244233')
            for x in (72,696):d.ellipse((x-16,63,x+16,95),'#a0a4a6')
        elif i in (8,9,10,11):
            bg,fg,t,tag=[('#933329','#fff3d7','小 夜','食 堂   ・   お で ん'),('#e8dfc9','#344442','藤 田 荘','F U J I T A     A P T.'),('#233e67','white','青葉二丁目','A O B A     2 – C H O M E'),('#ffeac7','#8a4c2c','ひなた','ベーカリー')][i-8]
            d.rectangle((0,0,W,H),bg);border(fg,4)
            label(t,384,134,124,fg);label(tag,384,281,46,fg)
        elif i==12:
            # Six by two labels, each with its own separate price strip.
            for k,(co,title,flavour) in enumerate([
                ('#305c39','緑茶','SENCHA'),('#a36b2c','麦茶','MUGI'),('#3c2820','珈琲','DEEP'),('#ca4323','橙','ORANGE'),
                ('#185176','渚水','PURE'),('#31919f','涼','SODA'),('#622d22','カフェ','AU LAIT'),('#e19d23','蜜柑','MIKAN'),
                ('#dc7270','桃','MOMO'),('#203139','黒','BLACK'),('#24549d','ラムネ','RAMUNE'),('#b8304a','梅','UME')]):
                x=k%6*128;y=k//6*192
                d.rectangle((x,y,x+127,y+142),co)
                d.arc((x+5,y+12,x+120,y+92),190,339,milk,3)
                d.line((x+13,y+120,x+115,y+120),ochre,3)
                label(title,x+64,y+59,49,milk,ma=108)
                label(flavour,x+64,y+98,18,'white',ma=108)
                label('¥'+str([160,150,120,140,120,160,130,180,160,120,160,150][k]),x+64,y+165,33,ink)
        elif i==13:
            d.rectangle((0,0,W,H),'#025572')
            for x in range(-40,840,65):d.line((x,0,x+250,384),'#11758d',24)
            label('渚  水',384,132,117,'white');label('N A G I S A     S O D A',384,276,47,milk)
        elif i in (14,15):
            d.rectangle((0,0,W,H),'#aa4938' if i==14 else '#243434');border('#c68f51',5)
            label('山 河 彼 岸' if i==14 else '夕 凪 橋',384,156,102,'#fbd38d',i==14)
            label('R I V E R S     B E Y O N D' if i==14 else '黄 昏 の 渡 し',384,285,36,'#e1ab72')
        elif 16<=i<24:
            a,b=[('江南水乡','JIANGNAN'),('桂林山水','GUILIN'),('张家界','ZHANGJIAJIE'),('西藏雪山','XIZANG'),('新疆草原','XINJIANG'),('敦煌大漠','DUNHUANG'),('长城秋色','GREAT WALL'),('上海江湾','SHANGHAI')][i-16]
            d.rectangle((0,0,W,H),'#22313b')
            border('#c8a476',6,14);border('#8c724d',2,25)
            label(a,384,150,109,'#fbe0ac',True);label(' '.join(b),384,285,42,'#dca65f')
        elif i==24:
            for j in range(30):
                y=j*13; d.rectangle((0,y,W,y+12),'#abadb0');d.line((0,y+10,W,y+10),'#666b75',3)
                d.line((0,y+1,W,y+1),'#cacdd3',1)
            for x in (20,740):d.rectangle((x,0,x+9,384),'#565966')
        elif i==25:
            d.rectangle((0,0,W,H),'#292924')
            for j in range(4):
                y=j*96
                for k in range(19):
                    x=k*40+5
                    c=rng.choice([red,ochre,teal,'#dd9d49','#4286ac','#909c68','#b0623d','#e8c6aa','#e9b8bf'])
                    h=rng.randint(46,80)
                    d.rectangle((x,y+87-h,x+37,y+87),c)
                    d.ellipse((x+4,y+101-h,x+33,y+122-h),'#f9e5be')
                    d.rectangle((x+8,y+130-h,x+30,y+132-h),'#fff3df')
                d.rectangle((0,y+85,W,y+93),'#e4e4d1')
                for x in range(0,W,74):d.rectangle((x+6,y+86,x+35,y+93),'#fbab3c')
        elif i==26:
            for x in range(14,760,17):
                l=rng.randrange(60,200)
                d.rectangle((x,0,x+16,H),(l,int(l*.83),int(l*.6)))
                d.line((x,0,x,H),'#593a34',4)
            d.rectangle((326,0,434,H),'#624443')
        elif i==27:
            d.rectangle((0,0,W,H),'#fdf4df');border('#437782')
            label('徐 行',384,145,130,red);label('歩行者優先',384,297,48,ink)
        elif i in (28,29,30):
            d.rectangle((0,0,W,H),'#a94626' if i==29 else '#16384c');border(ochre)
            label(['南   浦','望 月 阁','←   河川敷'][i-28],384,180,119,'#fae5b5',i!=30)
        elif i==31:
            d.rectangle((0,0,W,H),'#fdf1d6')
            d.rectangle((0,0,W,81),'#902f23')
            label('小夜の お品書き',384,37,51,milk)
            border('#b7673d',3,9)
            for j,(food,price) in enumerate([('本日の定食','八八〇円'),('焼き魚','六五〇円'),('牛すじ','三二〇円'),('大　根','一四〇円'),('たまご','一五〇円'),('こんにゃく','一二〇円')]):
                x=700-126*j
                d.line((x+59,91,x+59,363),'#debb91',2)
                for k,t in enumerate(food):label(t,x,111+32*k,31,ink)
                for k,t in enumerate(price):label(t,x,275+24*k,24,red)
        elif i in (32,33,34,35):
            if i==32:
                d.rectangle((0,0,W,H),'#592f2c')
                d.ellipse((34,282,384,358),'#c08651')
                d.ellipse((240,79,379,274),'#fff0ce')
                d.ellipse((266,103,351,240),'#592f2c')
                d.rounded_rectangle((77,96,298,315),56,'#f9f1db')
                d.ellipse((77,61,298,158),'#baa186')
                d.ellipse((87,75,289,154),'#321d1b')
                for k in range(3):d.arc((115+k*31,1,172+k*30,73),66,261,'#b3977d',6)
                label('焙煎珈琲',553,115,78,milk,ma=337)
                label('一杯  150円',555,246,52,'#fed594')
                label('S U N S E T   B L E N D',559,322,20,milk)
            if i==33:
                d.rectangle((0,0,W,H),'#1a7986')
                d.rectangle((0,313,W,H),'#30525c')
                label('冷たい',225,108,82,milk)
                label('ラムネ',229,222,93,milk)
                label('なぎさ堂   期間限定',240,343,32,'#ebf9c8')
                for j in range(32):
                    x=rng.randint(393,749);y=rng.randint(8,357);a=rng.randint(3,24)
                    d.ellipse((x-a,y-a,x+a,y+a),outline='#5dbdc8',width=3)
                for x,y,c in [(476,87,'#aacd59'),(657,101,'#f8bc55'),(566,25,'#50cbdf')]:
                    d.rounded_rectangle((x-48,y+63,x+50,y+247),25,'#a7e5e8')
                    d.rounded_rectangle((x-22,y+7,x+23,y+88),12,'#bdebeb')
                    d.rectangle((x-29,y,x+29,y+21),'#236285')
                    d.rectangle((x-49,y+114,x+51,y+206),c)
                    d.rectangle((x-39,y+83,x-30,y+226),'#dbf8f9')
                    label('涼',x+6,y+148,43,'#16485d')
            if i==34:
                d.rectangle((0,0,W,H),'#f4e6bb')
                d.rectangle((0,272,W,H),'#963529')
                d.ellipse((26,36,355,361),'#596c5b')
                for x,y in [(160,61),(211,116),(66,158)]:
                    d.rounded_rectangle((x,y+51,x+129,y+127),26,'#ffeedd')
                    d.polygon([(x+1,y+74),(x+54,y),(x+79,y),(x+128,y+74)],'#ffeedd')
                    d.rectangle((x+32,y+68,x+96,y+127),'#273638')
                    for k in range(23):
                        t=rng.randrange(-34,35)
                        d.ellipse((x+65+t,y+abs(t)+24,x+69+t,y+abs(t)+30),'#997362')
                label('おむすび',553,101,83,'#6e3925',ma=364)
                label('国 産 米  使 用',551,215,35,ink)
                label('梅 ・ 鮭 ・ こんぶ',555,322,38,milk)
            if i==35:
                d.rectangle((0,0,W,H),'#192946')
                for k in range(67):
                    x=rng.randrange(W);y=rng.randrange(270)
                    d.ellipse((x,y,x+2,y+2),'#fce4aa')
                for x,y,r,c in [(121,141,99,'#edf9fb'),(602,186,122,'#efb564'),(723,48,59,'#f18e67'),(39,277,43,'#eb7266')]:
                    for j in range(21):
                        a=j*math.tau/21
                        d.line((x+22*math.sin(a),y+22*math.cos(a),x+r*math.sin(a),y+r*math.cos(a)),c,4)
                label('花火の夕べ',346,135,53,'#fff0bb')
                label('夕 凪 橋',351,224,38,'#bed8e8')
                d.rectangle((0,305,W,H),'#dc5f37')
                label('八月十七日    午後七時より',384,337,40,milk)
        elif i==36:
            d.rectangle((0,0,W,H),'#fcfaf5');border(teal,11,6)
            d.rectangle((20,23,749,192),teal)
            label('自 動 ド ア',382,98,91,'white')
            label('ゆっくり お進みください',384,248,42,ink)
            for x in (91,300,511):
                d.line((x,320,x+138,320),teal,11)
                d.polygon([(x+138,294),(x+174,320),(x+138,346)],teal)
        elif i==37:
            d.rectangle((0,0,W,H),'#233a49');border('#dbc398',6)
            for x in [124,382,640]:
                d.ellipse((x-89,24,x+89,203),'#eee5d0')
                for j in range(3):
                    a=x-44+42*j
                    d.ellipse((a-15,66,a+15,154),'#bc6c3b')
                    d.arc((a-12,72,a+18,150),64,232,'#eeb563',5)
            label('焼きたて    毎朝八時',384,279,52,milk)
        elif i==38:
            d.rectangle((0,0,W,H),'#273353')
            for j in range(9):
                x=rng.randint(24,724)
                d.line((x,0,x,370),'#36456a',8)
            label('お で ん',384,181,149,'#fae5bd')
        elif i in (39,40):
            # A backlit room, with shadowed fittings and folds in the curtains.
            for y in range(H):
                k=min(1,abs(y-161)/300.)
                d.line((0,y,W,y),(int(253-59*k),int(213-72*k),int(151-35*k)))
            d.rectangle((0,0,W,36),'#785135')
            d.rectangle((0,306,W,H),'#9d6135')
            if i==39:
                d.rectangle((0,243,434,329),'#865235')
                d.rectangle((201,203,374,290),'#55362c')
                d.rectangle((216,213,360,271),'#6d4430')
                for x in range(46,130,15):d.rectangle((x,rng.randrange(168,206),x+11,244),'#85412b')
                d.rectangle((582,242,674,H),'#694835')
                for j in range(24):
                    x=rng.randrange(485,743);y=rng.randrange(126,248)
                    d.line((626,246,x,y),'#785738',5)
                    d.ellipse((x-22,y-14,x+21,y+16),'#775233')
            else:
                for x in range(22,760,97):d.rectangle((x,16,x+6,H),'#96613e')
                for y in range(16,H,64):d.rectangle((18,y,W,y+4),'#976c4b')
            d.line((458,0,458,78),'#5d4634',5)
            d.ellipse((404,73,511,114),'#fff6c8')
            d.polygon([(413,53),(497,53),(535,98),(377,98)],'#7a4a2d')
            for edge in [0,767]:
                for k in range(94):
                    x=edge+k*(1 if edge==0 else -1)
                    c=int(74+41*math.sin(k*.178)+23*math.cos(k*.047))
                    d.line((x,0,x,H),(c,int(.72*c),int(.51*c)))
        elif i==41:
            d.rectangle((0,0,W,H),'#644232')
            label('コ ロ ッ ケ',388,116,98,'#ffdf8b')
            label('揚げたての おいしさ',384,261,52,milk)
            border('#f4ab56',11)
        elif i in (42,43,44):
            d.rectangle((0,0,W,H),'#e9ebe2' if i!=43 else '#f7c551')
            label(['湘南   3 0 1','相模   5 8 3','湘南   5 0 7'][i-42],384,85,73,'#244233')
            label(['ぬ   75 - 02','の   38 - 46','は   12 - 85'][i-42],384,243,145,'#244233')
            for x in (72,696):d.ellipse((x-16,63,x+16,95),'#888d8d')
        elif i in (45,46):
            d.rectangle((0,0,W,H),'#333234')
            for j in range(4):
                y=j*96
                for k in range(13):
                    x=6+k*58
                    c=rng.choice([teal,'#589061','#5997c6','#ccbb88','#c26036','#e7e2cc'] if i==45 else ['#982c1c','#c76328','#be9029','#4c3422','#6d4d39','#e8d59e'])
                    top=y+rng.randint(14,34)
                    if i==45:
                        d.rounded_rectangle((x+3,top,x+47,y+85),7,c)
                        d.rectangle((x+16,top-8,x+33,top+2),'#c3d6d1')
                    else:d.rectangle((x+2,top,x+52,y+85),c)
                    d.rectangle((x+5,top,x+9,y+85),'#bba895')
                    d.ellipse((x+12,y+39,x+39,y+58),'#fada9c')
                    d.line((x+12,y+65,x+38,y+65),ink,4)
                    d.line((x+17,y+72,x+36,y+72),'#fff5df',2)
                d.rectangle((0,y+83,W,y+95),'#cdbfaa')
                for x in range(0,W,97):d.rectangle((x+12,y+83,x+43,y+94),'#ffca54')
        elif i==47:
            d.rectangle((0,0,W,H),'#3b4a51')
            label('つめた〜い',170,76,43,milk,ma=288)
            label('あったか〜い',586,76,43,milk,ma=288)
            d.rectangle((25,126,357,312),'#005a9c')
            d.rectangle((414,126,738,312),'#bc402e')
            label('COLD',194,210,85,milk)
            label('HOT',580,210,85,milk)
        allart.paste(im,((i%4)*W,(i//4)*H))
    save('signs',np.asarray(allart.convert('RGBA')))
def icon():
    # Rounded enamel tile. The wave and sun repeat the inlaid crest at the overlook.
    size=1024
    im=Image.new('RGBA',(size,size),(0,0,0,0)); d=ImageDraw.Draw(im)
    def grad(c,u,t):
        return tuple(round(a*(1-t)+b*t) for a,b in zip(c,u))
    for y in range(size):
        t=(y/size)**1.25
        c=grad((27,43,86),(179,108,126),t*1.74) if t<.574 else grad((179,108,126),(249,184,110),(t-.574)/.426)
        d.line((0,y,1024,y),c)
    d.ellipse((516,191,749,424),'#ffe0a1')
    d.polygon([(0,408),(111,456),(224,360),(296,402),(416,246),(627,492),(800,355),(1024,477),(1024,1024),(0,1024)],'#545078')
    d.polygon([(0,462),(148,397),(219,439),(307,389),(410,313),(612,517),(707,457),(738,483),(922,371),(1024,451),(1024,1024),(0,1024)],'#303855')
    d.polygon([(0,539),(129,484),(183,500),(339,434),(499,533),(642,582),(756,504),(827,531),(946,493),(1024,514),(1024,1024),(0,1024)],'#142236')
    d.polygon([(616,589),(725,595),(577,649),(431,662),(591,690),(759,717),(769,759),(603,815),(416,841),(301,909),(283,1024),(90,1024),(131,893),(271,795),(543,760),(639,735),(490,704),(296,684),(271,650),(377,625),(519,620)],'#ffca82')
    d.line([(233,367),(296,410),(416,249),(537,400)],'#fec395',22,joint='curve')
    d.line([(609,513),(731,447),(782,469),(905,378)],'#f4aa83',15,joint='curve')
    d.rounded_rectangle((41,41,982,982),205,outline='#d1a479',width=14)
    mask=Image.new('L',(size,size),0)
    ImageDraw.Draw(mask).rounded_rectangle((18,18,1005,1005),220,fill=255)
    im.putalpha(mask)
    im.save('observatory.ico',format='ICO',sizes=[(v,v) for v in (16,24,32,48,64,96,128,256)])

if __name__=='__main__':
    for func in [surfaces,skylight,lettering,turbulence,plants,icon]:
        if len(sys.argv)==1 or func.__name__ in sys.argv: func()
