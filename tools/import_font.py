#!/usr/bin/env python3
import pathlib,sys,subprocess,hashlib,re
from documents_usb import Phone
if len(sys.argv)>1:source=pathlib.Path(sys.argv[1]).expanduser()
else:source=pathlib.Path(subprocess.check_output(['osascript','-e','POSIX path of (choose file with prompt "Escolha uma fonte TTF ou OTF para o Pixel OS")'],text=True).strip())
if source.suffix.lower() not in ('.ttf','.otf') or not source.is_file():raise SystemExit('Escolha um arquivo .ttf ou .otf.')
data=source.read_bytes()
if not 12<=len(data)<=16*1024*1024 or data[:4] not in (b'\x00\x01\x00\x00',b'OTTO',b'true'):raise SystemExit('Fonte invalida ou maior que 16 MB.')
name=re.sub(r'[^A-Za-z0-9_-]','_',source.stem)[:70]+'-'+hashlib.sha256(data).hexdigest()[:8]+source.suffix.lower()
phone=Phone()
try:phone.upload(source,'Fontes/'+name)
finally:phone.close()
print('Fonte copiada. No celular: Fontes > Atualizar lista > Usar.\n'+name)
