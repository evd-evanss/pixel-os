#!/usr/bin/env python3
from pathlib import Path
import argparse,sys,tarfile
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'tools'))
from runtime_tree import RuntimeTree
p=argparse.ArgumentParser();p.add_argument('--deps',type=Path,default=root/'local/alpine-root');args=p.parse_args();out=root/'build/browser-root';out.mkdir(parents=True,exist_ok=True);tree=RuntimeTree(args.deps,out)
for name in ['usr/bin/Xvfb','usr/bin/dillo','usr/bin/dpid','usr/bin/dpidc','usr/bin/curl','usr/bin/xkbcomp']:tree.add(name)
for directory in ['usr/lib/dillo','usr/share/dillo','etc/dillo','etc/fonts','usr/share/fontconfig','usr/share/X11/xkb']:
 for path in (args.deps/directory).rglob('*'):
  if path.is_file() or path.is_symlink():tree.add(path.relative_to(args.deps))
for pattern in ['usr/share/fonts/**/DejaVuSans.ttf','usr/share/fonts/**/DejaVuSansMono.ttf']:
 for path in args.deps.glob(pattern):tree.add(path.relative_to(args.deps))
tree.add('etc/ssl/certs/ca-certificates.crt')
with tarfile.open(root/'build/browser-runtime.tar.gz','w:gz') as archive:
 for path in out.rglob('*'):
  if path.is_file() or path.is_symlink():archive.add(path,arcname=str(path.relative_to(out)),recursive=False)
print('Browser runtime assembled locally. Not installed on any device.')
