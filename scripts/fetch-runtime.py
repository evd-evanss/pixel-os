#!/usr/bin/env python3
"""Download exact, recorded Alpine APKs; never follows guest symlinks on host."""
from pathlib import Path,PurePosixPath
import hashlib,json,urllib.request,tarfile,io
root=Path(__file__).resolve().parents[1];cache=root/'local/downloads';dest=root/'local/alpine-root';cache.mkdir(parents=True,exist_ok=True);dest.mkdir(parents=True,exist_ok=True)
def relative(name):
 p=PurePosixPath(name)
 if p.is_absolute() or '..' in p.parts:raise ValueError('Unsafe archive path: '+name)
 return Path(*p.parts)
def target(path):
 result=dest/path
 for parent in result.parents:
  if parent==dest:break
  if parent.is_symlink():raise ValueError('Symlink ancestor in archive')
 return result
for package in json.loads((root/'runtime/locks/alpine-aarch64.json').read_text()):
 url=package['url'];path=cache/url.rsplit('/',1)[-1]
 if not path.exists():urllib.request.urlretrieve(url,path)
 data=path.read_bytes();expected=package.get('sha256_observed',package.get('sha256_observado'))
 if hashlib.sha256(data).hexdigest()!=expected:raise SystemExit('Package checksum mismatch: '+path.name)
 with tarfile.open(fileobj=io.BytesIO(data),mode='r:gz',ignore_zeros=True) as archive:
  for member in archive:
   if member.name.startswith('.') or member.name in ('','/'):continue
   rel=relative(member.name);out=target(rel)
   if member.isdir():
    if out.is_symlink():raise ValueError('Directory is a symlink')
    out.mkdir(parents=True,exist_ok=True)
   elif member.isfile():
    out.parent.mkdir(parents=True,exist_ok=True)
    if out.is_symlink():out.unlink()
    out.write_bytes(archive.extractfile(member).read());out.chmod(member.mode&0o777)
   elif member.issym():
    out.parent.mkdir(parents=True,exist_ok=True)
    if out.is_symlink() or out.exists():out.unlink()
    # Kept as guest metadata. No host traversal through this link is allowed.
    out.symlink_to(member.linkname)
   elif member.islnk():
    source=target(relative(member.linkname))
    if source.is_symlink() or not source.is_file():raise ValueError('Unsafe archive hardlink')
    out.parent.mkdir(parents=True,exist_ok=True)
    if out.is_symlink():out.unlink()
    out.write_bytes(source.read_bytes());out.chmod(member.mode&0o777)
 print(package['name'],package['version'],flush=True)
print('Exact runtime packages extracted to local/alpine-root. No phone was accessed.')
