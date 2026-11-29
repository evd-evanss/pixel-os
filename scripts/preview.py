#!/usr/bin/env python3
from pathlib import Path
import os,subprocess
from PIL import Image
root=Path(__file__).resolve().parents[1];out=root/'build/preview';out.mkdir(parents=True,exist_ok=True)
exe=out/'gui-preview';subprocess.run([os.environ.get('CC','cc'),'-O1','-DLAB_PREVIEW',str(root/'src/gui.c'),'-o',str(exe)],check=True)
for name,page in [('home',0),('apps',24),('appearance',21),('battery',5),('aios',25)]:
 ppm=out/(name+'.ppm');subprocess.run([str(exe),str(ppm),str(page)],check=True);Image.open(ppm).save(out/(name+'.png'))
print('Previews: '+str(out))
