#!/usr/bin/env python3
"""Extrai apenas imagens de boot de ZIP Samsung, sem expandir super.img."""
import argparse
import hashlib
import json
import pathlib
import shutil
import subprocess
import tarfile
import zipfile

parser=argparse.ArgumentParser()
parser.add_argument('firmware', type=pathlib.Path)
parser.add_argument('output', type=pathlib.Path)
args=parser.parse_args()
args.output.mkdir(parents=True,exist_ok=True)
wanted={'boot.img','vendor_boot.img','recovery.img','dtbo.img','vbmeta.img','vbmeta_system.img'}
manifest={'archive':args.firmware.name,'images':[]}
with zipfile.ZipFile(args.firmware) as archive:
    manifest['members']=archive.namelist()
    for package in archive.infolist():
        if not pathlib.PurePosixPath(package.filename).name.startswith(('AP_','BL_','CSC_')):
            continue
        with archive.open(package) as source:
            with tarfile.open(fileobj=source,mode='r|') as tar:
                for member in tar:
                    name=pathlib.PurePosixPath(member.name).name
                    plain=name.removesuffix('.lz4')
                    if plain not in wanted and not name.endswith('.pit'):
                        continue
                    if not member.isfile(): continue
                    path=args.output/name
                    with tar.extractfile(member) as data, path.open('wb') as dest:
                        shutil.copyfileobj(data,dest)
                    if name.endswith('.lz4'):
                        unpacked=args.output/plain
                        subprocess.run(['lz4','-d','-f',str(path),str(unpacked)],check=True)
                        path=unpacked
                    manifest['images'].append({'source':package.filename,'name':path.name,
                        'size':path.stat().st_size,'sha256':hashlib.sha256(path.read_bytes()).hexdigest()})
                    print(f'Extraido: {path}',flush=True)
            # Ler ate EOF garante que zipfile confira o CRC deste membro.
            while source.read(1024*1024): pass
    digest=hashlib.sha256()
    with args.firmware.open('rb') as source:
        for chunk in iter(lambda: source.read(4*1024*1024),b''):
            digest.update(chunk)
    manifest['archive_sha256']=digest.hexdigest()
(args.output/'manifest.json').write_text(json.dumps(manifest,indent=2)+'\n')
