#!/usr/bin/env python3
"""Cria initramfs de arvore local regular, sem device nodes do host."""
import gzip,os,pathlib,stat,sys
root,out=map(pathlib.Path,sys.argv[1:])
if not root.is_dir() or not (root/'init').is_file():raise SystemExit('Expected a rootfs directory containing init.')
archive=bytearray();inode=0
for path in sorted(root.rglob('*')):
 inode+=1;name=path.relative_to(root).as_posix().encode()+b'\0'
 if path.is_symlink():
  mode=stat.S_IFLNK|0o777;data=os.readlink(path).encode()
 elif path.is_dir():
  mode=stat.S_IFDIR|0o755;data=b''
 elif path.is_file():
  mode=stat.S_IFREG|(path.stat().st_mode&0o777);data=path.read_bytes()
 else:raise SystemExit('Tipo nao suportado: '+str(path))
 fields=[inode,mode,0,0,1,0,len(data),0,0,0,0,len(name),0]
 archive.extend(b'070701'+''.join(f'{v:08x}' for v in fields).encode()+name);archive.extend(b'\0'*(-len(archive)%4));archive.extend(data);archive.extend(b'\0'*(-len(archive)%4))
name=b'TRAILER!!!\0';fields=[0,0,0,0,1,0,0,0,0,0,0,len(name),0]
archive.extend(b'070701'+''.join(f'{v:08x}' for v in fields).encode()+name);archive.extend(b'\0'*(-len(archive)%4))
out.write_bytes(gzip.compress(bytes(archive),mtime=0));print(out)
