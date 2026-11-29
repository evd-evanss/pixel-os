#!/usr/bin/env python3
import os,termios,fcntl,struct,select,time,pathlib,re,glob,contextlib,secrets
class Phone:
 def __init__(self,activate=True):
  self.lock=open('/private/tmp/flip-lab-serial.lock','w');fcntl.flock(self.lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
  ports=glob.glob('/dev/cu.usbmodem*')
  if len(ports)!=1:raise RuntimeError('Conecte apenas o Pixel OS ao USB.')
  self.fd=os.open(ports[0],os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
  if activate:
   a=termios.tcgetattr(self.fd);a[0]=0;a[1]=0;a[3]=0;a[2]|=termios.CLOCAL|termios.CREAD;a[6][termios.VMIN]=0;a[6][termios.VTIME]=0;termios.tcsetattr(self.fd,termios.TCSANOW,a);fcntl.ioctl(self.fd,termios.TIOCMBIS,struct.pack('I',termios.TIOCM_DTR));time.sleep(.3)
  while select.select([self.fd],[],[],.05)[0]:os.read(self.fd,65536)
 def close(self):os.close(self.fd);self.lock.close()
 def request(self,line,marker=b'flip> ',timeout=8):
  data=(line+'\n').encode();sent=0
  while sent<len(data):
   try:sent+=os.write(self.fd,data[sent:])
   except BlockingIOError:select.select([],[self.fd],[],.1)
  out=bytearray();until=time.monotonic()+timeout
  while time.monotonic()<until:
   if select.select([self.fd],[],[],.1)[0]:
    chunk=os.read(self.fd,65536)
    if not chunk:break
    out.extend(chunk)
   if marker in out:
    if marker.startswith(b'DOC_'):
     at=out.find(marker)
     if b'\n' not in out[at:]:continue
    return bytes(out)
  raise RuntimeError('O celular nao respondeu. Verifique a conexao USB.')
 def listing(self,path=''):
  raw=self.request('docls '+(path.encode().hex() or '-'),b'DOC_END').decode(errors='replace');items=[]
  if 'DOC_ERROR' in raw:raise RuntimeError('Nao foi possivel listar Documentos.')
  for kind,size,name in re.findall(r'DOC_ENTRY ([DF]) (\d+) ([0-9a-f]+)',raw):items.append((kind,int(size),bytes.fromhex(name).decode()))
  return sorted(items,key=lambda v:(v[0]!='D',v[2]))
 def upload(self,source,relative,overwrite=False):
  source=pathlib.Path(source);size=source.stat().st_size
  if size>512*1024*1024:raise ValueError('Limite de 512 MB por arquivo.')
  target_encoded=relative.encode().hex();parent=str(pathlib.PurePosixPath(relative).parent);parent="" if parent=="." else parent+"/";staging=parent+".flip-usb-"+secrets.token_hex(8);encoded=staging.encode().hex();offset=0
  with source.open('rb') as f:
   while True:
    data=f.read(1024)
    if not data:break
    expected=f'DOC_PUT {offset} {len(data)}'.encode();out=self.request(f'docput {encoded} {offset} {data.hex()}',expected)
    if b'DOC_ERROR' in out:raise RuntimeError('Falha ao copiar arquivo.')
    offset+=len(data)
    if offset%(1024*1024)==0:print(f'{offset//1048576}/{(size+1048575)//1048576} MB',flush=True)
  if not size:
   self.request('docnew '+encoded,b'DOC_DONE')
   self.request(f'doccommit {encoded} {target_encoded} {int(overwrite)}',b'DOC_COMMITTED')
   return
  self.request('docdone '+encoded,b'DOC_DONE')
  self.request(f'doccommit {encoded} {target_encoded} {int(overwrite)}',b'DOC_COMMITTED')
 def download(self,relative,dest):
  encoded=relative.encode().hex();offset=0;dest=pathlib.Path(dest);temporary=dest.with_name(dest.name+'.flip-partial');created=False
  try:
   with temporary.open('xb') as f:
    created=True
    while True:
     raw=self.request(f'docget {encoded} {offset} 1024',f'DOC_DATA {offset} '.encode()).decode(errors='replace');m=re.search(r'DOC_DATA (\d+) (\d+) ([0-9a-f]*)',raw)
     if not m or int(m[1])!=offset:raise RuntimeError('Falha ao ler arquivo.')
     data=bytes.fromhex(m[3]);f.write(data);offset+=len(data)
     if offset>=int(m[2]):break
     if not data:raise RuntimeError('Transferencia incompleta.')
    f.flush();os.fsync(f.fileno())
   if dest.exists():raise FileExistsError('O destino ja existe. Escolha outro nome.')
   os.link(temporary,dest)
   temporary.unlink()
  finally:
   if created:
    with contextlib.suppress(FileNotFoundError):temporary.unlink()
