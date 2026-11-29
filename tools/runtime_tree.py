"""Copy an explicit ELF dependency closure from a guest Linux tree."""
from pathlib import Path
import struct,shutil,os

def elf_dependencies(path):
 data=Path(path).read_bytes()
 if data[:6]!=b'\x7fELF\x02\x01':return [],None
 offset=struct.unpack_from('<Q',data,40)[0];size,count=struct.unpack_from('<HH',data,58);sections=[struct.unpack_from('<IIQQQQIIQQ',data,offset+i*size) for i in range(count)];needed=[]
 for section in sections:
  if section[1]!=6:continue
  strings=sections[section[6]];table=data[strings[4]:strings[4]+strings[5]]
  for pos in range(section[4],section[4]+section[5],16):
   tag,value=struct.unpack_from('<qQ',data,pos)
   if tag==1:needed.append(table[value:table.index(b'\0',value)].decode())
 program_offset=struct.unpack_from('<Q',data,32)[0];program_size,program_count=struct.unpack_from('<HH',data,54);interpreter=None
 for i in range(program_count):
  header=struct.unpack_from('<IIQQQQQQ',data,program_offset+i*program_size)
  if header[0]==3:interpreter=data[header[2]:header[2]+header[5]].rstrip(b'\0').decode()
 return needed,interpreter

class RuntimeTree:
 def __init__(self,source,destination):self.source=Path(source);self.destination=Path(destination);self.seen=set()
 def add(self,relative):
  relative=Path(relative)
  if relative.is_absolute() or '..' in relative.parts:raise ValueError('Unsafe runtime path')
  if str(relative) in self.seen:return
  self.seen.add(str(relative));source=self.source/relative;dest=self.destination/relative;dest.parent.mkdir(parents=True,exist_ok=True)
  if source.is_symlink():
   link=os.readlink(source)
   if dest.exists() or dest.is_symlink():dest.unlink()
   dest.symlink_to(link)
   target=Path(link.lstrip('/')) if link.startswith('/') else Path(os.path.normpath(relative.parent/link))
   self.add(target);return
  if not source.is_file():raise FileNotFoundError(source)
  shutil.copy2(source,dest);self.add_dependencies(dest)
 def add_dependencies(self,binary):
  needed,interpreter=elf_dependencies(binary)
  if interpreter:self.add(interpreter.lstrip('/'))
  for name in needed:
   for parent in ['lib','usr/lib']:
    if (self.source/parent/name).exists():self.add(Path(parent)/name);break
   else:
    if name=='libc.so' and (self.source/'lib/ld-musl-aarch64.so.1').is_file():
     self.add('lib/ld-musl-aarch64.so.1');alias=self.destination/'lib/libc.so'
     if not alias.is_symlink():alias.symlink_to('ld-musl-aarch64.so.1')
    else:raise FileNotFoundError('Runtime dependency: '+name)
