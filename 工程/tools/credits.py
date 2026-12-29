"""Write the human-readable origin ledger and full notices offline."""
from pathlib import Path
import shutil,json,zipfile
src=Path(__file__).resolve().parents[1]
raw=src/'raw'
d=raw/'data'
rel=src.parent/'交付'
install=rel/'山河彼岸'
out=install/'许可'
ext=src/'third_party'
def read(k):return json.loads((d/k).read_bytes())
def link(title,url):return '['+title.replace('|','·')+']('+url+')'
def table(rows):return '\n'.join('| '+' | '.join(row)+' |' for row in rows)
def header(a):return [a,['---']*len(a)]
def show(q):return '、'.join(q)
def text(f,s):f.write_text(s.strip()+'\n',encoding='utf-8-sig',newline='\n')
def lines(rs):return '\n'.join(rs)
def unique(rs):return sorted(set(rs),key=str.casefold)
def gather():
    out.mkdir(parents=True,exist_ok=True)
    files={}
    for root in ext.iterdir():
        if not root.is_dir():continue
        old=sorted([p for p in root.glob('*') if p.is_file() and p.name.startswith(('LICENSE','COPYING'))])
        if not old:raise RuntimeError(root.name+' missing license')
        for p in old:
            dst=out/(root.name+'_'+p.name)
            if not p.suffix:dst=dst.with_suffix('.txt')
            shutil.copyfile(p,dst)
            files.setdefault(root.name,[]).append(dst.name)
        for notice in root.glob("SOURCE.md"):
            shutil.copyfile(notice,out/(root.name+"_SOURCE.md"))
    for source,name in [('waitan/NOTICE.txt','Polyfork_CC-BY-4.0.txt'),('huangpu/NOTICE.txt','CMAB_CC-BY-4.0.txt'),
                        ('flock/NOTICE.txt','ICAERUS_CC-BY-4.0.txt'),('alp/NOTICE.txt','swisstopo.txt'),('rooms/office.txt','LivePBR.txt'),('recordings/sources.json','AustralWaves.json')]:
        shutil.copyfile(d/source,out/name)
    with zipfile.ZipFile(d/'rooms/night_1k.zip') as archive:
        (out/'LivePBR_LICENSE-CC0.txt').write_bytes(archive.read('LICENSE-CC0.txt'))
    shutil.copyfile(raw/'OFL.txt',out/'Noto_OFL.txt')
    shutil.copyfile(raw/'OFL.txt',rel/'字体许可_OFL.txt')
    return files
def third(files):
    rows=header(['项目与固定版本','许可','使用位置与改动','随附全文'])
    for module,repository,version,license,use in [
        ('martini','mapbox/martini','','ISC','离线生成自适应地形网格，原版 JS'),
        ('meshoptimizer','zeux/meshoptimizer','','MIT','离线简化场景模型，构建反射用索引和细节层级，选用 v0.25 的部分 C++ 文件'),
        ('tinybvh','jbikker/tinybvh','','MIT','离线构建光追加速结构，采样天空光、遮蔽和间接光'),
        ('gujian-yingzao','s87343472/gujian-yingzao','','MIT','采用 Sagasu 的木构生成器。提取三开间柱列与铺作，重新排列为游戏月泉阁的八边形外廊。另制弧面屋脊、木栏、门窗与照明'),
        ('TreeForge','Kapilthakur1520/treeforge','61d3d49676423265ec8df3c8492ef42c01d0a22c','MIT','保留递归生成器和柳树预设。工程另写参数、采样与栽种程序'),
        ('morphing_birds','LydiaFrance/morphing_birds','21748ed5fe25a490dea5fca603f6e236d0a79d08','MIT','参考 Lydia France 项目的鸽子飞行样本，分析 20 个拍翼周期的关节相位。江鸥模型、动作与速度另制，不内置原始记录'),
        ('Waterways','Arnklit/Waterways','cd2e2193fe2c7792efb4c35118ade3ad868538b4','MIT','三张原始贴图供溪流流向、泡沫、法线采样，另写着色器'),
        ('CloudNoiseGen','Fewes/CloudNoiseGen','','MIT','保留原库及其噪声依赖许可，将周期噪声计算用于三维雾场'),
        ('tony-mc-mapface','h3r2tic/tony-mc-mapface','','MIT','采用 MIT 许可。使用色调映射查找表和采样方法，与原有映射混合'),
        ('FidelityFX-CAS','GPUOpen-Effects/FidelityFX-CAS','','MIT','采用 AMD 的 CAS 头文件，在时域抗锯齿后恢复细节'),
        ('pannellum','mpetroff/pannellum','2.5.7','MIT','仅用于离线观景页，内嵌 Matthew Petroff 的 libpannellum.js 及许可')
    ]:
        if not version:version=(ext/module/'commit.txt').read_text().strip()
        rows.append([link(module+' · '+version[:9],'https://github.com/'+repository+'/tree/'+version),license,use,'、'.join(files[module])])
    return table(rows)
def ph():
    items=read('polyhaven.json')
    rows=header(['用途','资产页','Poly Haven 列出的创作者'])
    used=set()
    def add(kind,items2):
        for k in sorted(items2,key=str.casefold):
            a=items[k]
            rows.append([kind,link(a['name'],a['url']),show(a['authors'])])
            used.add(k)
    add('天空', ['the_sky_is_on_fire','grasslands_sunset'])
    add('原版天空源文件，保留供对照',['belfast_sunset_puresky'])
    add('窗内空间',[x.stem for x in (d/'rooms').glob('*.hdr')])
    add('原工程表面',[x.name.split('_diff_')[0] for x in raw.glob('*_diff_1k.jpg')])
    add('新增表面',[x.stem.removesuffix('_nor_dx') for x in d.glob('*_nor_dx.jpg') if x.stem!='Metal013_nor_dx'])
    for folder,kind in [('fieldwork','草木、河岸及生活用品'),('forest','树木与灌丛'),('scarps','岩壁几何与表面')]:
        add(kind,[k.name for k in (d/folder).glob('*') if k.is_dir()])
    assert set(items)==used
    return table(rows)
def town():
    rows=header(['用途','模型或材质页'])
    def block(source,name):
        for f in sorted(source.glob('*.glb')):
            if f.stem.startswith(('town-','nature-','food-','restaurant-')):
                rows.append([name,link(f.stem,'https://3d.freegameui.net/en/models/'+f.stem)])
    block(d,'主街车辆、树木与竹丛')
    block(d/'fieldwork','街头陈设、车辆与芦苇')
    block(d/'blocks','建筑和街坊道具，提取局部重新封装')
    block(d/'pantry','便利店货品、面包架、冷柜与咖啡设备，提取局部重新封装')
    mats=['https://3d.freegameui.net/en/materials/'+read('izakaya.json')['asset_id']]
    mats.extend(q['source'] for q in read('fieldwork/fishing.json'))
    for url in unique(mats):
        rows.append(['铜件、渔具及编织表面',link(url.rsplit('/',1)[-1],url)])
    return table(rows)
def mint():
    names=[p.stem for p in (d/'harbour').glob('*.glb')]+['fisherman-with-fishing-net']
    return lines('- '+link(k,'https://mint.gg/free-3d-models/'+k) for k in unique(names))
def recordings():
    bank=read('recordings/sources.json')
    rows=header(['实录片段','取用起点与时长','工程文件'])
    for a in bank['recordings']:
        page=link(a['title'],a['source'])
        if 'author' in a:page+=' · '+link(a['author'],a['original_page'])
        rows.append([page,'%g 秒起，%g 秒'%(a['start_s'],a['length_s']),a['file']])
    return table(rows)
def shanghai():
    rows=header(['Polyfork 免费版资产','原件'])
    for a in read('waitan/sources.json'):
        rows.append([link(a['name'],a['url']),a['glb']])
    return table(rows)
def geodata():
    labels={'himalaya':'喜马拉雅山','xingping':'桂林兴坪','tianshan':'天山','mingsha':'敦煌鸣沙山',
            'yandu':'燕山','wuling':'武陵源','tianmu':'天目山'}
    elevation=read('relief.json')
    optical=read('optical.json')
    fields=header(['范围','高程图幅','光学影像编号'])
    for k,v in labels.items():
        fields.append([v,show(link(t,'https://s3.amazonaws.com/elevation-tiles-prod/skadi/'+t[:3]+'/'+t+'.hgt.gz') for t in elevation[k]['tiles']),show(link(n,a['url']) for n,a in optical[k].items())])
    fields.append(['龙井一带的茶山',link('N30E120',read('longjing.json')['source']),'—'])
    fields.append(['甘肃玉门冲积扇','—',read('wash.json')['item']])
    fields.append(['然乌湖岸线与后山林带',link('N29E096',read('ranwu-hills.json')['source']),read('ranwu.json')['scene']])
    fields.append(['慕田峪附近的沟壑与秋色','燕山 N40E116',show(link(a['channel'],a['source']) for a in read('autumn.json')['channels'])])
    fields.append(['鸣沙山多光向坡面','—',show(link(a['date']+' B04',a['input']) for a in read('sundial.json')['sources'])])
    return table(fields)

def compact():
    return """《山河彼岸》观景优化版  ·  随片署名
游戏画面、截图、全景与实机录像使用下列资料。完整清单与改编说明见《素材来源及授权》。

Derived from Federal Office of Topography swisstopo
SWISSIMAGE 10 cm · 2025 · 2736-1213，草地表面经裁切、重采样与重着色。
https://www.swisstopo.admin.ch/en/terms-of-use-free-geodata-and-geoservices

Contains modified Copernicus Sentinel data 2024.
Terrain Tiles by Mapzen / Tilezen, via AWS Open Data.
SRTM data courtesy of the U.S. Geological Survey. NASA / NGA.
GMTED2010 data courtesy of the U.S. Geological Survey. ETOPO1, NOAA.
Map services and data available from U.S. Geological Survey, National Geospatial Program.
https://registry.opendata.aws/terrain-tiles/
https://www.sciencebase.gov/catalog/item/62171f45d34ec739b2dbf3c2

""" + '\n\n'.join((d/s/'NOTICE.txt').read_text('utf-8-sig').strip() for s in ('huangpu','waitan','flock'))+"""

天空、扫描模型与部分表面由 Poly Haven 等以 CC0 提供。场地录音取自 yörgen 整理的 AustralWaves CC0 合集。
使用 Noto Sans CJK JP / SC，© 2014-2021 Adobe (http://www.adobe.com/). Noto is a trademark of Google Inc. SIL OFL 1.1.
"""
def build():
    files=gather()
    blurb=compact()
    text(out/'署名.txt',blurb)
    text(rel/'署名.txt',blurb)
    body=f"""# 《山河彼岸》观景优化版 · 素材来源及授权

沿用甲方提供的《山河彼岸》工程、河岸街道和登桥路线、移动控制、环境声合成及直接运行的 Windows 成品结构。在工作副本上调整地形、建筑、植物、光照、反射、运动、声音与观景操作。景观经过旋转、压缩、变形和重新布局，按一圈连续的想象山水设计。各地区、建筑的相对位置及比例均不作测绘用途。

单独拷贝或分发游戏时，请带上整个 **许可** 文件夹。另行分享录像、全景或游戏截图时，请附上 **署名.txt** 或在同一发布页写明相应来源和改动。素材和开源组件各自保留原许可，这些许可仅覆盖所标明的部分。下列链接用于追溯来源，游玩和常规构建均无需联网。

## 需要保留署名的资产

### 上海建筑和游船

[Polyfork · Contemporary Shanghai](https://polyfork.dev/kit/contemporary-shanghai-7f0da9) 免费版网格。作者 **Polyfork**，依[发布方许可](https://polyfork.dev/licensing)采用 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。工程保留原始 GLB，游戏调整布局和尺寸，拆分窗格与立面，重新绘制材质坐标、照明和遮蔽，加入水面运动。单项作者与完整链接同时收录在 Polyfork_CC-BY-4.0.txt。

{shanghai()}

### 上海楼群轮廓和高度

Yecheng Zhang, Huimin Zhao & Ying Long. [CMAB-The World's First National-Scale Multi-Attribute Building Dataset](https://doi.org/10.6084/m9.figshare.27992417.v7). figshare, 2025, v7. [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). [版本与许可记录](https://api.datacite.org/dois/10.6084/m9.figshare.27992417.v7)。采用上海局部轮廓、高度和用途估计值。抽取子集后按构图重排、变形、简化、三角化，另绘立面和照明。详见 CMAB_CC-BY-4.0.txt 和工程 raw/data/huangpu。

### 草甸微表面

**Derived from Federal Office of Topography swisstopo** · [SWISSIMAGE 10 cm · 2025 · 2736-1213](https://data.geo.admin.ch/ch.swisstopo.swissimage-dop10/swissimage-dop10_2025_2736-1213/swissimage-dop10_2025_2736-1213_0.1_2056.tif)。按[开放地理数据条款](https://www.swisstopo.admin.ch/en/terms-of-use-free-geodata-and-geoservices)及[署名指引](https://www.swisstopo.admin.ch/en/source-reference-ogd-swisstopo)使用。截取瑞士航片中的一块草皮，重采样、去除大尺度明暗，提取茎叶色斑和起伏，铺在重新塑形的草甸上。山脉取自天山。裁切参数与文件指纹见 swisstopo.txt。

### 羊群位置参考

Adrien Lebreton, Alexandra de Brito, Ewen Blaise, Thomas Jegorel, Léa Goin, Pierre-Guillaume Grisot, Estelle Nicolas 和 Louise Helary（2026）。[Drone images and their annotations of sheep in various conditions (for computer vision purpose)](https://doi.org/10.5281/zenodo.18889623)，Zenodo，ICAERUS，[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。保留 5 个俯拍样本的文字标注，按疏密、坡度、围栏及各羊只占地调整后，用于五块草坡上的布群。仅参考位置和形态，未收录照片。羊模型来自下列 Mint 清单。工程原始文件名与散列见 raw/data/flock/sources.json。

## 山体与水系数据

**Contains modified Copernicus Sentinel data 2024.** 使用 [Copernicus Sentinel 数据条款](https://sentinels.copernicus.eu/documents/247904/690755/Sentinel_Data_Legal_Notice)下的 Sentinel-2 影像。[L2A 云端优化影像](https://registry.opendata.aws/sentinel-2-l2a-cogs/)经选区、校正、重投影和调色后用于山体色彩、河滩纹理、然乌湖水体边界、后山林带和秋林的疏密与色彩。另用 [Google Cloud 公共数据中的 L1C](https://cloud.google.com/storage/docs/public-datasets/sentinel-2) 不同日期红光波段估计鸣沙山坡面细节。表中光学影像均已加工。分别见工程 raw/data 下的 optical、wash、ranwu、ranwu-forest、autumn、sundial 元数据。

[Mapzen / Tilezen Terrain Tiles](https://registry.opendata.aws/terrain-tiles/) · Skadi 高程，由 AWS Open Data 分发。依据[数据源说明](https://github.com/tilezen/joerd/blob/master/docs/attribution.md)列明鸣谢。SRTM data courtesy of the U.S. Geological Survey. NASA / NGA. GMTED2010 data courtesy of the U.S. Geological Survey. ETOPO1, NOAA. 以陆地区域 SRTM 高程为主，裁切、缩放、生成网格并与原地形过渡。

{geodata()}

近处细沙脊选用美国科罗拉多州的 [USGS 1 Meter 13 x45y418 CO_SanLuisJuanMiguel_2020_D20](https://www.sciencebase.gov/catalog/item/62171f45d34ec739b2dbf3c2)，发布于 2021-11-24。选取局部一米高程重塑沙脊及阴影，衔接鸣沙山。Map services and data available from U.S. Geological Survey, National Geospatial Program. [USGS 数据引用说明](https://www.usgs.gov/faqs/how-should-i-cite-datasets-and-services-national-map)。

## 开源代码、着色器与数据表

工程 third_party 保留选用版本及原许可。成品的许可目录同步提供全文。CloudNoiseGen 包含的噪声函数另附 NoiseShader、webgl-noise、glsl-worley 三份许可。

{third(files)}

## 拍摄素材与模型

### Poly Haven

下列 [Poly Haven 资产](https://polyhaven.com/license)按 [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) 使用。天空由两张高动态范围天空重定向、整色并提取光照遮蔽。其他资产按用途简化、重新组合成法线、反射、立面与植被层，或作为岩壁的形状样本。原版 Belfast 素材仍可用于回溯。

{ph()}

### 3D Free Game UI

[资产许可](https://3d.freegameui.net/en/license)为 CC0 1.0。树木按距离分层取样，车辆拆分成车漆与玻璃，街坊道具截取所需部件、调整尺寸和组合。

{town()}

### Mint

[Mint 的免费三维模型](https://mint.gg/free-3d-models)，各项按其资产页标注的 CC0 使用。工程保留 GLB。游戏内简化网格并按比例和材质用途重组，部分重新分配头颈、翅膀和船体动点。五种牛、马、羊的进一步姿态处理使用 [libigl](https://libigl.github.io/libigl/tutorial/) 的 ARAP 方法，[Python 绑定](https://github.com/libigl/libigl-python-bindings) 2.6.3 仅用于离线成形，成品和工程均不含该库。另有六顶毡房在原址自行建模，搭建方式参考 [UNESCO 关于毡房的介绍](https://ich.unesco.org/en/RL/traditional-knowledge-and-skills-in-making-kyrgyz-kazakh-and-karakalpak-yurts-turkic-nomadic-dwellings-02284)。

{mint()}

### 其他 CC0 资产

- Grab3D 提供的 [Saddlebags](https://grab3d.com/models/props/saddlebags/) 与 [Bedroll](https://grab3d.com/models/props/bedroll/)。取皮质驮袋和卷毯，去掉陈列架和枕头，按双峰驼背部重新布置。授权和文件校验值见 raw/data/fieldwork/cargo.json。

- [Sedan GT · Pearl White Four-Door Sports Sedan](https://willitblender.dev/assets/996b8060-fcc2-40cb-ba5c-8a17676d8072)，由 WillItBlender 制作。用于停车及远处车流，另设灯光、反射和行进路线。
- [ambientCG · Metal013](https://ambientcg.com/view?id=Metal013)，用于桥面金属构件。见 [ambientCG 许可](https://docs.ambientcg.com/license/)。
- [LivePBR · Nighttime Illuminated Glass Skyscraper Facade](https://livepbr.com/textures/nighttime-illuminated-glass-office-facade/)，用于高楼的 16 种玻璃窗格。原始包所附许可另存为 LivePBR_LICENSE-CC0.txt。

## 环境声和脚步

由 yörgen 整理的 [AustralWaves](https://australwaves.com/) 现场录音合辑，按[发布说明](https://yorgenmusic.itch.io/australwaves-cc0-field-recordings)以 CC0 1.0 提供。下表附所取原件和已知录音者。截取、重采样、滤波、交叠循环和脚步分段后，在游戏里与原工程实时生成的环境声按脚下材质、位置和方向混合。无配乐。文件指纹详见 AustralWaves.json。

{recordings()}

## 字体与开发工具

招牌与路牌沿用 [Noto Sans CJK JP Bold](https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/Japanese/NotoSansCJKjp-Bold.otf) 和 [Noto Sans CJK SC Medium](https://github.com/notofonts/noto-cjk/blob/main/Sans/OTF/SimplifiedChinese/NotoSansCJKsc-Medium.otf)，版本 2.004，[SIL Open Font License 1.1](https://github.com/notofonts/noto-cjk/blob/main/Sans/LICENSE)。工程 raw 内附两份原始字体与 OFL.txt。游戏读取绘制好的图集。© 2014-2021 Adobe (http://www.adobe.com/). Noto is a trademark of Google Inc.

开发和校验使用 Windows SDK、MSVC、Python 及图像处理库、Node.js、FFmpeg、浏览器与测试工具。工具本体未打包进游戏。实时成品通过 Windows 自带的图形、图像和音频接口运行。离线观景页使用随页附许可的 Pannellum。"""
    for p in [src,rel,out]:text(p/'素材来源及授权.md',body)
    print('Credits',sum(1 for f in out.glob('*') if f.is_file()),'files',len(body),'characters')
if __name__=='__main__':build()

