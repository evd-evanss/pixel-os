import os,glob,termios,fcntl,struct
ports=glob.glob('/dev/cu.usbmodem*')
if len(ports)!=1:raise SystemExit('Conecte apenas o Pixel OS ao USB e tente novamente.')
fd=os.open(ports[0],os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
try:
 a=termios.tcgetattr(fd);a[0]=0;a[1]=0;a[3]=0;a[2]|=termios.CLOCAL|termios.CREAD;a[6][termios.VMIN]=0;a[6][termios.VTIME]=0
 termios.tcsetattr(fd,termios.TCSANOW,a);fcntl.ioctl(fd,termios.TIOCMBIS,struct.pack('I',termios.TIOCM_DTR))
 print('USB ativado para testes. Mantenha esta janela aberta e volte ao chat.',flush=True)
 input('Pressione Enter somente para encerrar os testes. ')
finally:os.close(fd)
