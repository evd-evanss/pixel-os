#!/usr/bin/env python3
from pathlib import Path
import argparse,shutil,sys
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'tools'))
from runtime_tree import RuntimeTree
parser=argparse.ArgumentParser();parser.add_argument('--device-dir',type=Path,default=root/'local/device');parser.add_argument('--deps',type=Path,default=root/'local/alpine-root');args=parser.parse_args()
modules=['sec_tsp_log','sec_common_fn','sec_cmd','sec_secure_touch','sec_tsp_dumpkey','sec_tclm_v2','stm_ts'];firmware=args.device_dir/'firmware/fts9cu80f_b2.bin';key=root/'local/keys/update-public.key'
for path in [firmware,key,*[args.device_dir/'modules'/(name+'.ko') for name in modules]]:
 if not path.is_file():raise SystemExit('Required local input: '+str(path))
if key.stat().st_size!=32:raise SystemExit('Expected a 32-byte Ed25519 public key.')
compiled=['gui','init','platform-mount','driver-loader','set-value','suspend-probe','web-reader','wifi-psk','font-raster','browser-bridge','update-helper','aios-run']
for name in compiled:
 if not (root/'build/arm64'/name).is_file():raise SystemExit('Compile first: '+name)
out=root/'build/rootfs'
if out.exists():shutil.rmtree(out)
for name in ['dev','proc','sys','config','tmp','run','vendor','cache','persist','lab','bin','lib/firmware','lib/modules','etc','usr/lib','usr/share']:(out/name).mkdir(parents=True,exist_ok=True)
tree=RuntimeTree(args.deps,out)
for name in compiled:
 target=out/('init' if name=='init' else 'lab/'+name);shutil.copy2(root/'build/arm64'/name,target);tree.add_dependencies(target)
for name in ['bin/busybox','sbin/wpa_supplicant','sbin/wpa_cli','usr/sbin/iw']:tree.add(name)
# BusyBox links are guest-relative and never executed during this assembly.
for name in ['sh','awk','grep','sed','tr','od','mv','rm','chmod','mkdir','wc','seq','sleep','ifconfig','route','cat','sync','mount','umount','df','cmp','ps','kill','date','head','tail','find','timeout','ln','ls','cp','readlink','dmesg','sha256sum','mknod','base64']:
 p=out/'bin'/name
 if not p.exists() and not p.is_symlink():p.symlink_to('busybox')
for name in modules:shutil.copy2(args.device_dir/'modules'/(name+'.ko'),out/'lib/modules'/(name+'.ko'))
shutil.copy2(firmware,out/'lib/firmware'/firmware.name);shutil.copy2(key,out/'lab/update-public.key')
for path in (root/'runtime/lab').glob('*.sh'):shutil.copy2(path,out/'lab'/path.name)
(out/'lab/build-id').write_text((root/'VERSION').read_text().strip()+'\n')
print('Rootfs assembled in build/rootfs; no device or partition was written.')
