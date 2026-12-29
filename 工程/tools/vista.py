"""Compile full-azimuth incident radiance and extra game materials. No downloads."""
from pathlib import Path
import math
import numpy as np
import cv2

# Indices 12..55 in the game's existing material array
EXTRA='marble_cliff_01 marble_cliff_03 cliff_side rock_face_04 aerial_rocks_01 grass_ground aerial_sand worn_mossy_plasterwall mossy_stone_wall japanese_cedar_planks rocky_terrain_02 rock_pitted_mossy'.split()
EXTRA+='grey_roof_tiles grey_roof_01 japanese_stone_wall worn_brick_wall grey_plaster_02 worn_brick_floor castle_brick_01 black_painted_planks'.split()
EXTRA+='lacquered_cherry_wood weathered_brown_planks granite_tile_03 Metal013 izakaya concrete_block_wall_02 concrete_wall_006'.split()
EXTRA+='leafy_grass grass_path_2 sparse_grass poly_wool_herringbone'.split()
EXTRA+='rocks_ground_08 dry_ground_rocks withered_grass aerial_rocks_04'.split()
EXTRA+='ganges_river_pebbles dry_river_pebbles river_small_rocks mossy_rock'.split()
EXTRA+='rattan culm sudare'.split()
EXTRA+='marble_cliff_04 marble_cliff_06 hessian_380'.split()
def ease(a,b,x):
    u=np.clip((x-a)/(b-a),0,1)
    return u*u*(3-2*u)

def radiance():
    """Two directional HDR sky measurements. Only elevations above the observed
    roofs/trees are used. Pack a single continuous log-radiance hemisphere with
    the solar azimuth at u=.5. The game advances the clouds, not the solar disc.
    """
    sun=cv2.imread('data/the_sky_is_on_fire.hdr',-1)
    away=cv2.imread('data/grasslands_sunset.hdr',-1)
    width,height=8192,2048
    atlas=np.empty((height,width,4),np.uint8)
    x=(np.arange(width,dtype='f')+.5)/width-.5
    for j in range(0,height,64):
        y=90-(np.arange(64,dtype='f')[:,None]+j+.5)*(90/height)
        span=abs(x*360)[None,:]
        def sphere(h,u,v):
            vx,vy=np.broadcast_arrays((u%1)*h.shape[1]-.5,(.5-v/180)*h.shape[0]-.5)
            return cv2.remap(h,vx.astype('f'),np.maximum(vy,0).astype('f'),cv2.INTER_LINEAR,borderMode=cv2.BORDER_WRAP)[:,:,::-1]
        # Gently roll the low cloud deck up above the sun. At the zenith every
        # longitude converges to the same direction; nothing is mirrored at 0/360.
        elevation=y-(3.44*np.sin(np.minimum(y,17)*np.pi/34))*ease(73,19,y)
        # A strictly increasing remap at low altitudes prevents the last
        # usable row of sky being stretched into long vertical streaks.
        bottom=1.702+ease(38,65,span)*1.66
        y0=9.8
        f=np.minimum(1,y/y0)
        upper=y0-3.44*math.sin(y0*math.pi/34)
        elevation=np.where(y<y0,bottom+(upper-bottom)*f*(.401+.599*f),elevation)
        hot=sphere(sun,x+.6660,elevation)
        cold=sphere(away,x+.5999,10.2+y*.8866667)
        k=(1-ease(40,65,span))*(1-ease(50,82,y))
        l=(hot @ np.array([.26,.63,.11],'f'))
        hot=hot*(.8+.20*(1/np.maximum(.16,l))**.44)[:,:,None]
        # The cool side gets a hint of rose on lit cloud edges, with a blue dome.
        l=cold@np.array([.25,.65,.10],'f')
        high=ease(.8,1.62,l)*(1-ease(40,84,y))
        cold=cold**1.28*(1+high[:,:,None]*np.array([.38,.04,.03],'f'))
        sky=cold*(1-k[:,:,None])+hot*k[:,:,None]
        zen=ease(87,90,y)[:,:,None]
        sky=sky*(1-zen)+zen*np.array([.465,.828,1.37],'f')
        atlas[j:j+64,:,:3]=np.uint8(np.clip((np.log2(np.maximum(.0001,sky))+6)*(255/11)+.5,0,255))
        atlas[j:j+64,:,3]=255
    penumbra(atlas)
    return atlas

def penumbra(atlas):
    """Orthographic transmission in the otherwise unused alpha of the sky.
    The RGB panorama remains log HDR. Project its cloud breaks toward the
    valley along the solar axis, then blur by a finite angular sun radius.
    """
    unit=8192/(2*math.pi)
    portion=atlas[-1040:,2048:6144,:3].astype('f')*(11/255)-6
    log=np.log2((2**portion)@np.array([.26,.63,.11],dtype='f'))
    def blurred(im,s):
        return cv2.GaussianBlur(im,(0,0),s)
    trend=cv2.resize(blurred(cv2.resize(log,(512,130),interpolation=cv2.INTER_AREA),5.3),(4096,1040))
    openings=ease(-.312,.441,log-trend+.108*(trend-.37))
    disk=blurred(openings,4.58)
    a=math.radians(8.7)
    d=1640
    u=np.arange(4096,dtype='f')+.5-2048
    v=768-np.arange(1536,dtype='f')[:,None]-.5
    l=d*math.cos(a)-v*math.sin(a)
    x=2048+unit*np.arctan2(u,l)
    y=1040-unit*np.arctan2(d*math.sin(a)+v*math.cos(a),np.hypot(l,u))
    light=cv2.remap(disk,x-.5,y-.5,cv2.INTER_LINEAR,borderMode=cv2.BORDER_REPLICATE)
    weight=ease(2016,1198,abs(u))*ease(706,273,v)*ease(-237,-148,v)
    atlas[:,:,3]=147
    atlas[256:1792,2048:6144,3]=np.uint8(147+(light*255-147)*weight+.5)


