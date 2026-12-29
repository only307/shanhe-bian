"""Calibrate an array of interior radiance maps for parallax-corrected windows."""
from pathlib import Path
import cv2
import numpy as np

root = Path(__file__).resolve().parents[1]
src = root/'raw'/'data'/'rooms'
out = root.parent/'交付'/'山河彼岸'/'data'
# Horizontal centre for viewing each apartment from its principal window.
optical_axis = {
    'kiara_interior': 0.017,
    'blinds': 0.588,
    'comfy_cafe': 0.252,
    'reading_room': 0.35,
    'lythwood_lounge': 0.16,
    'hotel_room': 0.278,
    'relax_inn_seaview_suite': 0.362,
    'decor_shop': 0.19,
}

def compile_room(name, offset):
    image = cv2.imdecode(np.fromfile(src/(name+'.hdr'), np.uint8), cv2.IMREAD_UNCHANGED)
    assert image.shape == (512, 1024, 3)
    frame = np.roll(image[:, :, ::-1], round(1024*(.5-offset)), axis=1)
    common = frame[145:367, 328:696]
    # A broad exposure shoulder protects lamps and stops background windows
    # from looking like daylight. Keep some of the real room white balance.
    key = np.percentile(common, 59, axis=(0,1)).astype('f')
    lum = float(key @ np.float32([.26,.67,.07]))
    rgb = frame / np.maximum(.52*lum+.48*key, .00002)
    rgb = np.sqrt(rgb/(rgb+5.4))
    a = np.ones((512,1024,4), 'f')
    a[:, :, :3] = rgb
    return np.uint8(np.clip(a*255+.5,0,255))


def compile_office():
    """Separate independent bays so their mip levels cannot leak into each other."""
    from zipfile import ZipFile
    from hashlib import sha256
    file = src / 'night_1k.zip'
    assert sha256(file.read_bytes()).hexdigest() == 'a71d7ceb7074738f69369d347702224ee95b9c41d33795a93148764b3802719d'
    with ZipFile(file) as archive:
        def read_map(name):
            item = next(x for x in archive.namelist() if x.endswith('_'+name+'.png'))
            return cv2.imdecode(np.frombuffer(archive.read(item), 'u1'), -1).astype('f') / 255.
        e = read_map('Emissive')[:, :, ::-1]
        base = read_map('BaseColor')[:, :, ::-1]
        cover = read_map('AO')
        slope = read_map('Roughness')
    # Sixteen bays with real detail. Skip unlit blanks. Preserve differences
    # in colour between cool strip lights and blinds catching warm light.
    with (out/'office.bin').open('wb') as f:
        for k in (0,1,2,4,5,6,7,8,9,11,12,13,14,15,18,19):
            x = round(1024*(k%7)/7) + 11
            y = round(1024*(k//7)/3) + 14
            rect = np.s_[y:y+226,x:x+124]
            light = e[rect] * cover[rect][:,:,None]
            light = light * (.207/max(.061,float(light.mean())))**.74
            spec = (.193+.913*base[rect].mean(axis=2)) * (1.10-.88*slope[rect])
            profile = np.dstack((light, spec))
            bay = cv2.resize(profile, (64,128), interpolation=cv2.INTER_AREA)
            np.uint8(np.clip(255*bay+.5,0,255)).tofile(f)
        print('16 office bays,',f.tell(),'bytes')

if __name__ == '__main__':
    out.mkdir(parents=True, exist_ok=True)
    compile_office()
    with (out/'rooms.bin').open('wb') as f:
        for name, angle in optical_axis.items():
            compile_room(name, angle).tofile(f)
        print(len(optical_axis), 'window environments,', f.tell(), 'bytes')

