"""Offline source archive and checksum utility. Python 3.11+, no packages."""
from pathlib import Path
import argparse,hashlib,os,stat,zipfile,tempfile

project=Path(__file__).resolve().parent.parent
root=project.parent
dest=root/'交付'
cache=root/'制作记录'/'build'
archive=dest/'工程源码.zip'
manifest=dest/'SHA256SUMS.txt'

def require(ok,message):
    if not ok:raise ValueError(message)

def listing(folder):
    paths={}
    require(folder.is_dir(),f'Missing folder {folder}')
    for p in sorted(folder.rglob('*')):
        meta=p.lstat()
        require(not p.is_symlink() and not getattr(meta,'st_file_attributes',0)&stat.FILE_ATTRIBUTE_REPARSE_POINT,
                f'Unexpected link {p}')
        if p.is_dir():continue
        key=p.relative_to(folder).as_posix()
        require(p.is_file() and p.resolve().is_relative_to(folder.resolve()),f'Unexpected object at {key}')
        require(not any(ch in key for ch in ('\n','\r','\\')),f'Invalid name {key}')
        if p!=manifest:paths[key]=p
    require(paths,f'Empty folder {folder}')
    return paths

def digest(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()

def check_archive(path):
    entries={project.name+'/'+name:p for name,p in listing(project).items()}
    with zipfile.ZipFile(path,'r') as z:
        names=z.namelist()
        require(len(names)==len(entries) and set(entries)==set(names),'Zip file list mismatch')
        for name,p in entries.items():
            require(z.getinfo(name).file_size==p.stat().st_size,'Zip size mismatch '+name)
            with z.open(name,'r') as src:
                require(hashlib.file_digest(src,'sha256').hexdigest()==digest(p),'Zip mismatch '+name)
    print('Source verified',len(entries),'files',sum(p.stat().st_size for p in entries.values()),'unpacked bytes',
          path.stat().st_size,'compressed bytes.',flush=True)

def make_source():
    cache.mkdir(parents=True,exist_ok=True)
    dest.mkdir(exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=cache,prefix='source-',suffix='.zip',delete=False) as f:
        tmp=Path(f.name)
    try:
        files=listing(project)
        with zipfile.ZipFile(tmp,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=5,allowZip64=True) as z:
            for name,p in files.items():
                method=zipfile.ZIP_STORED if p.suffix.lower() in ('.zip','.jpg','.png','.npz') else zipfile.ZIP_DEFLATED
                z.write(p,arcname=project.name+'/'+name,compress_type=method,compresslevel=5)
        check_archive(tmp)
        os.replace(tmp,archive)
    finally:
        if tmp.is_file():tmp.unlink()

def verify_delivery(require_all=False):
    actual=listing(dest)
    records={}
    for line in manifest.read_text(encoding='utf-8').splitlines():
        h,sep,name=line.partition(' *')
        require(sep and name not in records and len(h)==64,'Malformed manifest record '+line)
        require(name in actual,'Missing '+name)
        records[name]=h
    require(records,'Empty manifest')
    for key,h in records.items():
        require(digest(actual[key])==h,'Changed '+key)
    extra=sorted(set(actual)-set(records))
    if require_all:require(not extra,'Files not listed '+repr(extra))
    print('Delivery verified',len(records),'files',sum(actual[key].stat().st_size for key in records),'bytes.',
          len(extra),'unlisted files (game photos, etc).',flush=True)

def sums():
    cache.mkdir(parents=True,exist_ok=True)
    entries=listing(dest)
    with tempfile.NamedTemporaryFile(mode='w',encoding='utf-8',newline='\n',dir=cache,
                                     prefix='delivery-',suffix='.txt',delete=False) as f:
        tmp=Path(f.name)
        for name,p in entries.items():
            f.write(digest(p)+' *'+name+'\n')
    os.replace(tmp,manifest)
    verify_delivery(True)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('task',choices=('source','check-source','manifest','verify'))
    task=parser.parse_args().task
    if task=='source':make_source()
    if task=='check-source':check_archive(archive)
    if task=='manifest':sums()
    if task=='verify':verify_delivery()
