"""Branch skeletons from TreeForge's MIT recursive willow preset.
No separate installation and no runtime dependency. All branch attachments
and bend order are preserved. The game supplies the leaf sprays and bark.
"""
from pathlib import Path
import json,struct,sys
import numpy as np

src=Path(__file__).resolve().parents[1]
tool=src/'third_party'/'TreeForge'
sys.path.insert(0,str(tool))
from treeforge.core.parameters import ParameterSpace,common_specs
from treeforge.core.interfaces import GeneratorContext
from treeforge.generators.recursive import RecursiveGenerator
from treeforge.core.rng import RandomSource

seeds=(3,6,14,20,26,39,47,55)
config=json.loads((tool/'treeforge/presets/builtin/willow.json').read_text(encoding='utf8'))
def compile_tree(k):
    p=ParameterSpace(common_specs()+RecursiveGenerator.extra_specs()).defaults()
    p.update(config["parameters"])
    p.update(seed=k,branches=8+k%3,branch_decay=.53,levels=3,segments=11,
             length_ratio=.56+.031*(k%4),radius_ratio=.49,
             trunk_split_height=.225+.033*(k%4),twist=121.+(k%4)*7,branch_angle=46.-k%5,
             base_radius=.331,curve_variation=.651,gnarliness=.234,
             apical_dominance=.14,split_variation=.54)
    tree=RecursiveGenerator().build_skeleton(GeneratorContext(params=p,rng=RandomSource(k)))
    cloud=tree.positions()
    top=cloud[:,1].max()
    reach=np.linalg.norm(cloud[:,[0,2]],axis=1).max()
    # The lower tips of the longest whips just clear the masonry parapet.
    base=min(0.0,float(cloud[:,1].min()))
    for j,n in enumerate(tree.nodes):
        x,y,z=n.position
        assert -1<=n.parent<j and n.level in range(4)
        v=(y-base)/(top-base)
        if n.level==0 and y<top*.38:
            v=np.interp(y,[0.,top*.38],[0.,(.38*top-base)/(top-base)])
        yield struct.pack('<ffffii',x/reach,float(v),z/reach,n.radius/top,n.parent,n.level)
if __name__=='__main__':
    build=src.parent/'制作记录'/'build'
    build.mkdir(parents=True,exist_ok=True)
    with (build/'salix.src').open('wb') as fp:
        for k in seeds:
            nodes=list(compile_tree(k))
            print(f'Willow seed {k:2}, {len(nodes)} nodes')
            fp.write(struct.pack('<I',len(nodes)))
            fp.writelines(nodes)

