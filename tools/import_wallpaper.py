#!/usr/bin/env python3
import pathlib,subprocess,tempfile,os
from PIL import Image,ImageOps
from documents_usb import Phone
source=subprocess.check_output(['osascript','-e','POSIX path of (choose file with prompt "Escolha uma imagem para o papel de parede do Pixel OS")'],text=True).strip()
with Image.open(source) as original:
 image=ImageOps.fit(ImageOps.exif_transpose(original).convert('RGB'),(360,880),method=Image.Resampling.LANCZOS)
 rgba=image.convert('RGBA');r,g,b,a=rgba.split();raw=Image.merge('RGBA',(b,g,r,a)).tobytes()
fd,name=tempfile.mkstemp(prefix='flip-wallpaper-',suffix='.rgb')
try:
 with os.fdopen(fd,'wb') as f:f.write(raw)
 phone=Phone()
 try:phone.upload(name,'Papel-de-parede.rgb',overwrite=True)
 finally:phone.close()
 print('Imagem enviada. No celular: Aparencia > Papel de parede > Estilo 4.')
finally:pathlib.Path(name).unlink(missing_ok=True)
