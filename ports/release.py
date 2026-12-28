"""Package only approved output files. Run from the project root after builds."""
from pathlib import Path
import hashlib,shutil,tarfile,zipfile
b=Path('build')
name='BLUE SPHERES RECOMPILED'
dest=b/'release'
dest.mkdir(exist_ok=True)
shutil.copy2(b/(name+'.apk'),dest/(name+' - Android ARM64.apk'))
shutil.copy2(b/(name+'.zip'),dest/(name+' - Windows x64.zip'))
with tarfile.open(dest/(name+' - Linux x64.tar.gz'),'w:gz') as tar:
    tar.add(b/'blue-spheres-test',arcname=name)
with zipfile.ZipFile(dest/(name+' - Web.zip'),'w',zipfile.ZIP_DEFLATED) as z:
    for file in ['index.html','game.js','game.wasm','qtloader.js','star.png']:
        z.write(b/'site'/file,file)
def check(filename,data):
    if data[256:260]==b'SEGA' or b'SEGA GENESIS    (C)SEGA 1994' in data or filename.lower().endswith(('.smd','.gen','.jks','.zip','.appimage')):
        raise ValueError(filename)
lines=[]
for path in sorted(dest.glob(name+' - *')):
    if path.suffix=='.gz':
        with tarfile.open(path) as tar:
            assert tar.getnames()==[name]
            check(name,tar.extractfile(name).read())
    else:
        with zipfile.ZipFile(path) as z:
            for f in z.namelist():
                check(f,z.read(f))
    lines.append(hashlib.sha256(path.read_bytes()).hexdigest()+'  '+path.name)
assert len(lines)==4
(dest/'SHA256SUMS').write_text('\n'.join(lines)+'\n')
