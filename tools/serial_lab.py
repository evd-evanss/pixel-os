#!/usr/bin/env python3
"""Administrative USB console client, adapted from the lab script.
Not ADB. Requires Pixel OS already booted and USB available.
"""
import argparse, os, pathlib, select, time
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--port',required=True,help='For example /dev/cu.usbmodemXXXX')
s=p.add_subparsers(dest='action',required=True)
c=s.add_parser('command');c.add_argument('commands',nargs='+')
u=s.add_parser('upload');u.add_argument('source',type=pathlib.Path);u.add_argument('destination')
a=p.parse_args()
if a.action=='upload':
    if not a.destination.startswith(('/tmp/','/lab/')) or '..' in a.destination or any(x.isspace() for x in a.destination):
        p.error('Upload destination must be a whitespace-free /tmp/ or /lab/ path without ..')
    data=a.source.read_bytes()
    if not data:p.error('Empty uploads are not supported by puthex')
fd=os.open(a.port,os.O_RDWR|os.O_NOCTTY|os.O_NONBLOCK)
def send(command,marker=b'flip> ',timeout=5):
    if '\n' in command or '\r' in command:raise ValueError('One console command per argument')
    data=(command+'\n').encode();offset=0;end=time.monotonic()+timeout
    while offset<len(data):
        if time.monotonic()>end:raise TimeoutError('USB write timeout')
        try:offset+=os.write(fd,data[offset:])
        except BlockingIOError:select.select([],[fd],[],0.1)
    result=bytearray()
    while time.monotonic()<end:
        if select.select([fd],[],[],0.1)[0]:
            try:part=os.read(fd,65536)
            except BlockingIOError:continue
            if not part:raise ConnectionError('USB disconnected')
            result.extend(part)
            if marker in result:return bytes(result)
    raise TimeoutError('USB response timeout; the command may already have run')
try:
    # Clear old replies, then establish a prompt before the first operation.
    while select.select([fd],[],[],0.1)[0]:
        if not os.read(fd,65536):raise ConnectionError('USB disconnected')
    send('')
    if a.action=='command':
        for command in a.commands:print(send(command).decode(errors='replace'))
    else:
        # puthex writes offsets without truncating: choose a NEW destination name.
        for offset in range(0,len(data),1024):
            chunk=data[offset:offset+1024]
            marker=f'PUT_OK {offset} {len(chunk)}'.encode()
            reply=send(f'puthex {a.destination} {offset} {chunk.hex()}',marker)
        print('UPLOAD_OK',a.destination,len(data))
finally:os.close(fd)
