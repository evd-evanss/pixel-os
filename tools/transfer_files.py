#!/usr/bin/env python3
import pathlib,subprocess,sys
from documents_usb import Phone

def choose(title,values):
 script='on run argv\nset promptText to item 1 of argv\nset choices to items 2 thru -1 of argv\nset selected to choose from list choices with prompt promptText\nif selected is false then return ""\nreturn item 1 of selected\nend run'
 return subprocess.check_output(['osascript','-e',script,title,*values],text=True).strip()

def browse(phone,files=False):
 relative=''
 while True:
  entries=phone.listing(relative);labels=['[Esta pasta]'] if not files else []
  if relative:labels.append('[Acima]')
  mapping={}
  for kind,size,name in entries:
   if kind=='D' or files:
    label=('Pasta: ' if kind=='D' else 'Arquivo: ')+name;labels.append(label);mapping[label]=(kind,name)
  if not labels:raise RuntimeError('Pasta vazia.')
  selection=choose('Documentos/'+relative,labels)
  if not selection:return None
  if selection=='[Esta pasta]':return relative
  if selection=='[Acima]':relative=str(pathlib.PurePosixPath(relative).parent);relative='' if relative=='.' else relative;continue
  kind,name=mapping[selection];relative=(relative+'/' if relative else '')+name
  if kind=='F':return relative

def main():
 mode=choose('Transferir arquivos com o Pixel OS',['Enviar para o celular','Salvar arquivo do celular no Mac'])
 if not mode:return
 phone=Phone()
 try:
  if mode.startswith('Enviar'):
   source=subprocess.check_output(['osascript','-e','POSIX path of (choose file with prompt "Escolha o arquivo para enviar ao Pixel OS")'],text=True).strip();source=pathlib.Path(source)
   folder=browse(phone)
   if folder is None:return
   target=(folder+'/' if folder else '')+source.name
   if any(item[2]==source.name for item in phone.listing(folder)):raise RuntimeError('Ja existe um arquivo com esse nome. Renomeie antes de enviar.')
   phone.upload(source,target);print('Arquivo enviado para Documentos/'+target)
  else:
   relative=browse(phone,True)
   if relative is None:return
   folder=subprocess.check_output(['osascript','-e','POSIX path of (choose folder with prompt "Onde salvar o arquivo do Pixel OS?")'],text=True).strip()
   dest=pathlib.Path(folder)/pathlib.PurePosixPath(relative).name;phone.download(relative,dest);print('Arquivo salvo: '+str(dest))
 finally:phone.close()
if __name__=='__main__':
 try:main()
 except Exception as error:raise SystemExit(str(error))
