"""Lay out two unaltered sets of screenshots for a local, offline comparison.
Inputs are snapshots produced by game.cpp shots() in separate working copies.
"""
from pathlib import Path
from PIL import Image
import csv,hashlib,json,shutil,sys
root=Path(__file__).resolve().parents[2]
work=root/'制作记录'
base=root/'交付'/'验收'
photos=base/'同机位实拍'
logs=base/'实测数据'
bin0=work/'原版校拍'/'交付'/'山河彼岸'/'山河彼岸.exe'
bin1=root/'交付'/'山河彼岸'/'山河彼岸.exe'
tools=Path(__file__).resolve().parent
places='江南水乡 桂林山水 张家界 西藏雪山 新疆草原 敦煌大漠 长城秋色 上海都市'.split()
labels=['河岸小镇 便利店窗前 水上夕阳 木桥入口 半山回望 桥上云霞 最后几步 登顶一刻'.split(),
        places,'都市与河巷 水乡与漓江 漓江与峰林 峰林与雪山 雪山与草原 草原与大漠 大漠与长城 长城与都市'.split(),
        '廊桥与河巷 石壁与江帆 天生桥 日照金山 牧野毡房 月牙泉 秋山烽火 陆家嘴'.split()]
chapters=['登桥','八景','交界','望远']
def digest(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def publish():
    logs.mkdir(parents=True,exist_ok=True)
    cases=(tools/'pair-views.txt').read_text('utf-8').strip().splitlines()
    assert len(cases)==32
    rows=[];entries=[]
    source_dirs=[work/'原版校拍'/'制作记录'/'并排校拍',work/'并排校拍']
    exes=[digest(p) if p.is_file() else '' for p in [bin0,bin1]]
    for i,line in enumerate(cases):
        group,item=divmod(i,8)
        key,x,z,yaw,pitch,fov,t=line.split()
        label=labels[group][item]
        entries.append(dict(id=key,name=label,yaw=float(yaw),pitch=float(pitch),fov=float(fov)))
        row=[key,chapters[group],label,x,z,yaw,pitch,fov,t,21]
        for j,edition in enumerate(['原版','优化版']):
            src=source_dirs[j]/(key+'.png')
            dst=photos/edition/src.name
            dst.parent.mkdir(parents=True,exist_ok=True)
            if src.exists() and (not dst.exists() or digest(src)!=digest(dst)):
                shutil.copyfile(src,dst)
            with Image.open(dst) as photo:
                assert photo.size==(1920,1080) and photo.format=='PNG'
                photo.verify()
            row+=[digest(dst)]
        assert row[-1]!=row[-2]
        rows.append(row)
    if exes[0] and exes[1]:
        with open(logs/'两版机位.csv','w',encoding='utf-8-sig',newline='') as f:
            w=csv.writer(f)
            w.writerow('机位 章节 名称 X Z 水平方向 仰角 垂直视角 起始秒 帧数 原版图SHA256 优化图SHA256 原程序SHA256 新程序SHA256'.split())
            for r in rows:w.writerow(r+exes)
    text=(tools/'comparison.html').read_text('utf-8')
    (base/'原版与优化版.html').write_text(text.replace('%%VIEWS%%',json.dumps(entries,ensure_ascii=False)),
                                   encoding='utf-8')
    print(len(rows),'pairs, full-resolution PNG')
if __name__=='__main__':publish()
