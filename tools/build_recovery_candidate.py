#!/usr/bin/env python3
"""Prepara candidato UNSIGNED/UNTESTED. Nao comunica nem grava no aparelho."""
import argparse
import hashlib
import json
from pathlib import Path
import shlex
import subprocess
import sys

parser=argparse.ArgumentParser()
parser.add_argument('--stock',type=Path,required=True)
parser.add_argument('--ramdisk',type=Path,required=True)
parser.add_argument('--out',type=Path,required=True)
args=parser.parse_args()
stock,ramdisk,out=args.stock.resolve(),args.ramdisk.resolve(),args.out.resolve()
if out==stock: raise SystemExit('Saida nao pode sobrescrever original')
if not out.name.endswith('-UNSIGNED-UNTESTED.img'):
    raise SystemExit('Nome deve terminar em -UNSIGNED-UNTESTED.img')
aosp=Path(__file__).resolve().parent/'aosp'
parts=out.parent/'candidate-stock-components'
out.parent.mkdir(parents=True,exist_ok=True)
raw=subprocess.check_output([sys.executable,str(aosp/'unpack_bootimg.py'),'--boot_img',str(stock),'--out',str(parts),'--format','mkbootimg'],text=True)
options=shlex.split(raw)
if options[options.index('--header_version')+1]!='2':
    raise SystemExit('Este fluxo foi preparado apenas para recovery v2')
options[options.index('--ramdisk')+1]=str(ramdisk)
idx=options.index('--cmdline')+1
options[idx]+=' rdinit=/init'
subprocess.run([sys.executable,str(aosp/'mkbootimg.py'),*options,'--output',str(out)],check=True)
if out.stat().st_size>stock.stat().st_size: raise SystemExit('Candidato excede tamanho original')
check=out.parent/'candidate-verification'
subprocess.run([sys.executable,str(aosp/'unpack_bootimg.py'),'--boot_img',str(out),'--out',str(check)],check=True,stdout=subprocess.DEVNULL)
for name in ['kernel','dtb','recovery_dtbo']:
    if (parts/name).read_bytes()!=(check/name).read_bytes():
        raise SystemExit('Componente alterado: '+name)
if (check/'ramdisk').read_bytes()!=ramdisk.read_bytes(): raise SystemExit('Ramdisk divergente')
record={'status':'UNSIGNED / UNTESTED / NAO GRAVAR AINDA','stock':stock.name,'output':out.name,
        'sha256':hashlib.sha256(out.read_bytes()).hexdigest(),
        'checks':['Kernel identico ao original','DTB identico ao original','Recovery DTBO identico ao original','Ramdisk igual ao prototipo USB','Tamanho menor que a particao original'],
        'limitations':['AVB/footer Samsung nao produzidos','Nao foi testado em hardware','Requer caminho de recuperacao e desbloqueio ainda nao executados']}
out.with_suffix('.json').write_text(json.dumps(record,indent=2)+'\n')
print(json.dumps(record,indent=2))
