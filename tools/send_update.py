#!/usr/bin/env python3
import pathlib,subprocess,hashlib,struct,tempfile,os
from documents_usb import Phone
root=pathlib.Path(__file__).resolve().parent
chosen=subprocess.check_output(['osascript','-e','POSIX path of (choose folder with prompt "Escolha a pasta do pacote de atualizacao Pixel OS")'],text=True).strip();folder=pathlib.Path(chosen)
meta=(folder/'sistema.meta').read_bytes();sig=(folder/'sistema.sig').read_bytes();image=folder/'sistema.img'
if len(meta)!=112 or len(sig)!=64 or meta[:8]!=b'FLIPUPD1' or struct.unpack_from('<Q',meta,8)[0]!=100663296:raise SystemExit('Pacote invalido.')
if image.stat().st_size!=100663296 or hashlib.sha256(image.read_bytes()).digest()!=meta[16:48]:raise SystemExit('Imagem corrompida.')
public=pathlib.Path(os.environ.get('PIXEL_UPDATE_PUBLIC_KEY', str(root.parent/'local/keys/update-public.der')))
if not public.is_file():raise SystemExit('Chave publica ausente. Gere suas chaves locais ou defina PIXEL_UPDATE_PUBLIC_KEY.')
subprocess.run(['openssl','pkeyutl','-verify','-pubin','-keyform','DER','-inkey',str(public),'-rawin','-in',str(folder/'sistema.meta'),'-sigfile',str(folder/'sistema.sig')],check=True)
print('Pacote: '+meta[48:].split(b'\0',1)[0].decode(),flush=True)
phone=Phone()
try:
 for name in ['sistema.img','sistema.meta','sistema.sig']:phone.upload(folder/name,'Atualizacoes/'+name,overwrite=True)
finally:phone.close()
print('Pacote enviado. No celular: Mais aplicativos > Atualizar > Verificar pacote > Instalar atualizacao.')
