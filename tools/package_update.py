#!/usr/bin/env python3
"""Assina metadados de uma imagem RECOVERY ja validada. A chave privada nao e incluida no pacote."""
import argparse,pathlib,hashlib,struct,subprocess,shutil
p=argparse.ArgumentParser();p.add_argument('--image',type=pathlib.Path,required=True);p.add_argument('--key',type=pathlib.Path,required=True);p.add_argument('--version',required=True);p.add_argument('--output',type=pathlib.Path,required=True);a=p.parse_args()
version=a.version.encode('ascii')
if len(version)>63:raise SystemExit('Versao muito longa.')
data=a.image.read_bytes()
if len(data)!=100663296 or data[:8]!=b'ANDROID!' or data[-64:-60]!=b'AVBf':raise SystemExit('Imagem RECOVERY completa invalida.')
a.output.mkdir(parents=True,exist_ok=True);target=a.output/'sistema.img'
if target.resolve()!=a.image.resolve():shutil.copyfile(a.image,target)
meta=b'FLIPUPD1'+struct.pack('<Q',len(data))+hashlib.sha256(data).digest()+version.ljust(64,b'\0');(a.output/'sistema.meta').write_bytes(meta)
subprocess.run(['openssl','pkeyutl','-sign','-rawin','-inkey',str(a.key),'-in',str(a.output/'sistema.meta'),'-out',str(a.output/'sistema.sig')],check=True)
print('Pacote assinado: '+a.version)
