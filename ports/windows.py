import pathlib,subprocess,re
home=pathlib.Path('ucrt64')
files={p.name.lower():p for p in (home/'bin').glob('*.dll')}
q=[pathlib.Path('windows/BlueSpheres.exe'),files['sdl3.dll'],home/'share/qt6/plugins/platforms/qoffscreen.dll',home/'share/qt6/plugins/platforms/qwindows.dll']+[files[f] for f in ['qt6widgets.dll','qt6core.dll','qt6gui.dll','sdl2.dll','libarchive-13.dll'] if f in files]
seen=set()
missing=set()
while q:
 p=q.pop()
 if p in seen:continue
 seen.add(p)
 s=subprocess.check_output(['usr/bin/x86_64-w64-mingw32-objdump','-p',p]).decode(errors='ignore')
 for dep in re.findall('DLL Name: (.+)',s.lower().replace('dll name:','DLL Name:')):
  if dep in files:q.append(files[dep])
  elif not dep.startswith(('api-','ext-')):missing.add(dep)
print(sorted(missing))
print(' '.join(p.name for p in seen))
import shutil
dest=pathlib.Path('../BLUE SPHERES RECOMPILED')
(dest/'platforms').mkdir(parents=True,exist_ok=True)
for p in seen:
 shutil.copy2(p,dest/'platforms' if p.parent.name=='platforms' else dest)
(dest/'BlueSpheres.exe').replace(dest/'BLUE SPHERES RECOMPILED.exe')
(dest/'qt.conf').write_text('[Paths]\nPlugins=.\n')
shutil.copytree(home/'share/licenses',dest/'licenses',dirs_exist_ok=True)
(dest/'README.txt').write_text("""BLUE SPHERES RECOMPILED - private Windows x64 test build
Extract the whole ZIP into a folder and launch BLUE SPHERES RECOMPILED.exe.
Enter selects your Sonic & Knuckles (World) standalone ROM or single-ROM ZIP.
Hold A+S+D together on NO WAY. Enter launches a stage.
Up starts running, Left/Right turn, Space jumps and Esc pauses.
F selects a PC file, F2 opens Settings, F10 changes aspect and F11 toggles fullscreen.
Keep the DLLs and platforms folder next to the executable.
""")
shutil.make_archive(str(dest),'zip',dest.parent,dest.name)
